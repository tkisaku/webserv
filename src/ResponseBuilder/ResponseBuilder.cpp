#include "ResponseBuilder.hpp"

ResponseBuilder::~ResponseBuilder()
{
	delete cgi_;
}

void ResponseBuilder::launch_cgi(Connection* conn)
{
	cgi_ = new CgiProcess();
	step_ = BI_PROCESSING_CGI;
	cgi_->launch(conn, interp_, file_path_);
}

bool ResponseBuilder::read_cgi(Connection* conn)
{
	if (cgi_->read(conn))
	{
		step_ = BI_COMPLETE;
		return true;
	}
	return false;
}

void	ResponseBuilder::kill_cgi(Connection* conn)
{
	cgi_->kill(conn);
}

void	ResponseBuilder::build_cgi(HTTPResponse* res)
{
	cgi_->build(res);
}
