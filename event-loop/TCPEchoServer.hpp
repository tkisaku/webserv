#ifndef TCPECHOSERVER_HPP_
# define TCPECHOSERVER_HPP_

# include "TCPSocket.hpp"
# include <vector>

class TCPEchoServer
{
	public:
		TCPEchoServer(std::vector<unsigned short> ports);
		~TCPEchoServer();
		void	start(void);
	private:
		TCPEchoServer(const TCPEchoServer&);
		TCPEchoServer& operator=(const TCPEchoServer&);
		void		echo(const ConnectedSocket& client_socket) const;
		std::vector<TCPSocket*>	listen_sockets_;
		std::string				echo_buffer_;
};

#endif

