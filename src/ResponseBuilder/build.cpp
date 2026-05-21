#include "ResponseBuilder.hpp"

void ResponseBuilder::build(const HTTPRequest& req)
{
	location_ = detect_loation(conf, port, req_path);
	file_path_ = detect_file_path(location_,req_path);
}
