#include <gtest/gtest.h>

#include <vector>

#include "../tests/HTTPRequestParser/test_http_request_utils.hpp"
#include "HTTPRequestParser.hpp"
#include "HTTPError.hpp"
#include "HTTPStatusCode.hpp"

// ── valid header cases ────────────────────────────────────────────────────

struct FieldLineParam
{
	std::string name;
	std::string value;
	std::string expected_key;
	std::string expected_val;
	const char* test_name;
};

struct FieldLineErrorParam
{
	std::string input;
	int expected_status_code;
	const char* test_name;
};

void PrintTo(const FieldLineParam& p, std::ostream* os)
{
	*os << p.name << ": " << p.value;
}

// ── shared fixture base
// ───────────────────────────────────────────────────────

class HTTPRequestFieldLineFixture : public HTTPRequestParserBase
{
	protected:
	void SetUp() override
	{
		advanceTo(req_p, HTTPRequestParser::PS_FIELD_LINE_START);
	}
};

class HTTPRequestFieldLine : public HTTPRequestParserFixture<FieldLineParam>
{
	protected:
	void SetUp() override
	{
		advanceTo(req_p, HTTPRequestParser::PS_FIELD_LINE_START);
	}
};

class HTTPRequestFieldLineError
	: public HTTPRequestParserFixture<FieldLineErrorParam>
{
	protected:
	void SetUp() override
	{
		advanceTo(req_p, HTTPRequestParser::PS_FIELD_LINE_START);
	}
};

TEST_P(HTTPRequestFieldLine, Feed)
{
	const FieldLineParam& p = GetParam();
	SCOPED_TRACE("header: " + p.name + ": " + p.value);

	std::vector<AssertSet> steps = {
		{std::string(1, p.name[0]),
		 HTTPRequestParser::PS_FIELD_LINE_NAME_AND_COLON},
		{p.name.substr(1) + ":",
		 HTTPRequestParser::PS_FIELD_LINE_VALUE_AND_CRLF},
		{p.value + "\r\n", HTTPRequestParser::PS_FIELD_LINE_START},
	};
	assertFeedingSets(req_p, steps);

	ASSERT_GT(req.headers.count(p.expected_key), 0u);
	EXPECT_EQ(req.headers.at(p.expected_key), p.expected_val);
}

TEST_P(HTTPRequestFieldLineError, ThrowsError)
{
	const FieldLineErrorParam& p = GetParam();
	try
	{
		req_p.feed(p.input);
		FAIL() << "Expected HTTPError";
	}
	catch (const HTTPError& e)
	{
		EXPECT_EQ(e.status_code(), p.expected_status_code);
	}
	catch (const std::exception& e)
	{
		FAIL() << "Internal error: " << e.what();
	}
	catch (...)
	{
		FAIL() << "Internal error: unknown exception";
	}
}

INSTANTIATE_TEST_SUITE_P(
	Valid, HTTPRequestFieldLine,
	::testing::Values(
		FieldLineParam{"Host", "example.com", "host", "example.com", "Host"},
		FieldLineParam{"Content-Type", "text/html", "content-type", "text/html",
					   "ContentType"}),
	[](const ::testing::TestParamInfo<FieldLineParam>& info)
	{ return info.param.test_name; });

INSTANTIATE_TEST_SUITE_P(
	ContentLength, HTTPRequestFieldLine,
	::testing::Values(FieldLineParam{"Content-Length", "5", "content-length",
									 "5", "Five"},
					  FieldLineParam{"Content-Length", "1024", "content-length",
									 "1024", "Large"}),
	[](const ::testing::TestParamInfo<FieldLineParam>& info)
	{ return info.param.test_name; });

INSTANTIATE_TEST_SUITE_P(
	EdgeCase, HTTPRequestFieldLine,
	::testing::Values(FieldLineParam{"Host", "\t example.com ", "host",
									 "example.com", "OWS"},
					  FieldLineParam{"Host", "", "host", "", "Large"}),
	[](const ::testing::TestParamInfo<FieldLineParam>& info)
	{ return info.param.test_name; });

INSTANTIATE_TEST_SUITE_P(
	ContentLengthInvalid, HTTPRequestFieldLineError,
	::testing::Values(FieldLineErrorParam{"Content-Length: abc\r\n",
										  SC_BAD_REQUEST, "NonNumeric"},
					  FieldLineErrorParam{"Content-Length: 01\r\n",
										  SC_BAD_REQUEST, "LeadingZero"},
					  FieldLineErrorParam{"Content-Length: 1.5\r\n",
										  SC_BAD_REQUEST, "Decimal"}),
	[](const ::testing::TestParamInfo<FieldLineErrorParam>& info)
	{ return info.param.test_name; });

// ── standalone tests
// ──────────────────────────────────────────────────────────

TEST_F(HTTPRequestFieldLineFixture, EndOfHeaders)
{
	AssertSet set = {"\r\n", HTTPRequestParser::PS_COMPLETE};
	assertFeedingSet(req_p, set);
}

TEST_F(HTTPRequestFieldLineFixture, Multiple)
{
	req_p.feed("Host: example.com\r\n");
	req_p.feed("Content-Type: text/plain\r\n");
	EXPECT_EQ(req_p.feed("\r\n"), HTTPRequestParser::PS_COMPLETE);

	ASSERT_GT(req.headers.count("host"), 0u);
	EXPECT_EQ(req.headers.at("host"), "example.com");
	ASSERT_GT(req.headers.count("content-type"), 0u);
	EXPECT_EQ(req.headers.at("content-type"), "text/plain");
}

TEST_F(HTTPRequestFieldLineFixture, Incomplete_Name)
{
	req_p.feed("H");  // START → NAME
	EXPECT_EQ(req_p.feed("ost"),
			  HTTPRequestParser::PS_FIELD_LINE_NAME_AND_COLON);
}

TEST_F(HTTPRequestFieldLineFixture, Incomplete_Value)
{
	EXPECT_EQ(req_p.feed("Host: partial"),
			  HTTPRequestParser::PS_FIELD_LINE_VALUE_AND_CRLF);
}

TEST_F(HTTPRequestFieldLineFixture, DuplicateKey)
{
	req_p.feed("Accept: text/html\r\n");
	req_p.feed("Accept: application/json\r\n");
	EXPECT_EQ(req_p.feed("\r\n"), HTTPRequestParser::PS_COMPLETE);

	ASSERT_GT(req.headers.count("accept"), 0u);
	EXPECT_EQ(req.headers.at("accept"), "text/html,application/json");
}

TEST_F(HTTPRequestFieldLineFixture, ContentLength_Duplicate_SameValue)
{
	req_p.feed("Content-Length: 5\r\n");
	EXPECT_EQ(req_p.feed("Content-Length: 5\r\n"),
			  HTTPRequestParser::PS_FIELD_LINE_START);

	ASSERT_GT(req.headers.count("content-length"), 0u);
	EXPECT_EQ(req.headers.at("content-length"), "5");
}

TEST_F(HTTPRequestFieldLineFixture, SetCookie)
{
	req_p.feed("Set-Cookie: sessionId=38afes7a8\r\n");
	EXPECT_EQ(
		req_p.feed(
			"Set-Cookie: id=a3fWa; Expires=Wed, 21 Oct 2025 07:28:00 GMT\r\n"),
		HTTPRequestParser::PS_FIELD_LINE_START);

	EXPECT_EQ(req.setCookieHeaders[0], "set-cookie: sessionId=38afes7a8");
	EXPECT_EQ(req.setCookieHeaders[1],
			  "set-cookie: id=a3fWa; Expires=Wed, 21 Oct 2025 07:28:00 GMT");
}

TEST_F(HTTPRequestFieldLineFixture, HeaderAtLimit)
{
	const std::string value(CLIENT_MAX_HEADER_SIZE - 5, 'a');
	EXPECT_NO_THROW(req_p.feed("n: " + value + "\r\n"));
}

TEST_F(HTTPRequestFieldLineFixture, HeaderOneOverLimit)
{
	const std::string value(CLIENT_MAX_HEADER_SIZE - 5 + 1, 'a');
	EXPECT_THROW(req_p.feed("n: " + value + "\r\n"), HTTPError);
}

TEST_F(HTTPRequestFieldLineFixture, HeaderAccumulatedOverLimit)
{
	req_p.feed("n: " + std::string(4090, 'a') + "\r\n");

	EXPECT_THROW(req_p.feed("n: " + std::string(4098, 'a') + "\r\n"),
				 HTTPError);
}

TEST_F(HTTPRequestFieldLineFixture, ContentLength_Duplicate_DifferentValue)
{
	req_p.feed("Content-Length: 5\r\n");
	try
	{
		req_p.feed("Content-Length: 10\r\n");
		FAIL() << "Expected HTTPError";
	}
	catch (const HTTPError& e)
	{
		EXPECT_EQ(e.status_code(), SC_BAD_REQUEST);
	}
	catch (const std::exception& e)
	{
		FAIL() << "Internal error: " << e.what();
	}
	catch (...)
	{
		FAIL() << "Internal error: unknown exception";
	}
}
