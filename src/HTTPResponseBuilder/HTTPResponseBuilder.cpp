#include "HTTPResponseBuilder.hpp"

HTTPResponseBuilder::~HTTPResponseBuilder()
{
	delete cgi_;
}

void HTTPResponseBuilder::launch_cgi(Connection* conn)
{
	cgi_ = new CgiProcess();
	step_ = BI_PROCESSING_CGI;
	cgi_->launch(conn, interp_, cgi_path_);
}

bool HTTPResponseBuilder::read_cgi(Connection* conn)
{
	if (cgi_->read(conn))
	{
		step_ = BI_COMPLETE;
		return true;
	}
	return false;
}

void	HTTPResponseBuilder::kill_cgi(Connection* conn)
{
	cgi_->kill(conn);
}

void	HTTPResponseBuilder::build_cgi(HTTPResponse* res)
{
	cgi_->build(res);
}
