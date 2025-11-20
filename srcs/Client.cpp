#include "Client.hpp"
#include <unistd.h>

Client::Client(int fd) : _fd(fd) {}

Client::~Client()
{
    close(_fd);
}

int Client::getFd() const
{
    return _fd;
}

void Client::appendData(const std::string& data)
{
    _buffer += data;
}

std::string& Client::getBuffer()
{
    return _buffer;
}
