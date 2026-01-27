#ifndef SERVERMANAGER_HPP
# define SERVERMANAGER_HPP

# include <vector>
# include <unistd.h>
# include <cstring>
# include <cerrno>
# include <error.h>
# include <stdexcept>
# include <fcntl.h>
# include <sys/types.h>
# include "Server.hpp"
# include "Config.hpp"
# include <sys/epoll.h>

# define MAX_EVENTS 1024

class ServerManager
{
	private:
		std::vector<Server *> servers_;
		int epollFD_;

	public:
		ServerManager(Config& config);
		~ServerManager();

		void run();
		int detect_duplicate_servers(Config& config);
};

#endif