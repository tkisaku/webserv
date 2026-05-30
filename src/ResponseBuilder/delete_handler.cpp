#include <sys/stat.h>

#include <cerrno>

#include "HTTPError.hpp"
#include "HTTPStatusCode.hpp"
#include "ResponseBuilder.hpp"
namespace
{
enum PathType
{
	PATH_NOT_FOUND,
	PATH_FILE,
	PATH_DIR
};

// TODO: delete this, post handler has this
PathType get_path_type(const std::string& path)
{
	struct stat st;
	if (stat(path.c_str(), &st) != 0) return PATH_NOT_FOUND;
	if (S_ISDIR(st.st_mode)) return PATH_DIR;
	if (S_ISREG(st.st_mode)) return PATH_FILE;
	return PATH_NOT_FOUND;	// socket, pipe, device, etc.
}
}  // namespace

void ResponseBuilder::delete_handler()
{
	switch (get_path_type(file_path_))
	{
		case PATH_FILE:
			if (std::remove(file_path_.c_str()) == 0)
			{
				res_.status_code = SC_NO_CONTENT;
				step_ = BI_COMPLETE;
				return;
			}
			else
			{
				Logger::error()
					<< "ResponseBuilder::delete_handler: " << file_path_
					<< " couldn't be removed on destructor";
				if (errno == EACCES || errno == EPERM)
					throw HTTPError(SC_FORBIDDEN);
				throw HTTPError(SC_INTERNAL_SERVER_ERROR);
			}
			break;
		case PATH_DIR:
			throw HTTPError(SC_FORBIDDEN);
			break;
		case PATH_NOT_FOUND:
			throw HTTPError(SC_NOT_FOUND);
			break;
	}
	throw HTTPError(SC_INTERNAL_SERVER_ERROR);
}
