// INFO: webserv_mkstemp implementation is refered to
// https://github.com/ikawamuk/ft_mkstemp.git
#include <unistd.h>

#include <cstdio>

#include "HTTPError.hpp"
#include "HTTPRequest.hpp"
#include "Logger.hpp"
#include "utils.hpp"

TempFile::~TempFile()
{
	if (file_path_.empty()) return;
	if (std::remove(file_path_.c_str()) != 0)
		Logger::error() << file_path_ << " couldn't be removed on destructor";
}

void TempFile::generate_file()
{
	if (!file_path_.empty()) return;
	char template_str[] = "/tmp/webserv_XXXXXX";
	int fd = ft_mkstemp(template_str);
	if (fd >= 0)
	{
		file_path_ = std::string(template_str);
		close(fd);
		return;
	}
	throw HTTPError(SC_INTERNAL_SERVER_ERROR);
}

const std::string &TempFile::file_path() const { return file_path_; }
