#include "ResponseBuilder.hpp"

void	ResponseBuilder::build(const HTTPRequest& req){}
void	ResponseBuilder::build_error(int error_status_code){}

void	ResponseBuilder::launch_cgi(Connection* conn)
{
	step_ = BI_PROCESSING_CGI;
	cgi_.launch(conn, interp_, file_path_);
}

bool	ResponseBuilder::write_cgi(Connection* conn)
{
	return cgi_.write(conn);
}

bool	ResponseBuilder::read_cgi(Connection* conn)
{
	if(cgi_.read(conn)) {
		step_ = BI_COMPLETE;
		return true;
	}
	return false;
}

void	ResponseBuilder::kill_cgi(Connection* conn)
{
	cgi_.kill(conn);
}

void	ResponseBuilder::build_cgi(HTTPResponse* res)
{
	cgi_.build(res);
	res->to_str();
}
