#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

#include "HTTPError.hpp"

namespace
{
void path_to_parts(std::vector<std::string> &parts, const std::string &path)
{
	std::string       token;
	std::stringstream ss(path);

	while (std::getline(ss, token, '/'))
	{
		if (token.empty() || token == ".") continue;

		if (token == "..")
		{
			if (parts.empty())
			{
				throw std::invalid_argument("normalize_path: given path is invalid");
			}
			parts.pop_back();
			continue;
		}

		parts.push_back(token);
	}
}

std::string parts_to_path(const std::vector<std::string> &parts, bool is_absolute, bool has_trailing_slash)
{
	std::string result;
	if (is_absolute)
		result = "/";
	else
		result = "./";

	for (size_t i = 0; i < parts.size(); i++)
	{
		result += parts[i];
		if (i + 1 < parts.size()) result += "/";
	}

	if (has_trailing_slash && result != "/" && result != "./") result += "/";

	return result;
}
}  // namespace

std::string normalize_path(std::string const &path)
{
	std::vector<std::string> parts;
	bool                     is_absolute       = !path.empty() && path[0] == '/';
	bool                     is_trailing_slash = !path.empty() && path.at(path.size() - 1) == '/';

	path_to_parts(parts, path);
	return parts_to_path(parts, is_absolute, is_trailing_slash);
}
