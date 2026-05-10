#include "TCPEchoClient.hpp"

//void	TCPEchoClient::echo(const std::string&	echoString)
//{
//	send_request(echoString);
//	receive_response(echoString.length());
//}

void	TCPEchoClient::send_request(const std::string&	message)
{
	socket_.send(message);
}

void	TCPEchoClient::receive_response(std::size_t response_len)
{
	std::string	response;
	while (response.length() < response_len)
		response += socket_.recieve();
	std::cout << "response:" << response << std::endl;
}
