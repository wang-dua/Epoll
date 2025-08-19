#include <iostream>
#include <sys/epoll.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>  // inet_addr
#include <unistd.h>
#include <cstring>

#define PORT 9999
#define MAX_EVENTS 10
#define BUF_SIZE 1024

int main()
{
	int sockfd = socket(AF_INET, SOCK_STREAM, 0);
	sockaddr_in srv{};
	srv.sin_family = AF_INET;
	srv.sin_port = htons(PORT);
	srv.sin_addr.s_addr = inet_addr("172.25.175.140");
	if (connect(sockfd, (sockaddr*) &srv, sizeof(srv)) < 0)
	{
		std::cerr << "connect\n";
		return -1;
	}

	//创建epoll实例
	int epfd = epoll_create1(0);
	// sockfd注册监听
	epoll_event ev{};
	ev.data.fd = sockfd;
	ev.events = EPOLLIN;
	epoll_ctl(epfd, EPOLL_CTL_ADD, sockfd, &ev);
	// 输入流注册监听
	epoll_event stdin_ev{};
	stdin_ev.data.fd = STDIN_FILENO;
	stdin_ev.events = EPOLLIN;
	epoll_ctl(epfd, EPOLL_CTL_ADD, STDIN_FILENO, &stdin_ev);

	epoll_event events[MAX_EVENTS];
	char buffer[BUF_SIZE];

	std::cout << "[Client] Connected to server. Type messages\n";

	while (true)
	{
		int nfds = epoll_wait(epfd, events, MAX_EVENTS, -1);
		for (int i = 0; i < nfds; i++)
		{
			//输入可读
			if (events[i].data.fd == STDIN_FILENO)
			{
				int n = read(STDIN_FILENO, buffer, BUF_SIZE);
				if (n > 0)
					send(sockfd, buffer, n, 0);
			}
			//通信可读
			if (events[i].data.fd == sockfd)
			{
				int n = recv(sockfd, buffer, BUF_SIZE, 0);
				if (n <= 0)
				{
					std::cout << "Server closed.\n";
					close(sockfd);
					return 0;
				}
				else
				{
					buffer[n] = '\0';
					std::cout << "Received messages from server: " << buffer << "\n";
				}
			}
		}

	}
	close(epfd);
	close(sockfd);
	return 0;
}