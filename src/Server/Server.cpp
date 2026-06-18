#include "Server.hpp"

#include <arpa/inet.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <signal.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>

#include <cstring>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>

#include "Logger.hpp"
#include "ServerExcept.hpp"
#include "utils.hpp"

namespace
{
uint32_t ft_inet_aton(const std::string& ip_str)
{
	std::stringstream ss(ip_str);
	unsigned int      a;
	unsigned int      b;
	unsigned int      c;
	unsigned int      d;
	char              dot1;
	char              dot2;
	char              dot3;

	if (!(ss >> a >> dot1 >> b >> dot2 >> c >> dot3 >> d) || dot1 != '.' || dot2 != '.' || dot3 != '.' || ss.rdbuf()->in_avail() != 0 || a > 255 ||
	    b > 255 || c > 255 || d > 255)
		throw std::invalid_argument("invalid ip address format");
	return (htonl((a << 24) | (b << 16) | (c << 8) | d));
}

void init_socket_address(struct sockaddr_in& addr, const std::string& socket_address_string)
{
	std::memset(&addr, 0, sizeof(addr));
	addr.sin_family                 = AF_INET;
	std::string::const_iterator cur = socket_address_string.begin();
	std::string::const_iterator end = socket_address_string.end();
	addr.sin_addr.s_addr            = ft_inet_aton(consume_ip_address(cur, end));
	consume_char(cur, end);
	addr.sin_port = htons(consume_port_number(cur, end));
}

void set_nonblocking(int fd)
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

int open_listen_sock_fd(const std::string& socket_address_string)
{
	int fd = socket(PF_INET, SOCK_STREAM, IPPROTO_TCP);
	if (fd < 0) throw SystemError("socket() failed");
	set_nonblocking(fd);
	int opt = 1;
	if (setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0)
	{
		std::stringstream ss;
		ss << "the Socket Address " << socket_address_string << " is not available";
		throw SystemError(ss.str());
	}
	struct sockaddr_in addr;
	init_socket_address(addr, socket_address_string);
	Logger::debug() << "bind " << socket_address_string;
	if (bind(fd, reinterpret_cast<struct sockaddr*>(&addr), sizeof(addr)) < 0)
	{
		std::stringstream ss;
		ss << "bind() failed at the Socket Address " << socket_address_string << " is not available";
		throw SystemError(ss.str());
	}
	static const std::size_t MAX_PENDING = 1 << 16;  // 1<<16 == 65,536
	if (listen(fd, MAX_PENDING) < 0) throw SystemError("listen() failed");
	return (fd);
}
}  // namespace

Server::Server(const Config& config) : poller_(), connections_table_(poller_), config_(config)
{
	try
	{
		for (std::map<std::string, ServerConf>::const_iterator it = config_.servers().begin(); it != config_.servers().end(); ++it)
		{
			std::string socket_address_string = it->first;
			int         listen_sock_fd        = open_listen_sock_fd(socket_address_string);
			listen_fd_port_map_.insert(std::make_pair(listen_sock_fd, socket_address_string));
			poller_.add(listen_sock_fd, Poller::READ);
		}
	}
	catch (SystemError& e)
	{
		for (std::map<int, std::string>::iterator it = listen_fd_port_map_.begin(); it != listen_fd_port_map_.end(); ++it) close(it->first);
		throw;
	}
}

Server::~Server()
{
	for (std::map<int, std::string>::iterator it = listen_fd_port_map_.begin(); it != listen_fd_port_map_.end(); ++it) close(it->first);
}

namespace
{
std::string ft_inet_ntoa(const unsigned char* bytes)
{
	std::stringstream ss;

	ss << static_cast<int>(bytes[0]) << "." << static_cast<int>(bytes[1]) << "." << static_cast<int>(bytes[2]) << "." << static_cast<int>(bytes[3]);
	return (ss.str());
}

int accept_connection_fd(struct sockaddr_in& new_addr, int listen_fd)
{
	try
	{
		unsigned int addr_size = sizeof(new_addr);
		int          new_fd    = accept(listen_fd, reinterpret_cast<struct sockaddr*>(&new_addr), &addr_size);
		if (new_fd < 0) throw std::runtime_error("accept() failed");
		int port = ntohs(new_addr.sin_port);
		Logger::info() << "accept new client from [" << ft_inet_ntoa(reinterpret_cast<const unsigned char*>(&new_addr.sin_addr)) << ":" << port
		               << "] (fd: " << new_fd << ")";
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

Connection* accept_new_connection(int listen_fd, const std::string& sokcet_address, const Config& conf)
{
	struct sockaddr_in new_addr;
	int                new_fd = accept_connection_fd(new_addr, listen_fd);
	if (new_fd < 0) return (NULL);
	return (new Connection(new_fd, sokcet_address, conf.servers().at(sokcet_address)));
}
}  // namespace

namespace
{
volatile sig_atomic_t g_sig;
void                  webserv_sig_handler(int sig) { g_sig = sig; }

void set_signal_handler(void)
{
	signal(SIGINT, webserv_sig_handler);
	signal(SIGTERM, webserv_sig_handler);
	signal(SIGQUIT, webserv_sig_handler);
}
}  // namespace

void Server::run(void)
{
	Logger::info() << "server has started";
	Logger::info() << "avilable ports:";
	{
		Logger::Indent i;
		for (std::map<int, std::string>::const_iterator it = listen_fd_port_map_.begin(); it != listen_fd_port_map_.end(); ++it)
		{
			Logger::info() << "fd " << it->first << " : port number " << it->second;
		}
	}
	set_signal_handler();
	try
	{
		g_sig                            = 0;
		bool is_running                  = true;
		bool requested_graceful_shutdown = false;
		while (is_running)
		{
			std::vector<int> fired_fd_arr = poller_.poll(0);
			for (std::vector<int>::iterator it = fired_fd_arr.begin(); it != fired_fd_arr.end(); it++) handle_fired_fd_(*it);
			process_timeout_connections_();
			if (g_sig == SIGTERM || g_sig == SIGINT)
			{
				Logger::info() << "signal recieved: fast shutdown...";
				is_running = false;
			}
			else if (g_sig == SIGQUIT)
			{
				Logger::info() << "signal recieved: graceful shutdown";
				requested_graceful_shutdown = true;
				for (std::map<int, std::string>::iterator it = listen_fd_port_map_.begin(); it != listen_fd_port_map_.end(); ++it)
					poller_.remove(it->first);
			}
			if (requested_graceful_shutdown && connections_table_.connections_map().empty())
			{
				Logger::info() << "all client proceessed shutdown...";
				is_running = false;
			}
		}
	}
	catch (const SystemError& e)
	{
		throw(static_cast<const std::runtime_error&>(e));
	}
}

void Server::handle_fired_fd_(int fd)
{
	std::map<int, std::string>::const_iterator it = listen_fd_port_map_.find(fd);
	if (it != listen_fd_port_map_.end())
	{
		Logger::debug() << "listen socket fired";
		Connection* new_conection = accept_new_connection(fd, it->second, config_);
		if (!new_conection) return;
		connections_table_.add(new_conection, new_conection->sock_fd, Poller::READ);
		new_conection->last_fired_time = std::time(NULL);
		Logger::debug() << "updated last_fired_time:" << std::ctime(&new_conection->last_fired_time);
		return;
	}
	if (connections_table_.connections_map().find(fd) != connections_table_.connections_map().end())
	{
		Connection* fired_conection = connections_table_.connections_map().at(fd);
		Logger::debug() << "recieve event from fd:" << fd << " sock fd:" << fired_conection->sock_fd
		                << " socket address:" << fired_conection->socket_address;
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
		return;
	}
	Logger::error() << "unregisterd socket fd:" << fd;
}
