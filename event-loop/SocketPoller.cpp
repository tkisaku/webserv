#include "SocketPoller.hpp"
#include <sys/epoll.h>
#include <cstring>

SocketPoller::SocketPoller(void)
:watching_sockets_()
{
	epoll_fd_ = epoll_create1(0);
	if (epoll_fd_ == -1)
		throw std::runtime_error("epoll_create1() failed");
}

SocketPoller::~SocketPoller()
{
	close(epoll_fd_);
}

void	SocketPoller::add(TCPSocket* socket, Event event)
{
	watching_sockets_.push_back(socket);
	struct epoll_event	ev;
	memset(&ev, 0, sizeof(ev));
	ev.events = event_to_flag(event);
	ev.data.ptr = socket;
	if (epoll_ctl(epoll_fd_, EPOLL_CTL_ADD, socket->socket_fd(), &ev) == -1)
		throw std::runtime_error(std::string("epoll_ctl() failed: ") + strerror(errno));
}

uint32_t	SocketPoller::event_to_flag(Event event)
{
	switch (event)
	{
		case READ:
			return (EPOLLIN);
		case WRITE:
			return (EPOLLOUT);
		default:
			throw std::runtime_error("unknown event");
	}
}

void	SocketPoller::remove(TCPSocket* socket)
{
	if (epoll_ctl(epoll_fd_, EPOLL_CTL_DEL, socket->socket_fd(), NULL) == -1)
		throw std::runtime_error(std::string("epoll_ctl() failed: ") + strerror(errno));
	for (std::vector<TCPSocket*>::iterator it = watching_sockets_.begin(); it != watching_sockets_.end(); ++it)
	{
		if (*it == socket)
		{
			watching_sockets_.erase(it);
			return ;
		}
	}
}

std::vector<TCPSocket*>	SocketPoller::poll(int timeout_sec)
{
	std::vector<TCPSocket*>	fired_sockets;
	static const int	MAX_EVENTS = 100;
	struct epoll_event	events[MAX_EVENTS];
	int timeout_ms = timeout_sec < 0 ? -1 : timeout_sec * 1000;
	int	num_fd = epoll_wait(epoll_fd_, events, MAX_EVENTS, timeout_ms);
	if (num_fd == -1)
		throw std::runtime_error("epoll_wait() failed");
	else if (num_fd == 0)
		return (std::vector<TCPSocket*>());
	for (int i = 0; i < num_fd; ++i)
		fired_sockets.push_back(static_cast<TCPSocket*>(events[i].data.ptr));
	return (fired_sockets);
}
