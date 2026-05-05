#ifndef TCPECHOSERVER_HPP_
#define TCPECHOSERVER_HPP_

#include <map>
#include <vector>

#include "Connection.hpp"
#include "Poller.hpp"

class ConnectionsManager
{
	public:
	ConnectionsManager(Poller &plr) : poller_(plr){};
	void add(Connection *fd);
	void remove(Connection *fd);
	void register_cgi_in(Connection *fd);
	void register_cgi_out(Connection *fd);
	void unregister_cgi_in(Connection *fd);
	void unregister_cgi_out(Connection *fd);
	Connection *get(int socket_fd);

	private:
	std::map<int, Connection *> connections_map_;
	Poller &poller_;
};

class CGIhandler
{
};

class TCPEchoServer
{
	public:
	TCPEchoServer(std::vector<unsigned short> ports);
	~TCPEchoServer();
	void start(void);

	private:
	TCPEchoServer(const TCPEchoServer &);
	TCPEchoServer &operator=(const TCPEchoServer &);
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
