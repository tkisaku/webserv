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
bool is_directory(const std::string& path)
{
	struct stat st;

	if (stat(path.c_str(), &st) == 0)
	{
		if (S_ISDIR(st.st_mode)) return (true);
		return (false);
	}
	if (errno == ENOENT || errno == ENOTDIR) throw(HTTPError(SC_NOT_FOUND));
	if (errno == EACCES) throw(HTTPError(SC_FORBIDDEN));
	if (errno == ENAMETOOLONG) throw(HTTPError(SC_URI_TOO_LONG));
	Logger::error() << "stat() failed";
	if (errno == ENOENT) throw(HTTPError(SC_NOT_FOUND));
	throw(HTTPError(SC_INTERNAL_SERVER_ERROR));
}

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

void upload(std::string const& dir_path, std::string const& req_body_path,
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
	upload(dir_path, req_body_path, req_headers);
	res.status_code = SC_CREATED;
}

std::string detect_upload_path(std::string const& path,
							   LocationConf const& location)
{
	if (!location.upload_store().empty())
		return join_path(location.upload_store(), path);
	return "";
}
}  // namespace

std::string detect_root_path(std::string const& path,
							 LocationConf const& location)
{
	(void)path;
	(void)location;
	return "";
}

void ResponseBuilder::post_handler(HTTPRequest const& req)
{
	// detect_root_path(file_path_, *location_);
	// cgiチェック
	file_path_ = detect_upload_path(req.path, *location_);
	if (file_path_.empty()) throw HTTPError(SC_BAD_REQUEST);
	if (is_directory(file_path_))
	{
		build_upload_file(res_, file_path_, req.body.file_path(), req.headers);
		step_ = BI_COMPLETE;
		return;
	}
	throw HTTPError(SC_INTERNAL_SERVER_ERROR);
}
