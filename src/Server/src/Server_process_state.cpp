#include "Server.hpp"
#include "Logger.hpp"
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
			case (Connection::SENDING_RESPONSE):
				process_sending_response(conn);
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
		return (std::string(recieveBuffer, static_cast<std::size_t>(recieve_size)));
	}

	void	parse_request(MockRequestParser& parser, const std::string& message)
	{
		parser.parse(message);
	}

	void	build_response(MockResponseBuilder& builder, const MockHttpRequest& req)
	{
		builder.build(req);
	}

	bool	is_parse_complete(Connection* conn)
	{
		return (conn->req_parser.step() == MockRequestParser::PS_COMPLETE);
	}

	bool	is_cgi(Connection* conn)
	{
		return (conn->res_builder.step() == MockResponseBuilder::BI_REQUEST_CGI);
	}
}	// namespace

void	Server::process_recieving_request(Connection* conn)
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
		conn->res_builder.launch_cgi(conn);
		Logger::debug() << "launched cgi process";
		connection_manager_.add(conn, conn->cgi_read, Poller::READ);
		connection_manager_.add(conn, conn->cgi_write, Poller::WRITE);
		Logger::debug() << "add cgi pipefd: R:" << conn->cgi_read << " and W:" << conn->cgi_write;
		conn->state = Connection::IO_CGI;
		Logger::debug() << "state processed to IO_CGI";
		return;
	}
	Logger::debug() << "state processed to SENDING_RESPONCE";
	conn->state = Connection::SENDING_RESPONSE;
	poller_.modify(conn->sock_fd, Poller::WRITE);
	conn->sending_offset = 0;
}

void Server::process_writing_cgi(Connection* conn)
{
	try
	{
		Logger::debug() << "recieved event WRITE_CGI";
		if (conn->res_builder.write_cgi(conn))
			connection_manager_.remove(conn->cgi_write);
	}
	catch (const std::exception& e)
	{
		std::cerr << e.what() << '\n';
		connection_manager_.remove(conn->cgi_read);
		connection_manager_.remove(conn->cgi_write);
		conn->res_builder.kill_cgi(conn);
		// エラーレスポンス作成
		conn->state = Connection::SENDING_RESPONSE;
		poller_.modify(conn->sock_fd, Poller::WRITE);
		conn->sending_offset = 0;
	}
}

void Server::process_reading_cgi(Connection* conn)
{
	try
	{
		Logger::debug() << "recieved event READ_CGI";
		if (conn->res_builder.read_cgi(conn))
		{
			connection_manager_.remove(conn->cgi_read);
			conn->res_builder.kill_cgi(conn);
			Logger::debug() << "state processed SENDING_RESPONSE";
			conn->state = Connection::SENDING_RESPONSE;
			poller_.modify(conn->sock_fd, Poller::WRITE);
			conn->sending_offset = 0;
		}
	}
	catch (const std::exception& e)
	{
		std::cerr << e.what() << '\n';
		connection_manager_.remove(conn->cgi_read);
		conn->res_builder.kill_cgi(conn);
		// エラーレスポンス作成
		conn->state = Connection::SENDING_RESPONSE;
		poller_.modify(conn->sock_fd, Poller::WRITE);
		conn->sending_offset = 0;
	}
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
