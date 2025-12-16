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

int Server::handleClient(Client* client)
{
    char buf[300000];
    ft_memset(buf, 0, sizeof(buf));

    int fd = client->getFd();
    int n = recv(fd, buf, sizeof(buf), 0);

    if (n == 0)
	{
        std::cout << "[Server] Client closed: FD=" << fd << std::endl;
        closeClient(client);
        return (0);
    }

    if (n < 0)
	{
        if (errno == EAGAIN || errno == EWOULDBLOCK)
            return (1);
        std::cout << "[Server] recv() error on FD=" << fd << std::endl;
        closeClient(client);
        return (0);
    }
    client->appendData(std::string(buf, n));
	HttpRequest request;
	request.parseRequest(std::string(buf));
	std::cout << buf << std::endl;
	std::cout << request.getRequestLine().requestTarget << std::endl;
	HttpResponse response(request);
	response.setServer(_serverconfig);
	response.buildResponse();

	std::string resp = response.getResponse();
    send(fd, resp.c_str(), resp.size(), 0);
    closeClient(client);
    return (0);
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