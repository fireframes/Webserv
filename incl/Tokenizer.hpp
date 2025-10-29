#ifndef TOKENIZER_HPP
# define TOKENIZER_HPP

# include <string>
# include <vector>
# include "utils.hpp"

class Tokenizer
{
	private:
		std::string text_;
		size_t 		pos_;
		int 		line_;

		char current_char();
		char read_next_char();
		void advance_to_next_char();
		void skip_white_space();
		void skip_if_comment();
		std::string read_string();
		std::string read_number_or_ip();
		std::string read_identifier();

	public:
		Tokenizer();
		std::vector<Token> tokenize(const std::string& config_text);
};

#endif