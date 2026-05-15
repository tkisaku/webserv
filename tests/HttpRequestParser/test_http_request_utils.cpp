#include "../HttpRequestParser/test_http_request_utils.hpp"

#include <gtest/gtest.h>

#include "HttpRequestParser.hpp"

std::string escapeStr(const std::string& s)
{
	std::string out;
	for (size_t i = 0; i < s.size(); i++)
	{
		if (s[i] == '\r')
			out += "\\r";
		else if (s[i] == '\n')
			out += "\\n";
		else if (s[i] == '\t')
			out += "\\t";
		else
			out += s[i];
	}
	return out;
}

void assertFeedingSet(HttpRequestParser& req_p, const AssertSet& set)
{
	if (set.reqStr.empty()) return;
	HttpRequestParser::PhaseState cur = req_p.feed(set.reqStr.c_str());
	SCOPED_TRACE("string: \"" + escapeStr(set.reqStr) + "\"");
	ASSERT_EQ(cur, set.nextPhase);
}

void assertFeedingSets(HttpRequestParser& req_p, std::vector<AssertSet> steps)
{
	for (const auto& step : steps)
		ASSERT_NO_FATAL_FAILURE(assertFeedingSet(req_p, step));
}

void advanceTo(HttpRequestParser& p, HttpRequestParser::PhaseState target)
{
	static const std::string sp = " ", crlf = "\r\n", method = "GET" + sp,
							 reqTarget = "/" + sp, ver = "HTTP/1.0" + crlf,
							 fieldLineStart = "F", fieldLineName = "ire:",
							 fieldLineValue = " water\r\n", bodyStart = "b",
							 body = "ody";
	HttpRequestParser::PhaseState currentPhase =
		HttpRequestParser::PS_METHOD_AND_SP;
	while (currentPhase != target) switch (currentPhase)
		{
			case HttpRequestParser::PS_METHOD_AND_SP:
				currentPhase = p.feed(method.c_str());
				break;
			case HttpRequestParser::PS_REQUEST_TARGET_AND_SP:
				currentPhase = p.feed(reqTarget.c_str());
				break;
			case HttpRequestParser::PS_HTTP_VERSION_AND_CRLF:
				currentPhase = p.feed(ver.c_str());
				break;
			case HttpRequestParser::PS_FIELD_LINE_START:
				if (target >= HttpRequestParser::PS_BODY_START)
					currentPhase = p.feed("\r\n");
				else
					currentPhase = p.feed(fieldLineStart.c_str());
				break;
			case HttpRequestParser::PS_FIELD_LINE_NAME_AND_COLON:
				currentPhase = p.feed(fieldLineName.c_str());
				break;
			case HttpRequestParser::PS_FIELD_LINE_VALUE_AND_CRLF:
				currentPhase = p.feed(fieldLineValue.c_str());
				break;
			case HttpRequestParser::PS_BODY_START:
				break;
			case HttpRequestParser::PS_BODY:
				currentPhase = p.feed(body.c_str());
				break;
			default:
				return;
		}
}

void advanceToBody(HttpRequestParser& p, size_t contentLength)
{
	p.feed("POST / HTTP/1.0\r\n");

	std::ostringstream oss;
	oss << "Content-Length: " << contentLength << "\r\n\r\n";
	p.feed(oss.str().c_str());
}


std::string readBodyFile(const std::string& path)
{
	if (path.empty()) return "";
	std::ifstream ifs(path.c_str(), std::ios::binary);
	if (!ifs.is_open()) return "";
	std::ostringstream oss;
	oss << ifs.rdbuf();
	return oss.str();
}
