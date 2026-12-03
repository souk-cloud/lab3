#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <sys/wait.h>

#define PORT 8080
#define BUF_SIZE 8192

void execute_cgi(int client_fd, const char *path, const char *method, const char *query, const char *body) {
    int in_pipe[2], out_pipe[2];
    if (pipe(in_pipe) < 0 || pipe(out_pipe) < 0) {
        perror("pipe 실패");
        return;
    }

    pid_t pid = fork();
    if (pid == 0) {
        // 자식 프로세스: CGI 표준 입출력 리다이렉션 및 환경변수 설정
        close(in_pipe[1]);
        close(out_pipe[0]);
        dup2(in_pipe[0], STDIN_FILENO);
        dup2(out_pipe[1], STDOUT_FILENO);
        close(in_pipe[0]);
        close(out_pipe[1]);

        setenv("REQUEST_METHOD", method, 1);
        if (strcmp(method, "GET") == 0) {
            setenv("QUERY_STRING", query ? query : "", 1);
        } else if (strcmp(method, "POST") == 0) {
            char len_buf[32];
            snprintf(len_buf, sizeof(len_buf), "%zu", body ? strlen(body) : 0);
            setenv("CONTENT_LENGTH", len_buf, 1);
        }

        execl(path, path, NULL);
        perror("execl 실패");
        exit(1);
    } else if (pid > 0) {
        // 부모 프로세스: POST 본문 전달 후 CGI 출력 결과를 클라이언트에 전송
        close(in_pipe[0]);
        close(out_pipe[1]);

        if (strcmp(method, "POST") == 0 && body != NULL && strlen(body) > 0) {
            write(in_pipe[1], body, strlen(body));
        }
        close(in_pipe[1]);

        const char *http_ok = "HTTP/1.1 200 OK\r\n";
        send(client_fd, http_ok, strlen(http_ok), 0);

        char cgi_out[BUF_SIZE];
        ssize_t n;
        while ((n = read(out_pipe[0], cgi_out, sizeof(cgi_out))) > 0) {
            send(client_fd, cgi_out, n, 0);
        }
        close(out_pipe[0]);
        waitpid(pid, NULL, 0);
    }
}

void serve_file(int client_fd, const char *filename) {
    FILE *fp = fopen(filename, "r");
    if (!fp) {
        const char *not_found = "HTTP/1.1 404 Not Found\r\nContent-Type: text/plain\r\n\r\n404 Not Found";
        send(client_fd, not_found, strlen(not_found), 0);
        return;
    }

    const char *header = "HTTP/1.1 200 OK\r\nContent-Type: text/html; charset=UTF-8\r\n\r\n";
    send(client_fd, header, strlen(header), 0);

    char file_buf[BUF_SIZE];
    size_t n;
    while ((n = fread(file_buf, 1, sizeof(file_buf), fp)) > 0) {
        send(client_fd, file_buf, n, 0);
    }
    fclose(fp);
}

void handle_client(int client_fd) {
    char req[BUF_SIZE] = {0};
    ssize_t total = recv(client_fd, req, sizeof(req) - 1, 0);
    if (total <= 0) {
        close(client_fd);
        return;
    }

    char method[16] = {0}, url[256] = {0}, proto[32] = {0};
    sscanf(req, "%15s %255s %31s", method, url, proto);
    printf("[HTTP 요청] %s %s\n", method, url);

    // 헤더와 본문(\r\n\r\n) 분리
    char *body = strstr(req, "\r\n\r\n");
    if (body) body += 4;

    // URL에서 경로와 쿼리 스트링(?) 분리
    char path[256] = {0};
    char *query = strchr(url, '?');
    if (query) {
        *query = '\0';
        query++;
    }
    strncpy(path, url, sizeof(path) - 1);

    if (strncmp(path, "/cgi-bin/", 9) == 0) {
        char local_cgi[300];
        snprintf(local_cgi, sizeof(local_cgi), ".%s", path);
        execute_cgi(client_fd, local_cgi, method, query, body);
    } else if (strcmp(method, "GET") == 0) {
        if (strcmp(path, "/") == 0) {
            serve_file(client_fd, "index.html");
        } else {
            char local_file[300];
            snprintf(local_file, sizeof(local_file), ".%s", path);
            serve_file(client_fd, local_file);
        }
    } else {
        const char *bad_req = "HTTP/1.1 405 Method Not Allowed\r\n\r\nMethod Not Allowed";
        send(client_fd, bad_req, strlen(bad_req), 0);
    }

    close(client_fd);
}

int main() {
    int server_fd = socket(AF_INET, SOCK_STREAM, 0);
    int opt = 1;
    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(PORT);

    if (bind(server_fd, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
        perror("bind 실패");
        exit(1);
    }
    listen(server_fd, 10);

    printf("=== 미니 HTTP & CGI 웹서버 실행 중 (http://127.0.0.1:%d) ===\n", PORT);

    while (1) {
        int client_fd = accept(server_fd, NULL, NULL);
        if (client_fd >= 0) {
            handle_client(client_fd);
        }
    }

    close(server_fd);
    return 0;
}
