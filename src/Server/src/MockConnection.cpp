#include "MockConnection.hpp"
#include "Logger.hpp"
#include <cstdlib>
#include <sstream>
#include "HTTPError.hpp"

void	MockRequestParser::parse(const std::string& message)
{
	req_.body += message;
	if (req_.body.length() >= 10)
		step_ = PS_COMPLETE;
}


void	MockResponseBuilder::build(const HTTPRequest& req, Config const& conf, int port)
{
	(void)conf;
	(void)port;
	if (req.path.find(".py") != std::string::npos)
	{
		step_ = BI_REQUEST_CGI;
		return ;
	}
	res_.body = "[RESPONSE]";
	res_.body += req.absolute_body_path;
	step_ = BI_COMPLETE;
}

//void	MockResponseBuilder::build_error(const std::map<int, std::string>& error_pages, const ProtcolError& e)
//{
//	std::stringstream	ss;
//	const HTTPError*	http_err = dynamic_cast<const HTTPError*>(&e);
//	if (!http_err)
//		res_.body = e.what();
//	else
//	{
//		ss << http_err->status_code();
//		res_.body = "it's Error response!!" + ss.str();
//		std::map<int, std::string>::const_iterator	it = error_pages.find(http_err->status_code());
//		if (it != error_pages.end())
//			res_.body += ("error page path:" + it->second);
//	}
//	step_ = BI_COMPLETE;
//}


#include "HTTPError.hpp"
#include "HTTPResponse.hpp"

template<typename T>
std::string num_to_str(T);

namespace
{
	void	handle_timeout_error(HTTPResponse& res, const TimeoutError& e)
	{
		if (dynamic_cast<const ClientTimeoutError*>(&e))
			res.status_code = SC_REQUEST_TIMEOUT;
		else if (dynamic_cast<const ServerTimeoutError*>(&e))
			res.status_code = SC_GATEWAY_TIMEOUT;
		else
			throw std::logic_error("unknown timeout error");
		return ;
	}

	void	build_http_error(HTTPResponse& res, const std::map<int, std::string>& error_pages)
	{
		res.headers.push_back("Connection: close");
		std::map<int, std::string>::const_iterator it = error_pages.find(res.status_code);
		if (it == error_pages.end())
		{
			res.body = "HTTPprotcol something went wrong \r\n webserv by Protocoholl.com \r\n";
			res.headers.push_back("Content-Length: " + num_to_str<std::size_t>(res.body.length()));
			return ;
		}
		res.body = it->second; // 仮で。[TODO]open file and cat
		res.headers.push_back("Content-Length: " + num_to_str<std::size_t>(res.body.length()));
		return ;
	}
}

void    MockResponseBuilder::build_error(const std::map<int, std::string>& error_pages, const ProtcolError& e)
{
	if (dynamic_cast<const TimeoutError*>(&e)) 
		handle_timeout_error(res_, dynamic_cast<const TimeoutError&>(e));
	else if (dynamic_cast<const HTTPError*>(&e))
		res_.status_code = dynamic_cast<const HTTPError&>(e).status_code();
	else
		throw std::logic_error("unknown Protcol Error throwed");
	build_http_error(res_, error_pages);
}


#include <fcntl.h>
namespace
{
	void	set_nonblocking(int fd)
	{
		int flags = fcntl(fd, F_GETFL, 0);
		if (flags == -1)
		{
			close(fd);
			throw std::runtime_error("fcntl() failed");
		}
		if (fcntl(fd, F_SETFL, flags | O_NONBLOCK) == -1)
		{
			close(fd);
			throw std::runtime_error("fcntl() failed");
		}
	}

	int	create_cgi_process(pid_t& cgi_pid, int& write_to_cgi, int& read_from_cgi)
	{
		std::string CGI_exe_path = "./cgi/sample_cgi.py";
		int	pipe_fd_to_cgi[2];
		int	pipe_fd_from_cgi[2];
		if (pipe(pipe_fd_to_cgi) < 0)
			throw ProtcolError("pipe() failed");
		if (pipe(pipe_fd_from_cgi) < 0)
			throw ProtcolError("pipe() failed");
		pid_t	pid = fork();
		if (pid < 0)
			throw ProtcolError("fork() failed");
		if (pid == 0)
		{
			close(pipe_fd_to_cgi[1]);
			close(pipe_fd_from_cgi[0]);
			int cgi_stdin = pipe_fd_to_cgi[0];
			int cgi_stdout = pipe_fd_from_cgi[1];
			if (dup2(cgi_stdin, STDIN_FILENO) < 0)
				exit(1);
			close(cgi_stdin);
			if (dup2(cgi_stdout, STDOUT_FILENO) < 0)
				exit(1);
			close(cgi_stdout);
			CGI_exe_path = "./cgi/sample_cgi.py";
			//CGI_exe_path = "./test/negative_test/endless_body_cgi.py";
			char * const argv[] = { (char *)CGI_exe_path.c_str(), (char *)0 };
			execve(CGI_exe_path.c_str(), argv, NULL);
			exit(0);
		}
		close(pipe_fd_to_cgi[0]);
		close(pipe_fd_from_cgi[1]);
		cgi_pid = pid;
		write_to_cgi = pipe_fd_to_cgi[1];
		read_from_cgi = pipe_fd_from_cgi[0];
		return (0);
	}
}

void	MockResponseBuilder::launch_cgi(Connection* conn)
{
	create_cgi_process(conn->cgi_pid, conn->cgi_write, conn->cgi_read);
	//waitpid(cgi_pid, NULL, 0); // 待っちゃだめ
	set_nonblocking(conn->cgi_write);
	set_nonblocking(conn->cgi_read);
	step_ = BI_PROCESSING_CGI;
	cgi_rd_buf_ = "";
	cgi_wt_offset_ = 0;
}

bool	MockResponseBuilder::write_cgi(Connection* conn)
{
	ssize_t wr_size = write(conn->cgi_write, conn->req.absolute_body_path.c_str(), conn->req.absolute_body_path.length());
	if (wr_size < 0)
	{
		if (errno == EAGAIN || errno == EWOULDBLOCK)
			return (0);
		throw ProtcolError("cgi_write() failed");
	}
	cgi_wt_offset_ += wr_size;
	if (cgi_wt_offset_ < conn->req.absolute_body_path.length())
		return (false);
	Logger::debug() << "ResBuilder:write to cgi: " << conn->req.absolute_body_path;
	step_ = BI_PROCESSING_CGI;
	return (true);
}

bool	MockResponseBuilder::read_cgi(Connection* conn)
{
	char	rdbuf[4094];
	ssize_t	rd_size = read(conn->cgi_read, rdbuf, 4094);
	if (rd_size < 0)
	{
		if (errno == EAGAIN || errno == EWOULDBLOCK)
			return (false);
		throw (ProtcolError("cgi read() failed"));
	}
	std::string	recieved_buf(rdbuf, rd_size);
	Logger::debug() << "ResBuilder:recieved from cgi: " << recieved_buf;
	cgi_rd_buf_ += recieved_buf;
	if (rd_size != 0) // ここで読み切ったかのチェック
		return (false);
	return (true);
}

void	MockResponseBuilder::build_cgi(void)
{
	res_.body = cgi_rd_buf_;
	//res_.body = std::string(10 * 1024 * 1024, 'A');
	step_ = BI_COMPLETE;
}

void	MockResponseBuilder::kill_cgi(Connection* conn)
{
	kill(conn->cgi_pid, SIGKILL);
	waitpid(-1, 0, 0);
	// waitpid(-1, NULL, WNOHANG) ???
}
