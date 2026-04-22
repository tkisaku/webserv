#include "HttpRequest.hpp"

int main(void)
{
  std::string reqBuf;
  HttpRequest req;
  HttpRequest::ParseResult result;

  reqBuf = "request line";
  result = req.feed(reqBuf.c_str(), reqBuf.size());

  reqBuf = "headers";
  result = req.feed(reqBuf.c_str(), reqBuf.size());

  reqBuf = "body";
  result = req.feed(reqBuf.c_str(), reqBuf.size());

  if(result == HttpRequest::PR_COMPLETE);

}
