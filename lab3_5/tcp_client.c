#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>

#define SERVER_IP "127.0.0.1"
#define PORT 9000
#define BUF_SIZE 256

int main() {
    int sock_fd;
    struct sockaddr_in server_addr;
    char send_buf[BUF_SIZE];
    char recv_buf[BUF_SIZE];

    // 1. 클라이언트 소켓 생성
    sock_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (sock_fd == -1) {
        perror("socket 생성 실패");
        exit(1);
    }

    // 2. 접속할 서버 주소 설정
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = inet_addr(SERVER_IP);
    server_addr.sin_port = htons(PORT);

    // 3. 서버에 연결 요청 (connect)
    if (connect(sock_fd, (struct sockaddr *)&server_addr, sizeof(server_addr)) == -1) {
        perror("connect 실패 (서버가 먼저 실행되어야 합니다)");
        close(sock_fd);
        exit(1);
    }

    printf("=== TCP 서버(%s:%d)에 연결되었습니다 ===\n", SERVER_IP, PORT);
    printf("전송할 메시지를 입력하세요. (종료하려면 quit 입력)\n\n");

    while (1) {
        printf("입력 > ");
        if (fgets(send_buf, BUF_SIZE, stdin) == NULL) break;

        if (strncmp(send_buf, "quit", 4) == 0) {
            printf("연결을 종료합니다.\n");
            break;
        }

        send(sock_fd, send_buf, strlen(send_buf), 0);

        memset(recv_buf, 0, BUF_SIZE);
        ssize_t str_len = recv(sock_fd, recv_buf, BUF_SIZE - 1, 0);
        if (str_len <= 0) {
            printf("서버로부터 연결이 끊어졌습니다.\n");
            break;
        }
        printf("서버 에코 응답 > %s", recv_buf);
    }

    close(sock_fd);
    return 0;
}
