#include "HTTPResponse.hpp"
#include "HTTPResponseBuilder.hpp"
#include "TempFile.hpp"
#include "strMap.hpp"
#include "utils.hpp"

namespace
{
void parse_cgi_output(TempFile const& cgi_output, HTTPResponse* res, StrMap& cgi_headers, std::vector<std::string>& cgi_cookie_headers)
{
	std::ifstream fs(cgi_output.file_path().c_str());
	if (!fs) throw HTTPError(SC_BAD_GATEWAY);
	std::string              line;
	StrMap                   tmp_headers;
	std::vector<std::string> tmp_cookie_headers;
	size_t                   cgi_content_length = 0;
	Logger::debug() << "CGI Body";
	Logger::Indent indent;
	while (std::getline(fs, line))
	{
		if (!line.empty() && last(line) == '\r') line.erase(line.size() - 1);
		Logger::debug() << line;
		if (line.empty())
		{
			if (!tmp_headers.count("content-type"))
			{
				Logger::error() << "NO content-type in CGI RES";
				throw HTTPError(SC_BAD_GATEWAY);
			}
			cgi_headers        = tmp_headers;
			cgi_cookie_headers = tmp_cookie_headers;
			try
			{
				res->body.append(fs);
			}
			catch (const std::runtime_error& e)
			{
				Logger::error() << "Failed to add body to CGI: " << e.what();
				throw HTTPError(SC_BAD_GATEWAY);
			}
			if (tmp_headers.count("content-length") && res->body.size() != cgi_content_length) throw HTTPError(SC_BAD_GATEWAY);
			return;
		}
		size_t colon = line.find(':');
		if (colon != std::string::npos)
		{
			std::string name = line.substr(0, colon);
			remove_prefix(name, is_ows);
			remove_suffix(name, is_ows);
			name              = to_lower(name);
			std::string value = line.substr(colon + 1);
			remove_prefix(value, is_ows);
			remove_suffix(value, is_ows);
			if (name == "status")
			{
				set_status(res->status_code, value);
				continue;
			}
			if (name == "content-length")
			{
				try
				{
					set_content_length(tmp_headers, cgi_content_length, name, value);
				}
				catch (const HTTPError& e)
				{
					throw HTTPError(SC_BAD_GATEWAY);
				}
				continue;
			}
			if (name == "set-cookie")
			{
				set_set_cookie_header(tmp_cookie_headers, name, value);
				continue;
			}
			set_normal_header(tmp_headers, name, value);
		}
	}
	Logger::error() << "NO LF in CGI RES";
	throw HTTPError(SC_BAD_GATEWAY);
}

void set_cgi_headers(HTTPResponse* res, StrMap& cgi_headers, std::vector<std::string>& cgi_cookie_headers)
{
	if (!cgi_headers.count("content-length")) cgi_headers["content-length"] = num_to_str(res->body.size());
	for (StrMap::iterator it = cgi_headers.begin(); it != cgi_headers.end(); ++it) res->headers.push_back(it->first + ": " + it->second);
	for (std::vector<std::string>::iterator it = cgi_cookie_headers.begin(); it != cgi_cookie_headers.end(); ++it) res->headers.push_back(*it);
	res->headers.push_back("Connection: close");
}
}  // namespace

void CgiProcess::build(HTTPResponse* res)

{
	Logger::debug() << "CGI PARSE START";
	{
		Logger::Indent indent;
		parse_cgi_output(cgi_rd_buf_, res, cgi_headers_, cgi_cookie_headers_);
		Logger::debug() << "CGI PARSE DONE";
		set_cgi_headers(res, cgi_headers_, cgi_cookie_headers_);
	}
	Logger::debug() << "CGI PROCCESS FINISHED";
}
