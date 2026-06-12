#include <sys/stat.h>
#include <errno.h>

#include <string>

#include "HTTPError.hpp"
#include "Logger.hpp"

bool expect_file(std::string const& file_path)
{
	struct stat st;

	if (stat(file_path.c_str(), &st) == 0)
	{
		if (S_ISREG(st.st_mode)) return (true);
		return (false);
	}
	if (errno == ENOENT || errno == ENOTDIR) throw(HTTPError(SC_NOT_FOUND));
	if (errno == EACCES) throw(HTTPError(SC_FORBIDDEN));
	if (errno == ENAMETOOLONG) throw(HTTPError(SC_URI_TOO_LONG));
	Logger::error() << "stat() failed";
	throw(HTTPError(SC_INTERNAL_SERVER_ERROR));
}
