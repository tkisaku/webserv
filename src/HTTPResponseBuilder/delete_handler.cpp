#include <string.h>
#include <sys/stat.h>

#include <cerrno>
#include <stdexcept>

#include "HTTPError.hpp"
#include "HTTPResponseBuilder.hpp"
#include "HTTPStatusCode.hpp"
#include "utils.hpp"

namespace
{
void delete_file(std::string const& file_path)
{
	if (std::remove(file_path.c_str()) == 0) return;
	int errno_tmp = errno;
	Logger::error() << "HTTPResponseBuilder::delete_handler: " << file_path
					<< " couldn't be removed";
	switch (errno_tmp)
	{
		case ENOENT:
		case ENOTDIR:
			throw HTTPError(SC_NOT_FOUND);
		case EACCES:
		case EPERM:
			throw HTTPError(SC_FORBIDDEN);
		case ENAMETOOLONG:
			throw HTTPError(SC_URI_TOO_LONG);
		default:
			throw HTTPError(SC_INTERNAL_SERVER_ERROR);
	}
}

void build_delete_file(HTTPResponse& res, std::string const& file_path)
{
	delete_file(file_path);
	res.status_code = SC_NO_CONTENT;
	res.headers.push_back("Connection: close");
}
}  // namespace

std::string detect_root_path(std::string const& path,
							 LocationConf const& location);

void HTTPResponseBuilder::delete_handler(HTTPRequest const& req)
{
	std::string root_path = detect_root_path(req.path, *location_);
	if (is_directory(root_path)) throw HTTPError(SC_FORBIDDEN);
	if (is_file(root_path))
	{
		build_delete_file(res_, root_path);
		step_ = BI_COMPLETE;
		return;
	}
	throw HTTPError(SC_NOT_FOUND);
}
