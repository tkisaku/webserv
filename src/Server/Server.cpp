#include "Server.hpp"
#include "Logger.hpp"
#include "ServerExcept.hpp"

#include <arpa/inet.h>

#include <netinet/in.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>
#include <fcntl.h>

#include <sstream>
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

	void	set_nonblocking(int fd)
	{
		int flags = fcntl(fd, F_GETFL, 0);
		if (flags == -1)
		{
			close(fd);
			throw std::runtime_error("fcntl() failed");
		}
		if (fcntl(fd, F_SETFL, flags | O_NONBLOCK) == -1)
		{
			close(fd);
			throw std::runtime_error("fcntl() failed");
		}
	}

	int	open_listen_sock_fd(unsigned short port_number)
	{
		int	fd = socket(PF_INET, SOCK_STREAM, IPPROTO_TCP);
		if (fd < 0)
			throw SystemError("socket() failed");
		set_nonblocking(fd);
		int opt = 1;
		if (setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0)
		{
			std::stringstream ss;
			ss << "the port " << port_number << " is not available";
			throw SystemError(ss.str());
		}
		struct sockaddr_in	addr;
		init_socket_address(addr, port_number);
		if (bind(fd, reinterpret_cast<struct sockaddr *>(&addr), sizeof(addr)) < 0)
		{
			std::stringstream ss;
			ss << "bind() failed at port " << port_number << " is not available";
			throw SystemError(ss.str());
		}
		static const std::size_t MAX_PENDING = 1<<16; // 1<<16 == 65,536
		if (listen(fd, MAX_PENDING) < 0)
			throw SystemError("listen() failed");
		return (fd);
	}
}

Server::Server(const Config& config)
:poller_(), connections_table_(poller_), config_(config)
{
	try
	{
		for (std::map<int, ServerConf>::const_iterator it = config_.servers().begin(); it != config_.servers().end(); ++it)
		{
			int	port_number = it->first;
			int	listen_sock_fd = open_listen_sock_fd(port_number);
			listen_fd_port_map_.insert(std::make_pair(listen_sock_fd, port_number));
			poller_.add(listen_sock_fd, Poller::READ);
		}
	}
	catch (SystemError& e)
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

namespace
{
	int	accept_connection_fd(struct sockaddr_in &new_addr, int listen_fd)
	{
		try
		{
			unsigned int addr_size = sizeof(new_addr);
			int new_fd = accept(listen_fd, reinterpret_cast<struct sockaddr*>(&new_addr), &addr_size);
			if (new_fd < 0) throw std::runtime_error("accept() failed");
			char ip_str[INET_ADDRSTRLEN];
			inet_ntop(AF_INET, &(new_addr.sin_addr), ip_str, INET_ADDRSTRLEN);
			int port = ntohs(new_addr.sin_port);
			Logger::info() << "accept new client from [" << ip_str << ":" << port << "] (fd: " << new_fd << ")";
			set_nonblocking(new_fd);
			Logger::debug() << "set non-blocking";
			return (new_fd);
		}
		catch (std::exception& e)
		{
			Logger::error() << e.what();
			return (-1);
		}
	}

	std::string	ft_inet_ntoa(const unsigned char *bytes)
	{
		std::stringstream	ss;

		ss << static_cast<int>(bytes[0]) << "."
			<< static_cast<int>(bytes[1]) << "."
			<< static_cast<int>(bytes[2]) << "."
			<< static_cast<int>(bytes[3]);
		return (ss.str());
	}

	Connection*	accept_new_connection(int listen_fd, int port_num, const Config& conf)
	{
		struct sockaddr_in new_addr;
		int	new_fd = accept_connection_fd(new_addr, listen_fd);
		if (new_fd < 0)
			return (NULL);
		const unsigned char* bytes = reinterpret_cast<const unsigned char*>(&new_addr.sin_addr);
		return (new Connection(new_fd, port_num, ft_inet_ntoa(bytes), conf.servers().at(port_num)));
	}
}

void	Server::run(void)
{
	Logger::info() << "server has started";
	Logger::info() << "avilable ports:";
	{
		Logger::Indent	i;
		for (std::map<int, int>::const_iterator it = listen_fd_port_map_.begin(); it != listen_fd_port_map_.end(); ++it)
		{
			Logger::info() << "fd " << it->first << " : port number " << it->second;
		}
	}
	try
	{
		while (1)
		{
			std::vector<int>	fired_fd_arr = poller_.poll(0);
			for (std::vector<int>::iterator it = fired_fd_arr.begin(); it != fired_fd_arr.end(); it++)
				handle_fired_fd_(*it);
			process_timeout_connections_();
		}
	}
	catch (const SystemError& e)
	{
		throw (static_cast<const std::runtime_error&>(e));
	}
}

void	Server::handle_fired_fd_(int fd)
{
	std::map<int, int>::const_iterator it = listen_fd_port_map_.find(fd);
	if (it != listen_fd_port_map_.end())
	{
		Logger::debug() << "listen socket fired";
		Connection*	new_conection = accept_new_connection(fd, it->second, config_);
		if (!new_conection)
			return ;
		connections_table_.add(new_conection, new_conection->sock_fd, Poller::READ);
		new_conection->last_fired_time = std::time(NULL);
		Logger::debug() << "updated last_fired_time:" << std::ctime(&new_conection->last_fired_time);
		return ;
	}
	if (connections_table_.connections_map().find(fd) != connections_table_.connections_map().end())
	{
		Connection*	fired_conection = connections_table_.connections_map().at(fd);
		Logger::debug() << "recieve event from fd:" << fd << " sock fd:" << fired_conection->sock_fd << " port:" << fired_conection->port_number;
		fired_conection->last_fired_time = std::time(NULL);
		Logger::debug() << "updated last_fired_time:" << std::ctime(&fired_conection->last_fired_time);
		try
		{
			process_state_(fired_conection, fd);
		}
		catch (const ConnectionError& e)
		{
			Logger::error() << "Connection Error:" << e.what();
			connections_table_.remove(fired_conection->cgi_read);
			connections_table_.remove(fired_conection->sock_fd);
		}
		return ;
	}
	Logger::error() << "unregisterd socket fd:" << fd;
}
