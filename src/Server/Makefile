NAME	=	server_module

SRCS	=	./src/server_main.cpp \
			./src/Server.cpp \
			./src/Server_process_state.cpp \
			./src/ConnectionTable.cpp \
			./src/MockConnection.cpp \
			../Config/Config.cpp \
			../Poller/Poller.cpp \
			../Logger/Logger.cpp \
			../HTTPRequest/TempFile.cpp \
			../HTTPRequestParser/feed.cpp \
			../HTTPRequestParser/parser_ocf.cpp \
			../HTTPRequestParser/parse_body.cpp \
			../HTTPRequestParser/parse_field_line.cpp \
			../HTTPRequestParser/parse_http_version.cpp \
			../HTTPRequestParser/parse_method.cpp \
			../HTTPRequestParser/parse_request_target.cpp \
			../HTTPRequestParser/utils.cpp \
			../utils/to_lower.cpp \
			../utils/is_ows.cpp \
			../utils/escape_crlf.cpp \
			../utils/ft_mkstemp.cpp \
			../HTTPStatusCode/HTTPStatusCode.cpp \
			../HTTPResponse/to_str.cpp \

VPATH	=	./src \
			: ../Config \
			: ../Poller \
			: ../Logger  \
			: ../HTTPRequest \
			: ../HTTPRequestParser \
			: ../utils \
			: ../HTTPStatusCode \
			: ../HTTPResponse \

INCDIRS	=	../../include \
			./include \
			../utils

INC_FLAGS = $(patsubst %, -I%, $(INCDIRS))

OBJDIR	=	obj
OBJS	= $(addprefix $(OBJDIR)/, $(notdir $(SRCS:.cpp=.o)))

CXX		=	c++
CXXFLUG	=	$(INC_FLAGS) -Wall -Werror -Wextra -std=c++98 -pedantic-errors -g -fsanitize=address
RM		=	rm -f
RMDIR	=	rm -rf

export LOG_LEVEL=DEBUG
export LOG_OUTPUT=stdout

all: $(NAME)

$(NAME): $(OBJS)
	$(CXX) $(CXXFLUG) $^ -o $@
	$(MAKE) clean

$(OBJS): $(OBJDIR)/%.o: %.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLUG) -c $< -o $@

clean:
	@$(RMDIR) $(OBJDIR)

fclean: clean
	@$(RM) $(NAME)

re: fclean
	@$(MAKE) all
