
#include "Server.hpp"
#include "Logger.hpp"

#include <netinet/in.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>

#include <iostream>
#include <stdexcept>
#include <string>
#include <cstring>

//#include "HTTP.hpp"
//#include "ResponseBuilder.hpp"

namespace
{
	void init_socket_address(struct sockaddr_in &addr, in_addr_t ip_addr, unsigned short port_number)
	{
		memset(&addr, 0, sizeof(addr));
		addr.sin_family = AF_INET;
		addr.sin_addr.s_addr = ip_addr;
		addr.sin_port = htons(port_number);
	}

	int	open_listen_sock_fd(unsigned short port_number)
	{
		int	fd = socket(PF_INET, SOCK_STREAM, IPPROTO_TCP);
		if (fd < 0)
			throw std::runtime_error("socket() failed");
		int opt = 1;
		if (setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0)
			throw std::runtime_error("setsockopt() failed");
		struct sockaddr_in	addr;
		init_socket_address(addr, htonl(INADDR_ANY), port_number);
		if (bind(fd, reinterpret_cast<struct sockaddr *>(&addr), sizeof(addr)) < 0)
			throw std::runtime_error("bind() failed");
		static const std::size_t MAX_PENDING = 5;
		if (listen(fd, MAX_PENDING) < 0)
			throw std::runtime_error("listen() failed");
		return (fd);
	}


	int	accept_connection_fd(int listen_fd)
	{
		struct sockaddr_in new_addr;
		unsigned int addr_size = sizeof(new_addr);
		int new_fd = accept(listen_fd, reinterpret_cast<struct sockaddr*>(&new_addr), &addr_size);
		if (new_fd < 0) std::runtime_error("accept() failed");
		Logger::debug() << "accept new socket fd:" << new_fd;
		return (new_fd);
	}
}

Server::Server(const Config& config)
:connection_manager_(poller_), config_(config)
{
	try
	{
		for (std::map<int, ServerConf>::const_iterator it = config_.servers().begin(); it != config_.servers().end(); ++it)
		{
			int	listen_sock_fd = open_listen_sock_fd(it->first);
			listen_fd_port_map_.insert(std::make_pair(listen_sock_fd, it->first));
			poller_.add(listen_sock_fd, Poller::READ);
		}
	}
	catch (std::runtime_error& e)
	{
		for (std::map<int, int>::iterator it = listen_fd_port_map_.begin(); it != listen_fd_port_map_.end(); ++it)
			close(it->second);
		throw ;
	}
}

Server::~Server()
{
	for (std::map<int, int>::iterator it = listen_fd_port_map_.begin(); it != listen_fd_port_map_.end(); ++it)
		close(it->second);
}

void	Server::start(void)
{
	Logger::debug() << "server start the event loop";
	for (std::map<int, int>::const_iterator it = listen_fd_port_map_.begin(); it != listen_fd_port_map_.end(); ++it)
		Logger::debug() << "fd " << it->first << " : port " << it->second;
	try
	{
		while (1)
		{
			std::vector<int>	fired_fd = poller_.poll(1);
			for (std::vector<int>::iterator it = fired_fd.begin(); it != fired_fd.end(); it++)
			{
				if (listen_fd_port_map_.find(*it) != listen_fd_port_map_.end())
				{
					connection_manager_.add(new Connection(accept_connection_fd(*it)));
					continue ;
				}
				if (connection_manager_.connections_map().find(*it) != connection_manager_.connections_map().end())
				{
					Connection*	fired_conection = connection_manager_.connections_map().at(*it);
					Logger::debug() << "recieve event from connection fd:" << *it;
					process_state(fired_conection, *it);
					continue ;
				}
				Logger::error() << "unregisterd socket fd:" << *it;
				throw (std::logic_error(""));
			}
		}
	}
	catch (std::exception& e)
	{
		// connection_manager_.destroy_all();
		throw ;
	}
}


void Server::process_state(Connection* conn, int fired_fd)
{
	(void)fired_fd;
	switch (conn->state)
	{
		case (Connection::RECIEVING_REQUEST):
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
	conn->state = Connection::SENDING_RESPONSE;
	return ;
	//build_request(conn->req_, message);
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
