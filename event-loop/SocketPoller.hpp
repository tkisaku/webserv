#ifndef POLLER_HPP_
# define POLLER_HPP_

# include "TCPSocket.hpp"
# include <vector>

class SocketPoller // epoll version
{
	public:
		SocketPoller(void);
		~SocketPoller();
		enum Event{
			READ,
			WRITE
		};
		void	add(TCPSocket* socket, Event event);
		void	remove(TCPSocket* socket);
		std::vector<TCPSocket*>	poll(int timeout_sec);
	private:
		uint32_t	event_to_flag(Event event);
		int						epoll_fd_;
		std::vector<TCPSocket*>	watching_sockets_;
};

#endif

