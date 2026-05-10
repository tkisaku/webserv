NAME	=	server_module

SRCS	=	./src/server_main.cpp \
			./src/Server.cpp \
			./src/Server_process_state.cpp \
			./src/ConnectionManager.cpp \
			./src/MockConnection.cpp \
			../config/Config.cpp \
			../Poller/Poller.cpp \
			../Logger/Logger.cpp \
<<<<<<< HEAD
			../HttpRequestParser/* \

VPATH	=	./src : ../config : ../Poller : ../Logger : ../HttpRequestParser
=======
			../HttpRequestParser/feed.cpp \
			../HttpRequestParser/ofc.cpp \
			../HttpRequestParser/parse_body.cpp \
			../HttpRequestParser/parse_field_line.cpp \
			../HttpRequestParser/parse_http_version.cpp \
			../HttpRequestParser/parse_method.cpp \
			../HttpRequestParser/parse_request_target.cpp \
			../HttpRequestParser/utils.cpp \
			../utils/to_lower.cpp \
			../HttpStatusCode/HttpStatusCode.cpp \

VPATH	=	./src \
			: ../config : ../Poller \
			: ../Logger  \
			: ../HttpRequestParser \
			: ../utils \
			: ../HttpStatusCode \
>>>>>>> main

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