#include <unistd.h>

#include <fstream>
#include <stdexcept>
#include <string>

#include "HTTPError.hpp"
#include "HTTPRequest.hpp"
#include "Logger.hpp"
#include "utils.hpp"

TempFile::TempFile()
{
	file_path_ = webserv_mkstemp("/tmp/webserv_XXXXXX");
	if (file_path_.empty())
		throw std::runtime_error("temp file couldn't be created, somehow");
}

TempFile::~TempFile()
{
	if (file_path_.empty()) return;
	if (std::remove(file_path_.c_str()) != 0)
		Logger::error() << file_path_ << " couldn't be removed on destructor";
}

void TempFile::copy_from(const std::string &src_filename) // TODO: rename this to copy_with_overwrite_from
{
	copy_file_with_overwrite(src_filename, file_path_);
}

void TempFile::append(const char *s, std::streamsize n)
{
	std::ofstream dst(file_path_.c_str(), std::ios::app | std::ios::binary);
	if (!dst)
		throw std::runtime_error("TempFile::append: Failed to open tmp file");
	dst.write(s, n);
	if (!dst)
		throw std::runtime_error(
			"TempFile::append: Failed to write to tmp file");
}
void TempFile::append(const std::string &str)
{
	append(str.c_str(), str.size());
}

const std::string &TempFile::file_path() const { return file_path_; }
