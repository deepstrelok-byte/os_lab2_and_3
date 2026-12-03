#define _GNU_SOURCE

#include <stdio.h>
#include <stdlib.h>
#include <errno.h>
#include <unistd.h>
#include <sys/syscall.h>

#include "thread_pool.h"


static int worker_loop(ThreadPool *pool)
{
    while (1)
    {
        int rc = pthread_mutex_lock(&pool->mutex);

        if (rc != 0)
            return rc;

        while (pool->head == NULL
               && pool->outstanding_tasks > 0
               && !pool->stopping)
        {
            rc = pthread_cond_wait(&pool->condition, &pool->mutex);

            if (rc != 0)
            {
                pool->worker_error = rc;
                pool->stopping = 1;

                pthread_cond_broadcast(&pool->condition);
                pthread_mutex_unlock(&pool->mutex);

                return rc;
            }
        }

        if (pool->stopping || pool->outstanding_tasks == 0)
        {
            pthread_mutex_unlock(&pool->mutex);
            return 0;
        }

        Task *task = pool->head;

        pool->head = task->next;

        if (pool->head == NULL)
            pool->tail = NULL;

        pthread_mutex_unlock(&pool->mutex);

        pool->task_function(
            pool->context,
            task->left,
            task->right
        );

        free(task);

        rc = pthread_mutex_lock(&pool->mutex);

        if (rc != 0)
            return rc;

        pool->outstanding_tasks--;

        if (pool->outstanding_tasks == 0)
            pthread_cond_broadcast(&pool->condition);

        pthread_mutex_unlock(&pool->mutex);
    }
}


static void *worker_start(void *arg)
{
    ThreadPool *pool = arg;

    pid_t pid = getpid();
    long tid = syscall(SYS_gettid);

    printf("Worker started: PID=%ld, TID=%ld\n",
           (long)pid, tid);

    int rc = worker_loop(pool);

    if (rc != 0)
    {
        fprintf(stderr, "Worker error: %d\n", rc);
    }

    return NULL;
}


int thread_pool_init(ThreadPool *pool, size_t max_threads)
{
    if (pool == NULL || max_threads == 0)
        return EINVAL;

    *pool = (ThreadPool){0};

    pool->max_threads = max_threads;
    pool->worker_capacity = max_threads - 1;

    if (pool->worker_capacity > 0)
    {
        pool->threads = calloc(
            pool->worker_capacity,
            sizeof(pthread_t)
        );

        if (pool->threads == NULL)
            return ENOMEM;
    }

    int rc = pthread_mutex_init(&pool->mutex, NULL);

    if (rc != 0)
    {
        free(pool->threads);
        pool->threads = NULL;
        return rc;
    }

    pool->mutex_initialized = 1;

    rc = pthread_cond_init(&pool->condition, NULL);

    if (rc != 0)
    {
        pthread_mutex_destroy(&pool->mutex);
        pool->mutex_initialized = 0;

        free(pool->threads);
        pool->threads = NULL;

        return rc;
    }

    pool->condition_initialized = 1;

    return 0;
}


int thread_pool_submit(ThreadPool *pool, size_t left, size_t right)
{
    Task *task = malloc(sizeof(Task));

    if (task == NULL)
        return ENOMEM;

    task->left = left;
    task->right = right;
    task->next = NULL;

    int rc = pthread_mutex_lock(&pool->mutex);

    if (rc != 0)
    {
        free(task);
        return rc;
    }

    if (pool->stopping)
    {
        pthread_mutex_unlock(&pool->mutex);
        free(task);
        return ECANCELED;
    }

    if (pool->tail == NULL)
    {
        pool->head = task;
        pool->tail = task;
    }
    else
    {
        pool->tail->next = task;
        pool->tail = task;
    }

    pool->outstanding_tasks++;

    pthread_cond_signal(&pool->condition);

    pthread_mutex_unlock(&pool->mutex);

    return 0;
}


int thread_pool_run(
    ThreadPool *pool,
    TaskFunction function,
    void *context,
    size_t left,
    size_t right
)
{
    if (pool == NULL || function == NULL)
        return EINVAL;

    pool->task_function = function;
    pool->context = context;

    int rc = thread_pool_submit(pool, left, right);

    if (rc != 0)
        return rc;

    int first_error = 0;

    for (size_t i = 0; i < pool->worker_capacity; i++)
    {
        rc = pthread_create(
            &pool->threads[i],
            NULL,
            worker_start,
            pool
        );

        if (rc != 0)
        {
            first_error = rc;
            break;
        }

        pool->created_workers++;
    }

    rc = worker_loop(pool);

    if (rc != 0 && first_error == 0)
        first_error = rc;

    for (size_t i = 0; i < pool->created_workers; i++)
    {
        rc = pthread_join(pool->threads[i], NULL);

        if (rc != 0 && first_error == 0)
            first_error = rc;
    }

    if (pool->worker_error != 0 && first_error == 0)
        first_error = pool->worker_error;

    return first_error;
}


int thread_pool_destroy(ThreadPool *pool)
{
    if (pool == NULL)
        return EINVAL;

    int first_error = 0;

    if (pool->mutex_initialized)
    {
        int rc = pthread_mutex_lock(&pool->mutex);

        if (rc == 0)
        {
            pool->stopping = 1;

            if (pool->condition_initialized)
                pthread_cond_broadcast(&pool->condition);

            rc = pthread_mutex_unlock(&pool->mutex);
        }

        if (rc != 0)
            first_error = rc;
    }

    Task *current = pool->head;

    while (current != NULL)
    {
        Task *next = current->next;
        free(current);
        current = next;
    }

    if (pool->condition_initialized)
    {
        int rc = pthread_cond_destroy(&pool->condition);

        if (rc != 0 && first_error == 0)
            first_error = rc;
    }

    if (pool->mutex_initialized)
    {
        int rc = pthread_mutex_destroy(&pool->mutex);

        if (rc != 0 && first_error == 0)
            first_error = rc;
    }

    free(pool->threads);

    pool->threads = NULL;

    return first_error;
}