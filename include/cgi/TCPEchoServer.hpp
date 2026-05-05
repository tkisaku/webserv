#ifndef TCPECHOSERVER_HPP_
#define TCPECHOSERVER_HPP_

#include <map>

#include "Connection.hpp"
#include "Poller.hpp"
#include "ConnectionsManager.hpp"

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
