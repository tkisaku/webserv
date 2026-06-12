#include "Config.hpp"
#include "HTTPError.hpp"
#include "HTTPResponseBuilder.hpp"
#include "HTTPStatusCode.hpp"
#include "utils.hpp"

namespace
{

bool is_redirect(const LocationConf& location)
{
	return (location.redirect().is_set());
}

bool is_method_allowed(std::set<std::string> const& allowed_methods,
					   std::string const& method)
{
	return allowed_methods.count(method);
}

void build_redirect(HTTPResponse& res, const LocationConf& location)
{
	res.status_code = location.redirect().code();
	res.headers.push_back("Location: " + location.redirect().url());
	res.headers.push_back("Connection:close");
}
}  // namespace

void HTTPResponseBuilder::build(HTTPRequest const& req)
{
	location_ = detect_location(server_config_, req.path);
	if (!location_)
		throw HTTPError(SC_NOT_FOUND);
	// TODO: check whether location_ is NULL or not
	if (is_redirect(*location_))
	{
		build_redirect(res_, *location_);
		step_ = BI_COMPLETE;
		return;
	}

	if (!is_method_allowed(location_->methods(), req.method))
		throw HTTPError(SC_METHOD_NOT_ALLOWED);

	if (req.method == "GET") return get_handler(req);
	if (req.method == "POST") return post_handler(req);
	if (req.method == "DELETE") return delete_handler(req);

	throw HTTPError(SC_NOT_IMPLEMENTED);
}
