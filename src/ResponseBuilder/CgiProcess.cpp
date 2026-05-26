#include <fcntl.h>
#include <sys/wait.h>
#include <unistd.h>

#include <sstream>

#include "Connection.hpp"
#include "HTTPError.hpp"
#include "ResponseBuilder.hpp"
#include "utils.hpp"

enum
{
	READ = 0,
	WRITE = 1
};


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

void CgiProcess::launch(Connection* conn, std::string const& interp,
						std::string const& file_path)
{
	int stdinPipe[2];
	int stdoutPipe[2];

	if (pipe(stdinPipe) < 0) throw HTTPError(SC_INTERNAL_SERVER_ERROR);
	if (pipe(stdoutPipe) < 0)
	{
		close(stdinPipe[READ]);
		close(stdinPipe[WRITE]);
		throw HTTPError(SC_INTERNAL_SERVER_ERROR);
	}

	conn->cgi_pid = fork();
	if (conn->cgi_pid < 0)
	{
		close(stdinPipe[READ]);
		close(stdinPipe[WRITE]);
		close(stdoutPipe[READ]);
		close(stdoutPipe[WRITE]);
		throw HTTPError(SC_SERVICE_UNAVAILABLE);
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
		if (!dir.empty() && chdir(dir.c_str()) < 0) _exit(1);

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


bool CgiProcess::write(Connection* conn)
{
	(void) conn;
	(void) cgi_wt_offset_;
	// size_t remaining = conn->req.body.size() - cgi_wt_offset_;
	// ssize_t n = ::write(conn->cgi_write,
	// 					conn->req.body.c_str() + cgi_wt_offset_, remaining);
	// if (n >= 0)
	// {
	// 	cgi_wt_offset_ += static_cast<size_t>(n);
	// 	if (cgi_wt_offset_ == conn->req.body.size()) return true;
	// 	return false;
	// }
	// if (errno == EAGAIN) return false;
	throw HTTPError(SC_BAD_GATEWAY);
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
		throw HTTPError(SC_BAD_GATEWAY);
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

namespace
{
void parseCgiOutput(std::string const& cgi_output, HTTPResponse* res,
					StrMap* cgi_headers, std::vector<std::string>* cgi_cookie_headers)
{
	std::istringstream ss(cgi_output);
	std::string line;
	StrMap tmp_headers;
	std::vector<std::string> tmp_cookie_headers;
	while (std::getline(ss, line))
	{
		if (!line.empty() && line[line.size() - 1] == '\r')
			line.erase(line.size() - 1);
		if (line.empty())
		{
			*cgi_headers = tmp_headers;
			*cgi_cookie_headers = tmp_cookie_headers;
			std::ostringstream oss;
			oss << ss.rdbuf();
			res->body = oss.str();
			return;
		}
		if (line.substr(0, 7) == "Status:")
		{
			int code = std::atoi(line.substr(7).c_str());
			if (code < 100 || code > 599) throw HTTPError(SC_BAD_GATEWAY);
			res->status_code = static_cast<HTTPStatusCode>(code);
			continue;
		}
		size_t colon = line.find(':');
		if (colon != std::string::npos)
		{
			std::string name = line.substr(0, colon);
			remove_prefix(name, is_ows);
			remove_suffix(name, is_ows);
			if (tmp_headers.count(name))
				continue;
			std::string value = line.substr(colon + 1);
			remove_prefix(value, is_ows);
			remove_suffix(value, is_ows);
			if ()
			tmp_headers[name] = value;
		}
	}
	res->body = cgi_output;
}

void set_cgi_headers(HTTPResponse* res, StrMap* cgi_headers)
{
	if ((*cgi_headers).find("Content-Type") == (*cgi_headers).end())
		(*cgi_headers)["Content-Type"] = "text/html";
	(*cgi_headers)["Content-Length"] =
		num_to_str(static_cast<long>(res->body.size()));
	for (StrMap::iterator it = (*cgi_headers).begin();
		 it != (*cgi_headers).end(); ++it)
	{
		res->headers.push_back(it->first + ": " + it->second);
	}
}
}  // namespace

void CgiProcess::build(HTTPResponse* res)
{
	parseCgiOutput(cgi_rd_buf_, res, &cgi_headers_, &cgi_cookie_headers_);
	set_cgi_headers(res, &cgi_headers_);
}
