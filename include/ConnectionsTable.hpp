#ifndef CONNECTIONSTABLE_HPP
#define CONNECTIONSTABLE_HPP

#include <map>

#include "Connection.hpp"
#include "Poller.hpp"

class ConnectionsTable
{
public:
	ConnectionsTable(Poller& plr) : poller_(plr) {};
	~ConnectionsTable();
	void                              add(Connection* conn, int fd, Poller::Event event);
	void                              remove(int& fd);
	const std::map<int, Connection*>& connections_map(void) const { return (connections_map_); }

private:
	std::map<int, Connection*> connections_map_;
	Poller&                    poller_;
};

#endif
