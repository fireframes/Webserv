/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   main_old.cpp                                       :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: jchompoo <jchompoo@student.42bangkok.co    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/09/25 15:19:03 by mmaksimo          #+#    #+#             */
/*   Updated: 2025/11/26 12:55:34 by jchompoo         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "HttpRequest.hpp"
#include <iostream>
#include <stdio.h>
#include <sys/socket.h>
#include <unistd.h>
#include <stdlib.h>
#include <netinet/in.h>
#include <cstring>
#include <string>

#define PORT 8888

int testRequest(const char buffer[]) {
	HttpRequest request;
	std::string requestStr(buffer);
	
	int result = request.parseRequest(requestStr);
	
	if (result != SUCCESS) {
		int statusCode = request.getStatusCode();
		std::cout << statusCode << " (";
		switch (result) {
			case BAD_REQUEST_400:
				std::cout << "Bad Request";
				break;
			case REQUEST_ENTITY_TOO_LARGE_413:
				std::cout << "Request Entity Too Large";
				break;
			case REQUEST_URI_TOO_LONG_414:
				std::cout << "Request-URI Too Long";
				break;
			case NOT_IMPLEMENTED_501:
				std::cout << "Not Implemented";
				break;
			default:
				std::cout << "Unknown Error";
		}
		std::cout << ")" << std::endl;
		return statusCode;
	}

	std::cout << "Method:\t\t" << request.getMethod() << std::endl;
	std::cout << "Target URI:\t" << request.getTarget() << std::endl;
	std::cout << "HTTP version:\t" << request.getProtocol() << std::endl;
	std::cout << "Host:\t\t" << request.getHeader("Host") << std::endl;
	std::cout << "User-Agent:\t" << request.getHeader("User-Agent") << std::endl;
	
	if (!request.getBody().empty()) {
		std::cout << "Body length:\t" << request.getBody().length() << std::endl;
		std::cout << "Body:\n" << request.getBody() << std::endl;
	}
	
	if (request.getProtocol() != "HTTP/1.1") {
		std::cout << "505 (HTTP Version Not Supported)" << std::endl;
		return 505;
	}
	
	if (request.getHeader("Host") != "localhost:8888") {
		std::cout << "400 (Bad Request - Invalid Host)" << std::endl;
		return 400;
	}
	
	if (request.getMethod() == "GET") {
		std::cout << "200 (OK)" << std::endl;
		return 200;
	} else if (request.getMethod() == "POST") {
		std::cout << "201 (Created)" << std::endl;
		return 201;
	} else if (request.getMethod() == "DELETE") {
		std::cout << "202 (Accepted)" << std::endl;
		return 202;
	} else {
		std::cout << "501 (Not Implemented)" << std::endl;
		return 501;
	}

	return 0;
}

int main(int argc, char **argv) {
	int					ssock_fd;
	int					new_sock;
	struct sockaddr_in	address;
	long				valread;

	int addrlen = sizeof(address);

	const char *resp_200 = "HTTP/1.1 200 OK\r\nContent-Type: text/plain\r\nContent-Length: 12\r\n\r\nHello world!";
	const char *resp_201 = "HTTP/1.1 201 Created\r\nContent-Type: application/json\r\nContent-Length: 25\r\n\r\n{\"message\":\"Created\"}";
	const char *resp_202 = "HTTP/1.1 202 Accepted\r\nContent-Type: text/plain\r\nContent-Length: 16\r\n\r\nDelete accepted";
	
	const char *resp_301 = "HTTP/1.1 301 Moved Permanently\r\nLocation: http://example.com/new\r\nContent-Length: 0\r\n\r\n";
	
	const char *resp_400 = "HTTP/1.1 400 Bad Request\r\nContent-Type: text/plain\r\nContent-Length: 11\r\n\r\nBad Request";
	const char *resp_403 = "HTTP/1.1 403 Forbidden\r\nContent-Type: text/html\r\nContent-Length: 18\r\n\r\n<h1>Forbidden</h1>";
	const char *resp_404 = "HTTP/1.1 404 Not Found\r\nContent-Type: text/html\r\nContent-Length: 23\r\n\r\n<h1>Page Not Found</h1>";
	const char *resp_413 = "HTTP/1.1 413 Request Entity Too Large\r\nContent-Type: text/plain\r\nContent-Length: 26\r\n\r\nRequest entity too large";
	const char *resp_414 = "HTTP/1.1 414 Request-URI Too Long\r\nContent-Type: text/plain\r\nContent-Length: 23\r\n\r\nRequest URI too long";

	const char *resp_500 = "HTTP/1.1 500 Internal Server Error\r\nContent-Type: text/plain\r\nContent-Length: 21\r\n\r\nServer error occurred";
	const char *resp_501 = "HTTP/1.1 501 Not Implemented\r\nContent-Type: text/plain\r\nContent-Length: 15\r\n\r\nNot implemented";
	const char *resp_505 = "HTTP/1.1 505 HTTP Version Not Supported\r\nContent-Type: text/plain\r\nContent-Length: 29\r\n\r\nHTTP version not supported";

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

	ft_memset(address.sin_zero, '\0', sizeof address.sin_zero);

	if (bind(ssock_fd, (struct sockaddr *)&address, sizeof(address)) < 0) {
		perror("Bind error");
		exit(EXIT_FAILURE);
	}
	
	if (listen(ssock_fd, 10) < 0) {
		perror("Listen error");
		exit(EXIT_FAILURE);
	}
	
	std::cout << "Server listening on port " << PORT << std::endl;
	
	while (1) {
		if ((new_sock = accept(ssock_fd, (struct sockaddr *)&address, (socklen_t *)&addrlen)) < 0) {
			perror("Accept error");
			exit(EXIT_FAILURE);
		}
		
		char buffer[30000] = {0};
		valread = read(new_sock, buffer, 30000);
		
		std::cout << "\n=== New Request ===" << std::endl;
		
		int status_code = testRequest(buffer);
		
		switch (status_code) {
			case 200:
				write(new_sock, resp_200, strlen(resp_200));
				break;
			case 201:
				write(new_sock, resp_201, strlen(resp_201));
				break;
			case 202:
				write(new_sock, resp_202, strlen(resp_202));
				break;
			case 400:
				write(new_sock, resp_400, strlen(resp_400));
				break;
			case 413:
				write(new_sock, resp_413, strlen(resp_413));
				break;
			case 414:
				write(new_sock, resp_414, strlen(resp_414));
				break;
			case 501:
				write(new_sock, resp_501, strlen(resp_501));
				break;
			case 505:
				write(new_sock, resp_505, strlen(resp_505));
				break;
			default:
				write(new_sock, resp_500, strlen(resp_500));
				break;
		}
		close(new_sock);
	}
	close(ssock_fd);
	return 0;
}
