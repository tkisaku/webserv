#include <unistd.h>

#include <stdexcept>
#include <string>

#include "Config.hpp"
#include "HTTPError.hpp"
#include "HTTPRequest.hpp"
#include "ResponseBuilder.hpp"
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
	StrMap::const_iterator it = headers.find("Content-Disposition");
	if (it == headers.end()) return "";
	return extract_file_name(it->second);
}

std::string prepare_copy_dst_file_path(const std::string& actual_path,
									   const StrMap& headers)
{
	std::string file_name = get_file_name(headers);
	if (!file_name.empty()) return join_path(actual_path, file_name);
	return webserv_mkstemp(
		join_path(actual_path, "XXXXX"));  // TODO: error handling
}

void upload(HTTPRequest const& req, const LocationConf& location)
{
	std::string actual_path = detect_upload_path(location, req);
	// if (!is_directory(actual_path)) throw something;
	std::string copy_dst_file_path =
		prepare_copy_dst_file_path(actual_path, req.headers);

	copy_file_with_overwrite(copy_dst_file_path,
							 req.body.file_path());	 // TODO: Error handling
}

void build_upload_file(HTTPRequest const& req, HTTPResponse& res,
					   LocationConf const& location)
{
	upload(req, location);
	res.status_code = SC_CREATED;
}

std::string detect_upload_path(std::string const& path,
							   LocationConf const& location)
{
	if (!location.upload_store().empty())
		return join_path(location.upload_store(), path);
	return "";
}

bool is_upload() { return }
}  // namespace

std::string detect_root_path(std::string const& path,
							 LocationConf const& location);

void ResponseBuilder::post_handler(HTTPRequest const& req)
{
	detect_root_path(file_path_, *location_);
	// cgiチェック
	detect_upload_path(file_path_, *location_);
	if (is_upload())
	{
		build_upload_file(req, res_, *location_);
		step_ = BI_COMPLETE;
		return;
	}
	throw HTTPError(SC_INTERNAL_SERVER_ERROR);
}
