#include <gtest/gtest.h>

#include "HTTPResponse.hpp"
#include "HTTPStatusCode.hpp"

TEST(HTTPResponseToStr, Basic)
{
	HTTPResponse res;
	res.status_code = SC_OK;
	res.body = getStatusMessage(SC_OK);

	std::string expected;
	expected = "HTTP/1.0 200 OK\r\n";
	expected += "Connection: close\r\n";
	expected += "Content-Length: 2\r\n";
	expected += "\r\n";
	expected += getStatusMessage(SC_OK);
	EXPECT_EQ(res.to_str(), expected);
}


TEST(HTTPResponseToStr, NoContent)
{
	HTTPResponse res;
	res.status_code = SC_OK;

	std::string expected;
	expected = "HTTP/1.0 200 OK\r\n";
	expected += "Connection: close\r\n";
	expected += "\r\n";
	EXPECT_EQ(res.to_str(), expected);
}
