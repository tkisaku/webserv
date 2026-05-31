#include <string.h>
#include <sys/stat.h>

#include <cerrno>
#include <stdexcept>

#include "HTTPError.hpp"
#include "HTTPStatusCode.hpp"
#include "ResponseBuilder.hpp"

namespace
{
HTTPError errno_to_http_err(int error_number)
{
	switch (error_number)
	{
		case ENOENT:
		case ENOTDIR:
			return HTTPError(SC_NOT_FOUND);

		case EACCES:
		case EPERM:
			return HTTPError(SC_FORBIDDEN);

		case ENAMETOOLONG:
			return HTTPError(SC_URI_TOO_LONG);

		default:
			return HTTPError(SC_INTERNAL_SERVER_ERROR);
	}
}
}  // namespace

void ResponseBuilder::delete_handler()
{
	struct stat st;
	if (stat(file_path_.c_str(), &st) != 0)
	{
		int errno_tmp = errno;
		Logger::error() << "stat(): " << strerror(errno_tmp);
		throw errno_to_http_err(errno_tmp);
	}
	if (S_ISREG(st.st_mode))  // file
	{
		if (std::remove(file_path_.c_str()) == 0)
		{
			res_.status_code = SC_NO_CONTENT;
			step_ = BI_COMPLETE;
			return;
		}
		int errno_tmp = errno;
		Logger::error() << "ResponseBuilder::delete_handler: " << file_path_
						<< " couldn't be removed";
		throw errno_to_http_err(errno_tmp);
	}
	throw HTTPError(SC_FORBIDDEN);
}
