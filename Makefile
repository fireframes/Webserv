NAME		=	webserv
CXX			=	c++
CXXFLAGS	=	-std=c++98 -Iincl -Wextra -Wall -Werror 
SRCS_DIR	=	srcs/
SRCS_FILES	=	main_test.cpp HttpRequest.cpp HttpResponse.cpp
SRCS		=	$(addprefix $(SRCS_DIR), $(SRCS_FILES))
OBJS		=	${SRCS:.cpp=.o}


all: $(NAME)

$(OBJS): %.o: %.cpp
	@echo "Compiling $< to $@..."
	@$(CXX) $(CXXFLAGS) -o $@ -c $<

$(NAME): $(OBJS)
	@$(CXX) $(OBJS) -o $(NAME)
	@echo "Linking object files to create $(NAME)..."
	@echo "'$(NAME)' executable successfully created\n"

clean:
	@echo "Cleaning object files..."
	@rm -f $(OBJS)

fclean: clean
	@rm -f $(NAME)
	@echo "Performed full clean"
	
re: fclean all

.PHONY: all clean fclean re
