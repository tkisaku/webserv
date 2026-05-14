#ifndef Server_HPP_
#define Server_HPP_

#include <map>

#include "MockConnection.hpp"
#include "Poller.hpp"
#include "ConnectionsTable.hpp"
#include "Config.hpp"

class Server
{
	public:
		Server(const Config& config);
		~Server();
		void	start(void);
	private:
		Server(const Server&);
		Server &operator=(const Server&);
		void	handle_fired_fd(int fd);
		void	hanle_timeout_connection(Connection* timeout_conn, std::vector<int>& delete_list);
		void	process_timeout_connections(void);
		void	process_state(Connection* fd, int fired_fd);
		void	process_recieving_request(Connection* fd);
		void	process_sending_response(Connection* fd);
		void	process_writing_cgi(Connection* fd);
		void	process_reading_cgi(Connection* fd);
		Poller				poller_;
		ConnectionsTable	connections_table_;
		const Config&		config_;
		std::map<int, int>	listen_fd_port_map_;
		static const int	TIMEOUT_SEC = 1;
};

#endif
