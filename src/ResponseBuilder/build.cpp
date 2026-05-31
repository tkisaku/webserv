#include "Config.hpp"
#include "HTTPError.hpp"
#include "HTTPStatusCode.hpp"
#include "Logger.hpp"
#include "MIMEType.hpp"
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

bool is_redirect(const LocationConf& location)
{
	return (location.redirect().is_set());
}

bool is_method_allowed(std::set<std::string> const& allowed_methods, std::string const& method) {
    return allowed_methods.count(method);
}

}  // namespace

void ResponseBuilder::build(HTTPRequest const& req, Config const& conf,
							int port)
{
	location_ = detect_loation(conf, port, req.path);
	if (is_redirect(*location_))
		return ResponseBuilder::build_redirect(*location_);
	file_path_ = detect_path(*location_, req.path);	 // filePath正規化、root結合はしなくても良いかも
	Logger::debug() << "Request Path: " << req.path
					<< ", Location Path: " << location_->path()
					<< ", Location Root: " << location_->root()
					<< ", Server path: " << file_path_;
	if (!is_method_allowed(location_->methods(), req.method))
		throw HTTPError(SC_METHOD_NOT_ALLOWED);
	if (req.method == "GET") return get_handler();
	if (req.method == "POST") return post_handler(req);
	if (req.method == "DELETE") return delete_handler();
	throw HTTPError(
		SC_INTERNAL_SERVER_ERROR);	// これはコンフィグで弾いて置くべきなので基本ありえない
}


std::string	join_path(std::string, std::string const&); // delete this one later
std::string detect_root_path(std::string const& path, LocationConf const& location)
{
	return join_path(location.root(), path);
}

void ResponseBuilder::post_handler(
	HTTPRequest const& req)	 // ディレクトリ、ファイル(CGI)
{
	(void)req;
}

void ResponseBuilder::build_redirect(const LocationConf& location)
{
	res_.status_code = location.redirect().code();
	res_.headers.push_back("Location: " + location.redirect().url());
	step_ = BI_COMPLETE;
}
