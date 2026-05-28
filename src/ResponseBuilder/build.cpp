#include "Config.hpp"
#include "HTTPError.hpp"
#include "HTTPStatusCode.hpp"
#include "Logger.hpp"
#include "ResponseBuilder.hpp"
#include "utils.hpp"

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
	try
	{
		const std::string& root = location.root();
		if (!root.empty() && (root.at(root.size() - 1) != '/'))
			return replace_prefix(req_path, location.path(),
								  location.root() + "/");
		return replace_prefix(req_path, location.path(), location.root());
	}
	catch (const std::exception& e)
	{
		Logger::error() << e.what();
		throw HTTPError(SC_INTERNAL_SERVER_ERROR);
	}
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
	Logger::debug() << "Request Path: " << req.path
					<< ", Location Path: " << location_->path()
					<< ", Location Root: " << location_->root()
					<< ", Server path: " << file_path_;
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
			res.body.write(ss.to_str());
		}
		catch (const std::runtime_error& e)
		{
			Logger::error() << e.what();
			throw HTTPError(SC_INTERNAL_SERVER_ERROR);
		}
		return ;
	}

	template<typename T>
	std::string num_to_str(T);

	namespace
	{
		std::size_t	get_file_size(const std::string& file_path)
		{
			std::size_t	file_size;
			struct stat st;
			if (stat(file_path.c_str(), &st) == 0)
				return (st.st_size);
			else
			{
				Logger::error() << "stat() failed";
				throw HTTPError(SC_INTERNAL_SERVER_ERROR);
			}
		}

		std::string	detect_content_type(const std::string& file_path)
		{
			struct MIMEType
			{
				std::string extention; std::string type_name;
			};
			static const std::vector<MIMEType>	mime_table = {
				{ "html", "text/html" },
				//{ "htm", "text/html" },
				{ "css", "text/css"},
				{ "js", "application/javascript"}
				//{ "json", "application/json"},
				//{ "png", "image/png"},
				//{ "jpg", "image/jpeg"},
				//{ "jpeg", "image/jpeg"},
				//{ "gif", "image/gif"},
				//{ "txt", "text/plain"},
				//{ "csv", "text/csv"},
				//{ "pdf", "application/pdf"},
				//{ "doc", "application/msword"},
				//{ "xml", "text/xml" },
				//{ "mp4", "application/mp4" },
			};
			std::size_t	dot_pos = file_path.rfind('.');
			if (dot_pos == std::string::npos || dot_pos == file_path.length() - 1)
				return ("");
			std::string::size_type slash_pos = file_path.rfind('/');
			if (slash_pos != std::string::npos && dot_pos < slash_pos)
				return ("");
			std::string	extention = file_path.substr(dot_pos + 1);
			for (std::vector<MIMEType>::const_iterator it = mime_table.begin(); it != mime_table.end(); ++it)
				if (it->extention == extention)
					return (it->type_name);
			return ("");
		}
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
		res.headers.push_back("Content-Type: " + detect_content_type(file_path));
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
	if (is_directory(file_path_))
	{
		if (is_auto_index(*location_))
			return build_auto_index(res_, file_path_);
		file_path_ = detect_index_file_path(file_path_, *location_);
	}
	// if (is_cgi()) return build_get_cgi();
	build_get_static_file(res_, file_path_);
}

void ResponseBuilder::post_handler(
	HTTPRequest const& req)	 //ディレクトリ、ファイル(CGI)
{
	(void)req;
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

