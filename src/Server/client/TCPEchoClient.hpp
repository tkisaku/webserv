
#ifndef TCPECHOCLIENT_HPP_
# define TCPECHOCLIENT_HPP_

# include "TCPSocket.hpp"
# include <string>

class TCPEchoClient
{
	public:
		TCPEchoClient(const std::string& servIP, unsigned short serverPort)
		:socket_(servIP, serverPort) {}
		//void	echo(const std::string&	echoString);
		void			send_request(const std::string&	message);
		void			receive_response(std::size_t response_len);
	private:
		ConnectedSocket	socket_;
};

#endif
