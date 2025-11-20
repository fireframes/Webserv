#include "Tokenizer.hpp"
#include "utils.hpp"

Tokenizer::Tokenizer() : pos_(0), line_(1) {}

char Tokenizer::current_char()
{
    if (pos_ >= text_.length()) return '\0';
    return (text_[pos_]);
}

char Tokenizer::read_next_char()
{
    if (pos_ + 1 >= text_.length()) return '\0';
    return (text_[pos_ + 1]);
}

void Tokenizer::advance_to_next_char()
{
    if (pos_ < text_.length())
	{
        if (text_[pos_] == '\n')
			line_++;
        pos_++;
    }
}

void Tokenizer::skip_white_space()
{
    while (current_char() != '\0' && ft_is_space_nl_tab(current_char()))
        advance_to_next_char();
}

void Tokenizer::skip_if_comment()
{
    if (current_char() == '#')
	{
        while (current_char() != '\0' && current_char() != '\n')
            advance_to_next_char();
    }
}

std::string Tokenizer::read_string()
{
    std::string result;
    
    if (current_char() == '"' || current_char() == '\'')
	{
        char quote = current_char();
        advance_to_next_char();
        
        while (current_char() != '\0' && current_char() != quote)
		{
            if (current_char() == '\\')
			{
                advance_to_next_char();
                if (current_char() != '\0')
				{
                    result += current_char();
                    advance_to_next_char();
                }
            }
			else
			{
                result += current_char();
                advance_to_next_char();
            }
        }
        
        if (current_char() == quote)
            advance_to_next_char();
    } 
	else 
	{
        while (current_char() != '\0' && 
               !ft_is_space_nl_tab(current_char()) &&
               current_char() != '{' && 
               current_char() != '}' && 
               current_char() != ';' &&
               current_char() != '#') 
		{
            result += current_char();
            advance_to_next_char();
        }
    }
    return (result);
}

std::string Tokenizer::read_number_or_ip()
{
    std::string result;
    while (current_char() != '\0' && 
           (ft_isdigit(current_char()) || current_char() == '.'))
	{
        result += current_char();
        advance_to_next_char();
    }
    return (result);
}

std::string Tokenizer::read_identifier()
{
    std::string result;
    while (current_char() != '\0' && 
           (my_isalnum(current_char()) || current_char() == '_' || current_char() == '-'))
	{
        result += current_char();
        advance_to_next_char();
    }
    return (result);
}

std::vector<Token> Tokenizer::tokenize(const std::string& config_text)
{
    text_ = config_text;
    pos_ = 0;
    line_ = 1;
    
    std::vector<Token> tokens;
    
    while (pos_ < text_.length())
	{
        skip_white_space();
        
        if (current_char() == '\0') 
			break;
        if (current_char() == '#')
		{
            skip_if_comment();
            continue;
        }
        int current_line = line_;
        if (current_char() == '{')
		{
            tokens.push_back(Token(LBRACE, "{", current_line));
            advance_to_next_char();
        }
        else if (current_char() == '}')
		{
            tokens.push_back(Token(RBRACE, "}", current_line));
            advance_to_next_char();
        }
        else if (current_char() == ';')
		{
            tokens.push_back(Token(SEMICOLON, ";", current_line));
            advance_to_next_char();
        }
        else if (ft_isdigit(current_char()))
		{
            std::string value = read_number_or_ip();
            if (value.find('.') != std::string::npos)
                tokens.push_back(Token(STRING, value, current_line));
            else
                tokens.push_back(Token(NUMBER, value, current_line));
        }
        else if (current_char() == '"' || current_char() == '\'')
		{
            std::string str = read_string();
            tokens.push_back(Token(STRING, str, current_line));
        }
        else if (ft_isalpha(current_char()) || current_char() == '_' || 
                 current_char() == '/' || current_char() == '.' || current_char() == '-')
		{
            std::string value = read_string();
            if (value == "server" || value == "listen" || value == "host" || 
                value == "root" || value == "index" || value == "server_name" ||
                value == "location" || value == "autoindex" || value == "error_page")
			{
                tokens.push_back(Token(IDENTIFIER, value, current_line));
            } 
			else 
                tokens.push_back(Token(STRING, value, current_line));
        }
        else
            advance_to_next_char();
    }
    tokens.push_back(Token(EOF_TOKEN, "", line_));
    return (tokens);
}