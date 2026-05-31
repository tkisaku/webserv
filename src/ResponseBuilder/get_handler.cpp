#include <dirent.h>
#include <sys/stat.h>

#include <cstring>
#include <sstream>

#include "HTTPError.hpp"
#include "HTTPRequest.hpp"
#include "Logger.hpp"
#include "MIMEType.hpp"
#include "ResponseBuilder.hpp"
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

bool is_auto_index(const LocationConf& location)
{
	return (location.index().empty());
}

std::vector<std::string> list_directory_content(const std::string& dir_path)
{
	DIR* dirp = opendir(dir_path.c_str());
	if (!dirp) throw std::runtime_error("opendir() failed");
	std::vector<std::string> contents;
	while (1)
	{
		errno = 0;
		struct dirent* dirent = readdir(dirp);
		if (!dirent)
		{
			if (!errno) return (contents);
			throw std::runtime_error("readdir() failed " +
									 std::string(strerror(errno)));
		}
		contents.push_back(dirent->d_name);
	}
	if (closedir(dirp) < 0) throw std::runtime_error("closedir() failed");
}

std::size_t get_file_size(const std::string& file_path)
{
	struct stat st;
	if (stat(file_path.c_str(), &st) == 0)
		return (st.st_size);
	else
	{
		Logger::error() << "stat() failed";
		throw HTTPError(SC_INTERNAL_SERVER_ERROR);
	}
}

struct MIMEType
{
	std::string extention;
	std::string type_name;
};

void build_get_static_file(HTTPResponse& res, const std::string& file_path)
{
	/* header
		Connection: close
		Content-Length
		Content-Type
	*/
	res.headers.push_back("Connection: close");
	res.status_code = SC_OK;
	res.headers.push_back("Content-Length: " +
						  num_to_str<std::size_t>(get_file_size(file_path)));
	res.headers.push_back("Content-Type: " +
						  mime_detect_content_type(file_path));
	try
	{
		res.body.copy_from(
			file_path);	 // HTTPResponse::bodyはstd::stringファイル名ならこれでOK
	}
	catch (const std::runtime_error& e)
	{
		Logger::error() << e.what();
		throw HTTPError(SC_INTERNAL_SERVER_ERROR);
	}
}

void build_auto_index(HTTPResponse& res, const std::string& dir_path)
{
	std::vector<std::string> contents;
	try
	{
		contents = list_directory_content(dir_path);
	}
	catch (const std::exception& e)
	{
		Logger::error() << e.what();
		throw(HTTPError(SC_INTERNAL_SERVER_ERROR));
	}
	std::stringstream ss;
	ss << "<html>\n";
	ss << "<head><title>Index of " << dir_path << "</title></head>\n";
	ss << "<body><h1>Index of " << dir_path << "</h1><hr>\n";
	ss << "<pre><a href=\"../\">../</a>";
	for (std::vector<std::string>::const_iterator it = contents.begin();
		 it != contents.end(); ++it)
		ss << "<a href=\"" << *it << "\">" << *it << "</a>\n";
	ss << "</pre><hr></body></html>";
	try
	{
		res.body.append(ss.str());
	}
	catch (const std::runtime_error& e)
	{
		Logger::error() << e.what();
		throw HTTPError(SC_INTERNAL_SERVER_ERROR);
	}
	return;
}

std::string detect_index_file_path(const std::string& dir_path,
								   const LocationConf& location)
{
	return (dir_path + location.index());
}

bool is_static_file(std::string const& file_path) {}
bool is_cgi_file(std::string const& file_path, LocationConf const& location) {}
}  // namespace

std::string detect_root_path(std::string const& path,
							 LocationConf const& location);

void ResponseBuilder::get_handler()	 // ディレクトリ、ファイル（静的、CGI）
{
	std::string root_path = detect_root_path(file_path_, *location_);
	if (is_directory(root_path))
	{
		Logger::debug() << "file path is derectory";
		if (is_auto_index(*location_))
		{
			Logger::debug() << "enter autoindex";
			return build_auto_index(res_, root_path);
		}
		root_path = detect_index_file_path(root_path, *location_);
	}
	if (is_static_file(root_path))
	{
		if (is_cgi_file(root_path, *location_))
		{
			Logger::debug() << "file path is cgi";
			step_ = BI_REQUEST_CGI;
			return;
		}
		Logger::debug() << "file path is static";
		return build_get_static_file(res_, root_path);
	}
	throw HTTPError(SC_NOT_FOUND);
}