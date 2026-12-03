#ifndef QUICKSORT_H
#define QUICKSORT_H

#include <stddef.h>

void quicksort(int arr[], size_t left, size_t right);

int quicksort_parallel(
    int arr[],
    size_t size,
    size_t max_threads
);

#endif