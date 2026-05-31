#include <sys/stat.h>
#include <unistd.h>

#include <fstream>
#include <ios>
#include <stdexcept>
#include <string>

#include "HTTPError.hpp"
#include "HTTPRequest.hpp"
#include "Logger.hpp"
#include "utils.hpp"

TempFile::TempFile()
{
	char template_str[] = "/tmp/webserv_XXXXXX";
	int fd = ft_mkstemp(template_str);
	if (fd < 0)
		throw std::runtime_error("temp file couldn't be created, somehow");
	file_path_ = std::string(template_str);
	close(fd);
	return;
}

TempFile::~TempFile()
{
	if (file_path_.empty()) return;
	if (std::remove(file_path_.c_str()) != 0)
		Logger::error() << file_path_ << " couldn't be removed on destructor";
}

namespace
{
void copy_stream(std::ofstream &dst, std::ifstream &src, const std::string &ctx)
{
	if (!src) throw std::runtime_error(ctx + ": Failed to open source file");
	if (!dst)
		throw std::runtime_error(ctx + ": Failed to open destination file");
	dst << src.rdbuf();
	if (!dst) throw std::runtime_error(ctx + ": Failed to copy");
}
}  // namespace

void TempFile::copy_from(const std::string &src_filename)
{
	std::ifstream src(src_filename.c_str(), std::ios::in | std::ios::binary);
	std::ofstream dst(file_path_.c_str(), std::ios::trunc | std::ios::binary);
	copy_stream(dst, src, "TempFile::copy_from");
}

void TempFile::append(std::ifstream &src)
{
	std::ofstream dst(file_path_.c_str(), std::ios::app | std::ios::binary);
	copy_stream(dst, src, "TempFile::append");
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

size_t TempFile::size() const
{
	struct stat st;
	if (stat(file_path_.c_str(), &st) == -1)
		throw std::runtime_error("TempFile::size got error somehow");
	return st.st_size;
}
