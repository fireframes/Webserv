#include "ServerManager.hpp"
#include "ServerConfig.hpp"
#include <iostream>
#include <errno.h>
#include <cstdio>

ServerManager::ServerManager(Config& configs) : size_(configs.getSize())
{
#ifdef __linux__
	epollFD_ = -1;
#elif defined(__APPLE__) || defined(__MACH__)
	kqueueFD_ = -1;
#endif
	std::vector<ServerConfig>& config = configs.getServers();
	for (size_t i = 0; i < size_; i++)
		{
			ServerConfig &sc = config[i];

			Server	*serptr = new Server(sc.getHost(), sc.getPort(), sc.getRoot(), sc.getIndex(), config[i]);
			try
			{
				serptr->init();
			}
			catch(const std::exception& e)
			{
				std::cerr << e.what() << '\n';
			}
			servers_.push_back(serptr);
		}
}

ServerManager::~ServerManager()
{
#ifdef __linux__
	if (epollFD_ != -1)
		close(epollFD_);
#elif defined(__APPLE__) || defined(__MACH__)
	if (kqueueFD_ != -1)
		close(kqueueFD_);
#endif
}

static void	set_fd_cloexec(int fd)
{
	int	flag = fcntl(fd, F_GETFD, 0);
	
	if (flag == -1)
	{
		perror("fcntl(F_GETFD)");
		return ;
	}
	fcntl(fd, F_SETFD, flag | FD_CLOEXEC);
}

#ifdef __linux__

void ServerManager::run()
{
	epollFD_ = epoll_create(1024);
	if (epollFD_ == -1)
		throw std::runtime_error("epoll_create failed");

	set_fd_cloexec(epollFD_);
	for (size_t i = 0; i < size_; ++i)
	{
		int fd = servers_[i]->getFD();
		struct epoll_event ev;
		ft_memset(&ev, 0, sizeof(ev));
		ev.events = EPOLLIN;
		ev.data.fd = fd;

		if (epoll_ctl(epollFD_, EPOLL_CTL_ADD, fd, &ev) == -1)
		{
			perror("epoll_ctl error");
			throw std::runtime_error("epoll_ctl ADD listen fd failed");
		}
	}
	std::cout << "ServerManager running with epoll (level-triggered)." << std::endl;

	struct epoll_event events[MAX_EVENTS];

	while (1)
	{
		int	nfds = epoll_wait(epollFD_, events, MAX_EVENTS, -1);
		if (nfds < 0)
		{
			if (errno == EINTR) continue;
			perror("epoll_wait");
			break ;
		}

		for (int i = 0; i < nfds; ++i)
		{
			int fd = events[i].data.fd;
			uint32_t e = events[i].events;

			int serverSocket = 0;
			for (size_t s = 0; s < size_; ++s)
			{
				if (fd == servers_[s]->getFD())
				{
					int	clientFD = servers_[s]->acceptClient();
					if (clientFD != -1)
					{
						struct epoll_event cev;
						ft_memset(&cev, 0, sizeof(cev));
						cev.events = EPOLLIN;
						cev.data.fd = clientFD;
						epoll_ctl(epollFD_, EPOLL_CTL_ADD, clientFD, &cev);
					}
					serverSocket = 1;
					break ;
				}
			}
			if (serverSocket) continue;

			for (size_t s = 0; s < size_; ++s)
			{
				Server* srv = servers_[s];
				std::vector<Client*>& clients = srv->getClients();

				for (size_t c = 0; c < clients.size(); ++c)
				{
					Client* client = clients[c];
					if (client->getFd() == fd)
					{
						if (e & (EPOLLERR | EPOLLHUP))
						{
							epoll_ctl(epollFD_, EPOLL_CTL_DEL, fd, 0);
							srv->closeClient(client);
							break ;
						}
						if (e & EPOLLIN)
						{
							int alive = srv->handleClient(client);

							if (!alive)
								epoll_ctl(epollFD_, EPOLL_CTL_DEL, fd, 0);
						}
						break;
					}
				}
			}
		}
	}
	close(epollFD_);
	epollFD_ = -1;
}

#elif defined(__APPLE__) || defined(__MACH__)

void ServerManager::run()
{
	kqueueFD_ = kqueue();
	if (kqueueFD_ == -1)
		throw std::runtime_error("kqueue() failed");

	set_fd_cloexec(kqueueFD_);

	for (size_t i = 0; i < size_; ++i)
	{
		int fd = servers_[i]->getFD();
		std::cout << "fd = " << fd << std::endl;
		std::cout << "port = " << servers_[i]->getPort() << std::endl;
	}

	for (size_t i = 0; i < size_; ++i)
	{
		struct kevent ev;
		int fd = servers_[i]->getFD();
		
		EV_SET(&ev, fd, EVFILT_READ, EV_ADD, 0, 0, NULL);
		if (kevent(kqueueFD_, &ev, 1, NULL, 0, NULL) == -1)
		{
			perror("kevent error");
			throw std::runtime_error("kevent ADD listen fd failed");
		}
	}
	std::cout << "ServerManager running with kqueue." << std::endl;

	struct kevent events[MAX_EVENTS];

	while (1)
	{
		int nfds = kevent(kqueueFD_, NULL, 0, events, MAX_EVENTS, NULL);
		if (nfds < 0)
		{
			if (errno == EINTR) continue;
			perror("kevent");
			break;
		}

		for (int i = 0; i < nfds; ++i)
		{
			int fd = events[i].ident;
			
			int serverSocket = 0;
			for (size_t s = 0; s < size_; ++s)
			{
				if (fd == servers_[s]->getFD())
				{
					int clientFD = servers_[s]->acceptClient();
					if (clientFD != -1)
					{
						struct kevent cev;
						EV_SET(&cev, clientFD, EVFILT_READ, EV_ADD, 0, 0, NULL);
						kevent(kqueueFD_, &cev, 1, NULL, 0, NULL);
					}
					serverSocket = 1;
					break;
				}
			}
			if (serverSocket) continue;

			for (size_t s = 0; s < size_; ++s)
			{
				Server* srv = servers_[s];
				std::vector<Client*>& clients = srv->getClients();

				for (size_t c = 0; c < clients.size(); ++c)
				{
					Client* client = clients[c];
					if (client->getFd() == fd)
					{
						if (events[i].flags & EV_EOF || events[i].flags & EV_ERROR)
						{
							struct kevent delev;
							EV_SET(&delev, fd, EVFILT_READ, EV_DELETE, 0, 0, NULL);
							kevent(kqueueFD_, &delev, 1, NULL, 0, NULL);
							srv->closeClient(client);
							break;
						}
						
						if (events[i].filter == EVFILT_READ)
						{
							int alive = srv->handleClient(client);
							if (!alive)
							{
								struct kevent delev;
								EV_SET(&delev, fd, EVFILT_READ, EV_DELETE, 0, 0, NULL);
								kevent(kqueueFD_, &delev, 1, NULL, 0, NULL);
							}
						}
						break;
					}
				}
			}
		}
	}
	close(kqueueFD_);
	kqueueFD_ = -1;
}

#endif