#include "Config.hpp"
#include "HTTPError.hpp"
#include "HTTPStatusCode.hpp"
#include "Logger.hpp"
#include "ResponseBuilder.hpp"
#include "utils.hpp"
#include "MIMEType.hpp"

namespace
{
// TODO: refactor this later
typedef std::vector<LocationConf> LocVec;
typedef LocVec::const_iterator LocationIt;

const LocationConf* detect_loation(Config const& conf, int port,
								   std::string const& req_path)
{
	const LocationConf* matched_loc = NULL;
	try
	{
		const LocVec& locations = conf.servers().at(port).locations();
		size_t max_matched = 0;
		for (LocationIt it = locations.begin(); it != locations.end(); it++)
		{
			if (start_with(req_path, it->path()) &&
				it->path().size() > max_matched)
			{
				max_matched = it->path().size();
				matched_loc = &(*it);
			}
		}
	}
	catch (const std::exception& e)
	{
		Logger::error() << e.what();
	}
	return matched_loc;
}

std::string detect_path(const LocationConf& location,
						std::string const& req_path)
{
	const std::string& root = location.root();
	if (root.empty()) return "";
	std::string normalized_root = root;
	if (normalized_root.at(normalized_root.size() - 1) == '/')
		normalized_root.erase(normalized_root.size() - 1);
	return normalized_root + req_path;
}
std::string detect_upload_path(const LocationConf& location,
							   std::string const& req_path)
{
	const std::string& upload_store = location.upload_store();
	if (upload_store.empty()) return "";
	std::string normalized_upload_store = upload_store;
	if (normalized_upload_store.at(normalized_upload_store.size() - 1) == '/')
		normalized_upload_store.erase(normalized_upload_store.size() - 1);
	return normalized_upload_store + req_path;
}
  
  bool	is_redirect(const LocationConf& location) { return (location.redirect().is_set()); }
}  // namespace

void ResponseBuilder::build(HTTPRequest const& req, Config const& conf,
							int port)
{
	step_ = BI_COMPLETE;  // TODO: delete this. this is for temporary to test
						  // right now
	location_ = detect_loation(conf, port, req.path);
	if(is_redirect(*location_)) return ResponseBuilder::build_redirect(*location_);
	file_path_ = detect_path(*location_, req.path);	 // filePath正規化
	upload_path_ = detect_upload_path(*location_, req.path);
	Logger::debug() << "Request Path: " << req.path
					<< ", Location Path: " << location_->path()
					<< ", Location Root: " << location_->root()
					<< ", Server path: " << file_path_
					<< ", Upload path: " << upload_path_;
	// filepathがlocationの範囲外に出ていないかチェック
	// if(isoutof_range(file_path, location))
	// throw HTTPError();
	//メゾットが存在するかチェック
	if (req.method == "GET") return get_handler(req);
	if (req.method == "POST") return post_handler(req);
	if (req.method == "DELETE") return delete_handler(req);
	throw HTTPError(
		SC_INTERNAL_SERVER_ERROR);	//これはコンフィグで弾いて置くべきなので基本ありえない
}

#include "HTTPRequest.hpp"
#include "Logger.hpp"
#include "HTTPError.hpp"
#include <sys/stat.h>
#include <dirent.h>
#include <cstring>
#include <fstream>

namespace
{
	std::vector<std::string>	list_directory_content(const std::string& dir_path)
	{
		DIR*	dirp = opendir(dir_path.c_str());
		if (!dirp)
			throw std::runtime_error("opendir() failed");
		std::vector<std::string>	contents;
		while (1)
		{
			errno = 0;
			struct dirent*	dirent = readdir(dirp);
			if (!dirent)
			{
				if (!errno)
					return (contents);
				throw std::runtime_error("readdir() failed " + std::string(strerror(errno)));
			}
			contents.push_back(dirent->d_name);
		}
		if (closedir(dirp) < 0)
			throw std::runtime_error("closedir() failed");
	}

	bool	is_directory(const std::string& path)
	{
		struct stat	st;

		if (stat(path.c_str(), &st) == 0)
		{
			if (S_ISDIR(st.st_mode))
				return (true);
			return (false);
		}
		Logger::error() << "stat() failed";
		if (errno == ENOENT)
			throw (HTTPError(SC_NOT_FOUND));
		throw (HTTPError(SC_INTERNAL_SERVER_ERROR));
	}

	bool	is_auto_index(const LocationConf& location)
	{
		return (location.index().empty());
	}

	std::string	detect_index_file_path(const std::string& dir_path, const LocationConf& location)
	{
		return (dir_path + location.index());
	}

	void	build_auto_index(HTTPResponse& res, const std::string& dir_path)
	{
		std::vector<std::string>	contents;
		try
		{
			contents = list_directory_content(dir_path);
		}
		catch (const std::exception& e)
		{
			Logger::error() << e.what();
			throw (HTTPError(SC_INTERNAL_SERVER_ERROR));
		}
		std::stringstream	ss;
		ss << "<html>\n";
		ss << "<head><title>Index of " << dir_path << "</title></head>\n";
		ss << "<body><h1>Index of " << dir_path << "</h1><hr>\n";
		ss << "<pre><a href=\"../\">../</a>";
		for (std::vector<std::string>::const_iterator it = contents.begin(); it != contents.end(); ++it)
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
		return ;
	}

	namespace
	{
		std::size_t	get_file_size(const std::string& file_path)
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
				std::string extention; std::string type_name;
			};
			
			}

	void	build_get_static_file(HTTPResponse& res, const std::string& file_path)
	{
		/* header
			Connection: close
			Content-Length
			Content-Type
		*/
		res.headers.push_back("Connection: close");
		res.status_code = SC_OK;
		res.headers.push_back("Content-Length: " + num_to_str<std::size_t>(get_file_size(file_path)));
		res.headers.push_back("Content-Type: " + mime_detect_content_type(file_path));
		try
		{
			res.body.copy_from(file_path); // HTTPResponse::bodyはstd::stringファイル名ならこれでOK
		}
		catch (const std::runtime_error& e)
		{
			Logger::error() << e.what();
			throw HTTPError(SC_INTERNAL_SERVER_ERROR);
		}
	}

}

void ResponseBuilder::get_handler(
	HTTPRequest const& req)	 //ディレクトリ、ファイル（静的、CGI）
{
	(void) req; // TODO: delete this if it's useless when this project is finished
	if (is_directory(file_path_))
	{
		Logger::debug() << "file path is derectory";
		if (is_auto_index(*location_))
		{
			Logger::debug() << "enter autoindex";
			return build_auto_index(res_, file_path_);
		}
		file_path_ = detect_index_file_path(file_path_, *location_);
	}
	// if (is_cgi()) return build_get_cgi();
	build_get_static_file(res_, file_path_);
}

void ResponseBuilder::delete_handler(HTTPRequest const& req)  //ファイル
{
	(void)req;
}

void ResponseBuilder::build_redirect(const LocationConf& location)
{
	res_.status_code = location.redirect().code();
	res_.headers.push_back("Location: "+ location.redirect().url());
	step_ = BI_COMPLETE;
}

