#include "ResponseBuilder.hpp"

#include <fcntl.h>
#include <unistd.h>

// TODO: implement for http server!!
// TODO: add config arg to determine whether cgi is applied to this request
void ResponseBuilder::build_response(HttpResponse& res, const HttpRequest& req)
{
	// TODO: cat file, generaqte error page, etc...
	if (is_cgi_)
		res.step = HttpResponse::REQUESTING_CGI;
	else
		res.step = HttpResponse::COMPLETE;
}

namespace
{
char** toEnvp(HttpRequest req) {}
}  // namespace

enum
{
	READ = 0,
	WRITE = 1
};

void ResponseBuilder::launch_cgi(Connection* conn)
{
	int stdinPipe[2];
	int stdoutPipe[2];

	if (pipe(stdinPipe) < 0) throw CgiLaunchException();
	if (pipe(stdoutPipe) < 0)
	{
		close(stdinPipe[READ]);
		close(stdinPipe[WRITE]);
		throw CgiLaunchException();
	}

	conn->pid_ = fork();
	if (conn->pid_ < 0)
	{
		close(stdinPipe[READ]);
		close(stdinPipe[WRITE]);
		close(stdoutPipe[READ]);
		close(stdoutPipe[WRITE]);
		throw CgiLaunchException();
	}
	if (conn->pid_ == 0)
	{
		close(stdinPipe[WRITE]);
		close(stdoutPipe[READ]);
		if (dup2(stdinPipe[READ], STDIN_FILENO) < 0) _exit(1);
		if (dup2(stdoutPipe[WRITE], STDOUT_FILENO) < 0) _exit(1);
		close(stdinPipe[READ]);
		close(stdoutPipe[WRITE]);

		std::string dir = file_path_.substr(0, file_path_.rfind('/'));
		std::string base = file_path_.substr(file_path_.rfind('/') + 1);
		if (!dir.empty()) chdir(dir.c_str());

		char* argv[3];
		argv[0] = const_cast<char*>(interp_.c_str());
		argv[1] = const_cast<char*>(base.c_str());
		argv[2] = NULL;
		char** envp = toEnvp(conn->req_);

		execve(interp_.c_str(), argv, envp);
		_exit(1);
	}
	close(stdinPipe[READ]);
	close(stdoutPipe[WRITE]);

	conn->cgi_write_ = stdinPipe[WRITE];
	conn->cgi_read_ = stdoutPipe[READ];
	fcntl(conn->cgi_write_, F_SETFL, O_NONBLOCK);  // エラーハンドリング必要？
	fcntl(conn->cgi_read_, F_SETFL, O_NONBLOCK);

	if (conn->req_.method_ == "GET")
	{
		close(conn->cgi_write_);
		conn->cgi_write_ = -1;
	}
}
