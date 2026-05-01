#include "HttpRequest.hpp"

#include <gtest/gtest.h>

#include <iterator>
#include <vector>

namespace
{
}

TEST(HttpRequestTest, BASIC)
{
	std::string method = "GET";
	std::string path = "/dummy-content.html";
	std::string httpVersion = "HTTP/1.0";
	std::string header = "key: value";
	std::string body = "body";
	std::string space = " ";
	std::string crlf = "\r\n";
	std::vector<std::string> reqStrVec;

	// TODO: maybe map is better
	reqStrVec.push_back(method);
	reqStrVec.push_back(space);
	reqStrVec.push_back(path);
	reqStrVec.push_back(space);
	reqStrVec.push_back(httpVersion);
	reqStrVec.push_back(crlf);
	reqStrVec.push_back(header);
	reqStrVec.push_back(crlf);
	reqStrVec.push_back(crlf);
	reqStrVec.push_back(body);
	HttpRequest req;
	for (std::vector<std::string>::iterator it = reqStrVec.begin();
		 it != reqStrVec.end(); it++)
	{
		// TODO: feed broken one for each
		// TODO: compare feed result using EXPECT_EQ
		req.feed((*it).c_str(), (*it).size());
	}
	EXPECT_EQ(req.method(), Method::GET);
	EXPECT_EQ(req.path(), path);
	EXPECT_EQ(req.httpVersion(), httpVersion);
	EXPECT_EQ(req.header("key"), "value");
	EXPECT_EQ(req.body(), body);
}
