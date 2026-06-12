#include <sys/stat.h>

#include <cerrno>
#include <cstring>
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
	Logger::error() << "HTTPResponseBuilder::delete_handler: " << file_path
					<< " couldn't be removed";
	throw std::runtime_error(strerror(errno));
}

void build_delete_file(HTTPResponse& res, std::string const& file_path)
{
	try
	{
		delete_file(file_path);
	}
	catch (...)
	{
		throw HTTPError(SC_INTERNAL_SERVER_ERROR);
	}
	res.status_code = SC_NO_CONTENT;
	res.headers.push_back("Connection: close");
}
}  // namespace

std::string detect_root_path(std::string const& path,
							 LocationConf const& location);

void HTTPResponseBuilder::delete_handler(HTTPRequest const& req)
{
	std::string root_path = detect_root_path(req.path, *location_);
	if (expect_directory(root_path)) throw HTTPError(SC_FORBIDDEN);
	if (expect_file(root_path))
	{
		build_delete_file(res_, root_path);
		step_ = BI_COMPLETE;
		return;
	}
	throw HTTPError(SC_NOT_FOUND);
}
