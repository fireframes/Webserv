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

// Platform-specific includes
#ifdef __linux__
# include <sys/epoll.h>
#elif defined(__APPLE__) || defined(__MACH__)
# include <sys/event.h>
# include <sys/time.h>
#endif

# define MAX_EVENTS 1024

class ServerManager
{
	private:
		std::vector<Server *> servers_;
		const size_t size_;
		
#ifdef __linux__
		int epollFD_;
#elif defined(__APPLE__) || defined(__MACH__)
		int kqueueFD_;
#endif

	public:
		ServerManager(Config& config);
		~ServerManager();

		void run();
};

#endif