#include <sys/stat.h>
#include <unistd.h>	 // for webserv_mkstemp

#include <cstdio>
#include <fstream>
#include <vector>

#include "Config.hpp"
#include "HTTPError.hpp"
#include "HTTPStatusCode.hpp"
#include "Logger.hpp"
#include "ResponseBuilder.hpp"
#include "utils.hpp"

int ft_mkstemp(char* template_str);

// /upload/already.php にPOST
// → .php → CGIハンドラが処理
// → CGIがstdinでボディを受け取る
// → CGIが何をするかはCGIの責務

namespace
{
std::string get_parent_dir(const std::string& path)
{
	std::string::size_type pos = path.find_last_of("/");

	if (pos == std::string::npos) return "";
	return path.substr(0, pos + 1);
}

void upload(HTTPRequest const& req, const std::string& upload_path)
{
	std::string upload_dst_file_path;
	switch (get_path_type(upload_path))
	{
		case PATH_FILE:
			upload_dst_file_path = upload_path;
			std::remove(upload_dst_file_path.c_str());
			break;
		case PATH_DIR:
			upload_dst_file_path = webserv_mkstemp(upload_path + "/" + "XXXXX");
			if (upload_dst_file_path.empty())
				throw HTTPError(SC_INTERNAL_SERVER_ERROR);
			break;
		case PATH_NOT_FOUND:
		{
			if (upload_path.at(upload_path.size() - 1) == '/')
				throw HTTPError(SC_CONFLICT);
			if (get_path_type(get_parent_dir(upload_path)) != PATH_DIR)
				throw HTTPError(SC_CONFLICT);
			upload_dst_file_path = upload_path;
			break;
		}
	}
	std::rename(req.body.file_path().c_str(), upload_dst_file_path.c_str());
}

}  // namespace

// post file to /upload/cgi.php and cgi is configured for php
// -> no uploading, just pass data to cgi.php
void ResponseBuilder::post_handler(HTTPRequest const& req)
{
	// if (bool is_cgi_req = true) return post_cgi_handler(req);
	if (!location_->upload_store().empty())
	{
		upload(req, upload_path_);
		res_.status_code = SC_CREATED;
		step_ = BI_COMPLETE;
		return;
	}
	throw HTTPError(SC_INTERNAL_SERVER_ERROR);
}
