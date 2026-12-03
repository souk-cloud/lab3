#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <pthread.h>

#define BUFFER_SIZE 5        // 제한 버퍼 최대 크기
#define NUM_PRODUCERS 2      // 생산자 쓰레드 수 (2명)
#define NUM_CONSUMERS 2      // 소비자 쓰레드 수 (2명)
#define ITEMS_PER_WORKER 6   // 각 작업자당 생산/소비할 아이템 수

typedef struct {
    int item[BUFFER_SIZE];
    int totalitems;          // 현재 버퍼에 들어있는 아이템 개수
    int in;                  // 생산자가 데이터를 넣을 인덱스
    int out;                 // 소비자가 데이터를 꺼낼 인덱스
    pthread_mutex_t mutex;
    pthread_cond_t not_full; // 버퍼에 빈 공간이 생겼음을 알리는 조건변수
    pthread_cond_t not_empty;// 버퍼에 데이터가 들어왔음을 알리는 조건변수
} buffer_t;

buffer_t bb = {
    .totalitems = 0,
    .in = 0,
    .out = 0,
    .mutex = PTHREAD_MUTEX_INITIALIZER,
    .not_full = PTHREAD_COND_INITIALIZER,
    .not_empty = PTHREAD_COND_INITIALIZER
};

// 버퍼에 아이템 삽입 (생산자 호출)
void insert_item(int prod_id, int item) {
    pthread_mutex_lock(&bb.mutex);

    // 다중 생산자 환경에서는 깨어난 뒤에도 조건을 재검사해야 하므로 while문 사용
    while (bb.totalitems >= BUFFER_SIZE) {
        printf("  [생산자 %d] 버퍼 가득 참(5/5) -> 대기(wait)...\n", prod_id);
        pthread_cond_wait(&bb.not_full, &bb.mutex);
    }

    bb.item[bb.in] = item;
    bb.in = (bb.in + 1) % BUFFER_SIZE;
    bb.totalitems++;

    printf("[생산자 %d] 아이템 생산: %3d (현재 버퍼 개수: %d/%d)\n",
           prod_id, item, bb.totalitems, BUFFER_SIZE);

    pthread_cond_signal(&bb.not_empty); // 대기 중인 소비자 깨우기
    pthread_mutex_unlock(&bb.mutex);
}

// 버퍼에서 아이템 추출 (소비자 호출)
int remove_item(int cons_id) {
    pthread_mutex_lock(&bb.mutex);

    while (bb.totalitems <= 0) {
        printf("  [소비자 %d] 버퍼 비어 있음(0/5) -> 대기(wait)...\n", cons_id);
        pthread_cond_wait(&bb.not_empty, &bb.mutex);
    }

    int item = bb.item[bb.out];
    bb.out = (bb.out + 1) % BUFFER_SIZE;
    bb.totalitems--;

    printf("    [소비자 %d] 아이템 소비: %3d (현재 버퍼 개수: %d/%d)\n",
           cons_id, item, bb.totalitems, BUFFER_SIZE);

    pthread_cond_signal(&bb.not_full); // 대기 중인 생산자 깨우기
    pthread_mutex_unlock(&bb.mutex);
    return item;
}

void *producer(void *arg) {
    int prod_id = *(int *)arg;
    for (int i = 1; i <= ITEMS_PER_WORKER; i++) {
        int item = prod_id * 100 + i; // 생산자 1은 101~106, 생산자 2는 201~206 생성
        insert_item(prod_id, item);
        usleep((rand() % 300 + 100) * 1000); // 0.1~0.4초 랜덤 작업 시간
    }
    return NULL;
}

void *consumer(void *arg) {
    int cons_id = *(int *)arg;
    for (int i = 1; i <= ITEMS_PER_WORKER; i++) {
        remove_item(cons_id);
        usleep((rand() % 400 + 150) * 1000); // 0.15~0.55초 랜덤 소비 시간
    }
    return NULL;
}

int main() {
    pthread_t prod_threads[NUM_PRODUCERS];
    pthread_t cons_threads[NUM_CONSUMERS];
    int prod_ids[NUM_PRODUCERS];
    int cons_ids[NUM_CONSUMERS];

    srand(time(NULL));
    printf("=== 다중 생산자(%d명)-소비자(%d명) 제한 버퍼(크기 %d) 실습 시작 ===\n\n",
           NUM_PRODUCERS, NUM_CONSUMERS, BUFFER_SIZE);

    for (int i = 0; i < NUM_PRODUCERS; i++) {
        prod_ids[i] = i + 1;
        pthread_create(&prod_threads[i], NULL, producer, &prod_ids[i]);
    }
    for (int i = 0; i < NUM_CONSUMERS; i++) {
        cons_ids[i] = i + 1;
        pthread_create(&cons_threads[i], NULL, consumer, &cons_ids[i]);
    }

    for (int i = 0; i < NUM_PRODUCERS; i++) {
        pthread_join(prod_threads[i], NULL);
    }
    for (int i = 0; i < NUM_CONSUMERS; i++) {
        pthread_join(cons_threads[i], NULL);
    }

    printf("\n=== 모든 생산 및 소비 작업이 데이터 유실 없이 완료되었습니다. ===\n");
    return 0;
}
