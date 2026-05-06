<<<<<<< feat/cgi-Server
#include "Server.hpp"
#include "Logger.hpp"
=======

#include "Server.hpp"
>>>>>>> feat/Server

#include <netinet/in.h>
#include <sys/socket.h>
#include <sys/types.h>
<<<<<<< feat/cgi-Server
#include <unistd.h>
#include <iostream>
#include <stdexcept>
#include <string>
#include <cstring>

namespace
{
	void	init_socket_address(struct sockaddr_in &addr, unsigned short port_number)
	{
		memset(&addr, 0, sizeof(addr));
		addr.sin_family = AF_INET;
		addr.sin_addr.s_addr = htonl(INADDR_ANY);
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
		init_socket_address(addr, port_number);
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
=======

#include <iostream>
#include <stdexcept>
#include <string>

#include "HTTP.hpp"

Server::Server(std::vector<unsigned short> ports)
	: connection_manager_(poller_)
{
	for (std::vector<unsigned short>::const_iterator it = ports.begin();
		 it != ports.end(); ++it)
		connection_manager_.add(new Connection(*it));
}

void Server::start(void)
{
	try
	{
		while (1)
		{
			std::vector<int> fired_sockets = poller_.poll(1);
			for (std::vector<int>::iterator it = fired_sockets.begin();
				 it != fired_sockets.end(); it++)
			{
				Connection *fired_fd = connection_manager_.get(*it);
				process_state(fired_fd, *it);
			}
		}
	}
	catch (std::runtime_error &e)
	{
		// connection_manager_.destroy_all();
	}
}

void Server::process_state(Connection *fd, int fired_fd)
{
	switch (fd->state)
	{
		case (Connection::State::LISTENING_CLINENT):
			process_listening_clinet(fd);
			break;
		case (Connection::State::RECIEVING_REQUEST):
			process_recieving_request(fd);
			break;
		case (Connection::State::SENDING_RESPONSE):
			process_sending_response(fd);
			break;
		case (Connection::State::IO_CGI):
			if (fd->cgi_write_ == fired_fd)
			{
				process_writing_cgi(fd);
				break;
			}
			else if (fd->cgi_read_ == fired_fd)
			{
				process_reading_cgi(fd);
				break;
			}
		default:
			throw std::runtime_error("");
	}
}

namespace
{
Connection *accept(int fd)
{
	struct sockaddr_in new_addr;
	unsigned int addr_size = sizeof(new_addr);
	int new_fd = ::accept(fd, reinterpret_cast<struct sockaddr *>(&new_addr),
						  &addr_size);
	if (new_fd < 0) std::runtime_error("accept() failed");
	// TODO: implement out
	// std::cout << "accepted new socket " << *this << std::endl;   return (new
	return new Connection(fd, Connection::RECIEVING_REQUEST);
}

}  // namespace

void Server::process_listening_clinet(Connection *fd)
{
	if (fd->state != Connection::LISTENING_CLINENT) return;
	Connection *new_connection = accept(fd->sock_fd_);
	connection_manager_.add(new_connection);
}

namespace
{
std::string recieve(int fd)
{
	static const std::size_t RECIEVE_BUF_SIZE = 10;
	char recieveBuffer[RECIEVE_BUF_SIZE];
	ssize_t recieve_size;
	recieve_size = recv(fd, recieveBuffer, RECIEVE_BUF_SIZE,
						0);	 // TODO: set non blocking here
	if (recieve_size < 0)
		throw std::runtime_error(
			"recv() failed or connection closed prematurely");
	return (std::string(recieveBuffer, static_cast<std::size_t>(recieve_size)));
}

// TODO: implement for http server!!
int build_request(HttpRequest &req, const std::string &string) {}

// TODO: implement for http server!!
// TODO: add config arg to determine whether cgi is applied to this request
int build_response(HttpResponse &res, const HttpRequest &req)
{
	if (int need_cgi = 1)
		res.step = HttpResponse::REQUESTING_CGI;
	else
	{
		// TODO: cat file, generaqte error page, etc...
		res.step = HttpResponse::COMPLETE;
	}
}

}  // namespace

// str -> req -> res -> ?cgi connection
void Server::process_recieving_request(Connection *conn)
{
	std::string message = recieve(conn->sock_fd_);
	build_request(conn->req_, message);
	if (conn->req_.step != HttpRequest::COMPLETE) return;
	build_response(conn->res_, conn->req_);
	if (conn->res_.step == HttpResponse::REQUESTING_CGI)
	{
		// REQUESTING_CGI -> WRITING_CGI
		// add pipe fds to res obj
		// add cgi conn to poller
		// don't remove client conn from poller
		connection_manager_.register_cgi(conn);
		return;
	}
	if (conn->res_.step == HttpResponse::COMPLETE)
	{
		conn->state = Connection::SENDING_RESPONSE;
		process_sending_response(conn);
		return;
	}
	// INFO: this shoud be internal error
	exit(1);
}

// void Server::process_writing_cgi(Connection *fd) {}

// void Server::process_reading_cgi(Connection *fd) {}

namespace
{
std::size_t send(int fd, const std::string &message)
{
	ssize_t sent_bytes = ::send(fd, message.c_str(), message.length(), 0);
	if (sent_bytes < 0) throw std::runtime_error("send() failed");
	return (sent_bytes);
}
}  // namespace

void Server::process_sending_response(Connection *fd)
{
	std::string res_str = fd->res_.to_str();
	ssize_t sent_bytes = send(fd->sock_fd_, res_str);
	// TODO: send offset management here
	ssize_t offset = 0;
	if (res_str.size() != sent_bytes + offset) return;
	connection_manager_.remove(fd);
>>>>>>> feat/Server
}
