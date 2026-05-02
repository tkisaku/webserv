#include "HttpRequest.hpp"

#include <cstring>

#include "HttpMethod.hpp"

// -- Orthodox Canonical Form --------------------------------------------------

HttpRequest::HttpRequest()
	: method_(UNKNOWN),
	  path_(""),
	  queryStr_(""),
	  httpVersion_(""),
	  body_(""),
	  errorCode_(0),
	  phase_(PS_METHOD),
	  tmpToken_(""),
	  tmpName_("")
{
}

HttpRequest::~HttpRequest() {}

HttpRequest::HttpRequest(const HttpRequest &copy)
	: method_(copy.method_),
	  path_(copy.path_),
	  queryStr_(copy.queryStr_),
	  httpVersion_(copy.httpVersion_),
	  headers_(copy.headers_),
	  body_(copy.body_),
	  errorCode_(copy.errorCode_),
	  phase_(copy.phase_),
	  tmpToken_(copy.tmpToken_),
	  tmpName_(copy.tmpName_)
{
}

HttpRequest &HttpRequest::operator=(const HttpRequest &copy)
{
	if (this == &copy) return *this;
	method_ = copy.method_;
	path_ = copy.path_;
	queryStr_ = copy.queryStr_;
	httpVersion_ = copy.httpVersion_;
	headers_ = copy.headers_;
	body_ = copy.body_;
	errorCode_ = copy.errorCode_;
	phase_ = copy.phase_;
	tmpToken_ = copy.tmpToken_;
	tmpName_ = copy.tmpName_;
	return *this;
}

// -- Accessors ----------------------------------------------------------------

const std::map<std::string, std::string> &HttpRequest::headers() const
{
	return headers_;
}

const std::string &HttpRequest::header(const std::string &name) const
{
	static const std::string empty;

	std::map<std::string, std::string>::const_iterator it = headers_.find(name);
	if (it == headers_.end()) return empty;
	return it->second;
}

// -- Stream operator ----------------------------------------------------------

std::ostream &operator<<(std::ostream &os, const HttpRequest &req)
{
	os << get_method_str(req.method()) << " " << req.path();
	if (!req.queryStr().empty()) os << "?" << req.queryStr();
	os << " " << req.httpVersion() << "\r\n";

	const std::map<std::string, std::string> &hdrs = req.headers();
	for (std::map<std::string, std::string>::const_iterator it = hdrs.begin();
		 it != hdrs.end(); ++it)
		os << it->first << ": " << it->second << "\r\n";

	os << "\r\n";
	if (!req.body().empty()) os << req.body();

	return os;
}

// -- Parser -------------------------------------------------------------------
namespace
{
bool starts_with(const std::string &str, const std::string &prefix)
{
	return str.size() >= prefix.size() &&
		   str.compare(0, prefix.size(), prefix) == 0;
}

HttpRequest::PhaseState parseMethod(Method &method, std::string &token)
{
	for (size_t i = 0; i < method_table_size; ++i)
	{
		if (starts_with(token, method_table[i].name))
		{
			method = method_table[i].value;
			token.erase(0, std::strlen(method_table[i].name));
			return HttpRequest::PS_SPACEPS_BEFORE_REQ_TARGET;
		}
	}
	if (token.size() == get_max_method_length()) return HttpRequest::PS_ERROR;
	return HttpRequest::PS_METHOD;
}
}  // namespace

HttpRequest::PhaseState HttpRequest::feed(const char *buf)
{
	tmpToken_ += buf;
	switch (phase_)
	{
		case PS_METHOD:
		{
			phase_ = parseMethod(method_, tmpToken_);
			if (phase_ == PS_METHOD) break;
		}
		case PS_SPACEPS_BEFORE_REQ_TARGET:
			break;
		case PS_REQUEST_TARGET:
			break;
		case PS_HTTP_VERSION:
			break;
		case PS_REQUEST_LINE_CRLF:
			break;
		case PS_FIELD_LINE_START:
			break;
		case PS_FIELD_LINE_NAME:
			break;
		case PS_FIELD_LINE_COLON:
			break;
		case PS_FIELD_LINE_VALUE:
			break;
		case PS_FIELD_LINE_CRLF:
			break;
		case PS_FIELD_LINE_EXTRA_CRLF:
			break;
		case PS_BODY_START:
			break;
		case PS_BODY:
			break;
		case PS_COMPLETE:
			break;
		case PS_ERROR:
			break;
	};

	return phase_;
}
