#include "ResponseBuilder.hpp"

void	ResponseBuilder::build(const HttpRequest& req){}
void	ResponseBuilder::build_error(int error_status_code){}

void	ResponseBuilder::launch_cgi(Connection* conn)
{
	cgi_.launch(conn);
}

bool	ResponseBuilder::write_cgi(Connection* conn)
{
	cgi_.write(conn);
}

bool	ResponseBuilder::read_cgi(Connection* conn)
{
	cgi_.read(conn);
}

void	ResponseBuilder::kill_cgi(Connection* conn)
{
	cgi_.kill(conn);
}
