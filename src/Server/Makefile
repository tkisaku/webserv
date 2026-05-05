NAME	=	server_module

SRCS	=	server_main.cpp \
			Server.cpp \
			../config/Config.cpp \
			../Poller/Poller.cpp \

INCDIRS	=	../../include

OBJDIR	=	obj
OBJS	= $(patsubst %.cpp, $(OBJDIR)/%.o, $(SRCS))

CXX		=	c++
CXXFLUG	=	-I$(INCDIRS) -Wall -Werror -Wextra -std=c++98 -pedantic-errors
RM		=	rm -f
RMDIR	=	rm -rf

$(NAME): $(OBJS)
	$(CXX) $(CXXFLUG) $^ -o $@

$(OBJS): $(OBJDIR)/%.o: %.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLUG) -c $< -o $@

clean:
	@$(RMDIR) $(OBJDIR)

fclean: clean
	@$(RM) $(NAME)

re: fclean
	@$(MAKE) all