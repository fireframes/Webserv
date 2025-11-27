#include "utils.hpp"

bool ft_is_space_nl_tab(char c)
{
    return (c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\f' || c == '\v');
}

bool ft_isdigit(char c)
{
    return (c >= '0' && c <= '9');
}

bool ft_isalpha(char c)
{
    return ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z'));
}

bool my_isalnum(char c)
{
    return (ft_isalpha(c) || ft_isdigit(c));
}

int ft_atoi(const std::string& str)
{
    int 	result = 0;
    bool 	negative = false;
    size_t 	i = 0;
    
    while (i < str.length() && ft_is_space_nl_tab(str[i]))
        i++;
    if (i < str.length() && (str[i] == '+' || str[i] == '-'))
	{
        negative = (str[i] == '-');
        i++;
    }
    while (i < str.length() && ft_isdigit(str[i]))
	{
        result = result * 10 + (str[i] - '0');
        i++;
    }
    
    return (negative ? -result : result);
}

std::string ft_to_string(int value)
{
    std::ostringstream oss;
    oss << value;
    return oss.str();
}

void	*ft_memset(void *s, int c, unsigned int n)
{
	unsigned int	index;
	char			*p;

	index = 0;
	p = (char *)s;
	while (index < n)
	{
		*(p + index) = c;
		index++;
	}
	return (s);
}