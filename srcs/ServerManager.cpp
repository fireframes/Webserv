#include "ServerManager.hpp"
#include "ServerConfig.hpp"
#include <iostream>

ServerManager::ServerManager(Config &config) : size_(config.getSize())
{
	const	std::vector<ServerConfig>& configs = config.getServers();

	for (size_t i = 0; i < config.getSize(); i++)
	{
		const ServerConfig &sc = configs[i];

		Server	server(sc.getHost(), sc.getPort(), sc.getRoot(), sc.getIndex());
		try
		{
			server.init();
		}
		catch(const std::exception& e)
		{
			std::cerr << e.what() << '\n';
		}
		servers_.push_back(server);
	}
}

void	ServerManager::run()
{

}