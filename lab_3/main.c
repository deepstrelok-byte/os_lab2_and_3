#define _POSIX_C_SOURCE 200809L
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <errno.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include <sys/syscall.h>

#include "quicksort.h"

#define DEFAULT_SIZE 20
#define DEFAULT_THREADS 1
#define MAX_THREADS 256
#define MAX_PRINT_SIZE 100


static int parse_size(const char *str, size_t *result)
{
    char *endptr;

    errno = 0;

    unsigned long long value = strtoull(str, &endptr, 10);

    if (errno != 0
        || endptr == str
        || *endptr != '\0'
        || str[0] == '-'
        || value == 0
        || value > SIZE_MAX)
    {
        return 0;
    }

    *result = (size_t)value;

    return 1;
}


static int check_sorted(const int arr[], size_t size)
{
    for (size_t i = 1; i < size; i++)
    {
        if (arr[i - 1] > arr[i])
            return 0;
    }

    return 1;
}


static void print_array(const int arr[], size_t size)
{
    for (size_t i = 0; i < size; i++)
    {
        printf("%d ", arr[i]);
    }

    printf("\n");
}


int main(int argc, char *argv[])
{
    size_t size = DEFAULT_SIZE;
    size_t max_threads = DEFAULT_THREADS;

    for (int i = 1; i < argc; i++)
    {
        if (strcmp(argv[i], "-n") == 0 && i + 1 < argc)
        {
            if (!parse_size(argv[++i], &size))
            {
                fprintf(stderr, "Invalid array size\n");
                return EXIT_FAILURE;
            }
        }
        else if (strcmp(argv[i], "-t") == 0 && i + 1 < argc)
        {
            if (!parse_size(argv[++i], &max_threads))
            {
                fprintf(stderr, "Invalid thread count\n");
                return EXIT_FAILURE;
            }
        }
        else
        {
            fprintf(
                stderr,
                "Usage: %s [-n array_size] [-t thread_count]\n",
                argv[0]
            );

            return EXIT_FAILURE;
        }
    }

    if (size > SIZE_MAX / sizeof(int))
    {
        fprintf(stderr, "Array is too large\n");
        return EXIT_FAILURE;
    }

    if (max_threads > MAX_THREADS)
    {
        fprintf(
            stderr,
            "Maximum supported thread count is %d\n",
            MAX_THREADS
        );

        return EXIT_FAILURE;
    }

    int *arr = malloc(size * sizeof(int));

    if (arr == NULL)
    {
        perror("malloc");
        return EXIT_FAILURE;
    }

    srand((unsigned int)time(NULL));

    for (size_t i = 0; i < size; i++)
    {
        arr[i] = rand() - RAND_MAX / 2;
    }

    printf("Array size: %zu\n", size);
    printf("Maximum threads: %zu\n", max_threads);

    printf(
        "Main thread: PID=%ld, TID=%ld\n",
        (long)getpid(),
        syscall(SYS_gettid)
    );

    if (size <= MAX_PRINT_SIZE)
    {
        printf("\nOriginal array:\n");
        print_array(arr, size);
    }

    struct timespec start;
    struct timespec end;

    if (clock_gettime(CLOCK_MONOTONIC, &start) != 0)
    {
        perror("clock_gettime");
        free(arr);
        return EXIT_FAILURE;
    }

    int rc = quicksort_parallel(arr, size, max_threads);

    if (clock_gettime(CLOCK_MONOTONIC, &end) != 0)
    {
        perror("clock_gettime");
        free(arr);
        return EXIT_FAILURE;
    }

    double elapsed =
        (end.tv_sec - start.tv_sec)
        + (end.tv_nsec - start.tv_nsec) / 1000000000.0;

    if (rc != 0)
    {
        fprintf(
            stderr,
            "Warning: sorting infrastructure returned error: %s\n",
            strerror(rc)
        );
    }

    if (size <= MAX_PRINT_SIZE)
    {
        printf("\nSorted array:\n");
        print_array(arr, size);
    }

    if (check_sorted(arr, size))
    {
        printf("\nSorting successful!\n");
    }
    else
    {
        fprintf(stderr, "\nSorting failed!\n");
        free(arr);
        return EXIT_FAILURE;
    }

    printf("Elapsed time: %.6f seconds\n", elapsed);

    free(arr);

    return EXIT_SUCCESS;
}