SRCS = \
src/HTTPRequestParser/parser_ocf.cpp \
src/HTTPStatusCode/HTTPStatusCode.cpp \
src/MIMEType/MIMEType.cpp \
src/Logger/Logger.cpp \
src/main.cpp \
src/Poller/Poller.cpp \
src/ResponseBuilder/build.cpp \
src/ResponseBuilder/build_error.cpp \
src/ResponseBuilder/CgiProcess.cpp \
src/ResponseBuilder/ResponseBuilder.cpp \
src/Server/src/ConnectionTable.cpp \
src/Server/src/Server.cpp \
src/Server/src/Server_process_state.cpp \
src/utils/escape_crlf.cpp \
src/utils/ft_mkstemp.cpp \
src/utils/is_ows.cpp \
src/utils/to_lower.cpp \
src/utils/replace_prefix.cpp \
src/utils/start_with.cpp \

TEST_SRCS = \
tests/CgiProcess/test_cgi_process_unit.cpp \
tests/CgiProcess/test_cgi_process_integration.cpp \
src/Connection/Connection.cpp \
src/ResponseBuilder/ResponseBuilder.cpp \
src/ResponseBuilder/CgiProcess.cpp \
