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

NAME = webserver_config_parsing_test.out

CPP_COMPILER = c++
CPP_FLAGS = -Wall -Wextra -Werror -Iincl $(EXTRA_FLAGS)

SOURCE_FILES = srcs/test.cpp \
			srcs/ConfigParser.cpp \
			srcs/Config.cpp \
			srcs/Tokenizer.cpp \
			srcs/utils.cpp \
			srcs/ConfigParserError.cpp \
			srcs/Server.cpp \
			srcs/Client.cpp \
			srcs/ServerManager.cpp\
			srcs/LocationConfig.cpp

HEADER_FILES = incl/ConfigParser.hpp \
			incl/Config.hpp \
			incl/Tokenizer.hpp \
			incl/utils.hpp \
			incl/ConfigParserError.hpp \
			incl/LocationConfig.hpp \
			incl/ServerConfig.hpp \
			incl/Server.hpp \
			incl/Client.hpp \
			incl/ServerManager.hpp

OBJECT_FILES = $(patsubst %.cpp,%.o,$(SOURCE_FILES))

all: $(NAME)

$(NAME): $(OBJECT_FILES)
	$(CPP_COMPILER) $(CPP_FLAGS) $(OBJECT_FILES) -o $(NAME)

%.o: %.cpp $(HEADER_FILES)
	$(CPP_COMPILER) $(CPP_FLAGS) -c $< -o $@

clean:
	rm -f $(OBJECT_FILES)

fclean: clean
	rm -f $(NAME)

re: fclean all

.PHONY: all clean fclean re