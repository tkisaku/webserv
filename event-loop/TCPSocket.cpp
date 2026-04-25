#include "TCPSocket.hpp"
#include <cstring>
#include <sys/socket.h>
#include <stdexcept>

namespace
{
	void	init_socket_address(struct sockaddr_in& addr, in_addr_t ip_addr, unsigned short port_number)
	{
		memset(&addr, 0, sizeof(addr));
		addr.sin_family = AF_INET;
		addr.sin_addr.s_addr = ip_addr;
		addr.sin_port = htons(port_number);
	}
}

/*
	本当はbind, listen, connectなどもインターフェースとして提供し、サーバークラス側で呼び出させたほうが柔軟だし、ライブラリとしては優れているのだが、
	constructerでつなげちゃっても今回は問題ないし、そのほうが使うがわが簡単なのでこうした。
*/
ListenSocket::ListenSocket(unsigned short port_number)
{
	int fd;
	struct sockaddr_in addr;
	static const std::size_t	MAX_PENDING = 5;
	init_socket_address(addr, htonl(INADDR_ANY), port_number);
	fd = socket(PF_INET, SOCK_STREAM, IPPROTO_TCP);
	if (fd < 0)
		throw std::runtime_error("socket() failed");
	if (bind(fd, reinterpret_cast<struct sockaddr*>(&addr), sizeof(addr)) < 0)
		throw std::runtime_error("bind() failed");
	if (listen(fd, MAX_PENDING) < 0)
		throw std::runtime_error("listen() failed");
	set_internal_data(ACCEPTING, fd, addr);
	std::cerr << "opend server socket " << *this << std::endl;
}

ConnectedSocket*	ListenSocket::accept(void) const
{
	struct sockaddr_in	new_addr;
	unsigned int		addr_size = sizeof(new_addr);
	int					new_fd = ::accept(socket_fd(), reinterpret_cast<struct sockaddr*>(&new_addr), &addr_size);
	if (new_fd < 0)
		std::runtime_error("accept() failed");
	std::cerr << "accepted new socket " << *this << std::endl;
	return (new ConnectedSocket(new_fd, new_addr));
}

ConnectedSocket::ConnectedSocket(const std::string& IP, unsigned short port_number)
{
	int fd;
	struct sockaddr_in addr;
	init_socket_address(addr, inet_addr(IP.c_str()), port_number);
	fd = socket(PF_INET, SOCK_STREAM, IPPROTO_TCP);
	if (fd < 0)
		throw std::runtime_error("socket() failed");
	if (connect(fd, reinterpret_cast<struct sockaddr*>(&addr), sizeof(addr)) < 0)
		throw std::runtime_error("connect() failed");
	set_internal_data(READING, fd, addr);
	std::cerr << "opend client socket " << *this << std::endl;
}

void	ConnectedSocket::send(const std::string& message)
{
	ssize_t sent_bytes = ::send(socket_fd(), message.c_str(), message.length(), 0);
	if (sent_bytes < 0 || static_cast<std::size_t>(sent_bytes) != message.length())
		throw std::runtime_error("send() failed");
	process_state();
}

std::string	ConnectedSocket::recieve(void)
{
	static const std::size_t	RECIEVE_BUF_SIZE = 10;
	char		recieveBuffer[RECIEVE_BUF_SIZE];
	ssize_t	recieve_size;
	recieve_size = recv(socket_fd(), recieveBuffer, RECIEVE_BUF_SIZE, 0);
	if (recieve_size < 0)
		throw std::runtime_error("recv() failed or connection closed prematurely");
	process_state();
	return (std::string(recieveBuffer, static_cast<std::size_t>(recieve_size)));
}

std::ostream&	operator<<(std::ostream& os, const TCPSocket& socket)
{
	os << inet_ntoa(socket.socket_address().sin_addr) << ":" << ntohs(socket.socket_address().sin_port);
	return (os);
}

