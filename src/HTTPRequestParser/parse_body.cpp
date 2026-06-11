#include <fcntl.h>
#include <string.h>
#include <unistd.h>

#include "HTTPError.hpp"
#include "HTTPRequestParser.hpp"
#include "HTTPStatusCode.hpp"
#include "Logger.hpp"

void HTTPRequestParser::parse_body_start_()
{
	if (phase_ != PS_BODY_START)
		throw std::logic_error(
			"HTTPRequestParser::parse_body_start_: state has to be "
			"PS_BODY_START");
	if (content_length_ == 0 || req_.method != "POST")
	{
		phase_ = PS_COMPLETE;
		return;
	}
	if (content_length_ > server_config_.client_max_body_size())
		throw HTTPError(SC_CONTENT_TOO_LARGE);
	phase_ = PS_BODY;
}

void HTTPRequestParser::parse_body_()
{
	if (phase_ != PS_BODY)
		throw std::logic_error(
			"HTTPRequestParser::parse_body_: state has to be PS_BODY");

	size_t remaining_body_size = content_length_ - written_body_size_;
	size_t write_size = std::min(tmp_token_.size(), remaining_body_size);
	if (remaining_body_size + write_size > server_config_.client_max_body_size())
		throw HTTPError(SC_CONTENT_TOO_LARGE);
	try
	{
		req_.body.append(tmp_token_.c_str(), write_size);
	}
	catch (...)
	{
		Logger::error() << "HTTPRequestParser::feed: couldn't append into tmp "
						   "file for body";
		throw HTTPError(SC_INTERNAL_SERVER_ERROR);
	}
	written_body_size_ += write_size;
	tmp_token_.erase(0, write_size);
	if (written_body_size_ < content_length_) return;
	phase_ = PS_COMPLETE;
}
