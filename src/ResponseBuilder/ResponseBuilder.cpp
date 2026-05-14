#include "ResponseBuilder.hpp"

void	ResponseBuilder::build(const HttpRequest& req){}
void	ResponseBuilder::build_error(int error_status_code){}
void	ResponseBuilder::launch_cgi(Connection* conn){}
bool	ResponseBuilder::write_cgi(Connection* conn){}
bool	ResponseBuilder::read_cgi(Connection* conn){}
void	ResponseBuilder::kill_cgi(Connection* conn){}