#include "HTTPStatusCode.hpp"

struct HTTPStatusCodeSet
{
	HTTPStatusCode code;
	const char*    message;
};

static const HTTPStatusCodeSet STATUS_TABLE[] = {
    // 1xx Informational
    // {SC_CONTINUE,            "Continue"},
    // {SC_SWITCHING_PROTOCOLS, "Switching Protocols"},

    // 2xx Successful
    {SC_OK, "OK"},
    {SC_CREATED, "Created"},
    // {SC_ACCEPTED,            "Accepted"},
    // {SC_NON_AUTHORITATIVE,   "Non-Authoritative Information"},
    {SC_NO_CONTENT, "No Content"},
    // {SC_RESET_CONTENT,       "Reset Content"},
    // {SC_PARTIAL_CONTENT,     "Partial Content"},

    // 3xx Redirection
    // {SC_MULTIPLE_CHOICES,    "Multiple Choices"},
    {SC_MOVED_PERMANENTLY, "Moved Permanently"},
    // {SC_FOUND,               "Found"},
    // {SC_SEE_OTHER,           "See Other"},
    // {SC_NOT_MODIFIED,        "Not Modified"},
    // {SC_USE_PROXY,           "Use Proxy"},
    // {SC_TEMPORARY_REDIRECT,  "Temporary Redirect"},
    // {SC_PERMANENT_REDIRECT,  "Permanent Redirect"},

    // 4xx Client Error
    {SC_BAD_REQUEST, "Bad Request"},
    // {SC_UNAUTHORIZED,        "Unauthorized"},
    // {SC_PAYMENT_REQUIRED,    "Payment Required"},
    {SC_FORBIDDEN, "Forbidden"},
    {SC_NOT_FOUND, "Not Found"},
    {SC_METHOD_NOT_ALLOWED, "Method Not Allowed"},
    // {SC_NOT_ACCEPTABLE,      "Not Acceptable"},
    // {SC_PROXY_AUTH_REQUIRED, "Proxy Authentication Required"},
    {SC_REQUEST_TIMEOUT, "Request Timeout"},
    {SC_CONFLICT, "Conflict"},
    // {SC_GONE,                "Gone"},
    // {SC_LENGTH_REQUIRED,     "Length Required"},
    // {SC_PRECOND_FAILED,      "Precondition Failed"},
    {SC_CONTENT_TOO_LARGE, "Content Too Large"},
    {SC_URI_TOO_LONG, "URI Too Long"},
    // {SC_UNSUPPORTED_MEDIA,   "Unsupported Media Type"},
    // {SC_RANGE_NOT_SATIS,     "Range Not Satisfiable"},
    // {SC_EXPECTATION_FAILED,  "Expectation Failed"},
    // {SC_UNPROCESSABLE,       "Unprocessable Content"},
    // {SC_UPGRADE_REQUIRED,    "Upgrade Required"},
    {SC_REQUEST_HEADER_FIELDS_TOO_LARGE, "Request header fields too large"},

    // 5xx Server Error
    {SC_INTERNAL_SERVER_ERROR, "Internal Server Error"},
    {SC_NOT_IMPLEMENTED, "Not Implemented"},
    {SC_BAD_GATEWAY, "Bad Gateway"},
    {SC_SERVICE_UNAVAILABLE, "Service Unavailable"},
    {SC_GATEWAY_TIMEOUT, "Gateway Timeout"},
    // {SC_HTTP_VER_NOT_SUPP,     "HTTP Version Not Supported"},
};

static const int TABLE_SIZE = sizeof(STATUS_TABLE) / sizeof(STATUS_TABLE[0]);

const char* get_status_message(HTTPStatusCode code)
{
	for (int i = 0; i < TABLE_SIZE; ++i)
	{
		if (STATUS_TABLE[i].code == code) return STATUS_TABLE[i].message;
	}
	return "Unknown";
}

int get_status_code(HTTPStatusCode code) { return static_cast<int>(code); }
