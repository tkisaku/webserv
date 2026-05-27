#include "utils.hpp"

void set_normal(StrMap& headers, const std::string& name,
				const std::string& value)
{
	if (headers.count(name))
		headers[name] += "," + value;
	else
		headers[name] += value;
}

void set_cookie_header(std::vector<std::string>& cookie_headers,
					   const std::string& name, const std::string& value)
{
	cookie_headers.push_back(name + ": " + value);
}
