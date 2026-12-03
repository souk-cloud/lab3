#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <sys/select.h>

#define SERVER_IP "127.0.0.1"
#define PORT 9001
#define BUF_SIZE 512

int main() {
    int sock_fd;
    struct sockaddr_in server_addr;
    fd_set read_fds;
    char buf[BUF_SIZE];

    sock_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (sock_fd == -1) {
        perror("socket 실패");
        exit(1);
    }

    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = inet_addr(SERVER_IP);
    server_addr.sin_port = htons(PORT);

    if (connect(sock_fd, (struct sockaddr *)&server_addr, sizeof(server_addr)) == -1) {
        perror("connect 실패");
        close(sock_fd);
        exit(1);
    }

    printf("=== 다중 채팅방에 접속했습니다 (종료: /quit) ===\n");

    int max_fd = (sock_fd > STDIN_FILENO ? sock_fd : STDIN_FILENO) + 1;

    while (1) {
        FD_ZERO(&read_fds);
        FD_SET(STDIN_FILENO, &read_fds);
        FD_SET(sock_fd, &read_fds);

        if (select(max_fd, &read_fds, NULL, NULL, NULL) == -1) {
            perror("select 오류");
            break;
        }

        // 키보드 입력 전송
        if (FD_ISSET(STDIN_FILENO, &read_fds)) {
            if (fgets(buf, BUF_SIZE, stdin) == NULL) break;
            if (strncmp(buf, "/quit", 5) == 0) {
                printf("채팅방을 나갑니다.\n");
                break;
            }
            send(sock_fd, buf, strlen(buf), 0);
        }

        // 서버로부터 브로드캐스트 메시지 수신
        if (FD_ISSET(sock_fd, &read_fds)) {
            memset(buf, 0, BUF_SIZE);
            ssize_t len = recv(sock_fd, buf, BUF_SIZE - 1, 0);
            if (len <= 0) {
                printf("서버와의 연결이 종료되었습니다.\n");
                break;
            }
            printf("%s", buf);
            fflush(stdout);
        }
    }

    close(sock_fd);
    return 0;
}
