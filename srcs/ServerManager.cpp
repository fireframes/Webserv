#include "ServerManager.hpp"
#include "ServerConfig.hpp"
#include <iostream>

ServerManager::ServerManager(Config &config) : size_(config.getSize()), epollFD_(-1)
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

// void ServerManager::run() {
//     epollFd_ = epoll_create(1024);
//     if (epollFd_ == -1)
//         throw std::runtime_error("epoll_create failed");

//     set_fd_cloexec(epollFd_);

//     // Register all server listening sockets
//     for (size_t i = 0; i < servers_.size(); ++i) {
//         int fd = servers_[i]->getFd();

//         struct epoll_event ev;
//         memset(&ev, 0, sizeof(ev));
//         ev.events = EPOLLIN;   // level-triggered
//         ev.data.fd = fd;

//         if (epoll_ctl(epollFd_, EPOLL_CTL_ADD, fd, &ev) == -1)
//             throw std::runtime_error("epoll_ctl ADD listen fd failed");
//     }

//     std::cout << "ServerManager running with epoll (level-triggered)." << std::endl;

//     struct epoll_event events[MAX_EVENTS];

//     while (true) {
//         int nfds = epoll_wait(epollFd_, events, MAX_EVENTS, -1);
//         if (nfds < 0) {
//             if (errno == EINTR) continue;
//             perror("epoll_wait");
//             break;
//         }

//         for (int i = 0; i < nfds; ++i) {
//             int fd = events[i].data.fd;
//             uint32_t e = events[i].events;

//             // 1) Check if it's a listening socket
//             bool serverSocket = false;
//             for (size_t s = 0; s < servers_.size(); ++s) {
//                 if (fd == servers_[s]->getFd()) {
//                     // Accept one client (level-triggered → safe)
//                     int clientFd = servers_[s]->acceptClient();
//                     if (clientFd != -1) {
//                         struct epoll_event cev;
//                         memset(&cev, 0, sizeof(cev));
//                         cev.events = EPOLLIN; // level-triggered
//                         cev.data.fd = clientFd;

//                         epoll_ctl(epollFd_, EPOLL_CTL_ADD, clientFd, &cev);
//                     }
//                     serverSocket = true;
//                     break;
//                 }
//             }
//             if (serverSocket) continue;

//             // 2) It's a client socket
//             for (size_t s = 0; s < servers_.size(); ++s) {
//                 Server* srv = servers_[s];
//                 std::vector<Client*>& clients = srv->getClients();

//                 for (size_t c = 0; c < clients.size(); ++c) {
//                     Client* client = clients[c];

//                     if (client->getFd() == fd) {
//                         // check error/hangup
//                         if (e & (EPOLLERR | EPOLLHUP)) {
//                             epoll_ctl(epollFd_, EPOLL_CTL_DEL, fd, 0);
//                             srv->closeClient(client);
//                             break;
//                         }

//                         if (e & EPOLLIN) {
//                             bool alive = srv->handleClient(client);

//                             if (!alive) {
//                                 // client closed inside handleClient
//                                 epoll_ctl(epollFd_, EPOLL_CTL_DEL, fd, 0);
//                             }
//                         }
//                         break;
//                     }
//                 }
//             }
//         }
//     }

//     close(epollFd_);
//     epollFd_ = -1;
// }

static	void	set_fd_cloexec(int fd)
{
	int	flag = fcntl(fd, F_GETFD, 0);
	
	if (flag == -1)
	{
		perror("fcntl(F_GETFD)");
		return ;
	}
	fcntl(fd, F_SETFD, flag | FD_CLOEXEC);
}

void	ServerManager::run()
{
	epollFD_ = epoll_create(1024);
	if (epollFD_ == -1)
		throw std::runtime_error("epoll_create failed");

	set_fd_cloexec(epollFD_);

	for (size_t i = 0; i < size_; ++i)
	{
		int fd = servers_[i]->getFD();
		struct epoll_event ev;
		memset(&ev, 0, sizeof(ev));
		ev.events = EPOLLIN;
		ev.data.fd = fd;

		if (epoll_ctl(epollFD_, EPOLL_CTL_ADD, fd, &ev) == -1)
			throw std::runtime_error("epoll_ctl ADD listen fd failed");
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
						memset(&cev, 0, sizeof(cev));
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
					if (client->getFD() == fd)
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
					}
					break ;
				}
			}
		}
	}
	close(epollFD_);
	epollFD_ = -1;
}