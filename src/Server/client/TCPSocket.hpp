
#ifndef SOCKET_HPP_
# define SOCKET_HPP_

# include <string>
# include <arpa/inet.h>
# include <iostream>
# include <unistd.h>

class TCPSocket
{
	public:
		enum State{
			ACCEPTING,
			READING,
			WRITING
		};
		virtual ~TCPSocket() { close(socket_fd_); }
		State				state(void) const { return (state_); }
		int					socket_fd(void) const { return (socket_fd_); }
		struct sockaddr_in	socket_address(void) const { return (socket_address_); }
	protected:
		TCPSocket(void){}
		void set_internal_data(State state, int fd, struct sockaddr_in addr){
			state_ = state;
			socket_fd_ = fd;
			socket_address_ = addr;
		}
		void	set_state(State state) { state_ = state; }
	private:
		State				state_;
		int					socket_fd_;
		struct sockaddr_in	socket_address_;
};

class ConnectedSocket;

class ListenSocket: public TCPSocket
{
	public:
		ListenSocket(unsigned short port_number);
		ConnectedSocket*	accept(void) const;
	private:
		void	process_state(){};
};

class ConnectedSocket: public TCPSocket
{
	public:
		ConnectedSocket(int fd, struct sockaddr_in addr) { set_internal_data(READING, fd, addr); }
		ConnectedSocket(const std::string& IP, unsigned short port_number);
		void		send(const std::string& message);
		std::string	recieve(void);
		void		process_state(void){
			if (state() == READING)
				set_state(WRITING);
			else if (state() == WRITING)
				set_state(READING);
		}
	private:
		std::string	read_buffer_;
		std::string	write_buffer;
};

std::ostream&	operator<<(std::ostream& os, const TCPSocket& socket);

#endif
