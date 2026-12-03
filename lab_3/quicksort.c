#include <stdlib.h>
#include <errno.h>

#include "quicksort.h"
#include "thread_pool.h"

#define PARALLEL_THRESHOLD 4096


static void swap(int *a, int *b)
{
    int temp = *a;
    *a = *b;
    *b = temp;
}


static size_t partition(int arr[], size_t left, size_t right)
{
    size_t middle = left + (right - left) / 2;

    if (arr[middle] < arr[left])
        swap(&arr[middle], &arr[left]);

    if (arr[right] < arr[left])
        swap(&arr[right], &arr[left]);

    if (arr[right] < arr[middle])
        swap(&arr[right], &arr[middle]);

    swap(&arr[middle], &arr[right]);

    int pivot = arr[right];

    size_t i = left;

    for (size_t j = left; j < right; j++)
    {
        if (arr[j] <= pivot)
        {
            swap(&arr[i], &arr[j]);
            i++;
        }
    }

    swap(&arr[i], &arr[right]);

    return i;
}


void quicksort(int arr[], size_t left, size_t right)
{
    while (left < right)
    {
        size_t pivot_index = partition(arr, left, right);

        if (pivot_index - left < right - pivot_index)
        {
            if (pivot_index > left)
                quicksort(arr, left, pivot_index - 1);

            left = pivot_index + 1;
        }
        else
        {
            if (pivot_index < right)
                quicksort(arr, pivot_index + 1, right);

            if (pivot_index == 0)
                break;

            right = pivot_index - 1;
        }
    }
}


typedef struct
{
    int *arr;
    ThreadPool *pool;

} QuickSortContext;


static void parallel_sort_task(
    void *context,
    size_t left,
    size_t right
)
{
    QuickSortContext *sort_context = context;

    int *arr = sort_context->arr;

    if (left >= right)
        return;

    size_t segment_size = right - left + 1;

    if (segment_size <= PARALLEL_THRESHOLD)
    {
        quicksort(arr, left, right);
        return;
    }

    size_t pivot_index = partition(arr, left, right);

    if (pivot_index > left)
    {
        int rc = thread_pool_submit(
            sort_context->pool,
            left,
            pivot_index - 1
        );

        if (rc != 0)
            quicksort(arr, left, pivot_index - 1);
    }

    if (pivot_index < right)
    {
        int rc = thread_pool_submit(
            sort_context->pool,
            pivot_index + 1,
            right
        );

        if (rc != 0)
            quicksort(arr, pivot_index + 1, right);
    }
}


int quicksort_parallel(
    int arr[],
    size_t size,
    size_t max_threads
)
{
    if (arr == NULL || size == 0 || max_threads == 0)
        return EINVAL;

    ThreadPool pool;

    int rc = thread_pool_init(&pool, max_threads);

    if (rc != 0)
        return rc;

    QuickSortContext context;

    context.arr = arr;
    context.pool = &pool;

    rc = thread_pool_run(
        &pool,
        parallel_sort_task,
        &context,
        0,
        size - 1
    );

    int destroy_rc = thread_pool_destroy(&pool);

    if (rc == 0)
        rc = destroy_rc;

    return rc;
}