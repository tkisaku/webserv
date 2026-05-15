#include "Connection.hpp"

Connection::~Connection()
{
	if (cgi_pid != -1)
	{
		res_builder.kill_cgi(this);
	}
}
