#include "ConnectionsTable.hpp"
#include "Logger.hpp"
#include <stdexcept>
#include <unistd.h>

ConnectionsTable::~ConnectionsTable()
{
	for (std::map<int, Connection*>::const_iterator it = connections_map_.begin(); it != connections_map_.end(); ++it)
	{
		if (it->first >= 0)
			close(it->first);
		delete (it->second);
	}
}

void	ConnectionsTable::add(Connection* conn, int fd, Poller::Event event)
{
	Logger::debug() << "add fd:" << fd;
	poller_.add(fd, event);
	if (connections_map_.find(fd) != connections_map_.end())
		throw (std::logic_error("already exists in map"));
	connections_map_[fd] = conn;
	Logger::debug() << "add new fd:" << fd << ". sock fd:" << conn->sock_fd;
}

void	ConnectionsTable::remove(int& fd)
{
	Logger::debug() << "remove fd:" << fd;
	if (fd < 0) return ;
	if (connections_map_.find(fd) == connections_map_.end())
		return ;
	Connection*	conn = connections_map_[fd];
	connections_map_.erase(fd);
	poller_.remove(fd);
	if (fd == conn->sock_fd)
		delete conn;
	if (fd >= 0)
		if (close(fd) == -1)
			Logger::error() << "close() failed";
	fd = -1;
}
