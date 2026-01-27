#include "ServerManager.hpp"
#include "ServerConfig.hpp"
#include <iostream>
#include <errno.h>
#include <cstdio>
#include <fcntl.h>
#include <unistd.h>
#include <cstring>

extern volatile sig_atomic_t g_running;

int ServerManager::detect_duplicate_servers(Config& configs)
{
	std::vector<ServerConfig>& config = configs.getServers();

	for (size_t i = 0; i < configs.getSize(); i++)
	{
		ServerConfig &sc1 = config[i];
		for (size_t j = i + 1; j < configs.getSize(); j++)
		{
			ServerConfig &sc2 = config[j];
			if (sc1.getPort() == sc2.getPort())
			{
				return 1;
			}
		}
	}
	return 0;
}

ServerManager::ServerManager(Config& configs)
{
	epollFD_ = -1;
	std::vector<ServerConfig>& config = configs.getServers();
    std::map<int, Server*> port_map;

	if (detect_duplicate_servers(configs))
		throw std::runtime_error("Duplicate server configurations detected (same host and port)");

	for (size_t i = 0; i < configs.getSize(); i++)
	{
		ServerConfig &sc = config[i];
        int port = sc.getPort();

        if (port_map.find(port) != port_map.end()) {
            port_map[port]->addServerConfig(sc);
        }
        else {
            Server  *serptr = new Server(sc.getHost(), sc.getPort(), sc.getRoot(), sc.getIndex(), sc.getServerName(), config[i]);
            try
            {
                serptr->init();
            }
            catch(const std::exception& e)
            {
                std::cerr << e.what() << '\n';
            }
            servers_.push_back(serptr);
            port_map[port] = serptr;
        }
	}
}

ServerManager::~ServerManager()
{
	for (size_t i = 0; i < servers_.size(); ++i)
		delete servers_[i];

	servers_.clear();
	if (epollFD_ != -1)
		close(epollFD_);
}

static void set_fd_cloexec(int fd)
{
	int flag = fcntl(fd, F_GETFD, 0);
	if (flag == -1)
	{
		perror("fcntl(F_GETFD)");
		return ;
	}
	fcntl(fd, F_SETFD, flag | FD_CLOEXEC);
}

void ServerManager::run()
{
	// 1. Initialize Epoll
	epollFD_ = epoll_create(1024);
	if (epollFD_ == -1)
		throw std::runtime_error("epoll_create failed");

	set_fd_cloexec(epollFD_);
	
	// 2. Register Server Listen Sockets
	for (size_t i = 0; i < servers_.size(); ++i)
	{
		int fd = servers_[i]->getFD();
		struct epoll_event ev;
		ft_memset(&ev, 0, sizeof(ev));
		ev.events = EPOLLIN;
		ev.data.fd = fd;
		if (epoll_ctl(epollFD_, EPOLL_CTL_ADD, fd, &ev) == -1)
			throw std::runtime_error("epoll_ctl ADD listen fd failed");
	}
	std::cout << "ServerManager running with epoll." << std::endl;

	struct epoll_event events[MAX_EVENTS];

	while (g_running)
	{
		int nfds = epoll_wait(epollFD_, events, MAX_EVENTS, -1);
		if (nfds < 0) {
			if (errno == EINTR) continue;
			perror("epoll_wait");
			break ;
		}

		for (int i = 0; i < nfds; ++i)
		{
			int fd = events[i].data.fd;
			uint32_t e = events[i].events;

			// ==========================================================
			// CASE 1: NEW CONNECTION (Server Socket)
			// ==========================================================
			int serverSocket = 0;
			for (size_t s = 0; s < servers_.size(); ++s) {
				if (fd == servers_[s]->getFD()) {
					int clientFD = servers_[s]->acceptClient();
					if (clientFD != -1) {
						struct epoll_event cev;
						ft_memset(&cev, 0, sizeof(cev));
						cev.events = EPOLLIN;
						cev.data.fd = clientFD;
						epoll_ctl(epollFD_, EPOLL_CTL_ADD, clientFD, &cev);
					}
					serverSocket = 1;
					break;
				}
			}
			if (serverSocket) continue;

			// ==========================================================
			// CASE 2 & 3: EXISTING CLIENT OR CGI PIPE
			// ==========================================================
			bool eventHandled = false;
			
			for (size_t s = 0; s < servers_.size(); ++s)
			{
				Server* srv = servers_[s];
				std::vector<Client*>& clients = srv->getClients();

				for (size_t c = 0; c < clients.size(); ++c)
				{
					Client* client = clients[c];
					CgiHandler* cgi = client->getCgiHandler();

					// --------------------------------------------------
					// SUB-CASE A: Event on Client Socket
					// --------------------------------------------------
					if (client->getFd() == fd)
					{
						eventHandled = true;

						// Check for Disconnection / Errors
						if (e & (EPOLLERR | EPOLLHUP | EPOLLRDHUP)) {
							epoll_ctl(epollFD_, EPOLL_CTL_DEL, fd, 0);
							srv->closeClient(client);
							break;
						}
						
						// Handle Incoming Data
						if (e & EPOLLIN) {
							int alive = srv->handleClient(client);
							
							if (alive == 0) {
								// Client Disconnected (recv returned 0)
								epoll_ctl(epollFD_, EPOLL_CTL_DEL, fd, 0);
							}
							else if (alive == 2) {
								// CGI Started
								if (client->getCgiHandler()) {
									int pipe_fd = client->getCgiHandler()->output_fd[0];
									
									// 1. Register CGI Pipe to Epoll
									struct epoll_event cgi_ev;
									ft_memset(&cgi_ev, 0, sizeof(cgi_ev));
									cgi_ev.events = EPOLLIN | EPOLLHUP | EPOLLRDHUP;
									cgi_ev.data.fd = pipe_fd;
									epoll_ctl(epollFD_, EPOLL_CTL_ADD, pipe_fd, &cgi_ev);
									
									// 2. Remove Client FD from Epoll (Pause)
									epoll_ctl(epollFD_, EPOLL_CTL_DEL, fd, 0);
									
									std::cout << "[Epoll] CGI started. Pipe: " << pipe_fd << " (Client paused)" << std::endl;
								}
							}
                            else if (alive == 3) {
                                // Response Ready - Switch to monitoring EPOLLOUT
                                struct epoll_event ev;
                                ft_memset(&ev, 0, sizeof(ev));
                                ev.events = EPOLLIN | EPOLLOUT | EPOLLHUP | EPOLLRDHUP;
                                ev.data.fd = fd;
                                if (epoll_ctl(epollFD_, EPOLL_CTL_MOD, fd, &ev) == -1) // Try MOD first
                                    epoll_ctl(epollFD_, EPOLL_CTL_ADD, fd, &ev);       // Fallback (if paused)
                            }
						}

                        // Handle Outgoing Data
                        if (e & EPOLLOUT) {
                             int alive = srv->handleWrite(client);
                             if (alive == 0) {
                                 // Done writing (and closed)
                                 epoll_ctl(epollFD_, EPOLL_CTL_DEL, fd, 0);
                             }
                        }
						break;
					}
					
					// --------------------------------------------------
					// SUB-CASE B: Event on CGI Pipe
					// --------------------------------------------------
					else if (cgi != NULL && cgi->output_fd[0] == fd)
					{
						eventHandled = true;
						char cgi_buf[4096];
						ssize_t bytes = 0;
						bool cgi_finished = false;

						// 1. Read Data if Available
						if (e & EPOLLIN) {
							bytes = read(fd, cgi_buf, sizeof(cgi_buf));
							if (bytes > 0) {
								std::cout << "[DEBUG] Pipe READ: " << bytes << " bytes." << std::endl;
								client->appendCgiOutput(std::string(cgi_buf, bytes));
							} else {
								// Read returned 0 (EOF) or error
								cgi_finished = true;
							}
						}

						// 2. Check for Hangup / Error (Implicit EOF)
						if ((e & (EPOLLHUP | EPOLLRDHUP)) && !cgi_finished) {
							std::cout << "[DEBUG] EPOLLHUP detected." << std::endl;
							
							// Try to read any remaining data just in case
							bytes = read(fd, cgi_buf, sizeof(cgi_buf));
							if (bytes > 0) {
								client->appendCgiOutput(std::string(cgi_buf, bytes));
							}
							cgi_finished = true;
						}

						// 3. Finalize if CGI is done
						if (cgi_finished) {
							std::cout << "[DEBUG] Finalizing response..." << std::endl;

							// A. Remove pipe from Epoll
							epoll_ctl(epollFD_, EPOLL_CTL_DEL, fd, 0);
							close(fd); 

							// B. Reap the Child Process
							waitpid(cgi->getPid(), NULL, 0); 

							// C. Construct Response
							std::string cgi_content = client->getCgiOutput();
							std::string response = "HTTP/1.1 200 OK\r\n";
							response += "Content-Length: " + ft_to_string(cgi_content.length()) + "\r\n";
							response += "\r\n";
							response += cgi_content;
							
							// D. Buffer Response
							client->appendResponse(response);
                            
                            // E. Switch to Writing Mode (Re-add since we deleted it earlier)
                            struct epoll_event ev;
                            ft_memset(&ev, 0, sizeof(ev));
                            ev.events = EPOLLOUT | EPOLLHUP | EPOLLRDHUP;
                            ev.data.fd = client->getFd();
                            epoll_ctl(epollFD_, EPOLL_CTL_ADD, client->getFd(), &ev);
                            
							std::cout << "[DEBUG] CGI Request Completed. Buffered response." << std::endl;
						}
						break;
					}
				}
				if (eventHandled) break;
			}
		}
	}
	close(epollFD_);
	epollFD_ = -1;
}