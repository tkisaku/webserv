#include "Server.hpp"
#include "Logger.hpp"
#include <string>
#include <sys/socket.h>

void Server::process_state(Connection* conn, int fired_fd)
{
	(void)fired_fd;
	switch (conn->state)
	{
		case (Connection::RECIEVE_REQUEST):
			process_recieving_request(conn);
			break;
		case (Connection::SENDING_RESPONSE):
			process_sending_response(conn);
			break;
		//case (Connection::State::IO_CGI):
		//	if (fd->cgi_write_ == fired_fd)
		//	{
		//		process_writing_cgi(fd);
		//		break;
		//	}
		//	else if (fd->cgi_read_ == fired_fd)
		//	{
		//		process_reading_cgi(fd);
		//		break;
		//	}
		default:
			throw std::runtime_error("unexpect state of Connection");
	}
}

namespace
{
//Connection* accept(int fd)
//{
//	struct sockaddr_in new_addr;
//	unsigned int addr_size = sizeof(new_addr);
//	int new_fd =
//		::accept(fd, reinterpret_cast<struct sockaddr*>(&new_addr), &addr_size);
//	if (new_fd < 0) std::runtime_error("accept() failed");
//	// TODO: implement out
//	// std::cout << "accepted new socket " << *this << std::endl;   return (new
//	return new Connection(fd, Connection::RECIEVING_REQUEST);
//}
}  // namespace

//void Server::process_listening_clinet(Connection* fd)
//{
//	if (fd->state != Connection::LISTENING_CLINENT) return;
//	Connection* new_connection = accept(fd->sock_fd_);
//	connection_manager_.add(new_connection);
//}

namespace
{
	std::string recieve(int fd)
	{
		static const std::size_t RECIEVE_BUF_SIZE = 10;
		char recieveBuffer[RECIEVE_BUF_SIZE];
		ssize_t recieve_size;
		recieve_size = recv(fd, recieveBuffer, RECIEVE_BUF_SIZE,0); // TODO: set non blocking here
		if (recieve_size < 0)
			throw (std::runtime_error("recv() failed or connection closed prematurely"));
		return (std::string(recieveBuffer, static_cast<std::size_t>(recieve_size)));
	}

// TODO: implement for http server!!
	//int	build_request( /*HttpRequest& req, const std::string& string*/ )
	//{
		
	//}

}  // namespace

// str -> req -> res -> ?cgi connection
void	Server::process_recieving_request(Connection* conn)
{
	std::string	message = recieve(conn->sock_fd);
	Logger::debug() << "recieved message:" << message;
	conn->parse_request(message);
	switch (conn->state)
	{
		case (Connection::IO_CGI):
			break ;
		case (Connection::BUILD_RESPONSE):
			break ;
		default:
			std::logic_error("unexpected states");
	}
	//if (conn->req_.step != HttpRequest::COMPLETE) return;
	//conn->builder_.build_response(conn->res_, conn->req_);
	//if (conn->res_.step == HttpResponse::REQUESTING_CGI)
	//{
	//	conn->builder_.launch_cgi(conn);
	//	connection_manager_.register_cgi_in(conn);
	//	connection_manager_.register_cgi_out(conn);
	//	// add cgi conn to poller. don't remove client conn from poller
	//	conn->state = Connection::IO_CGI;
	//	return;
	//}
	//else if (conn->res_.step == HttpResponse::COMPLETE)
	//{
	//	conn->state = Connection::SENDING_RESPONSE;
	//	// size_t sent等送信用データの初期化
	//	return;
	//}
}

//void Server::process_writing_cgi(Connection* conn)
//{
//	try
//	{
//		if (conn->builder_.write_cgi(conn))
//			connection_manager_.unregister_cgi_in(conn);
//	}
//	catch (const std::exception& e)
//	{
//		std::cerr << e.what() << '\n';
//		if (conn->cgi_write_ != -1) connection_manager_.unregister_cgi_in(conn);
//		if (conn->cgi_read_ != -1) connection_manager_.unregister_cgi_out(conn);
//		conn->builder_.close_cgi(conn);
//		// エラーレスポンス作成
//		conn->state = Connection::SENDING_RESPONSE;
//	}
//}

//void Server::process_reading_cgi(Connection* conn)
//{
//	try
//	{
//		if (conn->builder_.read_cgi(conn))
//		{
//			if (conn->cgi_write_ != -1) connection_manager_.unregister_cgi_in(conn);
//		if (conn->cgi_read_ != -1) connection_manager_.unregister_cgi_out(conn);
//			conn->builder_.close_cgi(conn);
//			conn->state = Connection::SENDING_RESPONSE;
//		}
//	}
//	catch (const std::exception& e)
//	{
//		std::cerr << e.what() << '\n';
//		if (conn->cgi_write_ != -1) connection_manager_.unregister_cgi_in(conn);
//		if (conn->cgi_read_ != -1) connection_manager_.unregister_cgi_out(conn);
//		conn->builder_.close_cgi(conn);
//		// エラーレスポンス作成
//		conn->state = Connection::SENDING_RESPONSE;
//	}
//}

namespace
{
	std::size_t send(int fd, const std::string& message)
	{
		ssize_t sent_bytes = ::send(fd, message.c_str(), message.length(), 0);
		if (sent_bytes < 0) throw std::runtime_error("send() failed");
		return (sent_bytes);
	}

}  // namespace

void Server::process_sending_response(Connection* conn)
{
	std::string	messaage = "it is message from server";
	ssize_t	sent_bytes = send(conn->sock_fd, messaage);
	if (sent_bytes < 0)
		throw (std::runtime_error("failed to send()"));
	Logger::debug() << "send message \"" << messaage << "\" to client:" << conn->sock_fd;
	conn->sending_offset += sent_bytes;
	if (conn->sending_offset < 15)
		return ;
	connection_manager_.remove(conn);
	//std::string res_str = fd->res.to_str();
	//ssize_t sent_bytes = send(fd->sock_fd, res_str);
	//if (sent_bytes < 0)
	//	throw (std::runtime_error("failed to send()"));
	//// TODO: send offset management here
	//ssize_t offset = 0;
	//if (res_str.size() != sent_bytes + offset) return;
	//connection_manager_.remove(fd);
}
