#include <dirent.h>
#include <sys/stat.h>

#include <cstring>
#include <sstream>

#include "HTTPError.hpp"
#include "HTTPRequest.hpp"
#include "HTTPResponseBuilder.hpp"
#include "Logger.hpp"
#include "MIMEType.hpp"
#include "utils.hpp"

namespace
{
bool is_auto_index(const LocationConf& location)
{
	return (location.index().empty());
}

std::vector<std::string> list_directory_content(const std::string& dir_path)
{
	DIR* dirp = opendir(dir_path.c_str());
	if (!dirp) throw std::runtime_error("opendir() failed");
	std::vector<std::string> path_entries;
	while (1)
	{
		errno = 0;
		struct dirent* dirent = readdir(dirp);
		if (!dirent)
		{
			if (!errno) break;
			throw std::runtime_error("readdir() failed " +
									 std::string(strerror(errno)));
		}
		path_entries.push_back(dirent->d_name);
	}
	if (closedir(dirp) < 0) throw std::runtime_error("closedir() failed");
	return path_entries;
}

void build_get_static_file(HTTPResponse& res, const std::string& file_path)
{
	try
	{
		res.body.copy_from(file_path);
		res.status_code = SC_OK;
		res.headers.push_back("Content-Length: " + num_to_str(res.body.size()));
		res.headers.push_back("Content-Type: " +
							  mime_detect_content_type(file_path));
		res.headers.push_back("Connection: close");
	}
	catch (const std::runtime_error& e)
	{
		Logger::error() << e.what();
		throw HTTPError(SC_INTERNAL_SERVER_ERROR);
	}
}

void build_auto_index(HTTPResponse& res, const std::string& dir_path, const std::string& uri_path)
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
	std::string base_uri = uri_path;
	if (base_uri.empty() || base_uri.at(base_uri.size() - 1) != '/')
		base_uri += "/";
	std::stringstream ss;
	ss << "<html>\n";
	ss << "<head>\n";
	ss << "  <title>Index of " << base_uri << "</title>\n";
	ss << "  <meta charset=\"UTF-8\">\n";
	ss << "</head>\n";
	ss << "<body><h1>Index of " << base_uri << "</h1><hr>\n";
	ss << "<pre><a href=\"../\">../</a>";
	for (std::vector<std::string>::const_iterator it = contents.begin();
		 it != contents.end(); ++it)
		ss << "<a href=\"" << (base_uri + *it) << "\">" << *it << "</a>\n";
	ss << "</pre><hr></body></html>";
	try
	{
		res.body.append(ss.str());
		res.headers.push_back("Connection: close");
		res.headers.push_back("Content-Type: text/html");
		res.headers.push_back("Content-Length: " + num_to_str(res.body.size()));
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
	return join_path(dir_path, location.index());
}
}  // namespace

std::string detect_root_path(std::string const& path,
							 LocationConf const& location);

void HTTPResponseBuilder::get_handler(HTTPRequest const& req)
{
	std::string root_path = detect_root_path(req.path, *location_);
	if (expect_directory(root_path))
	{
		Logger::debug() << "path is derectory";
		if (is_auto_index(*location_))
		{
			Logger::debug() << "enter autoindex";
			build_auto_index(res_, root_path, req.path);
			step_ = BI_COMPLETE;
			return;
		}
		root_path = detect_index_file_path(root_path, *location_);
		Logger::debug() << "index root path: " << root_path;
	}
	if (expect_file(root_path))
	{
		if (detect_cgi_(root_path))
		{
			Logger::debug() << "path is cgi";
			step_ = BI_REQUEST_CGI;
			return;
		}
		Logger::debug() << "path is static";
		build_get_static_file(res_, root_path);
		step_ = BI_COMPLETE;
		return;
	}
	throw HTTPError(SC_NOT_FOUND);
}
