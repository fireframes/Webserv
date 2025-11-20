#ifndef SERVERMANAGER_HPP
# define SERVERMANAGER_HPP

# include <vector>
# include <unistd.h>
# include <cstring>
# include <cerrno>
# include <stdexcept>
# include <sys/epoll.h>
# include <fcntl.h>
# include <sys/types.h>
# include "Server.hpp"
# include "Config.hpp"
# define MAX_EVENTS 1024

class ServerManager
{
	private:
		std::vector<Server *> servers_;
		const size_t size_;
		int				epollFD_;

	public:
		ServerManager(std::vector<Server *>& servers_);

		void	run();
};

#endif