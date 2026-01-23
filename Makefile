NAME		=	webserv
CXX			=	c++
CXXFLAGS	=	-std=c++98 -Iincl -Wextra -Wall -Werror 

STANDARD ?= 0
DEBUG ?= 0

ifeq ($(STANDARD), 0)
STANDARD_FLAG =
else
STANDARD_FLAG = -std=c++98
endif

ifeq ($(DEBUG), 0)
DEBUG_FLAG =
else
DEBUG_FLAG = -g
endif

EXTRA_FLAGS = $(DEBUG_FLAG) $(STANDARD_FLAG)

NAME_TEST	=	webserv_test

SRCS_DIR	=	srcs/
SRCS_FILES	=	main.cpp HttpRequest.cpp HttpResponse.cpp
SRCS		=	$(addprefix $(SRCS_DIR), $(SRCS_FILES))
OBJS		=	${SRCS:.cpp=.o}

SOURCE_FILES = srcs/main.cpp \
			srcs/ConfigParser.cpp \
			srcs/Config.cpp \
			srcs/Tokenizer.cpp \
			srcs/utils.cpp \
			srcs/ConfigParserError.cpp \
			srcs/Server.cpp \
			srcs/Client.cpp \
			srcs/ServerManager.cpp\
			srcs/HttpRequest.cpp\
			srcs/HttpResponse.cpp \
			srcs/CgiHandler.cpp

HEADER_FILES = incl/ConfigParser.hpp \
			incl/Config.hpp \
			incl/Tokenizer.hpp \
			incl/utils.hpp \
			incl/ConfigParserError.hpp \
			incl/ServerConfig.hpp \
			incl/Server.hpp \
			incl/Client.hpp \
			incl/ServerManager.hpp\
			incl/HttpRequest.hpp \
			incl/HttpResponse.hpp \
			incl/CgiHandler.hpp
			

OBJECT_FILES = $(patsubst %.cpp,%.o,$(SOURCE_FILES))

all: $(NAME)

$(NAME): $(OBJECT_FILES)
	@$(CXX) $(CXXFLAGS) $(OBJECT_FILES) -o $(NAME)
	@echo "Linking object files to create $(NAME)..."
	@echo "'$(NAME)' executable successfully created\n"

test: $(NAME_TEST)

$(NAME_TEST): $(OBJECT_FILES)
	$(CXX) $(CXXFLAGS) $(EXTRA_FLAGS) $(OBJECT_FILES) -o $(NAME_TEST)
	@echo "'$(NAME_TEST)' executable successfully created\n"


srcs/main.o: srcs/main.cpp $(HEADER_FILES)
	@echo "Compiling $< to $@..."
	@$(CXX) $(CXXFLAGS) -c $< -o $@

srcs/HttpRequest.o: srcs/HttpRequest.cpp $(HEADER_FILES)
	@echo "Compiling $< to $@..."
	@$(CXX) $(CXXFLAGS) -c $< -o $@

srcs/HttpResponse.o: srcs/HttpResponse.cpp $(HEADER_FILES)
	@echo "Compiling $< to $@..."
	@$(CXX) $(CXXFLAGS) -c $< -o $@

srcs/test.o: srcs/test.cpp $(HEADER_FILES)
	$(CXX) $(CXXFLAGS) $(EXTRA_FLAGS) -c $< -o $@

srcs/ConfigParser.o: srcs/ConfigParser.cpp $(HEADER_FILES)
	$(CXX) $(CXXFLAGS) $(EXTRA_FLAGS) -c $< -o $@

srcs/Config.o: srcs/Config.cpp $(HEADER_FILES)
	$(CXX) $(CXXFLAGS) $(EXTRA_FLAGS) -c $< -o $@

srcs/Tokenizer.o: srcs/Tokenizer.cpp $(HEADER_FILES)
	$(CXX) $(CXXFLAGS) $(EXTRA_FLAGS) -c $< -o $@

srcs/utils.o: srcs/utils.cpp $(HEADER_FILES)
	$(CXX) $(CXXFLAGS) $(EXTRA_FLAGS) -c $< -o $@

srcs/ConfigParserError.o: srcs/ConfigParserError.cpp $(HEADER_FILES)
	$(CXX) $(CXXFLAGS) $(EXTRA_FLAGS) -c $< -o $@

srcs/Server.o: srcs/Server.cpp $(HEADER_FILES)
	$(CXX) $(CXXFLAGS) $(EXTRA_FLAGS) -c $< -o $@

srcs/Client.o: srcs/Client.cpp $(HEADER_FILES)
	$(CXX) $(CXXFLAGS) $(EXTRA_FLAGS) -c $< -o $@

srcs/ServerManager.o: srcs/ServerManager.cpp $(HEADER_FILES)
	$(CXX) $(CXXFLAGS) $(EXTRA_FLAGS) -c $< -o $@



clean:
	@echo "Cleaning object files..."
	@rm -f $(OBJS) $(OBJECT_FILES)

fclean: clean
	@rm -f $(NAME) $(NAME_TEST)
	@echo "Performed full clean"
	
re: fclean all

.PHONY: all test clean fclean re