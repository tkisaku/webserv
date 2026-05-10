#ifndef CONNECTIONSMANAGER_HPP
#define CONNECTIONSMANAGER_HPP

#include<map>

#include "Poller.hpp"
#include "MockConnection.hpp"

class ConnectionsManager
{
	public:
		ConnectionsManager(Poller& plr) : poller_(plr) {};
		~ConnectionsManager();
		void	add(Connection* conn, int fd, Poller::Event event);
		void	remove(int fd);
		const std::map<int, Connection*>&	connections_map(void) const { return (connections_map_); }
	private:
		std::map<int, Connection*>	connections_map_;
		Poller&						poller_;
};

#endif
