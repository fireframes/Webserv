#ifndef CLIENT_HPP
#define CLIENT_HPP

#include <string>

class Client
{
private:
    int         _fd;
    std::string _buffer;

public:
    Client(int fd);
    ~Client();

    int getFd() const;
    void appendData(const std::string& data);
    std::string& getBuffer();
};

#endif
