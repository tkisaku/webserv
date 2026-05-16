#include "ResponseBuilder.hpp"

namespace
{

}

void ResponseBuilder::build(const HttpRequest& req)
{
	location_ = detect_loation(conf, port, req_path);
	file_path_ = detect_file_path(location_,req_path);
}

void ResponseBuilder::build_error(int error_status_code) {}

void ResponseBuilder::launch_cgi(Connection* conn)
{
	step_ = BI_PROCESSING_CGI;
	cgi_.launch(conn, interp_, file_path_);
}

bool ResponseBuilder::write_cgi(Connection* conn) { return cgi_.write(conn); }

bool ResponseBuilder::read_cgi(Connection* conn)
{
	if (cgi_.read(conn))
	{
		step_ = BI_COMPLETE;
		return true;
	}
	return false;
}

void ResponseBuilder::kill_cgi(Connection* conn) { cgi_.kill(conn); }
