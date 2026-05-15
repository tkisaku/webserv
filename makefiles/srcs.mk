SRCS = \
src/config/Config.cpp \
src/HttpRequest/ofc.cpp \
src/HttpRequestParser/feed.cpp \
src/HttpRequestParser/ofc.cpp \
src/HttpRequestParser/parse_body.cpp \
src/HttpRequestParser/parse_field_line.cpp \
src/HttpRequestParser/parse_http_version.cpp \
src/HttpRequestParser/parse_method.cpp \
src/HttpRequestParser/parse_request_target.cpp \
src/HttpRequestParser/utils.cpp \
src/HttpResponse/to_str.cpp \
src/HttpStatusCode/HttpStatusCode.cpp \
src/Logger/Logger.cpp \
src/main.cpp \
src/utils/to_lower.cpp \

TEST_SRCS = \
tests/HttpRequestParser/integration/test_invalid_requests.cpp \
tests/HttpRequestParser/integration/test_valid_requests.cpp \
tests/HttpRequestParser/test_http_request_utils.cpp \
tests/HttpRequestParser/unit/test_body.cpp \
tests/HttpRequestParser/unit/test_field_line.cpp \
tests/HttpRequestParser/unit/test_http_version.cpp \
tests/HttpRequestParser/unit/test_method.cpp \
tests/HttpRequestParser/unit/test_request_target.cpp \
tests/HttpResponse/test_to_str.cpp \
