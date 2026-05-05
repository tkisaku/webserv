#ifndef Server_HPP_
#define Server_HPP_

#include <map>
#include <vector>

#include "Connection.hpp"
#include "Poller.hpp"

class ConnectionsManager
{
	public:
	ConnectionsManager(Poller &plr) : poller_(plr){};
	void add(Connection *fd);
	void register_cgi(Connection *fd);
	void remove(Connection *fd);
	Connection *get(int socket_fd);

	private:
	std::map<int, Connection *> connections_map_;
	Poller &poller_;
};

class CGIhandler
{
};

class Server
{
	public:
	Server(std::vector<unsigned short> ports);
	~Server();
	void start(void);

	private:
	Server(const Server &);
	Server &operator=(const Server &);
	void process_state(Connection *fd, int fired_fd);
	void process_listening_clinet(Connection *fd);
	void process_recieving_request(Connection *fd);
	void process_sending_response(Connection *fd);
	void process_writing_cgi(Connection *fd);
	void process_reading_cgi(Connection *fd);
	ConnectionsManager connection_manager_;
	Poller poller_;
};

#endif
