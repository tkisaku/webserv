#include <sstream>
#include <string>
#include <vector>

#include "HTTPResponse.hpp"
#include "HTTPStatusCode.hpp"

namespace
{
template <typename T>
std::string num_to_str(T Number)
{
	std::ostringstream ss;
	ss << Number;
	return ss.str();
}
}  // namespace

std::string HTTPResponse::to_str()
{
	std::string res_str;
	static const std::string crlf = "\r\n";
	// status-line
	res_str += "HTTP/1.0 " + num_to_str(getStatusCode(status_code)) + " " +
			   getStatusMessage(status_code) + crlf;
	// field-line
	for (std::vector<std::string>::size_type i = 0; i < headers.size(); ++i)
		res_str += headers[i] += crlf;
	res_str += "Connection: close" + crlf;
	if (body.size() > 0)
		res_str += "Content-Length: " + num_to_str(body.size()) + crlf;
	res_str += crlf;
	// body
	res_str += body;

	return res_str;
}
