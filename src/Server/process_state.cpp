#include <sys/socket.h>

#include <cstring>
#include <string>

#include "HTTPError.hpp"
#include "HTTPResponseBuilder.hpp"
#include "HTTPStatusCode.hpp"
#include "Logger.hpp"
#include "Server.hpp"
#include "ServerExcept.hpp"
#include "utils.hpp"

namespace
{
enum RecvStatus
{
	RECV_OK,
	RECV_NO_DATA,
	RECV_CLOSED
};
RecvStatus receive(int fd, std::string& received_data)
{
	static const std::size_t RECEIVE_BUF_SIZE = 1000;
	char                     receive_buffer[RECEIVE_BUF_SIZE];
	ssize_t                  receive_size;
	receive_size = recv(fd, receive_buffer, RECEIVE_BUF_SIZE, 0);
	if (receive_size < 0)
	{
		if (errno == EAGAIN || errno == EWOULDBLOCK) return RECV_NO_DATA;
		throw ConnectionError("recv() failed: " + std::string(strerror(errno)));
	}
	if (receive_size == 0) return RECV_CLOSED;
	received_data = std::string(receive_buffer, static_cast<std::size_t>(receive_size));
	return RECV_OK;
}
}  // namespace

void Server::process_state_(Connection* conn, int fired_fd)
{
	switch (conn->state)
	{
		case (Connection::RECIEVING_REQUEST):
			if (conn->sock_fd == fired_fd)
			{
				Logger::debug() << "recieving request";
				process_recieving_request_(conn);
				break;
			}
			throw std::logic_error("event from unexpect fd");
		case (Connection::READING_CGI):
			if (conn->cgi_read == fired_fd)
			{
				Logger::debug() << "reading cgi";
				process_reading_cgi_(conn);
				break;
			}
			else if (conn->sock_fd == fired_fd)
			{
				// catch either of (EPOLLERR | EPOLLHUP | EPOLLRDHUP) nothing to do. just send a CGI response then close connection.
				std::string message;
				receive(fired_fd, message);
				Logger::debug() << "unexpected message from socket fd while CGI: " << escape_crlf(message);
				break;
			}
			throw std::logic_error("event from unexpect fd");
		case (Connection::SENDING_RESPONSE):
			if (conn->sock_fd == fired_fd)
			{
				Logger::debug() << "sending response";
				process_sending_response_(conn);
				break;
			}
			throw std::logic_error("event from unexpect fd");
		default:
			throw std::logic_error("unexpect state of Connection");
	}
}

namespace
{
void parse_request(HTTPRequestParser& parser, const std::string& message) { parser.feed(message); }

void build_response(HTTPResponseBuilder& builder, const HTTPRequest& req) { builder.build(req); }

void build_error_response(Connection* conn, const ProtcolError& e) { conn->res_builder.build_error(e); }

void launch_cgi(Connection* conn, ConnectionsTable& table)
{
	conn->res_builder.launch_cgi(conn);
	Logger::debug() << "launched cgi process";
	table.add(conn, conn->cgi_read, Poller::READ);
	Logger::debug() << "add cgi pipefd: R:" << conn->cgi_read;
}

bool is_parse_complete(Connection* conn) { return (conn->req_parser.is_completed()); }

bool is_cgi(Connection* conn) { return (conn->res_builder.step() == HTTPResponseBuilder::BI_REQUEST_CGI); }

void process_to_sending_response(Connection* conn, Poller& poller)
{
	conn->state = Connection::SENDING_RESPONSE;
	Logger::debug() << "state processed to SENDING_RESPONCE";
	poller.modify(conn->sock_fd, Poller::WRITE);
	conn->sending_buf    = "";
	conn->sending_offset = 0;
}
}  // namespace

void Server::process_recieving_request_(Connection* conn)
{
	Logger::Indent indent;
	try
	{
		std::string message;
		switch (receive(conn->sock_fd, message))
		{
			case RECV_OK:
				Logger::debug() << "received message:" << escape_crlf(message);
				parse_request(conn->req_parser, message);
				break;
			case RECV_NO_DATA:
				Logger::debug() << "received no data because of non-blocking";
				return;
			case RECV_CLOSED:
				Logger::debug() << "client is closed";
				if (!conn->req_parser.is_completed()) throw HTTPError(SC_BAD_REQUEST);
				break;
		};
		if (!is_parse_complete(conn)) return;
		Logger::debug() << "parse completed";
		{
			const HTTPRequest& r = conn->req;
			Logger::debug() << "  method: " << r.method;
			Logger::debug() << "  path: " << r.path;
			if (!r.query_str.empty()) Logger::debug() << "  query: " << r.query_str;
			Logger::debug() << "  version: " << r.http_version;
			for (StrMap::const_iterator it = r.headers.begin(); it != r.headers.end(); ++it)
				Logger::debug() << "  header: " << it->first << ": " << it->second;
			Logger::debug() << "  body size: " << r.body.size();
		}

		build_response(conn->res_builder, conn->req);
		if (is_cgi(conn))
		{
			Logger::debug() << "cgi requested";
			launch_cgi(conn, connections_table_);
			conn->state = Connection::READING_CGI;
			Logger::debug() << "state processed to READING_CGI";
			return;
		}
	}
	catch (const ProtcolError& e)
	{
		Logger::error() << e.what();
		build_error_response(conn, e);
	}
	process_to_sending_response(conn, poller_);
}

namespace
{
void close_cgi(ConnectionsTable& connections_table, Connection* conn)
{
	connections_table.remove(conn->cgi_read);
	conn->res_builder.kill_cgi(conn);
	Logger::debug() << "killed CGI process";
}
}  // namespace

namespace
{
void build_cgi_response(HTTPResponseBuilder& builder, HTTPResponse& res)
{
	Logger::debug() << "build CGI response";
	builder.build_cgi(&res);
}
}  // namespace

void Server::process_reading_cgi_(Connection* conn)
{
	try
	{
		if (!conn->res_builder.read_cgi(conn)) return;
		Logger::debug() << "reading CGI done";
		close_cgi(connections_table_, conn);
		build_cgi_response(conn->res_builder, conn->res);
	}
	catch (const ProtcolError& e)
	{
		Logger::error() << "CGI read throw " << e.what();
		close_cgi(connections_table_, conn);
		build_error_response(conn, e);
	}
	process_to_sending_response(conn, poller_);
}

namespace
{
std::size_t send(int fd, const char* message, std::size_t length)
{
	ssize_t sent_bytes = ::send(fd, message, length, MSG_NOSIGNAL);
	if (sent_bytes < 0)
	{
		if (errno == EAGAIN || errno == EWOULDBLOCK) return (0);
		throw(ConnectionError("failed to send(): " + std::string(strerror(errno))));
	}
	return (sent_bytes);
}

}  // namespace

void Server::process_sending_response_(Connection* conn)
{
	Logger::Indent indent;
	Logger::debug() << "sending buf size:" << conn->sending_buf.size() << " sending offset:" << conn->sending_offset;
	if (conn->sending_buf.size() == conn->sending_offset)
	{
		conn->sending_buf    = conn->res.get_next_buffer();
		conn->sending_offset = 0;
		if (conn->sending_buf.empty())
		{
			Logger::info() << "Successfully sent response to fd:" << conn->sock_fd;
			connections_table_.remove(conn->sock_fd);
			return;
		}
	}
	Logger::debug() << "sending_buf:" << escape_crlf(conn->sending_buf) << " sending_offset:" << conn->sending_offset;
	ssize_t sent_bytes = send(conn->sock_fd, conn->sending_buf.c_str() + conn->sending_offset, conn->sending_buf.size() - conn->sending_offset);
	conn->sending_offset += sent_bytes;
}

namespace
{
bool is_timeout(Connection* conn, double timeout_sec)
{
	time_t now = std::time(NULL);
	return (std::difftime(now, conn->last_fired_time) > timeout_sec);
}
}  // namespace

void Server::process_timeout_connections_(void)
{
	std::vector<int> delete_list;
	for (std::map<int, Connection*>::const_iterator it = connections_table_.connections_map().begin();
	     it != connections_table_.connections_map().end(); ++it)
	{
		if (is_timeout(it->second, static_cast<double>(TIMEOUT_SEC)))
		{
			Logger::warn() << "fd: " << it->first << " is timeout";
			handle_timeout_connection_(it->second, delete_list);
		}
	}
	for (std::vector<int>::iterator it = delete_list.begin(); it != delete_list.end(); ++it) connections_table_.remove(*it);
}

void Server::handle_timeout_connection_(Connection* timeout_conn, std::vector<int>& delete_list)
{
	switch (timeout_conn->state)
	{
		case (Connection::RECIEVING_REQUEST):
			Logger::debug() << "timeout state is RECIEVING_REQUEST";
			build_error_response(timeout_conn, ClientTimeoutError(TIMEOUT_SEC));
			process_to_sending_response(timeout_conn, poller_);
			timeout_conn->last_fired_time = std::time(NULL);
			break;
		case (Connection::READING_CGI):
			Logger::debug() << "timeout state is READING_CGI";
			delete_list.push_back(timeout_conn->cgi_read);
			timeout_conn->res_builder.kill_cgi(timeout_conn);
			Logger::debug() << "killed CGI process";
			build_error_response(timeout_conn, ServerTimeoutError(TIMEOUT_SEC));
			process_to_sending_response(timeout_conn, poller_);
			timeout_conn->last_fired_time = std::time(NULL);
			break;
		case (Connection::SENDING_RESPONSE):
			Logger::debug() << "timeout state is SENDING_RESPONSE";
			Logger::info() << "connection closed by peer on fd:" << timeout_conn->sock_fd;
			delete_list.push_back(timeout_conn->sock_fd);
			break;
	}
}
