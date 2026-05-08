#include "ConnectionsManager.hpp"
#include "Logger.hpp"
#include <stdexcept>
#include <unistd.h>

namespace
{
	Poller::Event	detect_watching_event(Connection::State state)
	{
		switch (state)
		{
			case Connection::RECIEVING_REQUEST: return (Poller::READ);
			case Connection::SENDING_RESPONSE: return (Poller::WRITE);
			default : return (Poller::READ);
		}
	}
}

void	ConnectionsManager::add(Connection* conn)
{
	poller_.add(conn->sock_fd, detect_watching_event(conn->state));
	if (connections_map_.find(conn->sock_fd) != connections_map_.end())
		throw (std::logic_error("already exists in map"));
	connections_map_[conn->sock_fd] = conn;
	Logger::debug() << "add new connection. sock fd:" << conn->sock_fd;
}

void	ConnectionsManager::remove(Connection* conn)
{
	connections_map_.erase(conn->sock_fd);
	poller_.remove(conn->sock_fd);
	close(conn->sock_fd);
}
