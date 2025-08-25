/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   main.cpp                                           :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: mmaksimo <mmaksimo@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/08/20 16:15:27 by mmaksimo          #+#    #+#             */
/*   Updated: 2025/08/25 18:09:05 by mmaksimo         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "../incl/HttpRequest.hpp"
#include <stdio.h>
#include <sys/socket.h>
#include <unistd.h>
#include <stdlib.h>
#include <netinet/in.h>
#include <string.h>

#define PORT 8000

int testRequest(const char buffer[]) {
	HttpRequest request;
	std::string requestStr(buffer);
	
	if (request.parseRequest(requestStr)) {
		// request.printDebug();
	} else {
		// response.status_code = 400;
		std::cout << "400 (Bad Request)" << std::endl;
		// close(fd); //close connection
		return 400;
	}

	std::cout << "Method:\t\t" << request.getMethod() << std::endl;
	std::cout << "Target URI:\t" << request.getTarget() << std::endl;
	std::cout << "HTTP version:\t" << request.getProtocol() << std::endl;
	std::cout << "Host:\t\t" << request.getHeader("Host") << std::endl;
	std::cout << "User-Agent:\t" << request.getHeader("User-Agent") << std::endl;
	std::cout << "Body:\n" << request.getBody() << std::endl;
	
	if (request.getHeader("Host") != "localhost:8000") {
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
	if (request.getProtocol() != "HTTP/1.1") {
		std::cout << "505 (HTTP Version Not Supported)" << std::endl;
		return 505;
	}

	return 0;
}

int main (int argc, char **argv)
{
	int	ssock_fd;
	int	new_sock;
	struct sockaddr_in address;
	long	valread;

	int	addrlen = sizeof(address);

	// 200 OK (GET response)
	const char *resp_200 = "HTTP/1.1 200 OK\nContent-Type: text/plain\nContent-Length: 12\n\nHello world!";
	// 201 Created (POST response)
	const char *resp_201 = "HTTP/1.1 201 Created\r\nContent-Type: application/json\r\nContent-Length: 25\r\n\r\n{\"message\":\"Created\"}";
	// 202 Accepted (DELETE response)
	const char *resp_202 = "HTTP/1.1 202 Accepted\r\nContent-Type: text/plain\r\nContent-Length: 16\r\n\r\nDelete accepted";
	
	// 301 Moved Permanently
	const char *resp_301 = "HTTP/1.1 301 Moved Permanently\r\nLocation: http://example.com/new\r\nContent-Length: 0\r\n\r\n";
	
	// 400 Bad Request
	const char *resp_400 = "HTTP/1.1 400 Bad Request\r\nContent-Type: text/plain\r\nContent-Length: 11\r\n\r\nBad Request";
	// 403 Forbidden
	const char *resp_403 = "HTTP/1.1 403 Forbidden\r\nContent-Type: text/html\r\nContent-Length: 18\r\n\r\n<h1>Forbidden</h1>";
	// 404 Not Found
	const char *resp_404 = "HTTP/1.1 404 Not Found\r\nContent-Type: text/html\r\nContent-Length: 23\r\n\r\n<h1>Page Not Found</h1>";

	// 500 Internal Server Error
	const char *resp_500 = "HTTP/1.1 500 Internal Server Error\r\nContent-Type: text/plain\r\nContent-Length: 21\r\n\r\nServer error occurred";
	// 501 Not Implemented (unsupported method)
	const char *resp_501 = "HTTP/1.1 501 Not Implemented\r\nContent-Type: text/plain\r\nContent-Length: 15\r\n\r\nNot implemented";
	// 505 HTTP Version Not Supported
	const char *resp_505 = "HTTP/1.1 505 HTTP Version Not Supported\r\nContent-Type: text/plain\r\nContent-Length: 29\r\n\r\nHTTP version not supported";

	
	ssock_fd = socket(AF_INET, SOCK_STREAM, 0);
	if (!ssock_fd)
	{
		perror("Create socket error");
		exit(EXIT_FAILURE);
	}

	address.sin_family = AF_INET;
	address.sin_addr.s_addr = INADDR_ANY;
	address.sin_port = htons(PORT);

	memset(address.sin_zero, '\0', sizeof address.sin_zero);

	if (bind(ssock_fd, (struct sockaddr *)&address, sizeof(address)) < 0)
	{
		perror("Bind error");
		exit(EXIT_FAILURE);
	}
	if (listen(ssock_fd, 10) < 0)
	{
		perror("Listen error");
		exit(EXIT_FAILURE);
	}
	while (1)
	{
		if ((new_sock = accept(ssock_fd, (struct sockaddr *)&address, (socklen_t *)&addrlen)) < 0)
		{
			perror("Accept error");
			exit(EXIT_FAILURE);
		}
		char buffer[30000] = {0};
		valread = read(new_sock, buffer, 30000);
		// printf("%s\n", buffer);
		int error_satus = testRequest(buffer);
		if (error_satus == 200)
			write(new_sock, resp_200, strlen(resp_200));
		else if (error_satus == 400)
			write(new_sock, resp_400, strlen(resp_400));
		else if (error_satus == 501)
			write(new_sock, resp_501, strlen(resp_501));

		close(new_sock);
	}
	close(ssock_fd);
}

// int main() {
// 	std::string testRequest = 
// 		"\n"
// 		"POST http://localhost:8080/tienda1/imagenes/3.gif HTTP/1.1\r\n"
// 		"Host: localhost:8080\r\n"
// 		"User-Agent: Mozilla/5.0 (compatible; Konqueror/3.5; Linux) KHTML/3.5.8 (like Gecko)\r\n"
// 		"Accept: text/xml,application/xml,application/xhtml+xml,text/html;q=0.9,text/plain;q=0.8,"
// 		"image/png,*/*;q=0.5\r\n"
// 		"Accept-Encoding: x-gzip, x-deflate, gzip, deflate\r\n"
// 		"Accept-Charset: utf-8, utf-8;q=0.5, *;q=0.5\r\n"
// 		"Accept-Language: en\r\n"
// 		"Cookie: JSESSIONID=FB018FFB06011CFABD60D8E8AD58CA21\r\n"
// 		"Cache-control: no-cache\r\n"
// 		"Connection: keep-alive\r\n"
// 		"\r\n";
	
	

// 	return 0;
// }
