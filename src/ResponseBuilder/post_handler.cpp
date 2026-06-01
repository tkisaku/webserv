#include <unistd.h>

#include <stdexcept>
#include <string>

#include "Config.hpp"
#include "HTTPError.hpp"
#include "HTTPRequest.hpp"
#include "HTTPStatusCode.hpp"
#include "ResponseBuilder.hpp"
#include "sys/stat.h"
#include "utils.hpp"

namespace
{
std::string extract_file_name(const std::string& str)
{
	const std::string key = "filename=\"";

	std::string::size_type begin = str.find(key);
	if (begin == std::string::npos) return "";

	begin += key.size();

	std::string::size_type end = str.find('"', begin);
	if (end == std::string::npos) return "";

	return str.substr(begin, end - begin);
}

std::string get_file_name(const StrMap& headers)
{
	StrMap::const_iterator it = headers.find(toLower("Content-Disposition"));
	if (it == headers.end()) return "";
	return extract_file_name(it->second);
}

std::string prepare_copy_dst_file_path(const std::string& dir_path,
									   const StrMap& headers)
{
	std::string file_name = get_file_name(headers);
	if (!file_name.empty()) return join_path(dir_path, file_name);

	std::string copy_dst_file;
	copy_dst_file = webserv_mkstemp(join_path(dir_path, "XXXXX"));
	if (copy_dst_file.empty())
	{
		std::string msg =
			"HTTPResponseBuilder::post_handler couldn't make tmp file";
		Logger::error() << msg;
		throw std::runtime_error(msg);
	}
	return copy_dst_file;
}

void upload_file(std::string const& dir_path, std::string const& req_body_path,
			StrMap const& req_headers)
{
	std::string copy_dst_file_path =
		prepare_copy_dst_file_path(dir_path, req_headers);

	copy_file_with_overwrite(copy_dst_file_path, req_body_path);
}

void build_upload_file(HTTPResponse& res, std::string const& dir_path,
					   std::string const& req_body_path,
					   StrMap const& req_headers)
{
	upload_file(dir_path, req_body_path, req_headers);
	res.status_code = SC_CREATED;
}
}  // namespace

std::string detect_root_path(std::string const& path,
							 LocationConf const& location);
std::string detect_upload_path(std::string const& path,
							   LocationConf const& location);
bool is_cgi_file(std::string const& file_path, LocationConf const& location);

void ResponseBuilder::post_handler(HTTPRequest const& req)
{
	std::string root_path = detect_root_path(path_, *location_);
	if (is_file(root_path) && is_cgi_file(root_path, *location_))
	{
		Logger::debug() << "path is cgi";
		step_ = BI_REQUEST_CGI;
		return;
	}
	std::string upload_path = detect_upload_path(path_, *location_);
	if (upload_path.empty()) throw HTTPError(SC_BAD_REQUEST);
	if (is_directory(upload_path))
	{
		build_upload_file(res_, upload_path, req.body.file_path(), req.headers);
		step_ = BI_COMPLETE;
		return;
	}
	throw HTTPError(SC_NOT_FOUND);
}
