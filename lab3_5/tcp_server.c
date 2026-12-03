#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>

#define PORT 9000
#define BUF_SIZE 256

int main() {
    int server_fd, client_fd;
    struct sockaddr_in server_addr, client_addr;
    socklen_t client_len = sizeof(client_addr);
    char buffer[BUF_SIZE];

    // 1. TCP 소켓 생성 (IPv4, 연결 지향형 TCP)
    server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd == -1) {
        perror("socket 생성 실패");
        exit(1);
    }

    // 서버 재실행 시 포트 점유(TIME_WAIT) 오류 방지 옵션
    int opt = 1;
    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    // 2. 서버 주소 구조체 초기화 및 bind()
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY; // 모든 네트워크 인터페이스 허용
    server_addr.sin_port = htons(PORT);

    if (bind(server_fd, (struct sockaddr *)&server_addr, sizeof(server_addr)) == -1) {
        perror("bind 실패");
        close(server_fd);
        exit(1);
    }

    // 3. 연결 대기 상태 진입 (listen)
    if (listen(server_fd, 5) == -1) {
        perror("listen 실패");
        close(server_fd);
        exit(1);
    }

    printf("=== TCP 에코 서버 실행 중 (포트: %d) ===\n", PORT);
    printf("클라이언트 연결을 기다립니다...\n");

    // 4. 클라이언트 연결 수락 (accept)
    client_fd = accept(server_fd, (struct sockaddr *)&client_addr, &client_len);
    if (client_fd == -1) {
        perror("accept 실패");
        close(server_fd);
        exit(1);
    }

    printf("[서버] 클라이언트 접속 완료 (%s:%d)\n",
           inet_ntoa(client_addr.sin_addr), ntohs(client_addr.sin_port));

    // 5. 데이터 수신(recv) 및 에코 송신(send)
    while (1) {
        memset(buffer, 0, BUF_SIZE);
        ssize_t str_len = recv(client_fd, buffer, BUF_SIZE - 1, 0);
        if (str_len <= 0) {
            printf("[서버] 클라이언트 연결이 종료되었습니다.\n");
            break;
        }
        printf("[서버 수신]: %s", buffer);
        send(client_fd, buffer, str_len, 0); // 받은 내용 그대로 반환
    }

    close(client_fd);
    close(server_fd);
    return 0;
}
