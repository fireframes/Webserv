#ifndef CONFIGPARSER_HPP
# define CONFIGPARSER_HPP

# include <string>
# include <vector>
# include "Config.hpp"
# include "ConfigParserError.hpp"
# include "Tokenizer.hpp"
# include "Location.hpp"

class ConfigParser
{
	private:
		std::vector<Token>	tokens_;
		size_t 				current_pos_;
		
		const Token& currentToken();
		void nextToken();
		void expectToken(TokenType expected_type);
		void expectToken(const std::string& expected_value);
		int parseInt();
		std::string parseString();
		bool hasMoreTokens();
		
		Config parseConfig();
		ServerConfig parseServerBlock();
		Location parseLocationBlock();
    	void parseServerDirective(ServerConfig& server);

	public:
		ConfigParser();
		Config parseConfigFile(const std::string& filename);
		Config parseConfigString(const std::string& config_text);
};

#endif