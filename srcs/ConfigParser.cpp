#include "ConfigParser.hpp"
#include "utils.hpp"
#include <sstream>
#include <fcntl.h>
#include <unistd.h>

static std::string read_config_file(const std::string& filename)
{
	int fd = open(filename.c_str(), O_RDONLY);

	if (fd == -1)
		return "";
	std::string result;
	char buffer[4096];
	ssize_t bytes_read;
	while ((bytes_read = read(fd, buffer, sizeof(buffer))) > 0)
		result.append(buffer, bytes_read);
	close(fd);
	return (result);
}

ConfigParser::ConfigParser() : current_pos_(0) {}

const Token& ConfigParser::currentToken()
{
	if (current_pos_ >= tokens_.size())
	{
		static Token eof_token(EOF_TOKEN, "", 0);
		return eof_token;
	}
	return (tokens_[current_pos_]);
}

void ConfigParser::nextToken()
{
	if (current_pos_ < tokens_.size())
		current_pos_++;
}

void ConfigParser::expectToken(TokenType expected_type)
{
	if (currentToken().type != expected_type)
	{
		std::string msg;
		if (expected_type == LBRACE)
			msg = "Expected '{' after directive name";
		else if (expected_type == RBRACE)
			msg = "Expected '}' to close block (check for missing semicolons)";
		else if (expected_type == SEMICOLON)
			msg = "Expected ';' after directive value";
		else if (expected_type == NUMBER)
			msg = "Expected number (e.g., port 8080)";
		else
			msg = "Syntax error in configuration";

		if (currentToken().type == EOF_TOKEN)
			msg += " but reached end of file";
		else
			msg += " but found '" + currentToken().value + "'";

		throw ConfigError(msg, currentToken().line_number);
	}
}

void ConfigParser::expectToken(const std::string& expected_value)
{
	if (currentToken().value != expected_value)
	{
		std::ostringstream oss;
		oss << "Expected '" << expected_value << "' but found '" << currentToken().value << "'";
		throw ConfigError(oss.str(), currentToken().line_number);
	}
}

int ConfigParser::parseInt()
{
	expectToken(NUMBER);
	int value = ft_atoi(currentToken().value);
	nextToken();
	return (value);
}

std::string ConfigParser::parseString()
{
	if (currentToken().type != STRING && currentToken().type != IDENTIFIER)
		throw ConfigError("Expected string value", currentToken().line_number);
	std::string value = currentToken().value;
	nextToken();
	return (value);
}

bool ConfigParser::hasMoreTokens()
{
	return (current_pos_ < tokens_.size() && currentToken().type != EOF_TOKEN);
}

Config ConfigParser::parseConfig()
{
	Config config;

	if (!hasMoreTokens())
		throw ConfigError("Empty configuration file - add a server block like: server { listen 8080; }", 1);

	while (hasMoreTokens())
	{
		if (currentToken().value == "server")
		{
			ServerConfig server = parseServerBlock();
			config.addServer(server);
		}
		else
		{
			throw ConfigError("Only 'server' blocks allowed at top level, found '" +
							currentToken().value + "'", currentToken().line_number);
		}
	}
	return (config);
}

ServerConfig ConfigParser::parseServerBlock()
{
	expectToken("server");
	nextToken();
	expectToken(LBRACE);
	nextToken();
	ServerConfig server;
	bool has_listen = false;

	while (hasMoreTokens() && currentToken().type != RBRACE)
	{
		if (currentToken().value == "listen")
			has_listen = true;
		parseServerDirective(server);
	}
	if (!has_listen)
		throw ConfigError("Server block missing required 'listen' directive", currentToken().line_number);
	expectToken(RBRACE);
	nextToken();
	return (server);
}

Location ConfigParser::parseLocationBlock()
{
	expectToken("location");
	nextToken();

	std::string path = parseString();
	if (path.empty())
		throw ConfigError("Location block requires a path (e.g., /, /static, /images)",
						currentToken().line_number);

	Location location(path);
	expectToken(LBRACE);
	nextToken();

	while (hasMoreTokens() && currentToken().type != RBRACE)
	{
		if (currentToken().value == "root")
		{
			nextToken();
			std::string root = parseString();
			if (root.empty())
				throw ConfigError("Root directive in location requires a path", currentToken().line_number);
			location.setRoot(root);
			expectToken(SEMICOLON);
			nextToken();
		}
		else if (currentToken().value == "alias")
		{
			nextToken();
			std::string alias = parseString();
			if (alias.empty())
				throw ConfigError("Alias directive requires a path", currentToken().line_number);
			location.setAlias(alias);
			expectToken(SEMICOLON);
			nextToken();
		}
		else if (currentToken().value == "index")
		{
			nextToken();
			if (currentToken().type == SEMICOLON)
				throw ConfigError("Index directive needs at least one filename", currentToken().line_number);

			std::string first_index = parseString();
			location.setIndex(first_index);

			while (hasMoreTokens() && currentToken().type != SEMICOLON)
			{
				// Note: If your Location class supports multiple indices, add them here.
				// Currently setIndex overwrites, which is fine for simple setups.
				parseString();
			}

			expectToken(SEMICOLON);
			nextToken();
		}
		else if (currentToken().value == "autoindex")
		{
			nextToken();
			std::string value = parseString();
			if (value != "on" && value != "off" && value != "true" && value != "false")
				throw ConfigError("Autoindex must be 'on', 'off', 'true', or 'false', not '" +
								value + "'", currentToken().line_number);
			location.setAutoindex(value == "on" || value == "true");
			expectToken(SEMICOLON);
			nextToken();
		}
		else if (currentToken().value == "return")
		{
			nextToken();
			std::string return_path = parseString();
			if (return_path.empty())
				throw ConfigError("Return directive requires a URL path", currentToken().line_number);
			location.setReturn(return_path);
			expectToken(SEMICOLON);
			nextToken();
		}
		else if (currentToken().value == "client_max_body_size")
		{
			nextToken();
			int size = parseInt();
			if (size < 0)
				throw ConfigError("max_body_size must be a positive number", currentToken().line_number);
			location.setMaxBodySize(static_cast<size_t>(size));
			expectToken(SEMICOLON);
			nextToken();
		}
		else if (currentToken().value == "upload_enable")
		{
			nextToken();
			std::string value = parseString();
			if (value != "on" && value != "off" && value != "true" && value != "false")
				throw ConfigError("upload_enable must be 'on', 'off', 'true', or 'false', not '" +
								value + "'", currentToken().line_number);
			location.setUploadEnable(value == "on" || value == "true");
			expectToken(SEMICOLON);
			nextToken();
		}
		else if (currentToken().value == "upload_store")
		{
			nextToken();
			std::string store_path = parseString();
			if (store_path.empty())
				throw ConfigError("upload_store directive requires a directory path", currentToken().line_number);
			location.setUploadStore(store_path);
			expectToken(SEMICOLON);
			nextToken();
		}
		else if (currentToken().value == "allowed_methods")
		{
			nextToken();
			if (currentToken().type == SEMICOLON)
				throw ConfigError("allowed_methods directive requires at least one HTTP method",
								currentToken().line_number);

			std::vector<bool> methods(3, false);

			while (hasMoreTokens() && currentToken().type != SEMICOLON) {
				std::string method = parseString();
				std::string upper_method = method;
				for (size_t i = 0; i < upper_method.length(); i++) {
					if (upper_method[i] >= 'a' && upper_method[i] <= 'z')
						upper_method[i] = upper_method[i] - 'a' + 'A';
				}

				if (upper_method == "GET") methods[0] = true;
				else if (upper_method == "POST") methods[1] = true;
				else if (upper_method == "DELETE") methods[2] = true;
				else throw ConfigError("Invalid HTTP method '" + method + "'", currentToken().line_number);
			}
			location.setMethods(methods);
			expectToken(SEMICOLON);
			nextToken();
		}
		else if (currentToken().value == "deny")
		{
			nextToken();
			if (currentToken().value != "all")
				throw ConfigError("deny directive only supports 'all' currently", currentToken().line_number);
			std::vector<bool> methods(3, false);
			location.setMethods(methods);
			nextToken();
			expectToken(SEMICOLON);
			nextToken();
		}
		// --- CGI EXTENSION PARSING ---
		else if (currentToken().value == "cgi_extension")
		{
			nextToken();
			if (currentToken().type == SEMICOLON)
				throw ConfigError("cgi_extension directive requires at least one extension", currentToken().line_number);

			while (hasMoreTokens() && currentToken().type != SEMICOLON)
			{
				location.addCgiExtension(parseString());
			}
			expectToken(SEMICOLON);
			nextToken();
		}
		// --- CGI PATH PARSING ---
		else if (currentToken().value == "cgi_path")
		{
			nextToken();
			if (currentToken().type == SEMICOLON)
				throw ConfigError("cgi_path directive requires at least one path", currentToken().line_number);

			while (hasMoreTokens() && currentToken().type != SEMICOLON)
			{
				location.addCgiPath(parseString());
			}
			expectToken(SEMICOLON);
			nextToken();
		}
		// ---------------------------------
		else
		{
			throw ConfigError("Unknown location directive '" + currentToken().value +
							"'. Valid: root, alias, index, autoindex, return, max_body_size, "
							"upload_enable, upload_store, allowed_methods, cgi_extension, cgi_path",
							currentToken().line_number);
		}
	}
	expectToken(RBRACE);
	nextToken();
	return (location);
}

void ConfigParser::parseServerDirective(ServerConfig& server)
{
    if (currentToken().value == "listen")
    {
        nextToken();
        int port = parseInt();
        if (port <= 0 || port > 65535)
            throw ConfigError("Port " + ft_to_string(port) + " is invalid (valid range: 1-65535)", 
                            currentToken().line_number);
        
        server.setPort(port);
        expectToken(SEMICOLON);
        nextToken();
    }
    else if (currentToken().value == "host")
    {
        nextToken();
        std::string host = parseString();
        if (host.empty())
            throw ConfigError("Host directive requires a value (e.g., 127.0.0.1 or localhost)", 
                            currentToken().line_number);
        server.setHost(host);
        expectToken(SEMICOLON);
        nextToken();
    }
    else if (currentToken().value == "root")
    {
        nextToken();
        std::string root = parseString();
        if (root.empty())
            throw ConfigError("Root directive requires a directory path (e.g., /var/www or docs/)", 
                            currentToken().line_number);
        server.setRoot(root);
        expectToken(SEMICOLON);
        nextToken();
    }
    else if (currentToken().value == "index")
    {
        nextToken();
        std::string index = parseString();
        if (index.empty())
            throw ConfigError("Index directive requires a filename (e.g., index.html)", 
                            currentToken().line_number);
        server.setIndex(index);
        expectToken(SEMICOLON);
        nextToken();
    }
    else if (currentToken().value == "client_max_body_size")
    {
        nextToken();
        int size = parseInt();
        if (size < 0)
            throw ConfigError("client_max_body_size must be a positive number", 
                            currentToken().line_number);
        server.setClientMaxBodySize(static_cast<size_t>(size)); // Use the parsed value instead of hardcoding
        expectToken(SEMICOLON);
        nextToken();
    }
    else if (currentToken().value == "error_page")
    {
        nextToken();
        
        std::vector<int> error_codes;
        while (hasMoreTokens() && currentToken().type == NUMBER)
        {
            int code = parseInt();
            if (code < 100 || code > 599)
                throw ConfigError("Error code " + ft_to_string(code) + " is invalid (valid range: 100-599)", 
                                currentToken().line_number);
            error_codes.push_back(code);
        }
        
        if (error_codes.empty())
            throw ConfigError("error_page directive requires at least one error code (e.g., 404, 500)", 
                            currentToken().line_number);
        
        std::string page_path = parseString();
        if (page_path.empty())
            throw ConfigError("error_page directive requires a file path (e.g., /errors/404.html)", 
                            currentToken().line_number);
        
        for (size_t i = 0; i < error_codes.size(); i++)
        {
            server.setErrorPage(error_codes[i], page_path);
        }
        
        expectToken(SEMICOLON);
        nextToken();
    }
	else if (currentToken().value == "server_name")
	{
		nextToken();
		std::string server_name = parseString();
        if (server_name.empty())
            throw ConfigError("Server needs a name directive requires a filename (e.g., index.html)", 
                            currentToken().line_number);
        server.setServerName(server_name);
		expectToken(SEMICOLON);
		nextToken();
	}
    else if (currentToken().value == "location")
    {
        Location location = parseLocationBlock();
        // If a location block didn't specify a root, inherit server root
        if (location.getRootLocation().empty())
            location.setRoot(server.getRoot());
        server.addLocation(location);
    }
    else
    {
        throw ConfigError("Unknown server directive '" + currentToken().value + 
                         "'. Valid directives: listen, host, root, index, client_max_body_size, error_page, location", 
                         currentToken().line_number);
    }
}

Config ConfigParser::parseConfigFile(const std::string& filename)
{
	std::string content = read_config_file(filename);

	if (content.empty())
		throw ConfigError("Cannot open config file: " + filename, 0);
	return (parseConfigString(content));
}

Config ConfigParser::parseConfigString(const std::string& config_text)
{
	Tokenizer tokenizer;
	tokens_ = tokenizer.tokenize(config_text);
	current_pos_ = 0;
	return (parseConfig());
}