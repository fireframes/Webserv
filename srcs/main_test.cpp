/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   main_test.cpp                                      :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: mmaksimo <mmaksimo@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/10/16 13:49:43 by mmaksimo          #+#    #+#             */
/*   Updated: 2025/10/16 13:53:43 by mmaksimo         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "HttpRequest.hpp"
#include "HttpResponse.hpp"
#include "ServerConfig.hpp"
#include <iostream>
#include <sys/socket.h>
#include <unistd.h>
#include <netinet/in.h>
#include <cstring>

#define PORT 8888

void setupTestServer(ServerConfig& server) {
	server.setRoot("./www");
	server.setIndex("index.html");
	server.setClientMaxBodySize(1048576);

	Location rootLoc("/");
	rootLoc.setRoot("./www");
	rootLoc.setIndex("index.html");
	rootLoc.setAutoindex(true);
	server.addLocation(rootLoc);

	Location uploadsLoc("/uploads/");
	uploadsLoc.setRoot("./www/uploads");
	uploadsLoc.setAutoindex(true);
	server.addLocation(uploadsLoc);

	server.setErrorPage(404, "/404.html");
	server.setErrorPage(403, "/403.html");
	server.setErrorPage(500, "/500.html");
}

int main() {
	int ssock_fd;
	int new_sock;
	struct sockaddr_in address;
	long valread;
	int addrlen = sizeof(address);

	ServerConfig server;
	setupTestServer(server);

	ssock_fd = socket(AF_INET, SOCK_STREAM, 0);
	if (ssock_fd == 0) {
		perror("Create socket error");
		exit(EXIT_FAILURE);
	}

	int opt = 1;
	if (setsockopt(ssock_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt))) {
		perror("setsockopt");
		exit(EXIT_FAILURE);
	}

	address.sin_family = AF_INET;
	address.sin_addr.s_addr = INADDR_ANY;
	address.sin_port = htons(PORT);
	memset(address.sin_zero, '\0', sizeof(address.sin_zero));

	if (bind(ssock_fd, (struct sockaddr *)&address, sizeof(address)) < 0) {
		perror("Bind error");
		exit(EXIT_FAILURE);
	}

	if (listen(ssock_fd, 10) < 0) {
		perror("Listen error");
		exit(EXIT_FAILURE);
	}

	std::cout << "Server listening on port " << PORT << std::endl;
	std::cout << "Document root: " << server.getRoot() << std::endl;

	while (1) {
		if ((new_sock = accept(ssock_fd, (struct sockaddr *)&address, 
								(socklen_t *)&addrlen)) < 0) {
			perror("Accept error");
			continue;
		}

		char buffer[30000] = {0};
		valread = read(new_sock, buffer, 30000);
		if (valread < 0) {
			perror("Read error");
			close(new_sock);
			continue;
		}
		
		std::cout << "\n=== New Request ===" << std::endl;

		HttpRequest request;
		request.parseRequest(std::string(buffer));

		std::cout << "Method: " << request.getMethod() << std::endl;
		std::cout << "Target: " << request.getTarget() << std::endl;
		std::cout << "Protocol: " << request.getProtocol() << std::endl;

		HttpResponse response(request);
		response.setServer(server);
		response.buildResponse();

		std::cout << "Status: " << response.getStatusCode() << std::endl;
		std::cout << "Response length: " << response.getResponseLength() << std::endl;

		std::string responseStr = response.getResponse();
		write(new_sock, responseStr.c_str(), responseStr.length());

		close(new_sock);
	}

	close(ssock_fd);
	return 0;
}
