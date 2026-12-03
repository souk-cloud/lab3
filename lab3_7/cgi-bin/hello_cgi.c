#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(void) {
    char *method = getenv("REQUEST_METHOD");
    char *query = getenv("QUERY_STRING");
    char *len_str = getenv("CONTENT_LENGTH");
    char post_data[1024] = {0};

    if (method != NULL && strcmp(method, "POST") == 0 && len_str != NULL) {
        int len = atoi(len_str);
        if (len > 0 && len < (int)sizeof(post_data)) {
            fread(post_data, 1, len, stdin);
        }
    }

    printf("Content-Type: text/html; charset=UTF-8\r\n\r\n");
    printf("<html><body>\n");
    printf("<h2>CGI 프로그램 실행 결과</h2>\n");
    printf("<p><b>요청 메소드 (REQUEST_METHOD):</b> %s</p>\n", method ? method : "NONE");
    if (method && strcmp(method, "GET") == 0) {
        printf("<p><b>GET 쿼리 문자열 (QUERY_STRING):</b> %s</p>\n", query ? query : "");
    } else if (method && strcmp(method, "POST") == 0) {
        printf("<p><b>POST 본문 데이터 (Body):</b> %s</p>\n", post_data);
    }
    printf("<a href=\"/\">메인으로 돌아가기</a>\n");
    printf("</body></html>\n");
    return 0;
}
