#ifndef HTTP_RESPONSE
#define HTTP_RESPONSE
#include <map>
#include <string>

class HttpResponse {
public:
  HttpResponse();
  ~HttpResponse();
  HttpResponse(const HttpResponse &copy);
  HttpResponse &operator=(const HttpResponse &copy);

  int status_code;
  std::string reason;
  std::map<std::string, std::string> headers;
  std::string body;

  const char *data() const { return serialized_.data() + sent_; }
  size_t remaining() const { return serialized_.size() - sent_; }
  void consume(size_t n) { sent_ += n; }

private:
  std::string serialized_; // serialized buffer
  size_t sent_;            // sent bytes
};

#endif
