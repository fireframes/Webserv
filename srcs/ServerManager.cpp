#include "ServerManager.hpp"
#include "ServerConfig.hpp"
#include <iostream>
#include <errno.h>
#include <cstdio>
#include <fcntl.h>
#include <unistd.h>
#include <cstring>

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
		Server  *serptr = new Server(sc.getHost(), sc.getPort(), sc.getRoot(), sc.getIndex(), config[i]);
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

// ==========================================
//                 LINUX (EPOLL)
// ==========================================
#ifdef __linux__

void ServerManager::run()
{
	// 1. Initialize Epoll
	epollFD_ = epoll_create(1024);
	if (epollFD_ == -1)
		throw std::runtime_error("epoll_create failed");

	set_fd_cloexec(epollFD_);
	
	// 2. Register Server Listen Sockets
	for (size_t i = 0; i < size_; ++i)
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

	while (1)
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
			for (size_t s = 0; s < size_; ++s) {
				if (fd == servers_[s]->getFD()) {
					int clientFD = servers_[s]->acceptClient();
					if (clientFD != -1) {
						struct epoll_event cev;
						ft_memset(&cev, 0, sizeof(cev));
						cev.events = EPOLLIN; // Add EPOLLRDHUP for robust disconnection handling if available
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
			
			for (size_t s = 0; s < size_; ++s)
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
									cgi_ev.events = EPOLLIN | EPOLLHUP | EPOLLRDHUP; // Listen for Hangup!
									cgi_ev.data.fd = pipe_fd;
									epoll_ctl(epollFD_, EPOLL_CTL_ADD, pipe_fd, &cgi_ev);
									
									// 2. Remove Client FD from Epoll (Pause)
									// This prevents processing new requests while CGI runs
									epoll_ctl(epollFD_, EPOLL_CTL_DEL, fd, 0);
									
									std::cout << "[Epoll] CGI started. Pipe: " << pipe_fd << " (Client paused)" << std::endl;
								}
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
							
							// D. Send Response to Client (FD is still open, just not in Epoll)
							send(client->getFd(), response.c_str(), response.size(), 0);
							
							// E. Clean up Client
							srv->closeClient(client);
							std::cout << "[DEBUG] CGI Request Completed." << std::endl;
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

#endif


// #elif defined(__APPLE__) || defined(__MACH__)


// void ServerManager::run()
// {
//     kqueueFD_ = kqueue();
//     if (kqueueFD_ == -1)
//         throw std::runtime_error("kqueue() failed");

//     set_fd_cloexec(kqueueFD_);

//     // Register Server Listen Sockets
//     for (size_t i = 0; i < size_; ++i)
//     {
//         struct kevent ev;
//         int fd = servers_[i]->getFD();
//         std::cout << "Server listening on port " << servers_[i]->getPort() << " (fd=" << fd << ")" << std::endl;
		
//         // udata is NULL for Server Sockets
//         EV_SET(&ev, fd, EVFILT_READ, EV_ADD, 0, 0, NULL);
//         if (kevent(kqueueFD_, &ev, 1, NULL, 0, NULL) == -1)
//         {
//             perror("kevent error");
//             throw std::runtime_error("kevent ADD listen fd failed");
//         }
//     }
//     std::cout << "ServerManager running with kqueue." << std::endl;

//     struct kevent events[MAX_EVENTS];

//     while (1)
//     {
//         int nfds = kevent(kqueueFD_, NULL, 0, events, MAX_EVENTS, NULL);
//         if (nfds < 0)
//         {
//             if (errno == EINTR) continue;
//             perror("kevent");
//             break;
//         }

//         for (int i = 0; i < nfds; ++i)
//         {
//             int fd = events[i].ident;

//             // ------------------------------------------------------------
//             // CASE 1: CGI PIPE EVENT
//             // We identify CGI events because we set udata = Client*
//             // ------------------------------------------------------------
//             if (events[i].udata != NULL)
//             {
//                 Client* client = (Client*)events[i].udata;
//                 CgiHandler* cgi = client->getCgiHandler();

//                 // Safety check: if CGI is null or FD doesn't match
//                 if (!cgi || fd != cgi->output_fd[0]) continue;

//                 if (events[i].filter == EVFILT_READ)
//                 {
//                     char cgi_buf[4096];
//                     ssize_t bytes = read(fd, cgi_buf, sizeof(cgi_buf));

//                     if (bytes > 0)
//                     {
//                         // Append chunk to buffer
//                         client->appendCgiOutput(std::string(cgi_buf, bytes));
//                     }
//                     else
//                     {
//                         // EOF (bytes == 0) or Error -> Script Finished
						
//                         // 1. Remove Pipe from Kqueue
//                         struct kevent delev;
//                         EV_SET(&delev, fd, EVFILT_READ, EV_DELETE, 0, 0, NULL);
//                         kevent(kqueueFD_, &delev, 1, NULL, 0, NULL);

//                         // 2. Prepare Response
//                         // Note: Ideally, you should parse headers from cgi output here.
//                         // For now, we wrap it simply.
//                         std::string cgi_content = client->getCgiOutput();
//                         std::string response = "HTTP/1.1 200 OK\r\n";
//                         response += "Content-Length: " + ft_to_string(cgi_content.length()) + "\r\n";
//                         response += "\r\n"; // End of HTTP Headers
//                         response += cgi_content;

//                         send(client->getFd(), response.c_str(), response.size(), 0);

//                         // 3. Cleanup Resources
//                         close(fd); // Close the pipe
//                         waitpid(cgi->getPid(), NULL, 0); // Reap zombie process

//                         // 4. Find the server and close the client
//                         // (Ideally Client should know its Server, but this loop works)
//                         bool found = false;
//                         for (size_t s = 0; s < size_; ++s) {
//                             Server* srv = servers_[s];
//                             std::vector<Client*>& clients = srv->getClients();
//                             for (size_t c = 0; c < clients.size(); ++c) {
//                                 if (clients[c] == client) {
//                                     srv->closeClient(client);
//                                     found = true;
//                                     break;
//                                 }
//                             }
//                             if (found) break;
//                         }
//                     }
//                 }
//                 continue; // Skip the rest of logic for this event
//             }

//             // ------------------------------------------------------------
//             // CASE 2: SERVER SOCKET (New Connection)
//             // ------------------------------------------------------------
//             bool is_server = false;
//             for (size_t s = 0; s < size_; ++s)
//             {
//                 if (fd == servers_[s]->getFD())
//                 {
//                     int clientFD = servers_[s]->acceptClient();
//                     if (clientFD != -1)
//                     {
//                         struct kevent cev;
//                         // Important: udata is NULL for standard Client Sockets
//                         EV_SET(&cev, clientFD, EVFILT_READ, EV_ADD, 0, 0, NULL);
//                         kevent(kqueueFD_, &cev, 1, NULL, 0, NULL);
//                     }
//                     is_server = true;
//                     break;
//                 }
//             }
//             if (is_server) continue;

//             // ------------------------------------------------------------
//             // CASE 3: CLIENT SOCKET (Read / Disconnect)
//             // ------------------------------------------------------------
//             for (size_t s = 0; s < size_; ++s)
//             {
//                 Server* srv = servers_[s];
//                 std::vector<Client*>& clients = srv->getClients();
//                 bool client_found = false;

//                 for (size_t c = 0; c < clients.size(); ++c)
//                 {
//                     Client* client = clients[c];
//                     if (client->getFd() == fd)
//                     {
//                         client_found = true;
//                         if (events[i].flags & EV_EOF || events[i].flags & EV_ERROR)
//                         {
//                             struct kevent delev;
//                             EV_SET(&delev, fd, EVFILT_READ, EV_DELETE, 0, 0, NULL);
//                             kevent(kqueueFD_, &delev, 1, NULL, 0, NULL);
//                             srv->closeClient(client);
//                         }
//                         else if (events[i].filter == EVFILT_READ)
//                         {
//                             int alive = srv->handleClient(client);
							
//                             if (alive == 0) // Connection Closed
//                             {
//                                 struct kevent delev;
//                                 EV_SET(&delev, fd, EVFILT_READ, EV_DELETE, 0, 0, NULL);
//                                 kevent(kqueueFD_, &delev, 1, NULL, 0, NULL);
//                             }
//                             else if (alive == 2) // CGI Started
//                             {
//                                 // Register the CGI pipe
//                                 CgiHandler* cgi = client->getCgiHandler();
//                                 if (cgi) {
//                                     struct kevent cgi_ev;
//                                     int pipe_fd = cgi->output_fd[0];
//                                     // Important: Set udata to 'client' so we can find it later
//                                     EV_SET(&cgi_ev, pipe_fd, EVFILT_READ, EV_ADD, 0, 0, client);
//                                     kevent(kqueueFD_, &cgi_ev, 1, NULL, 0, NULL);
//                                 }
//                             }
//                         }
//                         break; // Stop looking for clients
//                     }
//                 }
//                 if (client_found) break; // Stop looking in other servers
//             }
//         }
//     }
//     close(kqueueFD_);
//     kqueueFD_ = -1;
// }

// #endif
