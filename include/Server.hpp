#ifndef Server_HPP_
#define Server_HPP_

#include <map>

#include "Connection.hpp"
#include "Poller.hpp"
#include "ConnectionsManager.hpp"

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
