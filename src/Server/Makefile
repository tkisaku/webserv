NAME	=	server_module

SRCS	=	server_main.cpp \
			Server.cpp \
			Server_process_state.cpp \
			ConnectionManager.cpp \
			MockConnection.cpp \
			../config/Config.cpp \
			../Poller/Poller.cpp \
			../Logger/Logger.cpp \

VPATH	=	. : ../config : ../Poller : ../Logger

INCDIRS	=	../../include \
			./

INC_FLAGS = $(patsubst %, -I%, $(INCDIRS))

OBJDIR	=	obj
OBJS	=	$(addprefix $(OBJDIR)/, $(notdir $(SRCS:.cpp=.o)))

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