#include "HttpRequest.hpp"

std::ostream &operator<<(std::ostream &os, const HttpRequest &req)
{
	os << req.method << " " << req.path;
	if (!req.queryStr.empty()) os << "?" << req.queryStr;
	os << " " << req.httpVersion << "\r\n";

	const std::map<std::string, std::string> &hdrs = req.headers;
	for (std::map<std::string, std::string>::const_iterator it = hdrs.begin();
		 it != hdrs.end(); ++it)
		os << it->first << ": " << it->second << "\r\n";

	os << "\r\n";
	if (!req.body.empty()) os << req.body;

	return os;
}
