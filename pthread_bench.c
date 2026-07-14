#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <time.h>
#include <unistd.h>

#define MAX_TASK 2000

void *thread_task(void *arg) {
    // 模拟10ms IO等待
    usleep(10000);
    return NULL;
}

int main(int argc, char *argv[]) {
    if (argc != 2) {
        printf("用法: %s 任务数量\n", argv[0]);
        return 1;
    }
    int task_num = atoi(argv[1]);
    if (task_num <= 0 || task_num > MAX_TASK) {
        printf("任务数量请在1~%d之间\n", MAX_TASK);
        return 1;
    }

    pthread_t tids[MAX_TASK];
    struct timespec start, end;

    clock_gettime(CLOCK_MONOTONIC, &start);
    
    // 创建所有线程
    for (int i = 0; i < task_num; i++) {
        pthread_create(&tids[i], NULL, thread_task, NULL);
    }
    // 等待所有线程执行完毕
    for (int i = 0; i < task_num; i++) {
        pthread_join(tids[i], NULL);
    }

    clock_gettime(CLOCK_MONOTONIC, &end);

    double total = (end.tv_sec - start.tv_sec) + (end.tv_nsec - start.tv_nsec) / 1000000000.0;
    printf("[多线程] 任务数:%d 总耗时:%.4fs\n", task_num, total);
    return 0;
}
