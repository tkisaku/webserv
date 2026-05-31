#include <sstream>
#include <string>
#include <vector>

#include "HTTPResponse.hpp"
#include "HTTPStatusCode.hpp"
#include "utils.hpp"
namespace
{
static const std::string crlf = "\r\n";
static const std::string http_ver = "HTTP/1.0";
std::string generate_status_line(HTTPStatusCode code)
{
	return http_ver + " " + num_to_str(getStatusCode(code)) + " " +
		   getStatusMessage(code) + crlf;
}
std::string generate_field_line(const std::vector<std::string>& headers)
{
	std::string field_line;
	for (std::vector<std::string>::size_type i = 0; i < headers.size(); ++i)
		field_line += headers.at(i) + crlf;
	return field_line;
}

}  // namespace

std::string HTTPResponse::get_next_buffer()
{
	static bool is_sent_before_body = false;
	if (!is_sent_before_body)
	{
		is_sent_before_body = true;
		return generate_status_line(status_code) +
			   generate_field_line(headers) + crlf;
	}

	// body
	static std::ifstream ifs(body.file_path().c_str());
	static const std::size_t BUF_SIZE = 100;
	char buf[BUF_SIZE];
	if (!ifs.is_open()) throw HTTPError(SC_INTERNAL_SERVER_ERROR);
	ifs.read(buf, BUF_SIZE);
	if (ifs.bad()) throw HTTPError(SC_INTERNAL_SERVER_ERROR);
	return (std::string(buf, ifs.gcount()));
}
