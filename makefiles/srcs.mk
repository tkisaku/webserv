SRCS = \
src/Config/Config.cpp \
src/HTTPRequestParser/feed.cpp \
src/HTTPRequestParser/parse_body.cpp \
src/HTTPRequestParser/parse_field_line.cpp \
src/HTTPRequestParser/parse_http_version.cpp \
src/HTTPRequestParser/parse_method.cpp \
src/HTTPRequestParser/parse_request_target.cpp \
src/HTTPRequestParser/parser_ocf.cpp \
src/HTTPRequestParser/utils.cpp \
src/HTTPRequest/TempFile.cpp \
src/HTTPResponse/to_str.cpp \
src/HTTPStatusCode/HTTPStatusCode.cpp \
src/Logger/Logger.cpp \
src/main.cpp \
src/Poller/Poller.cpp \
src/utils/escape_crlf.cpp \
src/utils/ft_mkstemp.cpp \
src/utils/to_lower.cpp \
src/utils/is_ows.cpp \
src/utils/escape_crlf.cpp \

TEST_SRCS = \
tests/HTTPRequestParser/integration/test_invalid_requests.cpp \
tests/HTTPRequestParser/integration/test_valid_requests.cpp \
tests/HTTPRequestParser/test_http_request_utils.cpp \
tests/HTTPRequestParser/unit/test_body.cpp \
tests/HTTPRequestParser/unit/test_eof.cpp \
tests/HTTPRequestParser/unit/test_field_line.cpp \
tests/HTTPRequestParser/unit/test_http_version.cpp \
tests/HTTPRequestParser/unit/test_method.cpp \
tests/HTTPRequestParser/unit/test_request_target.cpp \
tests/HTTPResponse/test_to_str.cpp \
