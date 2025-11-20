#include "Server.hpp"
#include <iostream>
#include <unistd.h>
#include <cstring>
#include <arpa/inet.h>
#include <sys/select.h>

Server::Server(const std::string &host, int port, const std::string &root, const std::string &index) : _host(host), _port(port), _root(root), _index(index), _serverFd(-1) {}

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

    memset(&_addr, 0, sizeof(_addr));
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
}

// void Server::run()
// {
//     fd_set readfds;
//     int maxFd;

//     while (true)
// 	{
//         FD_ZERO(&readfds);
//         FD_SET(_serverFd, &readfds);
//         maxFd = _serverFd;

//         for (size_t i = 0; i < _clients.size(); i++)
// 		{
//             FD_SET(_clients[i]->getFd(), &readfds);
//             if (_clients[i]->getFd() > maxFd)
//                 maxFd = _clients[i]->getFd();
//         }

//         int activity = select(maxFd + 1, &readfds, NULL, NULL, NULL);
//         if (activity < 0)
// 		{
//             std::cerr << "select() error" << std::endl;
//             continue;
//         }

//         if (FD_ISSET(_serverFd, &readfds))
//             acceptClient();

//         for (size_t i = 0; i < _clients.size(); )
// 		{
//             Client* client = _clients[i];
//             if (FD_ISSET(client->getFd(), &readfds))
// 			{
//                 handleClient(client);
//                 // handleClient will close + remove client if needed
//                 // so don’t increment i if client was erased
//                 continue;
//             }
//             i++;
//         }
//     }
// }

int Server::acceptClient()
{
    int newFd;
    struct sockaddr_in clientAddr;
    socklen_t addrlen = sizeof(clientAddr);

    newFd = accept(_serverFd, (struct sockaddr*)&clientAddr, &addrlen);
    if (newFd < 0)
	{
        std::cerr << "accept() failed" << std::endl;
        return (-1);
    }

    Client* newClient = new Client(newFd);
    _clients.push_back(newClient);
    std::cout << "New connection accepted (fd=" << newFd << ")" << std::endl;
	return (newFd);
}

// int Server::handleClient(Client* client)
// {
//     char buffer[1024];
//     memset(buffer, 0, sizeof(buffer));

//     int bytesRead = recv(client->getFd(), buffer, sizeof(buffer) - 1, 0);
//     if (bytesRead <= 0)
// 	{
//         std::cout << "Client disconnected (fd=" << client->getFd() << ")" << std::endl;
//         closeClient(client);
//         return (0);
//     }

//     client->appendData(std::string(buffer, bytesRead));

//     // For now: just send Hello World
//     std::string response =
//         "HTTP/1.1 200 OK\r\n"
//         "Content-Type: text/plain\r\n"
//         "Content-Length: 12\r\n"
//         "\r\n"
//         "Hello World!";

//     send(client->getFd(), response.c_str(), response.size(), 0);
//     closeClient(client);
// }


int Server::handleClient(Client* client)
{
    char buf[4096];
    memset(buf, 0, sizeof(buf));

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
    const std::string resp =
        "HTTP/1.1 200 OK\r\n"
        "Content-Type: text/plain\r\n"
        "Content-Length: 12\r\n"
        "\r\n"
        "Hello World!";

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