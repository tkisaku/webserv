
#include "TCPEchoServer.hpp"
#include "SocketPoller.hpp"

TCPEchoServer::TCPEchoServer(std::vector<unsigned short> ports)
{
	listen_sockets_.reserve(ports.size());
	for (std::vector<unsigned short>::const_iterator it = ports.begin(); it != ports.end(); ++it)
		listen_sockets_.push_back(new ListenSocket(*it));
}

TCPEchoServer::~TCPEchoServer()
{
	for (std::vector<TCPSocket*>::iterator it = listen_sockets_.begin(); it != listen_sockets_.end(); ++it)
		delete *it;
}

void	TCPEchoServer::start(void)
{
	SocketPoller	poller;
	for (std::vector<TCPSocket*>::iterator it = listen_sockets_.begin(); it != listen_sockets_.end(); ++it)
		poller.add(*it, SocketPoller::READ);
	while (1)
	{
		std::vector<TCPSocket*> fired_sockets = poller.poll(1);
		for (std::vector<TCPSocket*>::iterator it = fired_sockets.begin(); it != fired_sockets.end(); ++it)
		{
			switch ((*it)->state())
			{
				case TCPSocket::ACCEPTING:
				{
					std::cout << "Handling client " << **it << std::endl;
					ConnectedSocket*	client_socket = dynamic_cast<ListenSocket*>(*it)->accept();
					poller.add(client_socket, SocketPoller::READ);
					break;
				}
				case TCPSocket::READING:
					echo_buffer_ += dynamic_cast<ConnectedSocket*>(*it)->recieve();
					if (echo_buffer_.empty())
						poller.remove(*it);
					else
						poller.modify(*it, SocketPoller::WRITE);
					break;
				case TCPSocket::WRITING:
					dynamic_cast<ConnectedSocket*>(*it)->send(echo_buffer_);
					poller.modify(*it, SocketPoller::READ);
					break;
			}
		}
	}
}

