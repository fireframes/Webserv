#ifndef SERVERMANAGER_HPP
# define SERVERMANAGER_HPP

# include <vector>
# include "Server.hpp"
# include "Config.hpp"

class ServerManager
{
	private:
		std::vector<Server> servers_;
		const size_t size_;

	public:
		ServerManager(Config &config);

		void	run();
};

#endif