#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <pthread.h>

#define ROUNDS 5 // 부모-자식 교대 출력 반복 횟수

int turn = 0; // 이진 플래그 (0: 부모 차례, 1: 자식 차례)
pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;
pthread_cond_t cond = PTHREAD_COND_INITIALIZER;

// 자식 쓰레드 실행 함수
void *child_thread(void *arg) {
    for (int i = 0; i < ROUNDS; i++) {
        pthread_mutex_lock(&mutex);

        // 자신의 차례(turn == 1)가 될 때까지 조건변수에서 대기
        while (turn != 1) {
            pthread_cond_wait(&cond, &mutex);
        }

        sleep(1); // 1초 대기
        printf("[%d회차] hello child\n", i + 1);
        fflush(stdout);

        turn = 0; // 이진 플래그를 부모 차례(0)로 변경
        pthread_cond_signal(&cond); // 대기 중인 부모 쓰레드 깨우기
        pthread_mutex_unlock(&mutex);
    }
    return NULL;
}

int main() {
    pthread_t tid;

    printf("=== 부모-자식 쓰레드 1초 간격 교대 출력 시작 (이진 플래그 + 뮤텍스 + 조건변수) ===\n\n");

    if (pthread_create(&tid, NULL, child_thread, NULL) != 0) {
        perror("pthread_create 실패");
        exit(1);
    }

    // 부모 쓰레드 실행 루프
    for (int i = 0; i < ROUNDS; i++) {
        pthread_mutex_lock(&mutex);

        // 자신의 차례(turn == 0)가 될 때까지 조건변수에서 대기
        while (turn != 0) {
            pthread_cond_wait(&cond, &mutex);
        }

        sleep(1); // 1초 대기
        printf("[%d회차] hello parent\n", i + 1);
        fflush(stdout);

        turn = 1; // 이진 플래그를 자식 차례(1)로 변경
        pthread_cond_signal(&cond); // 대기 중인 자식 쓰레드 깨우기
        pthread_mutex_unlock(&mutex);
    }

    pthread_join(tid, NULL);

    pthread_mutex_destroy(&mutex);
    pthread_cond_destroy(&cond);

    printf("\n=== 교대 출력 실습이 정상 종료되었습니다. ===\n");
    return 0;
}
