#include "ConfigParser.hpp"
#include "ServerManager.hpp"
#include <iostream>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>

Config loadConfiguration(const std::string& config_file)
{
    std::cout << "Loading configuration from: " << config_file << std::endl;
    ConfigParser parser;
    Config config = parser.parseConfigFile(config_file);
    const std::vector<ServerConfig>& servers = config.getServers();
    if (servers.empty())
	{
        std::cerr << "Error: No servers configured" << std::endl;
        exit(EXIT_FAILURE);
    }
    return (config);
}

std::string generateHttpResponse(const ServerConfig& server_config)
{
    std::string response_body = "<!DOCTYPE html>\n<html>\n<head>\n<title>Webserv Test</title>\n</head>\n<body>\n";
    response_body += "<h1>Configuration Parser Test</h1>\n";
    response_body += "<p><strong>Port:</strong> " + ft_to_string(server_config.getPort()) + "</p>\n";
    response_body += "<p><strong>Root:</strong> " + server_config.getRoot() + "</p>\n";
    response_body += "<p><strong>Index:</strong> " + server_config.getIndex() + "</p>\n";
    response_body += "<p><strong>Host:</strong> " + server_config.getHost() + "</p>\n";
    response_body += "<p style='color: green;'> Configuration parsing successful!</p>\n";
    response_body += "</body>\n</html>\n";
    std::string http_response = "HTTP/1.1 200 OK\r\nContent-Type: text/html\r\nContent-Length: ";
    http_response += ft_to_string(response_body.length());
    http_response += "\r\n\r\n";
    http_response += response_body;
    return (http_response);
}

int createAndSetupSocket(int port)
{
    int ssock_fd;
    struct sockaddr_in address;
    
    ssock_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (!ssock_fd)
	{
        perror("Create socket error");
        exit(EXIT_FAILURE);
    }
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(port);
    memset(address.sin_zero, '\0', sizeof address.sin_zero);
    if (bind(ssock_fd, (struct sockaddr *)&address, sizeof(address)) < 0)
	{
        perror("Bind error");
        exit(EXIT_FAILURE);
    }
    if (listen(ssock_fd, 10) < 0)
	{
        perror("Listen error");
        exit(EXIT_FAILURE);
    }
    return (ssock_fd);
}

void printServerStatus(int port)
{
    std::cout << "Server started!" << std::endl;
    std::cout << "Listening on http://localhost:" << port << std::endl;
    std::cout << "Pages to be tested if needed:" << std::endl;
    std::cout << "  curl http://localhost:" << port << "/" << std::endl;
    std::cout << "  curl http://localhost:" << port << "/static/" << std::endl;
    std::cout << "  curl http://localhost:" << port << "/images/" << std::endl;
    std::cout << "  curl http://localhost:" << port << "/downloads/" << std::endl;
    std::cout << "Press Ctrl+C to stop" << std::endl;
    std::cout << std::endl;
}

void handleRequest(int new_sock, const std::string& response)
{
    char buffer[30000] = {0};
    long valread;
    
    valread = read(new_sock, buffer, 30000);
    if (valread > 0)
	{
        std::string request(buffer);
        size_t first_line_end = request.find('\n');
        if (first_line_end != std::string::npos)
            std::cout << "request: " << request.substr(0, first_line_end) << std::endl;
    }
    write(new_sock, response.c_str(), response.length());
    close(new_sock);
}

void printLocationConfig(const LocationConfig& loc)
{
    std::cout << "  Location: " << loc.getPath() << std::endl;
    std::cout << "    Root: " << loc.getRoot() << std::endl;
    std::cout << "    Autoindex: " << (loc.isAutoindex() ? "on" : "off") << std::endl;
    
    const std::vector<std::string>& methods = loc.getAllowedMethods();
    if (!methods.empty())
    {
        std::cout << "    Allowed methods: ";
        for (size_t i = 0; i < methods.size(); i++)
        {
            std::cout << methods[i];
            if (i < methods.size() - 1)
                std::cout << ", ";
        }
        std::cout << std::endl;
    }
    else
    {
        std::cout << "    Allowed methods: ALL (default)" << std::endl;
    }
}

void printErrorPages(const ServerConfig& server)
{
    const std::map<int, std::string>& error_pages = server.getErrorPages();
    if (!error_pages.empty())
    {
        std::cout << "  Error pages:" << std::endl;
        for (std::map<int, std::string>::const_iterator it = error_pages.begin(); 
             it != error_pages.end(); ++it)
        {
            std::cout << "    " << it->first << " -> " << it->second << std::endl;
        }
    }
    else
    {
        std::cout << "  Error pages: None configured (using defaults)" << std::endl;
    }
}

int main(int argc, char **argv)
{
	Config config;
	std::string http_response;
	std::vector<ServerConfig> allServerConfig;
	
    // Default configuration file
    std::string config_file = "siege_with_locations.conf";
    if (argc > 1)
	config_file = argv[1];
	
    try
	{
		// Load and parse configuration
        config = loadConfiguration(config_file);
		allServerConfig = config.getServers();
		// for (size_t i = 0; i < allServerConfig.size(); i++)
		// {
		// 	std::cout << "\nServer " << i + 1 << ":" << std::endl;
		// 	std::cout << "  Port: " << allServerConfig[i].getPort() << std::endl;
		// 	std::cout << "  Host: " << allServerConfig[i].getHost() << std::endl;
		// 	printErrorPages(allServerConfig[i]);
		// 	std::cout << "\n  Locations:" << std::endl;
		// 	const std::vector<LocationConfig>& locations = allServerConfig[i].getLocations();
		// 	for (size_t j = 0; j < locations.size(); j++)
		// 	{
		// 		//printLocationConfig(locations[j]);
		// 	}
		// }

		std::vector<ServerConfig>& configs = config.getServers();
		std::vector<Server *> servers_;

		for (size_t i = 0; i < config.getSize(); i++)
		{
			ServerConfig &sc = configs[i];

			Server	*serptr = new Server(sc.getHost(), sc.getPort(), sc.getRoot(), sc.getIndex());
			try
			{
				serptr->init();
			}
			catch(const std::exception& e)
			{
				std::cerr << e.what() << '\n';
			}
			servers_.push_back(serptr);
		}
		for (int i = 0; i < 3; ++i)
		{
			std::cout << "port = " << servers_[i]->getPort() << std::endl;
		}
		ServerManager server(servers_);
		server.run();
        
        // Generate HTTP response
        //http_response = generateHttpResponse(server_config);
        
        // Setup socket
       	// int port = g_server_config.getPort();
       	// int ssock_fd = createAndSetupSocket(port);
        //printServerStatus(port);
        
        // Server variables
        // int new_sock;
        // struct sockaddr_in address;
        // int addrlen = sizeof(address);
        
        // // Main server loop
        // while (1)
		// {
        //     if ((new_sock = accept(ssock_fd, (struct sockaddr *)&address, (socklen_t *)&addrlen)) < 0)
		// 	{
        //         perror("Accept error");
        //         exit(EXIT_FAILURE);
        //     }
        //     handleRequest(new_sock, g_http_response);
        // }
    } catch (const ConfigError& e) {
        std::cerr << "Configuration Error on line " << e.getLine()
                  << ": " << e.getMessage() << std::endl;
        return 1;
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }
    return (0);
}
