#include <fcntl.h>
#include <sys/wait.h>
#include <unistd.h>

#include <cstdlib>

#include "Connection.hpp"
#include "utils.hpp"

namespace
{
enum
{
	READ  = 0,
	WRITE = 1
};

char** to_envp(std::vector<std::string>& env_str)
{
	char** envp = new char*[env_str.size() + 1];
	size_t i    = 0;
	for (std::vector<std::string>::iterator it = env_str.begin(); it != env_str.end(); ++it) envp[i++] = const_cast<char*>(it->c_str());
	envp[i] = NULL;
	return envp;
}

void create_env(Connection const& conn, std::vector<std::string>& env_str, std::string const& file_path)
{
	HTTPRequest const& req = conn.req;
	env_str.clear();
	env_str.push_back("REQUEST_METHOD=" + req.method);
	env_str.push_back("QUERY_STRING=" + req.query_str);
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
	env_str.push_back("REQUEST_URI=" + req.path + req.query_str);
	StrMap::const_iterator host_it = req.headers.find("host");
	if (host_it != req.headers.end())
	{
		std::string            host  = host_it->second;
		std::string::size_type colon = host.find(':');
		if (colon != std::string::npos) host = host.substr(0, colon);
		env_str.push_back("SERVER_NAME=" + host);
	}
	else
		env_str.push_back("SERVER_NAME=" + conn.server_conf.server_name());
	env_str.push_back("SERVER_PORT=" + conn.socket_address.substr(conn.socket_address.find_last_of(':') + 1));
	env_str.push_back("GATEWAY_INTERFACE=CGI/1.1");
	env_str.push_back("SERVER_PROTOCOL=HTTP/1.0");
	env_str.push_back("REMOTE_ADDR=" + conn.socket_address.substr(0, conn.socket_address.find_last_of(':')));
	env_str.push_back("SERVER_SOFTWARE=webserv/1.0");
	env_str.push_back("REDIRECT_STATUS=200");
	env_str.push_back("SCRIPT_FILENAME=" + file_path);
	for (StrMap::const_iterator it = req.headers.begin(); it != req.headers.end(); ++it)
	{
		if (it->first == "content-type" || it->first == "content-length") continue;
		std::string key = "HTTP_";
		for (size_t i = 0; i < it->first.size(); i++) key += (it->first[i] == '-') ? '_' : std::toupper(it->first[i]);
		env_str.push_back(key + "=" + it->second);
	}
}
}  // namespace

void CgiProcess::launch(Connection* conn, std::string const& interp, std::string const& file_path)
{
	int stdout_pipe[2];

	if (pipe(stdout_pipe) < 0) throw HTTPError(SC_INTERNAL_SERVER_ERROR);

	conn->cgi_pid = fork();
	if (conn->cgi_pid < 0)
	{
		close(stdout_pipe[READ]);
		close(stdout_pipe[WRITE]);
		throw HTTPError(SC_SERVICE_UNAVAILABLE);
	}
	if (conn->cgi_pid == 0)
	{
		close(stdout_pipe[READ]);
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
		if (dup2(stdout_pipe[WRITE], STDOUT_FILENO) < 0) std::exit(1);
		close(stdout_pipe[WRITE]);

		std::string dir  = file_path.substr(0, file_path.rfind('/'));
		std::string base = file_path.substr(file_path.rfind('/') + 1);
		if (!dir.empty() && chdir(dir.c_str()) < 0) std::exit(1);

		char* argv[3];
		argv[0] = const_cast<char*>(interp.c_str());
		argv[1] = const_cast<char*>(base.c_str());
		argv[2] = NULL;
		create_env(*conn, env_str_, file_path);
		char** envp = to_envp(env_str_);

		execve(interp.c_str(), argv, envp);
		Logger::error() << "execve is failed because interprinter is not found!!";
		std::exit(1);
	}
	close(stdout_pipe[WRITE]);

	conn->cgi_read = stdout_pipe[READ];
	fcntl(conn->cgi_read, F_SETFL, O_NONBLOCK);
}
