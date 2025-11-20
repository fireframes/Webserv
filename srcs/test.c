#include <stdio.h>
#include <sys/socket.h>
#include <unistd.h>
#include <stdlib.h>
#include <netinet/in.h>
#include <string.h>

#define PORT 8080

int main (int argc, char **argv)
{
	int	ssock_fd;
	int	new_sock;
	struct sockaddr_in address;
	long	valread;

	int	addrlen = sizeof(address);

	char	*con = "HTTP/1.1 200 OK\nContent-Type: text/plain\nContent-Length: 12\n\nHello world!";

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
		printf("%s\n", buffer);
		write(new_sock, con, strlen(con));
		close(new_sock);
	}
}