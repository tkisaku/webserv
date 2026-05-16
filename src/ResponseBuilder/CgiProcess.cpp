#include <fcntl.h>
#include <sys/wait.h>
#include <unistd.h>

#include "Connection.hpp"
#include "HTTPError.hpp"
#include "ResponseBuilder.hpp"

enum
{
	READ = 0,
	WRITE = 1
};

void CgiProcess::launch(Connection* conn, std::string const& interp,
						std::string const& file_path)
{
	int stdinPipe[2];
	int stdoutPipe[2];

	if (pipe(stdinPipe) < 0)
		throw HTTPError("Failed to create stdin pipe for CGI process");
	if (pipe(stdoutPipe) < 0)
	{
		close(stdinPipe[READ]);
		close(stdinPipe[WRITE]);
		throw HTTPError("Failed to create stdout pipe for CGI process");
	}

	conn->cgi_pid = fork();
	if (conn->cgi_pid < 0)
	{
		close(stdinPipe[READ]);
		close(stdinPipe[WRITE]);
		close(stdoutPipe[READ]);
		close(stdoutPipe[WRITE]);
		throw HTTPError("Failed to fork CGI process");
	}
	if (conn->cgi_pid == 0)
	{
		close(stdinPipe[WRITE]);
		close(stdoutPipe[READ]);
		if (dup2(stdinPipe[READ], STDIN_FILENO) < 0) _exit(1);
		if (dup2(stdoutPipe[WRITE], STDOUT_FILENO) < 0) _exit(1);
		close(stdinPipe[READ]);
		close(stdoutPipe[WRITE]);

		std::string dir = file_path.substr(0, file_path.rfind('/'));
		std::string base = file_path.substr(file_path.rfind('/') + 1);
		if (!dir.empty()) chdir(dir.c_str());

		char* argv[3];
		argv[0] = const_cast<char*>(interp.c_str());
		argv[1] = const_cast<char*>(base.c_str());
		argv[2] = NULL;
		char** envp = toEnvp(conn->req);

		execve(interp.c_str(), argv, envp);
		_exit(1);
	}
	close(stdinPipe[READ]);
	close(stdoutPipe[WRITE]);

	conn->cgi_write = stdinPipe[WRITE];
	conn->cgi_read = stdoutPipe[READ];
	fcntl(conn->cgi_write, F_SETFL, O_NONBLOCK);  // エラーハンドリング必要？
	fcntl(conn->cgi_read, F_SETFL, O_NONBLOCK);

	if (conn->req.method == "GET")
	{
		close(conn->cgi_write);
		conn->cgi_write = -1;
	}
}

namespace
{
char** toEnvp(HTTPRequest req)	// CGIの環境変数を作る関数。実装はモック。用実装
{
	static_cast<void>(req);
	char** test = new char*[1];
	test[1] = new char[1];
	return test;
}
}  // namespace

bool CgiProcess::write(Connection* conn)
{
	size_t remaining = conn->req.body.size() - cgi_wt_offset_;
	ssize_t n = ::write(conn->cgi_write,
						conn->req.body.c_str() + cgi_wt_offset_, remaining);
	if (n >= 0)
	{
		cgi_wt_offset_ += static_cast<size_t>(n);
		if (cgi_wt_offset_ == conn->req.body.size()) return true;
		return false;
	}
	if (errno == EAGAIN) return false;
	throw HTTPError("Failed to write to CGI process");
}

bool CgiProcess::read(Connection* conn)
{
	char buf[4096];
	while (true)
	{
		ssize_t n = ::read(conn->cgi_read, buf, sizeof(buf));
		if (n > 0)
		{
			cgi_rd_buf_.append(buf, static_cast<size_t>(n));
			continue;
		}
		if (n == 0) return true;
		if (errno == EAGAIN) break;
		throw HTTPError("Failed to read to CGI process");
	}
	return false;
}

void CgiProcess::kill(Connection* conn)
{
	if (waitpid(conn->cgi_pid, 0, WNOHANG) == 0)
	{
		::kill(conn->cgi_pid, SIGKILL);
		waitpid(conn->cgi_pid, 0, 0);
	}
	conn->cgi_pid = -1;
}
