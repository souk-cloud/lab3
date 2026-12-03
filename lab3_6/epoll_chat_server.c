#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <sys/epoll.h>

#define PORT 9001
#define MAX_EVENTS 64
#define MAX_CLIENTS 100
#define BUF_SIZE 512

int clients[MAX_CLIENTS];

void add_client(int fd) {
    for (int i = 0; i < MAX_CLIENTS; i++) {
        if (clients[i] == 0) {
            clients[i] = fd;
            break;
        }
    }
}

void remove_client(int fd) {
    for (int i = 0; i < MAX_CLIENTS; i++) {
        if (clients[i] == fd) {
            clients[i] = 0;
            break;
        }
    }
}

// 보낸 사람(sender_fd)을 제외한 모든 클라이언트에게 메시지 전송
void broadcast_message(int sender_fd, const char *msg) {
    for (int i = 0; i < MAX_CLIENTS; i++) {
        if (clients[i] != 0 && clients[i] != sender_fd) {
            send(clients[i], msg, strlen(msg), 0);
        }
    }
}

int main() {
    int server_fd, epoll_fd;
    struct sockaddr_in server_addr, client_addr;
    socklen_t client_len = sizeof(client_addr);
    struct epoll_event ev, events[MAX_EVENTS];

    memset(clients, 0, sizeof(clients));

    // 1. 서버 리스닝 소켓 생성 및 설정
    server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd == -1) {
        perror("socket 실패");
        exit(1);
    }

    int opt = 1;
    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(PORT);

    if (bind(server_fd, (struct sockaddr *)&server_addr, sizeof(server_addr)) == -1) {
        perror("bind 실패");
        exit(1);
    }

    if (listen(server_fd, 10) == -1) {
        perror("listen 실패");
        exit(1);
    }

    // 2. epoll 인스턴스 생성 및 서버 소켓 등록
    epoll_fd = epoll_create1(0);
    if (epoll_fd == -1) {
        perror("epoll_create1 실패");
        exit(1);
    }

    ev.events = EPOLLIN;
    ev.data.fd = server_fd;
    epoll_ctl(epoll_fd, EPOLL_CTL_ADD, server_fd, &ev);

    printf("=== epoll 다중 클라이언트 채팅 서버 시작 (포트: %d) ===\n", PORT);

    // 3. 이벤트 감지 루프
    while (1) {
        int nfds = epoll_wait(epoll_fd, events, MAX_EVENTS, -1);
        if (nfds == -1) {
            perror("epoll_wait 실패");
            break;
        }

        for (int i = 0; i < nfds; i++) {
            int fd = events[i].data.fd;

            if (fd == server_fd) {
                // 새로운 클라이언트 접속 처리
                int client_fd = accept(server_fd, (struct sockaddr *)&client_addr, &client_len);
                if (client_fd == -1) continue;

                ev.events = EPOLLIN;
                ev.data.fd = client_fd;
                epoll_ctl(epoll_fd, EPOLL_CTL_ADD, client_fd, &ev);
                add_client(client_fd);

                char notice[128];
                snprintf(notice, sizeof(notice), "[알림] 사용자(FD:%d)님이 채팅방에 입장했습니다.\n", client_fd);
                printf("%s", notice);
                broadcast_message(client_fd, notice);
            } else {
                // 기존 클라이언트의 데이터 수신 처리
                char buf[BUF_SIZE] = {0};
                ssize_t len = recv(fd, buf, sizeof(buf) - 1, 0);

                if (len <= 0) {
                    // 연결 종료 처리
                    char notice[128];
                    snprintf(notice, sizeof(notice), "[알림] 사용자(FD:%d)님이 퇴장했습니다.\n", fd);
                    printf("%s", notice);

                    epoll_ctl(epoll_fd, EPOLL_CTL_DEL, fd, NULL);
                    remove_client(fd);
                    close(fd);
                    broadcast_message(fd, notice);
                } else {
                    char out_msg[BUF_SIZE + 64];
                    snprintf(out_msg, sizeof(out_msg), "[사용자 %d]: %s", fd, buf);
                    printf("%s", out_msg);
                    broadcast_message(fd, out_msg);
                }
            }
        }
    }

    close(server_fd);
    close(epoll_fd);
    return 0;
}
