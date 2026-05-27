#include <sys/stat.h>
#include <unistd.h>	 // for webserv_mkstemp

#include <cstdio>
#include <fstream>
#include <vector>

#include "Config.hpp"
#include "HTTPError.hpp"
#include "HTTPStatusCode.hpp"
#include "ResponseBuilder.hpp"
#include "utils.hpp"

int ft_mkstemp(char* template_str);

// /upload/already.php にPOST
// → .php → CGIハンドラが処理
// → CGIがstdinでボディを受け取る
// → CGIが何をするかはCGIの責務

namespace
{
enum PathType
{
	PATH_NOT_FOUND,
	PATH_FILE,
	PATH_DIR
};
int ft_mkstemp(char* template_str);

const std::string webserv_mkstemp(const std::string& template_str)
{
	std::vector<char> tmp_file_path(template_str.begin(), template_str.end());
	tmp_file_path.push_back('\0');
	int fd = ft_mkstemp(tmp_file_path.data());
	if (fd >= 0)
	{
		close(fd);
		return std::string(tmp_file_path.data());
	}
	return "";
}

PathType get_path_type(const std::string& path)
{
	struct stat st;
	if (stat(path.c_str(), &st) != 0) return PATH_NOT_FOUND;
	if (S_ISDIR(st.st_mode)) return PATH_DIR;
	if (S_ISREG(st.st_mode)) return PATH_FILE;
	return PATH_NOT_FOUND;	// socket, pipe, device, etc.
}

void post_upload_handler(const std::string& actual_request_path)
{
	std::string upload_dst_file_path;
	switch (get_path_type(actual_request_path))
	{
		case PATH_FILE:
			upload_dst_file_path = actual_request_path;
		case PATH_DIR:
			upload_dst_file_path =
				webserv_mkstemp(actual_request_path + "/" + "XXXXX");
			if (upload_dst_file_path.empty())
				throw HTTPError(SC_INTERNAL_SERVER_ERROR);
			break;
		case PATH_NOT_FOUND:
			throw HTTPError(SC_CONFLICT);
	}
	std::rename("req.body.file_path()", upload_dst_file_path.c_str());
}

}  // namespace

// post file to /upload/cgi.php and cgi is configured for php
// -> no uploading, just pass data to cgi.php
void ResponseBuilder::post_handler(HTTPRequest const& req)
{
	// if (bool is_cgi_req = true) return post_cgi_handler(req);
	if (bool is_upload = true)
	{
		post_upload_handler(file_path_);
		res_.status_code = SC_CREATED;
		return;
	}
	throw HTTPError(SC_INTERNAL_SERVER_ERROR);
}
