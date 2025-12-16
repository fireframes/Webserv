#include "Server.hpp"
#include <iostream>
#include <unistd.h>
#include <cstring>
#include <cerrno>
#include <arpa/inet.h>
#include <sys/select.h>

Server::Server(const std::string &host, int port, const std::string &root, const std::string &index, const ServerConfig& serverconfig) : _host(host), _port(port), _root(root), _index(index), _serverFd(-1), _serverconfig(serverconfig) {}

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
    // if (newFd < 0)
	// {
    //     std::cerr << "accept() failed" << std::endl;
    //     return (-1);
    // }

    Client* newClient = new Client(newFd);
    _clients.push_back(newClient);
    std::cout << "New connection accepted (fd=" << newFd << ")" << std::endl;
	return (newFd);
}

// In Server.cpp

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
    // Note: In a real server, you should check if the request is complete (\r\n\r\n) before parsing
    ParseResult res = request.parseRequest(client->getData());
    
    if (res != SUCCESS) {
        // If parsing incomplete or failed, you might want to wait for more data or send error
        // For now, let's assume we proceed or return if critical error
        if (res == BAD_REQUEST_400) {
             // Send 400 response and close
             return 0;
        }
        // If just incomplete, return 1 to keep connection alive
        return 1;
    }

    std::string path = request.getPath();
    
    // --- 1. FIND MATCHING LOCATION (The missing logic) ---
    std::vector<Location>& locations = _serverconfig.getLocations();
    std::vector<Location>::iterator matched_loc = locations.end();
    size_t best_match_len = 0;

    for (std::vector<Location>::iterator it = locations.begin(); it != locations.end(); ++it) {
        std::string loc_path = it->getPath();
        // Check if request path starts with location path
        if (path.find(loc_path) == 0) {
            if (loc_path.length() > best_match_len) {
                best_match_len = loc_path.length();
                matched_loc = it;
            }
        }
    }

    // If no location found, might default to a root location or return 404
    if (matched_loc == locations.end()) {
        std::cout << "No matching location found for " << path << std::endl;
        // Build 404 response...
        return 0;
    }

    // --- 2. CHECK FOR CGI ---
    // Check if the file extension matches the location's allowed CGI extensions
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
        // Construct full path: Root + (Path - LocationPath) OR Root + Path depending on config
        // Simple mapping for now:
        std::string full_path = matched_loc->getRootLocation() + path.substr(matched_loc->getPath().length());
        
        // Safety: Ensure matched_loc has a CGI path defined
        if (matched_loc->getCgiPath().empty()) {
             std::cerr << "Error: CGI request but no cgi_path defined in config." << std::endl;
             // Send 500 Error
             return 0;
        }

        std::string script_path = full_path;
        std::cout << "Attempting to execute CGI script at: " << script_path << std::endl;
        CgiHandler* cgi = new CgiHandler(script_path);
        
        // Pass the valid iterator 'matched_loc'
        cgi->setupEnv(request, matched_loc);
        cgi->runCgi(err);

        if (err != 0) {
            delete cgi;
            // Send 500 error response
            return 0;
        }

        client->setCgiHandler(cgi);
        return 2; // Signal ServerManager to handle CGI pipes
    }

    // --- 3. STATIC FILE HANDLING ---
    HttpResponse response(request);
    response.setServer(_serverconfig);
    response.buildResponse();

    std::string resp = response.getResponse();
    send(fd, resp.c_str(), resp.size(), 0);
    closeClient(client);
    return 0;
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