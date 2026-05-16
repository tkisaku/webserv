#ifndef HTTP_STATUS_HPP
#define HTTP_STATUS_HPP

// RFC 9110 - HTTP Semantics (June 2022)
// https://www.rfc-editor.org/rfc/rfc9110.html#name-status-codes

enum HTTPStatusCode
{
	// 1xx Informational
	// SC_CONTINUE            = 100,
	// SC_SWITCHING_PROTOCOLS = 101,

	// 2xx Successful
	SC_OK = 200,
	// SC_CREATED             = 201,
	// SC_ACCEPTED            = 202,
	// SC_NON_AUTHORITATIVE   = 203,
	// SC_NO_CONTENT          = 204,
	// SC_RESET_CONTENT       = 205,
	// SC_PARTIAL_CONTENT     = 206,

	// 3xx Redirection
	// SC_MULTIPLE_CHOICES    = 300,
	// SC_MOVED_PERMANENTLY   = 301,
	// SC_FOUND               = 302,
	// SC_SEE_OTHER           = 303,
	// SC_NOT_MODIFIED        = 304,
	// SC_USE_PROXY           = 305,
	// SC_TEMPORARY_REDIRECT  = 307,
	// SC_PERMANENT_REDIRECT  = 308,

	// 4xx Client Error
	SC_BAD_REQUEST         = 400,
	// SC_UNAUTHORIZED        = 401,
	// SC_PAYMENT_REQUIRED    = 402,
	// SC_FORBIDDEN           = 403,
	SC_NOT_FOUND = 404,
	// SC_METHOD_NOT_ALLOWED  = 405,
	// SC_NOT_ACCEPTABLE      = 406,
	// SC_PROXY_AUTH_REQUIRED = 407,
	// SC_REQUEST_TIMEOUT     = 408,
	// SC_CONFLICT            = 409,
	// SC_GONE                = 410,
	// SC_LENGTH_REQUIRED     = 411,
	// SC_PRECOND_FAILED      = 412,
	SC_CONTENT_TOO_LARGE   = 413,
	SC_URI_TOO_LONG = 414,
	// SC_UNSUPPORTED_MEDIA   = 415,
	// SC_RANGE_NOT_SATIS     = 416,
	// SC_EXPECTATION_FAILED  = 417,
	// SC_UNPROCESSABLE       = 422,
	// SC_UPGRADE_REQUIRED    = 426,
	SC_REQUEST_HEADER_FIELDS_TOO_LARGE = 431,

	// 5xx Server Error
	SC_INTERNAL_SERVER_ERROR = 500
	// SC_NOT_IMPLEMENTED       = 501,
	// SC_BAD_GATEWAY           = 502,
	// SC_SERVICE_UNAVAILABLE   = 503,
	// SC_GATEWAY_TIMEOUT       = 504,
	// SC_HTTP_VER_NOT_SUPP     = 505,
};

const char* getStatusMessage(HTTPStatusCode code);
int getStatusCode(HTTPStatusCode code);

#endif
