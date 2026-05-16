#include "../HTTPRequestParser/test_http_request_utils.hpp"

#include <gtest/gtest.h>

#include "HTTPRequestParser.hpp"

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

void assertFeedingSet(HTTPRequestParser& req_p, const AssertSet& set)
{
	if (set.reqStr.empty()) return;
	HTTPRequestParser::PhaseState cur = req_p.feed(set.reqStr);
	SCOPED_TRACE("string: \"" + escapeStr(set.reqStr) + "\"");
	ASSERT_EQ(cur, set.nextPhase);
}

void assertFeedingSets(HTTPRequestParser& req_p, std::vector<AssertSet> steps)
{
	for (const auto& step : steps)
		ASSERT_NO_FATAL_FAILURE(assertFeedingSet(req_p, step));
}

void advanceTo(HTTPRequestParser& p, HTTPRequestParser::PhaseState target)
{
	static const std::string sp = " ", crlf = "\r\n", method = "GET" + sp,
							 reqTarget = "/" + sp, ver = "HTTP/1.0" + crlf,
							 fieldLineStart = "F", fieldLineName = "ire:",
							 fieldLineValue = " water\r\n", bodyStart = "b",
							 body = "ody";
	HTTPRequestParser::PhaseState currentPhase =
		HTTPRequestParser::PS_METHOD_AND_SP;
	while (currentPhase != target) switch (currentPhase)
		{
			case HTTPRequestParser::PS_METHOD_AND_SP:
				currentPhase = p.feed(method);
				break;
			case HTTPRequestParser::PS_REQUEST_TARGET_AND_SP:
				currentPhase = p.feed(reqTarget);
				break;
			case HTTPRequestParser::PS_HTTP_VERSION_AND_CRLF:
				currentPhase = p.feed(ver);
				break;
			case HTTPRequestParser::PS_FIELD_LINE_START:
				if (target >= HTTPRequestParser::PS_BODY_START)
					currentPhase = p.feed("\r\n");
				else
					currentPhase = p.feed(fieldLineStart);
				break;
			case HTTPRequestParser::PS_FIELD_LINE_NAME_AND_COLON:
				currentPhase = p.feed(fieldLineName);
				break;
			case HTTPRequestParser::PS_FIELD_LINE_VALUE_AND_CRLF:
				currentPhase = p.feed(fieldLineValue);
				break;
			case HTTPRequestParser::PS_BODY_START:
				break;
			case HTTPRequestParser::PS_BODY:
				currentPhase = p.feed(body);
				break;
			default:
				return;
		}
}

void advanceToBody(HTTPRequestParser& p, size_t contentLength)
{
	p.feed("POST / HTTP/1.0\r\n");

	std::ostringstream oss;
	oss << "Content-Length: " << contentLength << "\r\n\r\n";
	p.feed(oss.str());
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
