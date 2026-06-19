#include <climits>
#include <cstdlib>

#include "HTTPError.hpp"
#include "HTTPRequestParser.hpp"
#include "HTTPStatusCode.hpp"
#include "Logger.hpp"

bool ChunkedBodyParser::is_completed() const { return phase_ == PS_COMPLETE; }

void ChunkedBodyParser::set_location_conf(LocationConf const *location) { location_conf_ = location; }

void ChunkedBodyParser::feed(const std::string &data)
{
	Logger::Indent indent;
	if (data.empty() && phase_ != PS_COMPLETE) throw HTTPError(SC_BAD_REQUEST);
	tmp_token_ += data;

	PhaseState prev_phase;
	while (phase_ != PS_COMPLETE)
	{
		Logger::debug() << ChunkedBodyParser::PHASE_STATE_STRING[phase_];
		prev_phase = phase_;
		switch (phase_)
		{
			case PS_CHUNK_SIZE_AND_CRLF:
				parse_chunk_size_and_crlf_();
				break;
			case PS_CHUNK_DATA_AND_CRLF:
				parse_chunk_data_and_crlf_();
				break;
			case PS_TRAILER_START:
				parse_trailer_start_();
				break;
			case PS_TRAILER_AND_CRLF:
				parse_trailer_and_crlf_();
				break;
			case PS_COMPLETE:
				break;
		}
		if (phase_ == prev_phase) break;
	}
}

namespace
{
unsigned long parse_chunk_size(const std::string &chunk_size_str)
{
	char *endptr = NULL;

	errno              = 0;
	unsigned long size = std::strtoul(chunk_size_str.c_str(), &endptr, 16);

	if (endptr == chunk_size_str.c_str()) throw HTTPError(SC_BAD_REQUEST);   // nothing is parsed
	if (*endptr != '\0' && *endptr != ';') throw HTTPError(SC_BAD_REQUEST);  // stop at incorrect char
	if (errno == ERANGE) throw HTTPError(SC_BAD_REQUEST);                    // overflow

	return size;
}

}  // namespace

void ChunkedBodyParser::parse_chunk_size_and_crlf_()
{
	if (phase_ != PS_CHUNK_SIZE_AND_CRLF)
		throw std::logic_error(
		    "HTTPRequestParser::parse_chunk_size_and_crlf_: state has to be "
		    "PS_CHUNK_SIZE_AND_CRLF");
	std::string::size_type crlf_pos = tmp_token_.find(CRLF);
	if (crlf_pos == std::string::npos) return;

	tmp_chunk_size_ = parse_chunk_size(tmp_token_.substr(0, crlf_pos));
	if (tmp_chunk_size_ == 0)
	{
		phase_ = PS_TRAILER_START;
		return;
	}
	phase_ = PS_CHUNK_DATA_AND_CRLF;
	tmp_token_.erase(0, crlf_pos + std::string(CRLF).size());
}

void ChunkedBodyParser::parse_chunk_data_and_crlf_()
{
	if (phase_ != PS_CHUNK_DATA_AND_CRLF)
		throw std::logic_error(
		    "HTTPRequestParser::parse_ps_data_and_crlf_: state has to be "
		    "PS_DATA_AND_CRLF");
	if (location_conf_ == NULL)
		throw std::logic_error(
		    "HTTPRequestParser::parse_ps_data_and_crlf_: location_conf_ has to "
		    "be set HTTPRequestPaser::parse_request_target_and_space_");
	std::string::size_type crlf_pos = tmp_token_.find(CRLF);
	if (crlf_pos == std::string::npos) return;

	std::string data_str = tmp_token_.substr(0, crlf_pos);
	if (data_str.size() != tmp_chunk_size_) throw HTTPError(SC_BAD_REQUEST);
	if (location_conf_->client_max_body_size() < written_unchunked_body_size_ + data_str.size()) throw HTTPError(SC_CONTENT_TOO_LARGE);

	try
	{
		unchunked_body_.append(data_str);
		written_unchunked_body_size_ += data_str.size();
	}
	catch (...)
	{
		throw HTTPError(SC_INTERNAL_SERVER_ERROR);
	}
	phase_ = PS_CHUNK_SIZE_AND_CRLF;
	tmp_token_.erase(0, crlf_pos + CRLF.size());
}

void ChunkedBodyParser::parse_trailer_start_()
{
	if (phase_ != PS_TRAILER_START)
		throw std::logic_error(
		    "HTTPRequestParser::parse_trailer_start_: state has to be "
		    "PS_TRAILER_START");
	std::string::size_type crlf_pos = tmp_token_.find(CRLF);
	if (crlf_pos == std::string::npos) return;
	std::string trailer_value = tmp_token_.substr(0, crlf_pos);
	if (trailer_value.size() == 0)
	{
		phase_ = PS_COMPLETE;
		return;
	}
	phase_ = PS_TRAILER_AND_CRLF;
}

// INFO: header won't be appended as intended
void ChunkedBodyParser::parse_trailer_and_crlf_()
{
	if (phase_ != PS_TRAILER_AND_CRLF)
		throw std::logic_error(
		    "HTTPRequestParser::parse_chunk_data_and_crlf_: state has to be "
		    "PS_CHUNK_DATA_AND_CRLF");
	std::string::size_type crlf_pos = tmp_token_.find(CRLF);
	if (crlf_pos == std::string::npos) return;
	tmp_token_.erase(0, crlf_pos + CRLF.size());
	phase_ = PS_TRAILER_START;
}
