// INFO: ft_mkstemp implementation is refered to
// https://github.com/ikawamuk/ft_mkstemp.git
#include <fcntl.h>
#include <unistd.h>

#include <cstddef>

#include "utils.hpp"

namespace
{
size_t ft_strlen(const char *s)
{
	size_t len;

	len = 0;
	while (s[len]) len++;
	return (len);
}

char *ft_strchr(const char *s, int c)
{
	int i;
	int len;

	len = ft_strlen(s);
	i   = 0;
	while (i < len + 1)
	{
		if (s[i] == (char)c) return ((char *)(s + i));
		i++;
	}
	return (NULL);
}
void *ft_memcpy(void *dest, const void *src, size_t n)
{
	unsigned char *d;
	unsigned char *s;

	if (n == 0 || dest == src) return (dest);
	d = (unsigned char *)dest;
	s = (unsigned char *)src;
	while (n--) *d++ = *s++;
	return (dest);
}

int binary_to_string(char *buf, size_t len)
{
	const char charset[] = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789";
	size_t     i;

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
	char      buf[256];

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
	char * x;
	size_t len;

	x = ft_strchr(template_str, 'X');
	if (!x) return (-1);
	len = 0;
	while (x[len] == 'X' && len < 256) len++;
	if (fill_random_str(x, len) != 0) return (-1);
	return (open(template_str, O_CREAT | O_EXCL | O_RDWR, S_IRUSR | S_IWUSR));
}

}  // namespace

int ft_mkstemp(char *template_str)
{
	int    fd;
	size_t i;

	i = 0;
	while (i++ < MKSTEMP_TRYAL_MAX)
	{
		fd = try_create_tmpfile(template_str);
		if (fd != -1) return (fd);
	}
	return (-1);
}
