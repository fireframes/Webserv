#include "Server.hpp"
#include <iostream>
#include <unistd.h>
#include <cstring>
#include <cerrno>
#include <arpa/inet.h>
#include <sys/select.h>

Server::Server(const std::string &host, int port, const std::string &root,const std::string &index, const std::string &server_name, const ServerConfig& serverconfig) : _host(host), _port(port), _root(root), _index(index), _serverName(server_name), _serverFd(-1), _serverconfig(serverconfig) 
{
    _virtual_servers.push_back(_serverconfig);
}

void Server::addServerConfig(const ServerConfig& config)
{
    _virtual_servers.push_back(config);
}

Server::~Server()
{
    if (_serverFd != -1)
        close(_serverFd);

    for (size_t i = 0; i < _clients.size(); i++)
	{
        close(_clients[i]->getFd());
        delete _clients[i];
    }
}

void Server::init()
{
    _serverFd = socket(AF_INET, SOCK_STREAM, 0);
    if (_serverFd < 0)
        throw std::runtime_error("socket() failed");

    int opt = 1;
    if (setsockopt(_serverFd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0)
        throw std::runtime_error("setsockopt() failed");

    ft_memset(&_addr, 0, sizeof(_addr));
    _addr.sin_family = AF_INET;
    _addr.sin_addr.s_addr = INADDR_ANY;
    _addr.sin_port = htons(_port);

    if (bind(_serverFd, (struct sockaddr*)&_addr, sizeof(_addr)) < 0)
        throw std::runtime_error("bind() failed");

    if (listen(_serverFd, 10) < 0)
        throw std::runtime_error("listen() failed");

    std::cout << "Server listening on port " << _port << "..." << std::endl;
	std::cout << "Server's Host " << _host << "..." << std::endl;
	std::cout << "Server's Name " << _serverName << "..." << std::endl;
	std::cout << "Server's Root " << _root << "..." << std::endl;
	std::cout << "Server's Index " << _index << "..." << std::endl;
	_serverconfig.setErrorPage(404, "/404.html");
	_serverconfig.setErrorPage(403, "/403.html");
	_serverconfig.setErrorPage(500, "/500.html");
}

int Server::acceptClient()
{
    int newFd;
    struct sockaddr_in clientAddr;
    socklen_t addrlen = sizeof(clientAddr);

    newFd = accept(_serverFd, (struct sockaddr*)&clientAddr, &addrlen);

    Client* newClient = new Client(newFd);
    _clients.push_back(newClient);
    std::cout << "New connection accepted (fd=" << newFd << ")" << std::endl;
	return (newFd);
}

int Server::handleClient(Client* client)
{
    char buf[300000];
    ft_memset(buf, 0, sizeof(buf));

    int fd = client->getFd();
    int n = recv(fd, buf, sizeof(buf), 0);

    if (n <= 0) {
        if (n < 0 && (errno == EAGAIN || errno == EWOULDBLOCK)) return 1;
        std::cout << "[Server] Client closed: FD=" << fd << std::endl;
        closeClient(client);
        return 0;
    }

    // Append data to client buffer
    client->appendData(std::string(buf, n));

    // Parse the request
    HttpRequest request;
    ParseResult res = request.parseRequest(client->getData());
    
    if (res != SUCCESS) {
        if (res == BAD_REQUEST_400) {
             return 0;
        }
        return 1;
    }
    
    // std::cout << "REQUEST DEBUG INFO" << std::endl;
    // request.printDebug();

    std::string path = request.getPath();
    
    // --- 0. SELECT SERVER CONFIG ---
    ServerConfig* match_config = &_serverconfig;
    std::string host_header = request.getHeader("Host");
    if (!host_header.empty()) {
        size_t colon_pos = host_header.find(':');
        if (colon_pos != std::string::npos) {
            host_header = host_header.substr(0, colon_pos);
        }
        for (size_t i = 0; i < _virtual_servers.size(); ++i) {
             if (_virtual_servers[i].getServerName() == host_header) {
                 match_config = &_virtual_servers[i];
                 break;
             }
        }
    }

    // --- 1. FIND MATCHING LOCATION ---
    std::vector<Location>& locations = match_config->getLocations();
    Location* matched_loc = NULL;
    size_t best_match_len = 0;

    for (size_t i = 0; i < locations.size(); ++i) {
        std::string loc_path = locations[i].getPath();
        // Check if request path starts with location path
        if (path.find(loc_path) == 0) {
            // Ensure proper boundary matching
            if (loc_path == "/" || path.length() == loc_path.length() || 
                path[loc_path.length()] == '/') {
                if (loc_path.length() > best_match_len) {
                    best_match_len = loc_path.length();
                    matched_loc = &locations[i];
                }
            }
        }
    }

    // --- 2. CHECK FOR CGI (only if location was found) ---
    if (matched_loc != NULL) {
        std::string extension = "";
        size_t dot_pos = path.find_last_of(".");
        if (dot_pos != std::string::npos) {
            extension = path.substr(dot_pos);
        }

        bool is_cgi = false;
        std::vector<std::string> cgi_exts = matched_loc->getCgiExtension();
        for (size_t i = 0; i < cgi_exts.size(); ++i) {
            if (cgi_exts[i] == extension) {
                is_cgi = true;
                break;
            }
        }

        if (is_cgi) 
        {
            short err = 0;
            std::string full_path = matched_loc->getRootLocation() + path;
            std::cout << "CGI request detected for " << full_path << std::endl;
            
            if (matched_loc->getCgiPath().empty()) {
                std::cerr << "Error: CGI request but no cgi_path defined in config." << std::endl;
                // Fall through to static handling which will return 500
            } else {
                std::string script_path = full_path;
                
                // Check if CGI script file exists
                std::ifstream script_file(script_path.c_str());
                if (!script_file.good()) {
                    std::cerr << "CGI script not found: " << script_path << std::endl;
                    // Fall through to static handling which will return 404
                } else {
                    script_file.close();
                    std::cout << "Attempting to execute CGI script at: " << script_path << std::endl;
                    CgiHandler* cgi = new CgiHandler(script_path);
                
                    // Convert pointer back to iterator for setupEnv
                    std::vector<Location>::iterator it = locations.begin();
                    std::advance(it, matched_loc - &locations[0]);
                    cgi->setupEnv(request, it);
                    cgi->runCgi(err);

                    if (err != 0) {
                        delete cgi;
                        // Fall through to static handling which will return 500
                    } else {
                        client->setCgiHandler(cgi);
                        return 2; // Signal ServerManager to handle CGI pipes
                    }
                }
            }
        }
    }

    // --- 3. STATIC FILE HANDLING (handles both matched and unmatched locations) ---
    // If no location matched, HttpResponse will handle it and return 404
    HttpResponse response(request);
    response.setServer(*match_config);
    response.buildResponse();

    std::string resp = response.getResponse();
    
    // BUFFERING THE RESPONSE
    client->appendResponse(resp);
    
    // Concise Request Logging
    std::string method = request.getMethod();
    std::string target = request.getTarget();
    int status = response.getStatusCode();
    std::string statusStr = HttpResponse::statusCodeString(status);
    
    std::string color;
    if (status >= 400)
        color = "\033[1;31m";
    else if (status >= 300)
        color = "\033[1;33m";
    else
        color = "\033[1;32m";

    std::string reset = "\033[0m";
    
    std::cout << "[" << method << "] " << target << " -> " << color << status << " " << statusStr << reset << std::endl;

    // Signal to ServerManager that we want to WRITE now (return 3)
    // We do NOT close the client here anymore, unless it's an error.
    // The client will be closed after writing is done (or keep-alive).
    // For now, let's assume close-after-write for simplicity in this refactor step, 
    // but the actual closing happens in handleWrite when buffer is empty.
    
    return 3; 
}

int Server::handleWrite(Client* client)
{
    std::string& buffer = client->getResponseBuffer();
    if (buffer.empty()) {
        return 0; // Nothing to write
    }

    ssize_t bytes_sent = send(client->getFd(), buffer.c_str(), buffer.size(), 0);

    if (bytes_sent < 0) {
        if (errno == EAGAIN || errno == EWOULDBLOCK) {
            return 1; // Try again later
        }
        std::cerr << "send() failed: " << strerror(errno) << std::endl;
        closeClient(client);
        return 0; // Error / Closed
    }

    if (bytes_sent > 0) {
        // Remove sent bytes from buffer
        buffer.erase(0, bytes_sent);
    }

    if (buffer.empty()) {
        // Done writing response
        // TODO: Handle keep-alive here if supported. For now, close as per original logic.
        closeClient(client);
        return 0; // Done / Closed
    }

    return 1; // Still have data to write
}

void Server::closeClient(Client* client)
{
    int fd = client->getFd();
    close(fd);
    for (std::vector<Client*>::iterator it = _clients.begin(); it != _clients.end(); ++it)
	{
        if (*it == client) {
            delete *it;
            _clients.erase(it);
            break;
        }
    }
}

int	Server::getFD()
{
	return _serverFd;
}

int Server::getPort()
{
	return _port;
}
