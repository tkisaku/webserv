#include "ConnectionsManager.hpp"
#include "Logger.hpp"
#include <stdexcept>
#include <unistd.h>

void	ConnectionsManager::add(Connection* conn, int fd, Poller::Event event)
{
	Logger::debug() << "add fd:" << fd;
	poller_.add(fd, event);
	if (connections_map_.find(fd) != connections_map_.end())
		throw (std::logic_error("already exists in map"));
	connections_map_[fd] = conn;
	Logger::debug() << "add new connection. sock fd:" << conn->sock_fd;
}

void	ConnectionsManager::remove(int fd)
{
	Logger::debug() << "remove fd:" << fd;
	connections_map_.erase(fd);
	poller_.remove(fd);
	if (fd >= 0)
		close(fd);
}
