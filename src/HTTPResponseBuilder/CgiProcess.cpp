#include <fcntl.h>
#include <sys/wait.h>
#include <unistd.h>

#include <cstdlib>
#include <fstream>
#include <iostream>

#include "Connection.hpp"
#include "HTTPError.hpp"
#include "HTTPResponseBuilder.hpp"
#include "utils.hpp"

namespace
{

enum
{
	READ = 0,
	WRITE = 1
};

char** to_envp(std::vector<std::string>& env_str)
{
	char** envp = new char*[env_str.size() + 1];
	size_t i = 0;
	for (std::vector<std::string>::iterator it = env_str.begin();
		 it != env_str.end(); ++it)
		envp[i++] = const_cast<char*>(it->c_str());
	envp[i] = NULL;
	return envp;
}

void create_env(Connection const& conn, std::vector<std::string>& env_str,
				std::string const& file_path)
{
	HTTPRequest const& req = conn.req;
	env_str.clear();
	env_str.push_back("REQUEST_METHOD=" + req.method);
	env_str.push_back("QUERY_STRING=" + req.queryStr);
	StrMap::const_iterator len_it = req.headers.find("content-length");
	if (len_it != req.headers.end() && req.method == "POST")
	{
		env_str.push_back("CONTENT_LENGTH=" + len_it->second);
		StrMap::const_iterator type_it = req.headers.find("content-type");
		if (type_it != req.headers.end())
			env_str.push_back("CONTENT_TYPE=" + type_it->second);
		else
			env_str.push_back("CONTENT_TYPE=application/octet-stream");
	}
	env_str.push_back("SCRIPT_NAME=" + req.path);
	env_str.push_back("PATH_INFO=" + req.path);
	env_str.push_back("REQUEST_URI=" + req.path + req.queryStr);
	env_str.push_back("SERVER_NAME=webserve");
	env_str.push_back("PATH_INFO=");
	StrMap::const_iterator host_it = req.headers.find("host");
	if (host_it != req.headers.end())
	{
		std::string host = host_it->second;
		std::string::size_type colon = host.find(':');
		if (colon != std::string::npos) host = host.substr(0, colon);
		env_str.push_back("SERVER_NAME=" + host);
	}
	else
		env_str.push_back("SERVER_NAME=webserve");
	env_str.push_back("SERVER_PORT=" + num_to_str(conn.port_number));
	env_str.push_back("GATEWAY_INTERFACE=CGI/1.1");
	env_str.push_back("SERVER_PROTOCOL=HTTP/1.0");
	env_str.push_back("REMOTE_ADDR=" + conn.client_ip);
	env_str.push_back("SERVER_SOFTWARE=webserv/1.0");
	env_str.push_back("REDIRECT_STATUS=200");
	env_str.push_back("SCRIPT_FILENAME=" + file_path);
	for (StrMap::const_iterator it = req.headers.begin();
		 it != req.headers.end(); ++it)
	{
		if (it->first == "content-type" || it->first == "content-length")
			continue;
		std::string key = "HTTP_";
		for (size_t i = 0; i < it->first.size(); i++)
			key += (it->first[i] == '-') ? '_' : toupper(it->first[i]);
		env_str.push_back(key + "=" + it->second);
	}
}
}  // namespace

void CgiProcess::launch(Connection* conn, std::string const& interp,
						std::string const& file_path)
{
	int stdoutPipe[2];

	if (pipe(stdoutPipe) < 0) throw HTTPError(SC_INTERNAL_SERVER_ERROR);

	conn->cgi_pid = fork();
	if (conn->cgi_pid < 0)
	{
		close(stdoutPipe[READ]);
		close(stdoutPipe[WRITE]);
		throw HTTPError(SC_SERVICE_UNAVAILABLE);
	}
	if (conn->cgi_pid == 0)
	{
		close(stdoutPipe[READ]);
		if (conn->req.method == "POST")
		{
			int fd = open(conn->req.body.file_path().c_str(), O_RDONLY);
			if (fd < 0) std::exit(1);
			if (dup2(fd, STDIN_FILENO) < 0) std::exit(1);
			close(fd);
		}
		else
		{
			int fd = open("/dev/null", O_RDONLY);
			if (fd < 0) std::exit(1);
			if (dup2(fd, STDIN_FILENO) < 0) std::exit(1);
			close(fd);
		}
		if (dup2(stdoutPipe[WRITE], STDOUT_FILENO) < 0) std::exit(1);
		close(stdoutPipe[WRITE]);

		std::string dir = file_path.substr(0, file_path.rfind('/'));
		std::string base = file_path.substr(file_path.rfind('/') + 1);
		if (!dir.empty() && chdir(dir.c_str()) < 0) std::exit(1);

		char* argv[3];
		argv[0] = const_cast<char*>(interp.c_str());
		argv[1] = const_cast<char*>(base.c_str());
		argv[2] = NULL;
		create_env(*conn, env_str_, file_path);
		char** envp = to_envp(env_str_);

		execve(interp.c_str(), argv, envp);
		std::cerr << "NO iterp" << std::endl;
		std::exit(1);
	}
	close(stdoutPipe[WRITE]);

	conn->cgi_read = stdoutPipe[READ];
	fcntl(conn->cgi_read, F_SETFL, O_NONBLOCK);
}

bool CgiProcess::read(Connection* conn)
{
	char buf[4096];
	while (true)
	{
		ssize_t n = ::read(conn->cgi_read, buf, sizeof(buf));
		if (n > 0)
		{
			try
			{
				cgi_rd_buf_.append(buf, static_cast<size_t>(n));
			}
			catch (const std::runtime_error& e)
			{
				throw HTTPError(SC_BAD_GATEWAY);
			}
			cgi_rd_size_ += n;
			if (cgi_rd_size_ > CGI_RD_MAX_SIZE) throw HTTPError(SC_BAD_GATEWAY);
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
void parse_cgi_output(TempFile const& cgi_output, HTTPResponse* res,
					  StrMap& cgi_headers,
					  std::vector<std::string>& cgi_cookie_headers)
{
	std::ifstream fs(cgi_output.file_path().c_str());
	if (!fs) throw HTTPError(SC_BAD_GATEWAY);
	std::string line;
	StrMap tmp_headers;
	std::vector<std::string> tmp_cookie_headers;
	size_t cgi_content_length = 0;
	std::cerr << "\n\nCGI body\n\n";
	while (std::getline(fs, line))
	{
		std::cerr << line << std::endl;
		if (!line.empty() && line[line.size() - 1] == '\r')
			line.erase(line.size() - 1);
		if (line.empty())
		{
			if (!tmp_headers.count("content-type"))
			{
				Logger::error() << "NO content-type in CGI RES";
				throw HTTPError(SC_BAD_GATEWAY);
			}
			cgi_headers = tmp_headers;
			cgi_cookie_headers = tmp_cookie_headers;
			try
			{
				if (fs.eof())
					res->body.append(fs);
			}
			catch (const std::runtime_error& e)
			{
				Logger::error() << "Failed to add body to CGI.";
				throw HTTPError(SC_BAD_GATEWAY);
			}
			// std::cerr << "\n\nCGI response body\n\n";
			// std::ifstream body_fs(res->body.file_path().c_str());
			// std::cerr << body_fs.rdbuf() << std::endl;
			if (tmp_headers.count("content-length") &&
				res->body.size() != cgi_content_length)
				throw HTTPError(SC_BAD_GATEWAY);
			return;
		}
		size_t colon = line.find(':');
		if (colon != std::string::npos)
		{
			std::string name = line.substr(0, colon);
			remove_prefix(name, is_ows);
			remove_suffix(name, is_ows);
			name = toLower(name);
			std::string value = line.substr(colon + 1);
			remove_prefix(value, is_ows);
			remove_suffix(value, is_ows);
			if (name == "status")
			{
				set_status(res->status_code, value);
				continue;
			}
			if (name == "content-length")
			{
				try
				{
					set_content_length(tmp_headers, cgi_content_length, name,
									   value);
				}
				catch (const HTTPError& e)
				{
					throw HTTPError(SC_BAD_GATEWAY);
				}
				continue;
			}
			if (name == "set-cookie")
			{
				set_cookie_header(tmp_cookie_headers, name, value);
				continue;
			}
			set_normal(tmp_headers, name, value);
		}
	}
	Logger::error() << "NO LF in CGI RES";
	throw HTTPError(SC_BAD_GATEWAY);
}

void set_cgi_headers(HTTPResponse* res, StrMap& cgi_headers,
					 std::vector<std::string>& cgi_cookie_headers)
{
	if (!cgi_headers.count("content-length"))
		cgi_headers["content-length"] = num_to_str(res->body.size());
	for (StrMap::iterator it = cgi_headers.begin(); it != cgi_headers.end();
		 ++it)
		res->headers.push_back(it->first + ": " + it->second);
	for (std::vector<std::string>::iterator it = cgi_cookie_headers.begin();
		 it != cgi_cookie_headers.end(); ++it)
		res->headers.push_back(*it);
	res->headers.push_back("Connection: close");
}
}  // namespace

void CgiProcess::build(HTTPResponse* res)

{
	Logger::debug() << "CGI PARSE START";
	parse_cgi_output(cgi_rd_buf_, res, cgi_headers_, cgi_cookie_headers_);
	Logger::debug() << "CGI PARSE DONE";
	set_cgi_headers(res, cgi_headers_, cgi_cookie_headers_);
}
