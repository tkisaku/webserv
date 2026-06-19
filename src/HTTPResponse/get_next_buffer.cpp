#include <string>
#include <vector>

#include "HTTPResponse.hpp"
#include "HTTPStatusCode.hpp"
#include "utils.hpp"
namespace
{
static const std::string CRLF     = "\r\n";
static const std::string HTTP_VER = "HTTP/1.0";
std::string              generate_status_line(HTTPStatusCode code)
{
	return HTTP_VER + " " + num_to_str(get_status_code(code)) + " " + get_status_message(code) + CRLF;
}
std::string generate_field_line(const std::vector<std::string>& headers)
{
	std::string field_line;
	for (std::vector<std::string>::size_type i = 0; i < headers.size(); ++i) field_line += headers.at(i) + CRLF;
	return field_line;
}

}  // namespace

std::string HTTPResponse::get_next_buffer()
{
	if (!is_sent_before_body_)
	{
		is_sent_before_body_ = true;
		return generate_status_line(status_code) + generate_field_line(headers) + CRLF;
	}

	// body
	static const std::size_t BUF_SIZE = 4096;
	char                     buf[BUF_SIZE];
	if (!body_ifs_.is_open())
	{
		body_ifs_.open(body.file_path().c_str());
		if (body_ifs_.fail()) throw HTTPError(SC_INTERNAL_SERVER_ERROR);
	}
	body_ifs_.read(buf, BUF_SIZE);
	if (body_ifs_.bad()) throw HTTPError(SC_INTERNAL_SERVER_ERROR);
	return (std::string(buf, body_ifs_.gcount()));
}
