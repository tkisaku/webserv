#ifndef HTTP_REQUEST
#define HTTP_REQUEST
#include <map>
#include <string>

enum Method { M_UNKNOWN, M_GET, M_POST, M_DELETE };

class HttpRequest {
public:
  HttpRequest();
  ~HttpRequest();
  HttpRequest(const HttpRequest &copy);
  HttpRequest &operator=(const HttpRequest &copy);

  const Method getMethod() const { return method_; };
  const std::string &getPath() const { return path_; };
  const std::string &getQueryStr() const { return queryStr_; };
  const std::string &getHttpVersion() { return httpVersion_; };
  const std::map<std::string, std::string> &getHeaders() const;
  const std::string &getHeader(const std::string &name) const;
  const std::string &geBody() const { return body_; };
  const int getErrorCode() const { return errorCode_; };

  enum PhaseState {
    PS_METHOD,
    PS_SPACEPS_BEFORE_REQ_TARGET,
    PS_REQUEST_TARGET,
    PS_HTTP_VERSION,
    PS_REQUEST_LINE_CRLF,
    PS_FIELD_LINE_START, // phase that judge no field line or not
    PS_FIELD_LINE_NAME,
    PS_FIELD_LINE_COLON,
    PS_FIELD_LINE_VALUE,
    PS_FIELD_LINE_CRLF, // back to PS_FIELD_LINE_START
    PS_FIELD_LINE_EXTRA_CRLF,
    PS_BODY_START, // phase that judge no body or not
    PS_BODY,       // count until Content-Length to determine body is fed
                   // sufficiently.
    PS_COMPLETE,
    PS_ERROR
  };
  PhaseState feed(const char *buf, size_t len);

private:
  // -- Parse result -------------------------------------
  Method method_;
  std::string path_; // Normilized path which starts from `/`
  std::string queryStr_;
  std::string httpVersion_; // Only HTTP/1.0 is allowed here

  std::map<std::string, std::string> headers_;

  std::string body_;

  int errorCode_;

  // -- Parse process ------------------------------------
  PhaseState phase_;
  std::string tmpToken_; // temporary buffer before determination
  std::string tmpName_;  // tmp buf for header. ex) Host:
};

#endif
