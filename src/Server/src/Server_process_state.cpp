#include <sys/socket.h>

#include <string>

#include "HTTPError.hpp"
#include "Logger.hpp"
#include "Server.hpp"
<<<<<<< HEAD

void Server::process_state(Connection* conn, int fired_fd)
=======
#include "ServerExcept.hpp"

void Server::process_state_(Connection* conn, int fired_fd)
>>>>>>> feat/response-builder
{
	switch (conn->state)
	{
		case (Connection::RECIEVING_REQUEST):
			process_recieving_request_(conn);
			break;
		case (Connection::IO_CGI):
			if (conn->cgi_write == fired_fd)
			{
				process_writing_cgi_(conn);
				break;
			}
			else if (conn->cgi_read == fired_fd)
			{
				process_reading_cgi_(conn);
				break;
			}
		case (Connection::SENDING_RESPONSE):
			process_sending_response_(conn);
			break;
		default:
			throw std::logic_error("unexpect state of Connection");
	}
}

namespace
{
<<<<<<< HEAD
std::string recieve(int fd)
{
	static const std::size_t RECIEVE_BUF_SIZE = 10;
	char recieveBuffer[RECIEVE_BUF_SIZE];
	ssize_t recieve_size;
	recieve_size = recv(fd, recieveBuffer, RECIEVE_BUF_SIZE, 0);
	if (recieve_size < 0)
		throw(std::runtime_error(
			"recv() failed or connection closed prematurely"));
	return (std::string(recieveBuffer, static_cast<std::size_t>(recieve_size)));
}

void parse_request(MockRequestParser& parser, const std::string& message)
{
	parser.parse(message);
}

void build_response(MockResponseBuilder& builder, const MockHttpRequest& req)
{
	builder.build(req);
}

void build_error_response(MockResponseBuilder& builder, int error_status_code)
{
	builder.build_error(error_status_code);
}

void launch_cgi(Connection* conn, ConnectionsManager& manager)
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
	return (conn->req_parser.step() == MockRequestParser::PS_COMPLETE);
}

bool is_cgi(Connection* conn)
{
	return (conn->res_builder.step() == MockResponseBuilder::BI_REQUEST_CGI);
}

void process_to_SENDING_RESPONSE(Connection* conn, Poller& poller)
{
	conn->state = Connection::SENDING_RESPONSE;
	Logger::debug() << "state processed to SENDING_RESPONCE";
	poller.modify(conn->sock_fd, Poller::WRITE);
	conn->sending_offset = 0;
}
}  // namespace

void Server::process_recieving_request(Connection* conn)
=======
	std::string recieve(int fd)
	{
		static const std::size_t RECIEVE_BUF_SIZE = 10;
		char recieveBuffer[RECIEVE_BUF_SIZE];
		ssize_t recieve_size;
		recieve_size = recv(fd, recieveBuffer, RECIEVE_BUF_SIZE, 0);
		if (recieve_size < 0) throw(ConnectionError("recv() failed or connection closed prematurely"));
		if (recieve_size == 0) throw(ConnectionError("recieved EOF"));
		return (std::string(recieveBuffer, static_cast<std::size_t>(recieve_size)));
	}

	void parse_request(HTTPRequestParser& parser, const std::string& message)
	{
		parser.feed(message.c_str());
	}

	void build_response(MockResponseBuilder& builder, const HTTPRequest& req)
	{
		builder.build(req);
	}

	void build_error_response(MockResponseBuilder& builder, const ProtcolError& e)
	{
		builder.build_error(e);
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
		return (conn->res_builder.step() == MockResponseBuilder::BI_REQUEST_CGI);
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
>>>>>>> feat/response-builder
{
	try
	{
		std::string message = recieve(conn->sock_fd);
		Logger::debug() << "recieved message:" << message;
		parse_request(conn->req_parser, message);
		if (!is_parse_complete(conn)) return;
		Logger::debug() << "parse completed";
		build_response(conn->res_builder, conn->req);
		if (is_cgi(conn))
		{
			Logger::debug() << "cgi requested";
			launch_cgi(conn, connections_table_);
			conn->state = Connection::IO_CGI;
			Logger::debug() << "state processed to IO_CGI";
			return;
		}
	}
<<<<<<< HEAD
	catch (const HTTPError& e)
	{
		build_error_response(conn->res_builder, e.status_code());
=======
	catch (const ProtcolError& e)
	{
		Logger::error() << e.what();
		build_error_response(conn->res_builder, e);
>>>>>>> feat/response-builder
	}
	process_to_SENDING_RESPONSE(conn, poller_);
}

void Server::process_writing_cgi_(Connection* conn)
{
	try
	{
		Logger::debug() << "recieved event WRITE_CGI";
		if (conn->res_builder.write_cgi(conn))
			connections_table_.remove(conn->cgi_write);
		return;
	}
	catch (const ProtcolError& e)
	{
		Logger::debug() << "CGI write throw " << e.what();
		build_error_response(conn->res_builder, e);
	}
	connections_table_.remove(conn->cgi_read);
	connections_table_.remove(conn->cgi_write);
	conn->res_builder.kill_cgi(conn);
	Logger::debug() << "killed CGI process";
	process_to_SENDING_RESPONSE(conn, poller_);
}

void Server::process_reading_cgi_(Connection* conn)
{
	try
	{
		Logger::debug() << "recieved event READ_CGI";
		if (!conn->res_builder.read_cgi(conn))	// true is cgi done
			return;
	}
	catch (const ProtcolError& e)
	{
		Logger::error() << "CGI read throw " << e.what();
		build_error_response(conn->res_builder, e);
	}
	connections_table_.remove(conn->cgi_read);
	connections_table_.remove(conn->cgi_write);
	conn->res_builder.kill_cgi(conn);
	Logger::debug() << "killed CGI process";
	process_to_SENDING_RESPONSE(conn, poller_);
}

namespace
{
	std::size_t send(int fd, const std::string& message)
	{
		ssize_t sent_bytes =
			::send(fd, message.c_str(), message.length(), MSG_NOSIGNAL);
		if (sent_bytes < 0) throw(ConnectionError("failed to send()"));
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
	Logger::debug() << "send message \"" << messaage
					<< "\" to client:" << conn->sock_fd;
	conn->sending_offset += sent_bytes;
	if (!is_all_sended(conn)) return;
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
			handle_timeout_connection(it->second, delete_list);
	}
	for (std::vector<int>::iterator it = delete_list.begin(); it != delete_list.end(); ++it)
		connections_table_.remove(*it);
}

void	Server::handle_timeout_connection(Connection* timeout_conn, std::vector<int>& delete_list)
{
	switch (timeout_conn->state)
	{
		case (Connection::RECIEVING_REQUEST):
			build_error_response(timeout_conn->res_builder, ClientTimeoutError(TIMEOUT_SEC));
			process_to_SENDING_RESPONSE(timeout_conn, poller_);
			timeout_conn->last_fired_time = std::time(NULL);
			break ;
		case (Connection::IO_CGI):
			delete_list.push_back(timeout_conn->cgi_read);
			delete_list.push_back(timeout_conn->cgi_write);
			timeout_conn->res_builder.kill_cgi(timeout_conn);
			Logger::debug() << "killed CGI process";
			build_error_response(timeout_conn->res_builder, CGITimeoutError(TIMEOUT_SEC));
			process_to_SENDING_RESPONSE(timeout_conn, poller_);
			timeout_conn->last_fired_time = std::time(NULL);
			break ;
		case (Connection::SENDING_RESPONSE):
			delete_list.push_back(timeout_conn->sock_fd);
			break ;
	}
}
