#include <unistd.h>

#include <string>

#include "Config.hpp"
#include "HTTPError.hpp"
#include "HTTPRequest.hpp"
#include "HTTPResponseBuilder.hpp"
#include "HTTPStatusCode.hpp"
#include "utils.hpp"

namespace
{
std::string extract_file_name(const std::string& str)
{
	const std::string KEY = "filename=\"";

	std::string::size_type begin = str.find(KEY);
	if (begin == std::string::npos) return "";

	begin += KEY.size();

	std::string::size_type end = str.find('"', begin);
	if (end == std::string::npos) return "";

	return str.substr(begin, end - begin);
}

std::string get_file_name(const StrMap& headers)
{
	StrMap::const_iterator it = headers.find(to_lower("Content-Disposition"));
	if (it == headers.end()) return "";
	return extract_file_name(it->second);
}

std::string prepare_copy_dst_file_path(const std::string& dir_path, const StrMap& headers)
{
	std::string file_name = get_file_name(headers);
	if (!file_name.empty()) return join_path(dir_path, file_name);

	return webserv_mkstemp(join_path(dir_path, "XXXXX"));
}

// Below header is going to give builder filename because filename value is
// arrounded by double quote
//  ex) Content-Dispotion: filename="test.txt"
void build_upload_file(HTTPResponse& res, std::string const& dir_path, std::string const& req_body_path, StrMap const& req_headers)
{
	try
	{
		std::string copy_dst_file_path = prepare_copy_dst_file_path(dir_path, req_headers);
		copy_file_with_overwrite(copy_dst_file_path, req_body_path);
	}
	catch (...)
	{
		throw HTTPError(SC_INTERNAL_SERVER_ERROR);
	}
	res.status_code = SC_CREATED;
	res.headers.push_back("Connection: close");
}
}  // namespace

std::string detect_root_path(std::string const& path, LocationConf const& location);
std::string detect_upload_path(std::string const& path, LocationConf const& location);

void HTTPResponseBuilder::post_handler_(HTTPRequest const& req)
{
	std::string root_path = detect_root_path(req.path, *location_);
	if (detect_cgi_(root_path))
	{
		Logger::debug() << "path is cgi";
		step_ = BI_REQUEST_CGI;
		return;
	}

	std::string upload_path = detect_upload_path(req.path, *location_);
	Logger::debug() << "upload_path: " << upload_path;
	if (!upload_path.empty() && expect_directory(upload_path))
	{
		Logger::debug() << "path is upload";
		build_upload_file(res_, upload_path, req.body.file_path(), req.headers);
		step_ = BI_COMPLETE;
		return;
	}

	res_.status_code = SC_OK;
	res_.headers.push_back("Connection: close");
	step_ = BI_COMPLETE;
}
