#include "Server.hpp"
#include "Logger.hpp"

#include <netinet/in.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>
#include <fcntl.h>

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

namespace
{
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

	int	accept_connection_fd(int listen_fd)
	{
		try
		{
			struct sockaddr_in new_addr;
			unsigned int addr_size = sizeof(new_addr);
			int new_fd = accept(listen_fd, reinterpret_cast<struct sockaddr*>(&new_addr), &addr_size);
			if (new_fd < 0) throw std::runtime_error("accept() failed");
			Logger::debug() << "accept new socket fd:" << new_fd;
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

	Connection*	accept_new_connection(int listen_fd)
	{
		int	new_fd = accept_connection_fd(listen_fd);
		if (new_fd < 0)
			return (0);
		return (new Connection(new_fd));
	}

	bool	is_timeout(Connection* conn)
	{
		(void)conn;
		return (false);
	}

	void	process_timeout_connections(const std::map<int, Connection*>& connections_map)
	{
		for (std::map<int, Connection*>::const_iterator it = connections_map.begin(); it != connections_map.end(); ++it)
		{
			if (is_timeout(it->second))
			{
				/*
					3パターンに分岐
					A:RECIEVING_REQUESTのタイムアウト(408)	
						it->second->res_builder.build_error(408);
						process_to_SENDING_RESPONSE(conn, poller_);
					B:IO_CGIのタイムアウト(504)
						it->second->res_builder.kill_cgi(it->second);
						it->second->res_builder.build_error(504);
						process_to_SENDING_RESPONSE(conn, poller_);
					C:SENDING_RESPONSEのタイムアウト
						connections_table_.remove(conn->sock_fd);
					fired_conection->last_fired_time = TimeoutChecker::time();
				*/
			}
		}
	}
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
			std::vector<int>	fired_fd_arr = poller_.poll(0);
			for (std::vector<int>::iterator it = fired_fd_arr.begin(); it != fired_fd_arr.end(); it++)
				handle_fired_fd(*it);
			process_timeout_connections(connections_table_.connections_map());
		}
	}
	catch (const SystemError& e)
	{
		throw (static_cast<const std::runtime_error&>(e));
	}
}

void	Server::handle_fired_fd(int fd)
{
	if (listen_fd_port_map_.find(fd) != listen_fd_port_map_.end())
	{
		Connection*	new_conection = accept_new_connection(fd);
		if (!new_conection)
			return ;
		connections_table_.add(new_conection, new_conection->sock_fd, Poller::READ);
		return ;
	}
	if (connections_table_.connections_map().find(fd) != connections_table_.connections_map().end())
	{
		Connection*	fired_conection = connections_table_.connections_map().at(fd);
		// fired_conection->last_fired_time = TimeoutChecker::time();
		Logger::debug() << "recieve event from connection fd:" << fd;
		try
		{
			process_state(fired_conection, fd);
		}
		catch (const ConnectionError& e)
		{
			connections_table_.remove(fired_conection->sock_fd);
		}
		return ;
	}
	Logger::error() << "unregisterd socket fd:" << fd;
}
