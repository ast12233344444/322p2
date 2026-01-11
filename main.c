#include <stdio.h>
#include <stdlib.h>
#include "hash_parallelization_v3.h"

int main(void) {
    // 1. Initialize parameters
    // Example values: n=1000, m=800, t=4, k=10
    struct timespec ts;
    init(1500000, 1500000, 2, 10000, 12345);

    printf("--- Initializing Arrays ---\n");
    if (array_allocation() != 0) {
        fprintf(stderr, "Allocation failed\n");
        return 1;
    }

    // 2. Set up test values
    for (int i = 0; i < m; i++) {
        entry_list[i].value = i * 13; // Arbitrary unique values
        entry_list[i].timestamp = 0;
    }

    printf("--- Running h_1 Speedup Comparison ---\n");
    speedup_comparison_h_1();

    array_deallocation();
    array_allocation();

    for (int i = 0; i < m; i++) {
        entry_list[i].value = i * 17;
        entry_list[i].timestamp = 0;
    }

    printf("--- Running Parallel h_2 ---\n");
    clock_gettime(CLOCK_MONOTONIC, &ts);
    long start = ts.tv_sec * 1000000  + ts.tv_nsec / 1000;
    parallel_h_2();
    clock_gettime(CLOCK_MONOTONIC, &ts);
    long end = ts.tv_sec * 1000000  + ts.tv_nsec / 1000;
    printf("h_2 Execution Time: %f s\n", (double)(end - start) / CLOCKS_PER_SEC);

    check_entry_list();
    array_deallocation();

    return 0;
}