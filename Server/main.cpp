#include <arpa/inet.h>
#include <sys/epoll.h>
#include <unistd.h>
#include <string>
#include <iostream>

#define MAX_EVENTS 10
#define PORT 9999
#define BUF_SIZE 1024
int main()
{
	int lfd = socket(AF_INET, SOCK_STREAM, 0);
	sockaddr_in srv{};
	srv.sin_family = AF_INET;
	srv.sin_port = htons(PORT);
	srv.sin_addr.s_addr = INADDR_ANY;
	if (bind(lfd, (sockaddr*)&srv, sizeof(srv)) < 0)
	{
		std::cerr << "bind\n";
		return -1;
	}
	if (listen(lfd, 5) < 0)
	{
		std::cerr << "listen\n";
		return -1;
	}

	int epfd = epoll_create1(0); //epoll实例, 用于注册事件, 相当于事件监听的容器
	epoll_event ev{}, events[MAX_EVENTS];
	char buffer[BUF_SIZE];
	ev.events = EPOLLIN;
	ev.data.fd = lfd; //data 只是注释内容
	/*
	 * 在epoll实例epfd中, 将lfd添加到监听, 监听事件由ev(struct epoll_event)指定
	 * epfd相当于监控池, 可以将多个socket添加监听
	 */
	epoll_ctl(epfd, EPOLL_CTL_ADD, lfd, &ev);

	std::cout << "[Server] server is listening on port " << PORT << "\n";

	/*
	 * 服务端的逻辑:
	 * 当epoll_wait返回events后, 遍历events, 查看是否有新的连接 和 接收到的消息
	 * 有新的连接就把连接的通信fd加入注册监听,
	 * 接收到消息后, 判断到客户端关闭, 将该fd从epd移除监听, 正常收到消息回显
	 */
	while (true)
	{
		/*
		 * nfds 返回的是出现情况的fd个数
		 * events返回了监控的 就绪事件, 阻塞的事件不返回
		 * 服务端监听的fd只有两种: 新连接 和 已连接的发送消息
		 */
		int nfds = epoll_wait(epfd, events, MAX_EVENTS, -1);
		for (int i = 0; i < nfds; i++)
		{
			/*有新的连接*/
			if (events[i].data.fd == lfd)
			{
				int connfd = accept(lfd, nullptr, nullptr);
				if (connfd < 0)
				{
					std::cerr << "New client connect failed. " << connfd << "\n";
					return -1;
				}
				std::cout << "New client connect. " << connfd << "\n";

				//连接后将新客户端的通信fd添注册监听, 关心可读
				epoll_event client_ev{};
				client_ev.events = EPOLLIN;
				client_ev.data.fd = connfd;
				epoll_ctl(epfd, EPOLL_CTL_ADD, connfd, &client_ev);
			}
			/*已连接的客户端发送消息*/
			else
			{
				int client_fd = events[i].data.fd;
				int n = recv(client_fd, buffer, BUF_SIZE, 0);
				if (n <= 0)
				{
					std::cerr << "Client closed " << client_fd << "\n";
					close(client_fd);
					epoll_ctl(epfd, EPOLL_CTL_DEL, client_fd, nullptr);
				}
				else
				{
					buffer[n] = '\0';
					std::cout << "Received form client " << client_fd << "\n";
					send(client_fd, buffer, n, 0);
				}
			}

		}
	}
	close(lfd);
	close(epfd);
	return 0;
}