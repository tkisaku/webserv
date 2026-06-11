#include <string>

int match_path_char(std::string::const_iterator it, std::string::const_iterator end);

bool is_absolute_path(const std::string& path)
{
	if (path.empty() || path[0] != '/') return false;

	std::string::const_iterator it = path.begin() + 1;

	while (it != path.end())
	{
		if (*it == '/')
		{
			++it;
			continue;
		}

		int consumed = match_path_char(it, path.end());
		if (consumed == 0) return false;
		it += consumed;
	}
	return true;
}
