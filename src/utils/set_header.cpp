#include <cstring>
#include <cerrno>
#include <cstdlib>

#include "HTTPError.hpp"
#include "Logger.hpp"
#include "utils.hpp"

void set_normal_header(StrMap& headers, const std::string& name,
				const std::string& value)
{
	if (headers.count(name))
		headers[name] += "," + value;
	else
		headers[name] += value;
}


void set_cookie_header(StrMap& headers, const std::string& name,
				const std::string& value)
{
	if (headers.count(name))
		headers[name] += ";" + value;
	else
		headers[name] += value;
}

void set_set_cookie_header(std::vector<std::string>& cookie_headers,
					   const std::string& name, const std::string& value)
{
	cookie_headers.push_back(name + ": " + value);
}



namespace
{
size_t myStrtoul(const std::string& dst)
{
	if (dst.empty()) return 0;
	if (dst.size() > 1 && dst[0] == '0') throw HTTPError(SC_BAD_REQUEST);

	char* end;
	errno = 0;
	unsigned long n = std::strtoul(dst.c_str(), &end, 10);

	if (*end != '\0') throw HTTPError(SC_BAD_REQUEST);
	if (errno == ERANGE)
	{
		Logger::error() << "write failed: " << strerror(errno);
		throw HTTPError(SC_INTERNAL_SERVER_ERROR);
	}

	return static_cast<size_t>(n);
}
}  // namespace

void set_content_length(StrMap& headers, size_t& content_length,
						const std::string& name, const std::string& value)
{
	if (headers.count(name))
	{
		if (headers.at(name) != value) throw HTTPError(SC_BAD_REQUEST);
		return;
	}
	content_length = myStrtoul(value);
	headers[name] = value;
}

void set_status(HTTPStatusCode& status_code, const std::string& value)
{
	size_t code = myStrtoul(value.substr(0, value.find(' ')));
	if (code < 100 || code > 599) throw HTTPError(SC_BAD_GATEWAY);
	status_code = static_cast<HTTPStatusCode>(code);
}
