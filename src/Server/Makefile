NAME	=	server_module

SRCS	=	./src/server_main.cpp \
			./src/Server.cpp \
			./src/Server_process_state.cpp \
			./src/ConnectionManager.cpp \
			./src/MockConnection.cpp \
			../config/Config.cpp \
			../Poller/Poller.cpp \
			../Logger/Logger.cpp \
			../HTTPRequest/ofc.cpp \
			../HTTPRequestParser/feed.cpp \
			../HTTPRequestParser/parser_ocf.cpp \
			../HTTPRequestParser/parse_body.cpp \
			../HTTPRequestParser/parse_field_line.cpp \
			../HTTPRequestParser/parse_http_version.cpp \
			../HTTPRequestParser/parse_method.cpp \
			../HTTPRequestParser/parse_request_target.cpp \
			../HTTPRequestParser/utils.cpp \
			../utils/to_lower.cpp \
			../HTTPStatusCode/HTTPStatusCode.cpp \

VPATH	=	./src \
			: ../config \
			: ../Poller \
			: ../Logger  \
			: ../HTTPRequest \
			: ../HTTPRequestParser \
			: ../utils \
			: ../HTTPStatusCode \

INCDIRS	=	../../include \
			./include

INC_FLAGS = $(patsubst %, -I%, $(INCDIRS))

OBJDIR	=	obj
OBJS	= $(addprefix $(OBJDIR)/, $(notdir $(SRCS:.cpp=.o)))

CXX		=	c++
CXXFLUG	=	$(INC_FLAGS) -Wall -Werror -Wextra -std=c++98 -pedantic-errors
RM		=	rm -f
RMDIR	=	rm -rf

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