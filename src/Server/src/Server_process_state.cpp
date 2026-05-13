#include "Server.hpp"
#include "Logger.hpp"
#include "HttpError.hpp"
#include <string>
#include <sys/socket.h>

void	Server::process_state(Connection* conn, int fired_fd)
{
	try
	{
		switch (conn->state)
		{
			case (Connection::RECIEVING_REQUEST):
				process_recieving_request(conn);
				break;
			case (Connection::IO_CGI):
				if (conn->cgi_write == fired_fd)
				{
					process_writing_cgi(conn);
					break;
				}
				else if (conn->cgi_read == fired_fd)
				{
					process_reading_cgi(conn);
					break;
				}
			case (Connection::SENDING_RESPONSE):
				process_sending_response(conn);
				break;
			default:
				throw std::runtime_error("unexpect state of Connection");
		}
	}
	catch (std::exception& e)
	{
		Logger::error() << e.what();
	}
}

namespace
{
	std::string	recieve(int fd)
	{
		static const std::size_t RECIEVE_BUF_SIZE = 10;
		char recieveBuffer[RECIEVE_BUF_SIZE];
		ssize_t recieve_size;
		recieve_size = recv(fd, recieveBuffer, RECIEVE_BUF_SIZE,0);
		if (recieve_size < 0)
			throw (std::runtime_error("recv() failed or connection closed prematurely"));
		if (recieve_size == 0)
			throw (std::runtime_error("recieved EOF"));
		return (std::string(recieveBuffer, static_cast<std::size_t>(recieve_size)));
	}

	void	parse_request(HttpRequestParser& parser, const std::string& message)
	{
		parser.feed(message.c_str());
	}

	void	build_response(MockResponseBuilder& builder, const HttpRequest& req)
	{
		builder.build(req);
	}

	void	build_error_response(MockResponseBuilder& builder, int error_status_code)
	{
		builder.build_error(error_status_code);
	}

	void	launch_cgi(Connection* conn, ConnectionsTable& manager)
	{
		conn->res_builder.launch_cgi(conn);
		Logger::debug() << "launched cgi process";
		manager.add(conn, conn->cgi_read, Poller::READ);
		manager.add(conn, conn->cgi_write, Poller::WRITE);
		Logger::debug() << "add cgi pipefd: R:" << conn->cgi_read << " and W:" << conn->cgi_write;
	}

	bool	is_parse_complete(Connection* conn)
	{
		return (conn->req_parser.isCompleted());
	}

	bool	is_cgi(Connection* conn)
	{
		return (conn->res_builder.step() == MockResponseBuilder::BI_REQUEST_CGI);
	}

	void	process_to_SENDING_RESPONSE(Connection* conn, Poller& poller)
	{
		conn->state = Connection::SENDING_RESPONSE;
		Logger::debug() << "state processed to SENDING_RESPONCE";
		poller.modify(conn->sock_fd, Poller::WRITE);
		conn->sending_offset = 0;
	}
}	// namespace

void	Server::process_recieving_request(Connection* conn)
{
	try
	{
		std::string	message = recieve(conn->sock_fd);
		Logger::debug() << "recieved message:" << message;
		parse_request(conn->req_parser, message);
		if (!is_parse_complete(conn))
			return;
		Logger::debug() << "parse completed";
		build_response(conn->res_builder, conn->req);
		if (is_cgi(conn))
		{
			Logger::debug() << "cgi requested";
			launch_cgi(conn, connection_manager_);
			conn->state = Connection::IO_CGI;
			Logger::debug() << "state processed to IO_CGI";
			return;
		}
	}
	catch (const HttpError& e)
	{
		Logger::error() << e.what();
		build_error_response(conn->res_builder, e.status_code);
	}
	catch (const std::runtime_error& e)
	{
		connection_manager_.remove(conn->sock_fd);
		return ;
	}
	process_to_SENDING_RESPONSE(conn, poller_);
}

void Server::process_writing_cgi(Connection* conn)
{
	try
	{
		Logger::debug() << "recieved event WRITE_CGI";
		if (conn->res_builder.write_cgi(conn))
			connection_manager_.remove(conn->cgi_write);
		return ;
	}
	catch (HttpError& e)
	{
		Logger::debug() << e.what();
		connection_manager_.remove(conn->cgi_read);
		connection_manager_.remove(conn->cgi_write);
		conn->res_builder.kill_cgi(conn);
		Logger::debug() << "killed CGI process";
		build_error_response(conn->res_builder, e.status_code);
		process_to_SENDING_RESPONSE(conn, poller_);
	}
}

void Server::process_reading_cgi(Connection* conn)
{
	try
	{
		Logger::debug() << "recieved event READ_CGI";
		if (!conn->res_builder.read_cgi(conn)) // true is cgi done
			return ;
		connection_manager_.remove(conn->cgi_read);
		conn->res_builder.kill_cgi(conn);
		Logger::debug() << "killed CGI process";
	}
	catch (HttpError& e)
	{
		// the module
			build_error_response(conn->res_builder, e.status_code);
		// Serverの担当
		Logger::debug() << e.what();
		connection_manager_.remove(conn->cgi_read);
		conn->res_builder.kill_cgi(conn);
		Logger::debug() << "killed CGI process";
		
	}
	process_to_SENDING_RESPONSE(conn, poller_);
}

namespace
{
	std::size_t send(int fd, const std::string& message)
	{
		ssize_t sent_bytes = ::send(fd, message.c_str(), message.length(), MSG_NOSIGNAL);
		if (sent_bytes < 0) throw std::runtime_error("send() failed");
		return (sent_bytes);
	}

	bool	is_all_sended(Connection* conn)
	{
		return (conn->sending_offset == conn->res.to_str().length());
	}
}  // namespace

void Server::process_sending_response(Connection* conn)
{
	std::string	messaage = conn->res.to_str().substr(conn->sending_offset);
	ssize_t	sent_bytes = send(conn->sock_fd, messaage);
	if (sent_bytes < 0)
		throw (std::runtime_error("failed to send()"));
	Logger::debug() << "send message \"" << messaage << "\" to client:" << conn->sock_fd;
	conn->sending_offset += sent_bytes;
	if (!is_all_sended(conn))
		return ;
	connection_manager_.remove(conn->sock_fd);
}
