// INFO: webserv_mkstemp implementation is refered to
// https://github.com/ikawamuk/ft_mkstemp.git
#include <stddef.h>
#include <unistd.h>

#include <stdexcept>

#include "HTTPRequest.hpp"
#include "Logger.hpp"

TempFile::~TempFile()
{
	if (file_path_.empty()) return;
	if (std::remove(file_path_.c_str()) != 0)
		Logger::error() << file_path_ << " could't be removed on destructor";
}
namespace
{
#define TRYAL_MAX 20
int binary_to_string(char *buf, size_t len)
{
	const char charset[] =
		"abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789";
	size_t i;

	i = 0;
	while (i < len)
	{
		buf[i] = charset[(unsigned char)buf[i] % 62];
		i++;
	}
	return (0);
}

int fill_random_str(char *ptr, size_t len)
{
	const int rand_fd = open("/dev/urandom", O_RDONLY);
	char buf[256];

	if (rand_fd == -1) return (-1);
	if (read(rand_fd, buf, len) < 0)
	{
		close(rand_fd);
		return (-1);
	}
	close(rand_fd);
	binary_to_string(buf, len);
	ft_memcpy(ptr, buf, len);
	return (0);
}

int try_create_tmpfile(char *template_str)
{
	char *x;
	size_t len;

	x = ft_strchr(template_str, 'X');
	if (!x) return (-1);
	len = 0;
	while (x[len] == 'X' && len < 256) len++;
	if (fill_random_str(x, len) != 0) return (-1);
	return (open(template_str, O_CREAT | O_EXCL | O_RDWR));
}

int webserv_mkstemp(char *template_str)
{
	int fd;
	size_t i;

	i = 0;
	while (i++ < TRYAL_MAX)
	{
		fd = try_create_tmpfile(template_str);
		if (fd != -1) return (fd);
	}
	return (-1);
}
}  // namespace

static const std::string DIR = "/tmp";

void TempFile::generate_file()
{
	if (!file_path_.empty()) return;
	file_path_ = webserv_mkstemp(DIR + "/webserv_XXXXXX");
	return;
}

const std::string &TempFile::file_path() { return file_path_; }
