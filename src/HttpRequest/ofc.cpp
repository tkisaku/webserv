#include <cerrno>
#include <cstdio>
#include <string.h>

#include "HttpRequest.hpp"
#include "Logger.hpp"

HttpRequest::~HttpRequest()
{
	if (absolute_body_path.empty()) return;
	if (std::remove(absolute_body_path.c_str()) != 0)
		Logger::error() << "std::remove: " << strerror(errno);
}
