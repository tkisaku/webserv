
#include "TCPEchoServer.hpp"

#include <fcntl.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>

#include <iostream>
#include <stdexcept>
#include <string>

#include "HTTP.hpp"

TCPEchoServer::TCPEchoServer(std::vector<unsigned short> ports)
	: connection_manager_(poller_)
{
	for (std::vector<unsigned short>::const_iterator it = ports.begin();
		 it != ports.end(); ++it)
		connection_manager_.add(new Connection(*it));
}

void TCPEchoServer::start(void)
{
	try
	{
		while (1)
		{
			std::vector<int> fired_sockets = poller_.poll(1);
			for (std::vector<int>::iterator it = fired_sockets.begin();
				 it != fired_sockets.end(); it++)
			{
				Connection* fired_fd = connection_manager_.get(*it);
				process_state(fired_fd, *it);
			}
		}
	}
	catch (std::runtime_error& e)
	{
		// connection_manager_.destroy_all();
	}
}

void TCPEchoServer::process_state(Connection* fd, int fired_fd)
{
	switch (fd->state)
	{
		case (Connection::State::LISTENING_CLINENT):
			process_listening_clinet(fd);
			break;
		case (Connection::State::RECIEVING_REQUEST):
			process_recieving_request(fd);
			break;
		case (Connection::State::SENDING_RESPONSE):
			process_sending_response(fd);
			break;
		case (Connection::State::IO_CGI):
			if (fd->cgi_write_ == fired_fd)
			{
				process_writing_cgi(fd);
				break;
			}
			else if (fd->cgi_read_ == fired_fd)
			{
				process_reading_cgi(fd);
				break;
			}
		default:
			throw std::runtime_error("");
	}
}

namespace
{
Connection* accept(int fd)
{
	struct sockaddr_in new_addr;
	unsigned int addr_size = sizeof(new_addr);
	int new_fd =
		::accept(fd, reinterpret_cast<struct sockaddr*>(&new_addr), &addr_size);
	if (new_fd < 0) std::runtime_error("accept() failed");
	// TODO: implement out
	// std::cout << "accepted new socket " << *this << std::endl;   return (new
	return new Connection(fd, Connection::RECIEVING_REQUEST);
}

}  // namespace

void TCPEchoServer::process_listening_clinet(Connection* fd)
{
	if (fd->state != Connection::LISTENING_CLINENT) return;
	Connection* new_connection = accept(fd->sock_fd_);
	connection_manager_.add(new_connection);
}

namespace
{
std::string recieve(int fd)
{
	static const std::size_t RECIEVE_BUF_SIZE = 10;
	char recieveBuffer[RECIEVE_BUF_SIZE];
	ssize_t recieve_size;
	recieve_size = recv(fd, recieveBuffer, RECIEVE_BUF_SIZE,
						0);	 // TODO: set non blocking here
	if (recieve_size < 0)
		throw std::runtime_error(
			"recv() failed or connection closed prematurely");
	return (std::string(recieveBuffer, static_cast<std::size_t>(recieve_size)));
}

// TODO: implement for http server!!
int build_request(HttpRequest& req, const std::string& string) {}

// TODO: implement for http server!!
// TODO: add config arg to determine whether cgi is applied to this request
int build_response(HttpResponse& res, const HttpRequest& req)
{
	if (int need_cgi = 1)
		res.step = HttpResponse::REQUESTING_CGI;
	else
	{
		// TODO: cat file, generaqte error page, etc...
		res.step = HttpResponse::COMPLETE;
	}
}

char** toEnvp(HttpRequest req) {}

enum
{
	READ = 0,
	WRITE = 1
};

void launch_cgi(Connection* conn)
{
	int stdinPipe[2];
	int stdoutPipe[2];

	if (pipe(stdinPipe) < 0)
		// throw 例外
		if (pipe(stdoutPipe) < 0)
		{
			close(stdinPipe[READ]);
			close(stdinPipe[WRITE]);
			// throw 例外
		}

	conn->pid_ = fork();
	if (conn->pid_ < 0)
	{
		close(stdinPipe[READ]);
		close(stdinPipe[WRITE]);
		close(stdoutPipe[READ]);
		close(stdoutPipe[WRITE]);
		// throw 例外
	}
	if (conn->pid_ == 0)
	{
		close(stdinPipe[WRITE]);
		close(stdoutPipe[READ]);
		if (dup2(stdinPipe[READ], STDIN_FILENO) < 0) _exit(1);
		if (dup2(stdoutPipe[WRITE], STDOUT_FILENO) < 0) _exit(1);
		close(stdinPipe[READ]);
		close(stdoutPipe[WRITE]);

		std::string dir =
			conn->res_.file_path_.substr(0, conn->res_.file_path_.rfind('/'));
		std::string base =
			conn->res_.file_path_.substr(conn->res_.file_path_.rfind('/') + 1);
		if (!dir.empty()) chdir(dir.c_str());

		char* argv[3];
		argv[0] = const_cast<char*>(conn->res_.interp_.c_str());
		argv[1] = const_cast<char*>(base.c_str());
		argv[2] = NULL;
		char** envp = toEnvp(conn->req_);

		execve(conn->res_.interp_.c_str(), argv, envp);
		_exit(1);
	}
	close(stdinPipe[READ]);
	close(stdoutPipe[WRITE]);

	conn->cgi_write_ = stdinPipe[WRITE];
	conn->cgi_read_ = stdoutPipe[READ];
	fcntl(conn->cgi_write_, F_SETFL, O_NONBLOCK); // エラーハンドリング必要？
	fcntl(conn->cgi_read_, F_SETFL, O_NONBLOCK);

	if (conn->req_.method_ == "GET")
	{
		close(conn->cgi_write_);
			conn->cgi_write_ = -1;
	}
}

}  // namespace

// str -> req -> res -> ?cgi connection
void TCPEchoServer::process_recieving_request(Connection* conn)
{
	std::string message = recieve(conn->sock_fd_);
	build_request(conn->req_, message);
	if (conn->req_.step != HttpRequest::COMPLETE) return;
	build_response(conn->res_, conn->req_);
	if (conn->res_.step == HttpResponse::REQUESTING_CGI)
	{
		launch_cgi(conn);
		connection_manager_.register_cgi(
			conn);	// add cgi conn to poller. don't remove client conn from
					// poller
		conn->state = Connection::IO_CGI;
		return;
	}
	if (conn->res_.step == HttpResponse::COMPLETE)
	{
		conn->state = Connection::SENDING_RESPONSE;
		// size_t sent等送信用データの初期化
		return;
	}
	// INFO: this shoud be internal error
	exit(1);
}

// void TCPEchoServer::process_writing_cgi(Connection *fd) {}

// void TCPEchoServer::process_reading_cgi(Connection *fd) {}

namespace
{
std::size_t send(int fd, const std::string& message)
{
	ssize_t sent_bytes = ::send(fd, message.c_str(), message.length(), 0);
	if (sent_bytes < 0) throw std::runtime_error("send() failed");
	return (sent_bytes);
}
}  // namespace

void TCPEchoServer::process_sending_response(Connection* fd)
{
	std::string res_str = fd->res_.to_str();
	ssize_t sent_bytes = send(fd->sock_fd_, res_str);
	// TODO: send offset management here
	ssize_t offset = 0;
	if (res_str.size() != sent_bytes + offset) return;
	connection_manager_.remove(fd);
}
