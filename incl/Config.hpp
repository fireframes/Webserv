#ifndef CONFIG_HPP
# define CONFIG_HPP

# include <string>
# include <vector>
# include <map>
# include <iostream>
# include "LocationConfig.hpp"
# include "ServerConfig.hpp"

class Config
{
	private:
		std::vector<ServerConfig> servers_;
		size_t size_;

	public:
		Config();
		void addServer(const ServerConfig& server);
		const std::vector<ServerConfig>& getServers() const { return servers_; }
//    	ServerConfig* findServer(int port, const std::string& host);
		size_t	getSize() const;
};

#endif