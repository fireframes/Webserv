#ifndef SERVER_HPP
#define SERVER_HPP

#include <vector>
#include <string>
#include <sys/socket.h>
#include <netinet/in.h>
#include "Client.hpp"
#include "utils.hpp"
#include "HttpRequest.hpp"
#include "HttpResponse.hpp"
#include "ServerConfig.hpp"


class Server
{
private:
	std::string 				_host;
	int                 		_port;
	std::string 				_root;
	std::string 				_index;
	std::string 				_serverName;
	int                 		_serverFd;
    struct sockaddr_in  		_addr;
    std::vector<Client*>		 _clients;
	ServerConfig				_serverconfig;
	std::vector<ServerConfig>	_virtual_servers;

	
	public:
    Server(const std::string& host, int port, const std::string& root, const std::string &index, const std::string &server_name, const ServerConfig& serverconfig);
    ~Server();
	
    void init();
    void addServerConfig(const ServerConfig& config);
	int getFD();
    int acceptClient();
    int handleClient(Client* client);
    int handleWrite(Client* client);
    void closeClient(Client* client);
	int getPort();

	std::vector<Client*>& getClients() { return _clients; }
};

#endif
