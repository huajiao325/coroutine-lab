#include <stdio.h>
#include <stdlib.h>
#include <ucontext.h>
#include <time.h>
#include <unistd.h>

#define STACK_SIZE  (1024 * 64)
#define MAX_TASK    2000

enum CoState { READY, RUNNING, SUSPENDED, FINISHED };

typedef struct {
    ucontext_t ctx;
    enum CoState state;
    char stack[STACK_SIZE];
} Coroutine;

typedef struct {
    ucontext_t main_ctx;
    Coroutine tasks[MAX_TASK];
    int current;
    int task_num;
} Scheduler;

static Scheduler sch;

static void co_task(void) {
    // 模拟IO等待：主动让出CPU，回到调度器
    sch.tasks[sch.current].state = SUSPENDED;
    swapcontext(&sch.tasks[sch.current].ctx, &sch.main_ctx);
    // IO完成，协程恢复后直接结束
    sch.tasks[sch.current].state = FINISHED;
}

static void scheduler_init(int n) {
    sch.task_num = n;
    sch.current = -1;
    for (int i = 0; i < n; i++) {
        Coroutine *co = &sch.tasks[i];
        getcontext(&co->ctx);
        co->ctx.uc_stack.ss_sp = co->stack;
        co->ctx.uc_stack.ss_size = STACK_SIZE;
        co->ctx.uc_link = &sch.main_ctx;
        makecontext(&co->ctx, co_task, 0);
        co->state = READY;
    }
}

static void scheduler_run(void) {
    // 第一轮：启动所有协程，全部进入IO等待状态
    for (int i = 0; i < sch.task_num; i++) {
        if (sch.tasks[i].state == READY) {
            sch.current = i;
            sch.tasks[i].state = RUNNING;
            swapcontext(&sch.main_ctx, &sch.tasks[i].ctx);
        }
    }
    // 模拟所有IO并发等待10ms
    usleep(10000);
    // 第二轮：恢复所有挂起的协程，执行完毕
    for (int i = 0; i < sch.task_num; i++) {
        if (sch.tasks[i].state == SUSPENDED) {
            sch.current = i;
            sch.tasks[i].state = RUNNING;
            swapcontext(&sch.main_ctx, &sch.tasks[i].ctx);
        }
    }
}

int main(int argc, char *argv[]) {
    if (argc != 2) {
        printf("用法: %s 任务数量\n", argv[0]);
        return 1;
    }
    int n = atoi(argv[1]);
    if (n <= 0 || n > MAX_TASK) {
        printf("任务数量请在1~%d之间\n", MAX_TASK);
        return 1;
    }

    struct timespec start, end;
    scheduler_init(n);

    clock_gettime(CLOCK_MONOTONIC, &start);
    scheduler_run();
    clock_gettime(CLOCK_MONOTONIC, &end);

    double total = (end.tv_sec - start.tv_sec) + (end.tv_nsec - start.tv_nsec) / 1000000000.0;
    printf("[协程] 任务数:%d 总耗时:%.4fs\n", n, total);
    return 0;
}
