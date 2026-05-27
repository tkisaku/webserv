#include <unistd.h>

#include <vector>

#include "utils.hpp"

const std::string webserv_mkstemp(const std::string& template_str)
{
	std::vector<char> tmp_file_path(template_str.begin(), template_str.end());
	tmp_file_path.push_back('\0');
	int fd = ft_mkstemp(tmp_file_path.data());
	if (fd >= 0)
	{
		close(fd);
		return std::string(tmp_file_path.data());
	}
	return "";
}
