#ifndef HTTP_REQUEST
#define HTTP_REQUEST
#include <map>
#include <string>

class HttpRequest {
public:
  HttpRequest();
  ~HttpRequest();
  HttpRequest(const HttpRequest &copy);
  HttpRequest &operator=(const HttpRequest &copy);

  // parse result
  enum Method { M_UNKNOWN, M_GET, M_POST, M_DELETE };
  Method method;
  std::string uri;
  std::string query;
  int http_major;
  int http_minor;
  std::map<std::string, std::string> headers;
  std::string body;

  // status changes every time buffer is fed
  // feed is streaming parser func
  enum ParseResult { PR_INCOMPLETE, PR_COMPLETE, PR_ERROR };
  // http code when it's error
  int error_code;
  ParseResult feed(const char *buf, size_t len);

private:
  // INFO: uncomment if you want more performance
  enum ParsePhase {
    S_METHOD,
    S_SPACES_BEFORE_URI,
    S_REQUEST_TARGET,
    // S_URI,
    // S_QUERY,
    S_HTTP_VERSION,
    // S_HTTP_H,
    // S_HTTP_HT,
    // S_HTTP_HTT,
    // S_HTTP_HTTP,
    // S_HTTP_SLASH,
    // S_MAJOR_DIGIT,
    // S_DOT,
    // S_MINOR_DIGIT,
    S_REQUEST_LINE_CRLF,
    S_FIELD_LINE_START, // phase that judge no field line or not
    S_FIELD_LINE_NAME,
    S_FIELD_LINE_COLON,
    S_FIELD_LINE_VALUE,
    S_FIELD_LINE_CRLF, // back to S_FIELD_LINE_START
    S_FIELD_LINE_EXTRA_CRLF,
    S_BODY_START, // phase that judge no body or not
    S_BODY, // count until Content-Length to determine body is fed sufficiently
    S_DONE,
  };
  ParsePhase phase_;
  std::string tmp_token_; // temporary buffer before determination
  std::string tmp_name_;  // tmp buf for header. ex) Host:
};

#endif
