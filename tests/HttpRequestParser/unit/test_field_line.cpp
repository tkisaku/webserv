#include <gtest/gtest.h>

#include <vector>

#include "../tests/HttpRequestParser/test_http_request_utils.hpp"
#include "HttpRequestParser.hpp"

// ── shared fixture base ───────────────────────────────────────────────────────
// FieldLineFixture is a plain Test-based fixture used by standalone TEST_F
// cases.  The two TestWithParam subclasses duplicate the same three lines
// because multiple inheritance with TestWithParam is non-trivial in gtest.

class FieldLineFixture : public ::testing::Test
{
protected:
	HttpRequest req;
	HttpRequestParser req_p{req};

	void SetUp() override
	{
		advanceTo(req_p, HttpRequestParser::PS_FIELD_LINE_START);
	}
};

// ── valid header cases ────────────────────────────────────────────────────────

struct FieldLineParam
{
	std::string name;
	std::string value;
	std::string expected_key;
	std::string expected_val;
	const char* test_name;
};

void PrintTo(const FieldLineParam& p, std::ostream* os)
{
	*os << p.name << ": " << p.value;
}

class HttpRequestFieldLineTest
	: public ::testing::TestWithParam<FieldLineParam>
{
protected:
	HttpRequest req;
	HttpRequestParser req_p{req};

	void SetUp() override
	{
		advanceTo(req_p, HttpRequestParser::PS_FIELD_LINE_START);
	}
};

TEST_P(HttpRequestFieldLineTest, Feed)
{
	const FieldLineParam& p = GetParam();
	SCOPED_TRACE("header: " + p.name + ": " + p.value);

	std::vector<AssertSet> steps = {
		{std::string(1, p.name[0]), HttpRequestParser::PS_FIELD_LINE_NAME_AND_COLON},
		{p.name.substr(1) + ":", HttpRequestParser::PS_FIELD_LINE_VALUE_AND_CRLF},
		{" " + p.value + "\r\n", HttpRequestParser::PS_FIELD_LINE_START},
	};
	assertFeedingSets(req_p, steps);

	ASSERT_GT(req.headers.count(p.expected_key), 0u);
	EXPECT_EQ(req.headers.at(p.expected_key), p.expected_val);
}

INSTANTIATE_TEST_SUITE_P(
	General, HttpRequestFieldLineTest,
	::testing::Values(
		FieldLineParam{"Host", "example.com", "host", "example.com", "Host"},
		FieldLineParam{"Content-Type", "text/html", "content-type", "text/html",
					   "ContentType"}),
	[](const ::testing::TestParamInfo<FieldLineParam>& info)
	{ return info.param.test_name; });

INSTANTIATE_TEST_SUITE_P(
	ContentLength, HttpRequestFieldLineTest,
	::testing::Values(
		FieldLineParam{"Content-Length", "5", "content-length", "5", "Five"},
		FieldLineParam{"Content-Length", "1024", "content-length", "1024",
					   "Large"}),
	[](const ::testing::TestParamInfo<FieldLineParam>& info)
	{ return info.param.test_name; });

// ── error cases ───────────────────────────────────────────────────────────────

class HttpRequestFieldLineErrorTest
	: public ::testing::TestWithParam<std::pair<std::string, std::string>>
{
protected:
	HttpRequest req;
	HttpRequestParser req_p{req};

	void SetUp() override
	{
		advanceTo(req_p, HttpRequestParser::PS_FIELD_LINE_START);
	}
};

TEST_P(HttpRequestFieldLineErrorTest, Feed)
{
	EXPECT_EQ(req_p.feed(GetParam().first.c_str()),
			  HttpRequestParser::PS_ERROR);
}

INSTANTIATE_TEST_SUITE_P(
	MissingSpaceAfterColon, HttpRequestFieldLineErrorTest,
	::testing::Values(std::make_pair("Host:example.com\r\n", "NoSpace"),
					  std::make_pair("Host:\r\n", "EmptyValue")),
	[](const ::testing::TestParamInfo<std::pair<std::string, std::string>>&
		   info) { return info.param.second; });

INSTANTIATE_TEST_SUITE_P(
	ContentLengthInvalid, HttpRequestFieldLineErrorTest,
	::testing::Values(
		std::make_pair("Content-Length: abc\r\n", "NonNumeric"),
		std::make_pair("Content-Length: 01\r\n", "LeadingZero"),
		std::make_pair("Content-Length: 1.5\r\n", "Decimal")),
	[](const ::testing::TestParamInfo<std::pair<std::string, std::string>>&
		   info) { return info.param.second; });

// ── standalone tests (use FieldLineFixture) ───────────────────────────────────

TEST_F(FieldLineFixture, FieldLine_EndOfHeaders)
{
	// Bare CRLF at FIELD_LINE_START ends the header section → BODY_START
	AssertSet set = {"\r\n", HttpRequestParser::PS_BODY_START};
	assertFeedingByChar(req_p, set);
}

TEST_F(FieldLineFixture, FieldLine_Multiple)
{
	// Multiple header lines all accumulate in req.headers
	req_p.feed("Host: example.com\r\n");
	req_p.feed("Content-Type: text/plain\r\n");
	EXPECT_EQ(req_p.feed("\r\n"), HttpRequestParser::PS_BODY_START);

	ASSERT_GT(req.headers.count("host"), 0u);
	EXPECT_EQ(req.headers.at("host"), "example.com");
	ASSERT_GT(req.headers.count("content-type"), 0u);
	EXPECT_EQ(req.headers.at("content-type"), "text/plain");
}

TEST_F(FieldLineFixture, FieldLine_Incomplete_Name)
{
	// No ':' yet → parser stays in PS_FIELD_LINE_NAME_AND_COLON
	req_p.feed("H");  // START → NAME
	EXPECT_EQ(req_p.feed("ost"), HttpRequestParser::PS_FIELD_LINE_NAME_AND_COLON);
}

TEST_F(FieldLineFixture, FieldLine_Incomplete_Value)
{
	// Colon + space received but no CRLF yet → stays in PS_FIELD_LINE_VALUE_AND_CRLF
	req_p.feed("Host: partial");
	EXPECT_EQ(req_p.getPhase(), HttpRequestParser::PS_FIELD_LINE_VALUE_AND_CRLF);
}

TEST_F(FieldLineFixture, FieldLine_DuplicateKey)
{
	// Duplicate non-Content-Length headers must be combined with ','
	req_p.feed("Accept: text/html\r\n");
	req_p.feed("Accept: application/json\r\n");
	EXPECT_EQ(req_p.feed("\r\n"), HttpRequestParser::PS_BODY_START);

	ASSERT_GT(req.headers.count("accept"), 0u);
	EXPECT_EQ(req.headers.at("accept"), "text/html,application/json");
}

TEST_F(FieldLineFixture, FieldLine_ContentLength_Duplicate_SameValue)
{
	// Identical Content-Length repeated → silently ignored
	req_p.feed("Content-Length: 5\r\n");
	EXPECT_EQ(req_p.feed("Content-Length: 5\r\n"),
			  HttpRequestParser::PS_FIELD_LINE_START);

	ASSERT_GT(req.headers.count("content-length"), 0u);
	EXPECT_EQ(req.headers.at("content-length"), "5");
}

TEST_F(FieldLineFixture, FieldLine_ContentLength_Duplicate_DifferentValue)
{
	// Conflicting Content-Length values → error
	req_p.feed("Content-Length: 5\r\n");
	EXPECT_EQ(req_p.feed("Content-Length: 10\r\n"),
			  HttpRequestParser::PS_ERROR);
}
