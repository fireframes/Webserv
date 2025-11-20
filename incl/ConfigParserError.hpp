#ifndef CONFIGPARSER_ERROR_HPP
# define CONFIGPARSER_ERROR_HPP

# include <string>
# include <exception>

class ConfigError : public std::exception
{
	private:
		std::string	message_;
		int 		line_number_;

	public:
		ConfigError(const std::string& msg, int line) 
			: message_(msg), line_number_(line) {}
			
		virtual ~ConfigError() throw() {}
		
		virtual const char* what() const throw()
		{
			return message_.c_str();
		}
		
		int getLine() const { return line_number_; }
		const std::string& getMessage() const { return message_; }
};

#endif