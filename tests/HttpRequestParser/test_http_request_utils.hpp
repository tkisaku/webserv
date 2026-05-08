#ifndef __TEST_HTTP_REQUEST_UTILS_HPP__
#define __TEST_HTTP_REQUEST_UTILS_HPP__

#include <gtest/gtest.h>

#include <ostream>
#include <vector>

#include "HttpRequestParser.hpp"

struct AssertSet
{
	std::string reqStr;
	HttpRequestParser::PhaseState nextPhase;
};

std::string escapeStr(const std::string& s);
void assertFeedingSet(HttpRequestParser& req_p, const AssertSet& set);
void assertFeedingSets(HttpRequestParser& req_p, std::vector<AssertSet> steps);

inline void advanceTo(HttpRequestParser& p,
					  HttpRequestParser::PhaseState target)
{
	static const std::string sp = " ", method = "GET" + sp,
							 reqTarget = "/" + sp, ver = "HTTP/1.0" + sp,
							 fieldLineStart = "F", fieldLineName = "ire:",
							 fieldLineValue = " water\r\n", bodyStart = "b",
							 body = "ody";

	while (p.getPhase() != target)
	{
		switch (p.getPhase())
		{
			case HttpRequestParser::PS_METHOD_AND_SP:
				p.feed(method.c_str());
				break;
			case HttpRequestParser::PS_REQUEST_TARGET_AND_SP:
				p.feed(reqTarget.c_str());
				break;
			case HttpRequestParser::PS_HTTP_VERSION_AND_CRLF:
				p.feed(ver.c_str());
				break;
			case HttpRequestParser::PS_FIELD_LINE_START:
				p.feed(fieldLineStart.c_str());
				break;
			case HttpRequestParser::PS_FIELD_LINE_NAME_AND_COLON:
				p.feed(fieldLineName.c_str());
				break;
			case HttpRequestParser::PS_FIELD_LINE_VALUE_AND_CRLF:
				p.feed(fieldLineValue.c_str());
				break;
			case HttpRequestParser::PS_BODY_START:
				p.feed(bodyStart.c_str());
				break;
			case HttpRequestParser::PS_BODY:
				p.feed(body.c_str());
				break;
			default:
				return;
		}
	}
}

inline void advanceToBody(HttpRequestParser& p, size_t contentLength)
{
	p.feed("GET / HTTP/1.0\r\n");

	std::ostringstream oss;
	oss << "Content-Length: " << contentLength << "\r\n\r\n";
	p.feed(oss.str().c_str());
}

#endif
