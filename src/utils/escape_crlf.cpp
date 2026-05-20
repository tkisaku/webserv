#include <string>

std::string escape_crlf(const std::string &s)
{
	std::string out;
	for (size_t i = 0; i < s.size(); i++)
	{
		if (s[i] == '\r')
			out += "\\r";
		else if (s[i] == '\n')
			out += "\\n";
		else
			out += s[i];
	}
	return out;
}
