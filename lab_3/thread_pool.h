#ifndef THREAD_POOL_H
#define THREAD_POOL_H

#include <stddef.h>
#include <pthread.h>

typedef void (*TaskFunction)(void *context, size_t left, size_t right);

typedef struct Task
{
    size_t left;
    size_t right;
    struct Task *next;
} Task;

typedef struct ThreadPool
{
    pthread_t *threads;

    size_t max_threads;
    size_t worker_capacity;
    size_t created_workers;

    Task *head;
    Task *tail;

    size_t outstanding_tasks;

    int stopping;
    int worker_error;

    pthread_mutex_t mutex;
    pthread_cond_t condition;

    int mutex_initialized;
    int condition_initialized;

    TaskFunction task_function;
    void *context;

} ThreadPool;

int thread_pool_init(ThreadPool *pool, size_t max_threads);

int thread_pool_submit(ThreadPool *pool, size_t left, size_t right);

int thread_pool_run(
    ThreadPool *pool,
    TaskFunction function,
    void *context,
    size_t left,
    size_t right
);

int thread_pool_destroy(ThreadPool *pool);

#endif