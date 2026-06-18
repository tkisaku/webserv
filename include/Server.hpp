#ifndef Server_HPP_
#define Server_HPP_

#include <map>

#include "Config.hpp"
#include "Connection.hpp"
#include "ConnectionsTable.hpp"
#include "Poller.hpp"

class Server
{
public:
	Server(const Config& config);
	~Server();
	void run(void);

private:
	Server(const Server&);
	Server&                    operator=(const Server&);
	void                       handle_fired_fd_(int fd);
	void                       handle_timeout_connection_(Connection* timeout_conn, std::vector<int>& delete_list);
	void                       process_timeout_connections_(void);
	void                       process_state_(Connection* fd, int fired_fd);
	void                       process_recieving_request_(Connection* fd);
	void                       process_sending_response_(Connection* fd);
	void                       process_reading_cgi_(Connection* fd);
	void                       clean_listen_sockets_(void);
	Poller                     poller_;
	ConnectionsTable           connections_table_;
	const Config&              config_;
	std::map<int, std::string> listen_fd_port_map_;
	static const int           TIMEOUT_SEC = 5;
};

#endif
