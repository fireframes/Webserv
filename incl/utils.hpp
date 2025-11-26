#ifndef UTILS_HPP
# define UTILS_HPP

# include <fcntl.h>
# include <unistd.h>
# include <string>
# include <sstream>

enum TokenType
{
    IDENTIFIER,
    STRING,
    NUMBER,
    LBRACE,
    RBRACE,
    SEMICOLON,
    EOF_TOKEN
};

struct Token
{
    TokenType 	type;
    std::string value;
    int 		line_number;

    Token() : type(EOF_TOKEN), line_number(0) {}
    Token(TokenType t, const std::string& val, int line) 
        : type(t), value(val), line_number(line) {}
};

bool ft_is_space_nl_tab(char c);
bool ft_isdigit(char c);
bool ft_isalpha(char c);
bool my_isalnum(char c);
int ft_atoi(const std::string& str);
std::string ft_to_string(int value);
void	*ft_memset(void *s, int c, unsigned int n);

#endif