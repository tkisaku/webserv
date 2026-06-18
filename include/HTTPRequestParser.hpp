#ifndef HTTP_REQUEST_PARSER_HPP
#define HTTP_REQUEST_PARSER_HPP

#include <sys/types.h>

#include <string>

#include "Config.hpp"
#include "HTTPRequest.hpp"
#include "TempFile.hpp"

// TODO: these values should be reffered to Configuration file value
const size_t      CLIENT_MAX_URI_SIZE    = 8 * 1024;  // 8KB
const size_t      CLIENT_MAX_HEADER_SIZE = 8 * 1024;  // 8KB
const std::string CRLF                   = "\r\n";

static const std::string ChunkedPhaseStateString[] = {"PS_CHUNK_SIZE_AND_CRLF", "PS_CHUNK_DATA_AND_CRLF", "PS_TRAILER_START", "PS_TRAILER_AND_CRLF",
                                                      "PS_COMPLETE"};

class ChunkedBodyParser
{
public:
	ChunkedBodyParser(TempFile &unchunked_body)
	    : unchunked_body_(unchunked_body),
	      location_conf_(NULL),
	      tmp_token_(""),
	      phase_(PS_CHUNK_SIZE_AND_CRLF),
	      tmp_chunk_size_(0),
	      written_unchunked_body_size_(0)
	{
	}
	void feed(const std::string &buf);
	bool is_completed() const;

	void set_location_conf(LocationConf const *location);

private:
	enum PhaseState
	{
		PS_CHUNK_SIZE_AND_CRLF,
		PS_CHUNK_DATA_AND_CRLF,
		PS_TRAILER_START,
		PS_TRAILER_AND_CRLF,
		PS_COMPLETE
	};

	void parse_chunk_size_and_crlf_();
	void parse_chunk_data_and_crlf_();
	void parse_trailer_start_();
	void parse_trailer_and_crlf_();

	TempFile &          unchunked_body_;
	const LocationConf *location_conf_;

	std::string tmp_token_;

	PhaseState    phase_;
	unsigned long tmp_chunk_size_;
	size_t        written_unchunked_body_size_;
};

static const std::string PhaseStateString[] = {"PS_METHOD_AND_SP",
                                               "PS_REQUEST_TARGET_AND_SP",
                                               "PS_HTTP_VERSION_AND_CRLF",
                                               "PS_FIELD_LINE_START",
                                               "PS_FIELD_LINE_NAME_AND_COLON",
                                               "PS_FIELD_LINE_VALUE_AND_CRLF",
                                               "PS_BODY_START",
                                               "PS_BODY",
                                               "PS_COMPLETE"};

class HTTPRequestParser
{
public:
	enum PhaseState
	{
		PS_METHOD_AND_SP,
		PS_REQUEST_TARGET_AND_SP,
		PS_HTTP_VERSION_AND_CRLF,
		PS_FIELD_LINE_START,  // phase that judge no field line or not
		PS_FIELD_LINE_NAME_AND_COLON,
		PS_FIELD_LINE_VALUE_AND_CRLF,
		PS_BODY_START,    // phase that judge no body or not
		PS_BODY,          // count until Content-Length to determine body is fed
		                  // sufficiently.
		PS_CHUNKED_BODY,  // count until Content-Length to determine body is fed
		// sufficiently.
		PS_COMPLETE
	};

	HTTPRequestParser(HTTPRequest &req, const ServerConf &conf)
	    : req_(req),
	      server_config_(conf),
	      location_conf_(NULL),
	      phase_(PS_METHOD_AND_SP),
	      tmp_token_(),
	      tmp_name_(),
	      written_header_size_(0),
	      written_body_size_(0),
	      content_length_(0),
	      chunked_body_parser_(req.body)
	{
	}
	~HTTPRequestParser(){};

	PhaseState feed(const std::string &data);
	bool       is_completed();

private:
	enum ConsumeResult
	{
		MACTCHED,
		NEED_MORE,
		INVALID
	};

	ConsumeResult consume_token_(const std::string &token);
	void          store_field_(const std::string &name, const std::string &value);

	void parse_method_and_space_();
	void parse_request_target_and_space_();
	void parse_http_version_and_crlf_();
	void parse_field_line_start_();
	void parse_field_line_name_and_colon_();
	void parse_field_line_value_crlf_();
	void parse_body_start_();
	void parse_body_();
	void parse_chunked_body_();

	HTTPRequest &       req_;
	const ServerConf &  server_config_;
	const LocationConf *location_conf_;

	PhaseState  phase_;
	std::string tmp_token_;  // temporary buffer before determination
	std::string tmp_name_;   // tmp buf for header. ex) Host:

	// field-line
	size_t written_header_size_;

	// body
	size_t written_body_size_;
	size_t content_length_;

	ChunkedBodyParser chunked_body_parser_;
};

int  match_path_char(std::string::const_iterator it, std::string::const_iterator end);
bool is_token_char(unsigned char c);

#endif
