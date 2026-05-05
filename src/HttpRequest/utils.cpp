#include <algorithm>

#include "HttpRequest.hpp"
namespace
{
// TODO: make utils file and include this func
std::string toLower(const std::string &input)
{
	std::string result = input;

	std::transform(result.begin(), result.end(), result.begin(), ::tolower);

	return result;
}
}  // namespace

const std::string &getHeader(const HttpRequest &req, const std::string &name)
{
	static const std::string empty;

	std::map<std::string, std::string>::const_iterator it =
		req.headers.find(toLower(name));
	if (it == req.headers.end()) return empty;
	return it->second;
}

std::ostream &operator<<(std::ostream &os, const HttpRequest &req)
{
	os << get_method_str(req.method) << " " << req.path;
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
