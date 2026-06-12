#include <sys/wait.h>

#include "Connection.hpp"
#include "HTTPResponseBuilder.hpp"
void CgiProcess::kill(Connection* conn)
{
	if (waitpid(conn->cgi_pid, 0, WNOHANG) == 0)
	{
		::kill(conn->cgi_pid, SIGKILL);
		waitpid(conn->cgi_pid, 0, 0);
	}
	conn->cgi_pid = -1;
}
