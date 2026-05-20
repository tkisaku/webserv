#include <gtest/gtest.h>

#include "../tests/HTTPRequestParser/test_http_request_utils.hpp"
#include "HTTPError.hpp"
#include "HTTPRequestParser.hpp"
#include "HTTPStatusCode.hpp"

// ─── helper ──────────────────────────────────────────────────────────────────

static void expectEofBadRequest(HTTPRequestParser& p)
{
	try
	{
		p.feed("");
		FAIL() << "Expected HTTPError to be thrown on EOF";
	}
	catch (const HTTPError& e)
	{
		EXPECT_EQ(e.status_code(), SC_BAD_REQUEST);
	}
	catch (...)
	{
		FAIL() << "Unexpected exception type on EOF";
	}
}

// ─── fixture ─────────────────────────────────────────────────────────────────

class HTTPRequestEof : public HTTPRequestParserBase
{
};

// ─── EOF at each parse phase ─────────────────────────────────────────────────

// EOF before any data arrives (fresh/idle connection)
TEST_F(HTTPRequestEof, AtMethod_Initial)
{
	expectEofBadRequest(req_p);
}

// EOF mid-token while parsing method ("GE" — could still be "GET")
TEST_F(HTTPRequestEof, AtMethod_Partial)
{
	req_p.feed("GE");
	expectEofBadRequest(req_p);
}

// EOF immediately after method + SP (empty request-target buffer)
TEST_F(HTTPRequestEof, AtRequestTarget_Empty)
{
	advanceTo(req_p, HTTPRequestParser::PS_REQUEST_TARGET_AND_SP);
	expectEofBadRequest(req_p);
}

// EOF mid request-target (no terminating SP received yet)
TEST_F(HTTPRequestEof, AtRequestTarget_Partial)
{
	advanceTo(req_p, HTTPRequestParser::PS_REQUEST_TARGET_AND_SP);
	req_p.feed("/partial");
	expectEofBadRequest(req_p);
}

// EOF immediately after request-target SP (empty HTTP-version buffer)
TEST_F(HTTPRequestEof, AtHttpVersion_Empty)
{
	advanceTo(req_p, HTTPRequestParser::PS_HTTP_VERSION_AND_CRLF);
	expectEofBadRequest(req_p);
}

// EOF mid HTTP-version token ("HTTP/1." — no CRLF yet)
TEST_F(HTTPRequestEof, AtHttpVersion_Partial)
{
	advanceTo(req_p, HTTPRequestParser::PS_HTTP_VERSION_AND_CRLF);
	req_p.feed("HTTP/1.");
	expectEofBadRequest(req_p);
}

// EOF at field-line start (request-line complete, headers not yet started)
TEST_F(HTTPRequestEof, AtFieldLineStart)
{
	advanceTo(req_p, HTTPRequestParser::PS_FIELD_LINE_START);
	expectEofBadRequest(req_p);
}

// EOF while buffering a field-line name (colon not received yet)
TEST_F(HTTPRequestEof, AtFieldLineName)
{
	advanceTo(req_p, HTTPRequestParser::PS_FIELD_LINE_NAME_AND_COLON);
	expectEofBadRequest(req_p);
}

// EOF immediately after colon (empty value buffer)
TEST_F(HTTPRequestEof, AtFieldLineValue_Empty)
{
	advanceTo(req_p, HTTPRequestParser::PS_FIELD_LINE_VALUE_AND_CRLF);
	expectEofBadRequest(req_p);
}

// EOF mid field-line value (CRLF not received yet)
TEST_F(HTTPRequestEof, AtFieldLineValue_Partial)
{
	advanceTo(req_p, HTTPRequestParser::PS_FIELD_LINE_VALUE_AND_CRLF);
	req_p.feed("partial-value");
	expectEofBadRequest(req_p);
}

// EOF during body transfer (fewer bytes than Content-Length)
TEST_F(HTTPRequestEof, InBody_Partial)
{
	advanceToBody(req_p, 10);
	req_p.feed("partial");  // 7 of 10 bytes
	expectEofBadRequest(req_p);
}

// EOF with zero body bytes delivered (body phase just entered)
TEST_F(HTTPRequestEof, InBody_Empty)
{
	advanceToBody(req_p, 5);
	expectEofBadRequest(req_p);
}

// ─── EOF after a complete request is fine ────────────────────────────────────

TEST_F(HTTPRequestEof, WhenComplete_NoThrow)
{
	req_p.feed("GET / HTTP/1.0\r\n\r\n");
	EXPECT_EQ(req_p.feed(""), HTTPRequestParser::PS_COMPLETE);
}
