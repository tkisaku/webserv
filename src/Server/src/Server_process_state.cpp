#include <sys/socket.h>

#include <string>

#include "HTTPError.hpp"
#include "HTTPStatusCode.hpp"
#include "Logger.hpp"
#include "Server.hpp"
#include "ServerExcept.hpp"
#include "utils.hpp"
#include "ResponseBuilder.hpp"

namespace
{
	std::string recieve(int fd)
	{
		static const std::size_t RECIEVE_BUF_SIZE = 1000;
		char recieveBuffer[RECIEVE_BUF_SIZE];
		ssize_t recieve_size;
		recieve_size = recv(fd, recieveBuffer, RECIEVE_BUF_SIZE, 0);
		if (recieve_size < 0)
		{
			if (errno == EAGAIN || errno == EWOULDBLOCK)
				return (std::string(""));
			throw(ConnectionError("recv() failed or connection closed prematurely"));
		}
		return (std::string(recieveBuffer, static_cast<std::size_t>(recieve_size)));
	}
}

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
		case (Connection::IO_CGI):
			if (conn->cgi_write == fired_fd)
			{
				Logger::debug() << "writing cgi";
				process_writing_cgi_(conn);
				break ;
			}
			else if (conn->cgi_read == fired_fd)
			{
				Logger::debug() << "reading cgi";
				process_reading_cgi_(conn);
				break ;
			}
			else if (conn->sock_fd == fired_fd)
			{
				// catch either of (EPOLLERR | EPOLLHUP | EPOLLRDHUP) nothing to do. just send a CGI response then close connection.
				std::string message = recieve(fired_fd);
				Logger::debug() << "unexpected message from socket fd while CGI: " << escape_crlf(message);
				break ;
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
	void parse_request(HTTPRequestParser& parser, const std::string& message)
	{
		parser.feed(message);
	}

	void build_response(ResponseBuilder& builder, const HTTPRequest& req, const Config& conf, int port)
	{
		builder.build(req, conf, port);
	}

	void build_error_response(const Config& conf, Connection* conn, const ProtcolError& e)
	{
		const std::map<int, std::string>	error_pages = conf.servers().at(conn->port_number).error_pages();
		conn->res_builder.build_error(error_pages, e);
	}

	void launch_cgi(Connection* conn, ConnectionsTable& manager)
	{
		conn->res_builder.launch_cgi(conn);
		Logger::debug() << "launched cgi process";
		manager.add(conn, conn->cgi_read, Poller::READ);
		manager.add(conn, conn->cgi_write, Poller::WRITE);
		Logger::debug() << "add cgi pipefd: R:" << conn->cgi_read
						<< " and W:" << conn->cgi_write;
	}

	bool is_parse_complete(Connection* conn)
	{
		return (conn->req_parser.isCompleted());
	}

	bool is_cgi(Connection* conn)
	{
		return (conn->res_builder.step() == ResponseBuilder::BI_REQUEST_CGI);
	}

	void process_to_SENDING_RESPONSE(Connection* conn, Poller& poller)
	{
		conn->state = Connection::SENDING_RESPONSE;
		Logger::debug() << "state processed to SENDING_RESPONCE";
		poller.modify(conn->sock_fd, Poller::WRITE);
		conn->sending_offset = 0;
	}
}  // namespace

void Server::process_recieving_request_(Connection* conn)
{
	try
	{
		std::string message = recieve(conn->sock_fd);
		Logger::debug() << "recieved message:" << escape_crlf(message);
		parse_request(conn->req_parser, message);
		if (!is_parse_complete(conn)) return;
		Logger::debug() << "parse completed";
		build_response(conn->res_builder, conn->req, config_, conn->port_number);
		if (is_cgi(conn))
		{
			Logger::debug() << "cgi requested";
			launch_cgi(conn, connections_table_);
			conn->state = Connection::IO_CGI;
			Logger::debug() << "state processed to IO_CGI";
			return;
		}
	}
	catch (const ProtcolError& e)
	{
		Logger::error() << e.what();
		build_error_response(config_, conn, e);
	}
	process_to_SENDING_RESPONSE(conn, poller_);
}

namespace
{
	void	close_cgi(ConnectionsTable& connections_table, Connection* conn)
	{
		connections_table.remove(conn->cgi_read);
		connections_table.remove(conn->cgi_write);
		conn->res_builder.kill_cgi(conn);
		Logger::debug() << "killed CGI process";
	}
}

void Server::process_writing_cgi_(Connection* conn)
{
	try
	{
		if (conn->res_builder.write_cgi(conn))
			connections_table_.remove(conn->cgi_write);
		return;
	}
	catch (const ProtcolError& e)
	{
		Logger::debug() << "CGI write throw " << e.what();
		build_error_response(config_, conn, e);
	}
	close_cgi(connections_table_, conn);
	process_to_SENDING_RESPONSE(conn, poller_);
}

namespace
{
	void	build_cgi_response(ResponseBuilder& builder)
	{
		Logger::debug() << "build CGI response";
		throw HTTPError(SC_INTERNAL_SERVER_ERROR);
		(void) builder;
		// builder.build_cgi();
	}
}

void Server::process_reading_cgi_(Connection* conn)
{
	try
	{
		if (!conn->res_builder.read_cgi(conn))	// true is cgi done
			return;
		Logger::debug() << "reading CGI done";
		close_cgi(connections_table_, conn);
		build_cgi_response(conn->res_builder);
	}
	catch (const ProtcolError& e)
	{
		Logger::error() << "CGI read throw " << e.what();
		close_cgi(connections_table_, conn);
		build_error_response(config_, conn, e);
	}
	process_to_SENDING_RESPONSE(conn, poller_);
}

namespace
{
	std::size_t send(int fd, const std::string& message)
	{
		ssize_t sent_bytes =
			::send(fd, message.c_str(), message.length(), MSG_NOSIGNAL);
		if (sent_bytes < 0)
		{
			if (errno == EAGAIN || errno == EWOULDBLOCK)
				return (0);
			throw(ConnectionError("failed to send()"));
		}
		return (sent_bytes);
	}

	bool is_all_sended(Connection* conn)
	{
		return (conn->sending_offset == conn->res.to_str().length());
	}
}  // namespace

void Server::process_sending_response_(Connection* conn)
{
	std::string messaage = conn->res.to_str().substr(conn->sending_offset);
	ssize_t sent_bytes = send(conn->sock_fd, messaage);
	conn->sending_offset += sent_bytes;
	//Logger::debug() << "message: " << messaage;
	//Logger::debug() << "send " << sent_bytes << " bytes.";
	if (!is_all_sended(conn)) return;
	Logger::debug() << "send message \"" << escape_crlf(messaage)
					<< "\" to client:" << conn->sock_fd;
	connections_table_.remove(conn->sock_fd);
}

namespace
{
	bool	is_timeout(Connection* conn, double timeout_sec)
	{
		time_t	now = std::time(NULL);
		return (std::difftime(now, conn->last_fired_time) > timeout_sec);
	}
}

void	Server::process_timeout_connections_(void)
{
	std::vector<int>	delete_list;
	for (std::map<int, Connection*>::const_iterator it = connections_table_.connections_map().begin(); it != connections_table_.connections_map().end(); ++it)
	{
		if (is_timeout(it->second, static_cast<double>(TIMEOUT_SEC)))
		{
			Logger::debug() << "fd: " << it->first << " is timeout";
			handle_timeout_connection_(it->second, delete_list);
		}
	}
	for (std::vector<int>::iterator it = delete_list.begin(); it != delete_list.end(); ++it)
		connections_table_.remove(*it);
}

void	Server::handle_timeout_connection_(Connection* timeout_conn, std::vector<int>& delete_list)
{
	switch (timeout_conn->state)
	{
		case (Connection::RECIEVING_REQUEST):
			Logger::debug() << "timeout state is RECIEVING_REQUEST";
			build_error_response(config_, timeout_conn, ClientTimeoutError(TIMEOUT_SEC));
			process_to_SENDING_RESPONSE(timeout_conn, poller_);
			timeout_conn->last_fired_time = std::time(NULL);
			break ;
		case (Connection::IO_CGI):
			Logger::debug() << "timeout state is IO_CGI";
			delete_list.push_back(timeout_conn->cgi_read);
			delete_list.push_back(timeout_conn->cgi_write);
			timeout_conn->res_builder.kill_cgi(timeout_conn);
			Logger::debug() << "killed CGI process";
			build_error_response(config_, timeout_conn, ServerTimeoutError(TIMEOUT_SEC));
			process_to_SENDING_RESPONSE(timeout_conn, poller_);
			timeout_conn->last_fired_time = std::time(NULL);
			break ;
		case (Connection::SENDING_RESPONSE):
			Logger::debug() << "timeout state is SENDING_RESPONSE";
			delete_list.push_back(timeout_conn->sock_fd);
			break ;
	}
}
