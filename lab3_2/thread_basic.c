#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <pthread.h>

#define NUM_THREADS 3

// 각 쓰레드가 실행할 작업 함수
void *worker_thread(void *arg) {
    int thread_num = *(int *)arg;
    pthread_t tid = pthread_self(); // 현재 쓰레드의 고유 ID 획득

    printf("  [쓰레드 #%d] 시작 (TID: %lu) - 1초간 작업 수행 중...\n", thread_num, (unsigned long)tid);
    sleep(1);

    // 메인 쓰레드로 반환할 결과값 동적 할당
    int *result = malloc(sizeof(int));
    *result = thread_num * 100;

    printf("  [쓰레드 #%d] 작업 완료. 결과값 %d 반환 후 종료합니다.\n", thread_num, *result);
    pthread_exit((void *)result);
}

int main() {
    pthread_t threads[NUM_THREADS];
    int thread_args[NUM_THREADS];

    printf("[메인 쓰레드 (TID: %lu)] %d개의 작업 쓰레드를 생성합니다.\n",
           (unsigned long)pthread_self(), NUM_THREADS);

    // 1. pthread_create()를 이용한 쓰레드 생성
    for (int i = 0; i < NUM_THREADS; i++) {
        thread_args[i] = i + 1;
        if (pthread_create(&threads[i], NULL, worker_thread, &thread_args[i]) != 0) {
            perror("pthread_create 실패");
            exit(1);
        }
    }

    // 2. pthread_join()을 이용한 쓰레드 종료 대기 및 반환값 회수
    for (int i = 0; i < NUM_THREADS; i++) {
        void *ret_val;
        if (pthread_join(threads[i], &ret_val) != 0) {
            perror("pthread_join 실패");
            exit(1);
        }
        int *res = (int *)ret_val;
        printf("[메인 쓰레드] 쓰레드 #%d 회수 완료 -> 반환값: %d\n", i + 1, *res);
        free(res);
    }

    printf("[메인 쓰레드] 모든 쓰레드가 정상 종료되었습니다.\n");
    return 0;
}
