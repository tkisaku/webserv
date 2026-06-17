#include "HTTPError.hpp"
#include "HTTPResponseBuilder.hpp"
#include "HTTPStatusCode.hpp"
#include "Logger.hpp"
#include "ServerExcept.hpp"
#include "utils.hpp"

namespace
{
void handle_timeout_error(HTTPResponse& res, const TimeoutError& e)
{
	if (dynamic_cast<const ClientTimeoutError*>(&e))
		res.status_code = SC_REQUEST_TIMEOUT;
	else if (dynamic_cast<const ServerTimeoutError*>(&e))
		res.status_code = SC_GATEWAY_TIMEOUT;
	else
		throw std::logic_error("unknown timeout error");
	return;
}

void build_http_error(HTTPResponse& res, const std::map<int, std::string>& error_pages, const std::string&	host_name)
{
	static const std::string default_webserv_err_msg =
	    " : HTTPprotcol something went wrong \r\n" + host_name + "\r\n";
	res.headers.push_back("Connection: close");
	std::map<int, std::string>::const_iterator it = error_pages.find(res.status_code);

	try
	{
		if (it == error_pages.end())
			res.body.append(num_to_str(res.status_code) + getStatusMessage(res.status_code) + default_webserv_err_msg);
		else
			res.body.copy_from(it->second);
	}
	catch (const std::runtime_error& e)
	{
		Logger::error() << e.what();
		try
		{
			res.body.append(num_to_str(res.status_code) + getStatusMessage(res.status_code) + default_webserv_err_msg);
		}
		catch (...)
		{
			throw ConnectionError("Cannot modify tmp file for making response message");
		}
	}
	res.headers.push_back("Content-Length: " + num_to_str<std::size_t>(res.body.size()));
	return;
}
}  // namespace

void HTTPResponseBuilder::build_error(const ProtcolError& e)
{
	if (dynamic_cast<const TimeoutError*>(&e))
		handle_timeout_error(res_, dynamic_cast<const TimeoutError&>(e));
	else if (dynamic_cast<const HTTPError*>(&e))
		res_.status_code = dynamic_cast<const HTTPError&>(e).status_code();
	else
		throw std::logic_error("unknown Protcol Error throwed");
	build_http_error(res_, server_config_.error_pages(), server_config_.server_name());
}
