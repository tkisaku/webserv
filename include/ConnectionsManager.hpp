#ifndef CONNECTIONSMANAGER_HPP
#define CONNECTIONSMANAGER_HPP

#include<map>

#include "Poller.hpp"
#include "Connection.hpp"

class ConnectionsManager
{
	public:
	ConnectionsManager(Poller& plr) : poller_(plr) {};
	void add(Connection* fd);
	void remove(Connection* fd);
	void register_cgi_in(Connection* fd);
	void register_cgi_out(Connection* fd);
	void unregister_cgi_in(Connection* fd);
	void unregister_cgi_out(Connection* fd);
	Connection*	get(int socket_fd);

	private:
	std::map<int, Connection*> connections_map_;
	Poller& poller_;
};

#endif
