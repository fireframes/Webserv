#include "ConfigParser.hpp"
#include "ServerManager.hpp"
#include <iostream>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <signal.h>

volatile sig_atomic_t g_running = 1;

void handleSignal(int signal)
{
	if (signal == SIGINT || signal == SIGTERM)
		g_running = 0;
}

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

    std::cout << "Parsed " << servers.size() << " server(s):" << std::endl;
    for (size_t i = 0; i < servers.size(); ++i)
    {
        const ServerConfig& srv = servers[i];
        std::cout << " Server #" << i + 1 << ": port=" << srv.getPort()
                  << ", host=" << srv.getHost() << ", root=" << srv.getRoot()
                  << ", index=" << srv.getIndex() << std::endl;

        const std::vector<Location>& locs = srv.getLocations();
        if (!locs.empty())
        {
            std::cout << "  Locations:" << std::endl;
            for (size_t j = 0; j < locs.size(); ++j)
            {
                const Location& L = locs[j];
                std::cout << "   - path='" << L.getPath() << "' root='" << L.getRootLocation()
                          << "' index='" << L.getIndexLocation() << "' autoindex='" << (L.getAutoindex() ? "on" : "off") << "'";

                std::vector<bool> methods = L.getMethods();
                if (methods.size() > 0)
                {
                    std::cout << " methods=[";
                    const char* names[] = {"GET", "POST", "DELETE", "PUT", "HEAD"};
                    bool first = true;
                    for (size_t m = 0; m < methods.size() && m < 5; ++m)
                    {
                        if (methods[m])
                        {
                            if (!first) std::cout << ",";
                            std::cout << names[m];
                            first = false;
                        }
                    }
                    std::cout << "]";
                }
                std::cout << std::endl;
            }
        }
        else
        {
            std::cout << "  (no locations)\n";
        }
    }
    return (config);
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

void printLocationConfig(const Location& loc)
{
    std::cout << "  Location: " << loc.getPath() << std::endl;
    std::cout << "    Root: " << loc.getRootLocation() << std::endl;
    std::cout << "    Autoindex: " << (loc.getAutoindex() ? "on" : "off") << std::endl;

    std::vector<bool> methods = loc.getMethods();
    if (!methods.empty())
    {
        std::cout << "    Allowed methods: ";
        const char* names[] = {"GET", "POST", "DELETE", "PUT", "HEAD"};
        bool first = true;
        for (size_t i = 0; i < methods.size() && i < 5; ++i)
        {
            if (methods[i])
            {
                if (!first) std::cout << ", ";
                std::cout << names[i];
                first = false;
            }
        }
        if (first) // none explicitly allowed -> treated as all
            std::cout << "GET";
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
	
    std::string config_file = "conf/siege_with_locations.conf";
	
    if (argc > 1)
		config_file = argv[1];

	signal(SIGINT, handleSignal);
	
    try
	{
        config = loadConfiguration(config_file);
		ServerManager server(config);
		server.run();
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
