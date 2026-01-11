#include "hash_parallelization_v3.h"
#include <unistd.h>

#define NUM_WINDOWS (n / k)

typedef struct {
    int thread_id;
    int start_index;
    int end_index;
} thread_arg_t;


int array_allocation() {
    // Allocate hash_array (array of pointers to entries)
    hash_array = (struct entry_struct **)malloc(n * sizeof(struct entry_struct *));
    if (hash_array == NULL) return -1;

    // Initialize hash_array to null
    for (int i = 0; i < n; i++) {
        hash_array[i] = NULL;
    }

    // Allocate entry_list (array of actual entry structs)
    entry_list = (struct entry_struct *)malloc(m * sizeof(struct entry_struct));
    if (entry_list == NULL) return -1;

    // Allocate lock_list (array of mutexes)
    lock_list = (pthread_mutex_t *)malloc(n * sizeof(pthread_mutex_t));
    if (lock_list == NULL) return -1;

    for (int i = 0; i < n; i++) {
        pthread_mutex_init(&lock_list[i], NULL);
    }

    return 0;
}

int array_deallocation() {
    if (lock_list != NULL) {
        for (int i = 0; i < n; i++) {
            pthread_mutex_destroy(&lock_list[i]);
        }
        free(lock_list);
        lock_list = NULL;
    }

    if (hash_array != NULL) {
        free(hash_array);
        hash_array = NULL;
    }

    if (entry_list != NULL) {
        free(entry_list);
        entry_list = NULL;
    }

    return 0;
}

int empty() {
    printf("empty called \n");
}

int sequential_h_1() {
    struct timespec ts;
    /*pthread_t threads[t];
    thread_arg_t args[t];
    int chunk_size = m / t; // [cite: 255]

    for (int i = 0; i < t; i++) {
        args[i].thread_id = i;
        args[i].start_index = i * chunk_size;
        // Last thread handles remaining items (though m is divisible by t per PDF)
        args[i].end_index = (i == t - 1) ? m : (i + 1) * chunk_size;
        pthread_create(&threads[i], NULL, empty, &args[i]);
    }*/

    for (int j = 0; j < m; j++) {
        int i_val = entry_list[j].value;
        int c = 0;
        
        while (1) {
            int idx = (i_val + c) % n; // h_1 formula
            //pthread_mutex_trylock(&lock_list[idx]);
            //pthread_mutex_unlock(&lock_list[idx]);
            if (hash_array[idx] == NULL) {
                hash_array[idx] = &entry_list[j];
                clock_gettime(CLOCK_REALTIME, &ts);
                entry_list[j].timestamp = ts.tv_sec * 1000000000l + ts.tv_nsec; // Set timestamp
                break; // Mark processed and move to next
            } else {
                c++;
            }
        }
    }
    return 0;
}

void *worker_h_1(void *arg) {
    struct timespec ts;
    thread_arg_t *t_arg = (thread_arg_t *)arg;

    for (int j = t_arg->start_index; j < t_arg->end_index; j++) {
        int i_val = entry_list[j].value;
        int c = 0;

        while (1) {
            int idx = (i_val + c) % n;

            if (pthread_mutex_trylock(&lock_list[idx]) == 0) {
                //lock acquired
                if (hash_array[idx] == NULL) {
                        hash_array[idx] = &entry_list[j];
                        clock_gettime(CLOCK_MONOTONIC, &ts);
                        entry_list[j].timestamp = ts.tv_sec * 1000000000l + ts.tv_nsec;

                        pthread_mutex_unlock(&lock_list[idx]);
                        break;
                    } else {
                        pthread_mutex_unlock(&lock_list[idx]);
                        c++;
                    }
            }

        }
    }
    //printf("worker took %f seconds \n", (double)end / CLOCKS_PER_SEC);
    return NULL;
}


int parallel_h_1() {
    pthread_t threads[t];
    thread_arg_t args[t];
    int chunk_size = m / t; // [cite: 255]

    for (int i = 0; i < t; i++) {
        args[i].thread_id = i;
        args[i].start_index = i * chunk_size;
        // Last thread handles remaining items (though m is divisible by t per PDF)
        args[i].end_index = (i == t - 1) ? m : (i + 1) * chunk_size;
        pthread_create(&threads[i], NULL, worker_h_1, &args[i]);
    }

    for (int i = 0; i < t; i++) {
        pthread_join(threads[i], NULL);
    }
    return 0;
}


void *worker_h_2(void *arg) {
    struct timespec ts;
    thread_arg_t *t_arg = (thread_arg_t *)arg;
    int num_windows = n / k;

    int *locked_indices = malloc(num_windows * sizeof(int));
    for (int j = t_arg->start_index; j < t_arg->end_index; j++) {
        //if ((j - t_arg->start_index) % 1 == 0) {
        //    printf("worker h2 at %d %d \n",t_arg->thread_id, j - t_arg->start_index);
        //}
        int i_val = entry_list[j].value;
        int c = 0;

        while (1) {
            int rand_val = get_random_val();
            
            int locked_count = 0;
            int lock_success = 1;

            for (int cnt = 0; cnt < num_windows; cnt++) {
                //int window_idx = (rand_val + cnt) % num_windows;
                //int idx = ((i_val + c) % k) + (window_idx * (n / k));
                // ((i + c) mod k) + ((rand_val + cnt) mod (n/k)) * k
                int idx = (i_val + c) % k + ((rand_val + cnt)%(n/k))*k;

                if (idx >= n) idx %= n;

                if (pthread_mutex_trylock(&lock_list[idx]) == 0) {
                    locked_indices[locked_count++] = idx;
                } else {
                    for (int x = 0; x < locked_count; x++) {
                        pthread_mutex_unlock(&lock_list[locked_indices[x]]);
                    }
                    lock_success = 0;
                    break;
                }
            }

            if (lock_success) {
                int found_slot = 0;
                for (int cnt = 0; cnt < num_windows; cnt++) {
                    //int window_idx = (rand_val + cnt) % num_windows;
                    //int idx = ((i_val + c) % k) + (window_idx * (n / k));
                    // ((i + c) mod k) + ((rand_val + cnt) mod (n/k)) * k
                    int idx = (i_val + c) % k + ((rand_val + cnt)%(n/k))*k;
                    if (idx >= n) idx %= n;

                    if (hash_array[idx] == NULL) {
                        hash_array[idx] = &entry_list[j];
                        clock_gettime(CLOCK_REALTIME, &ts);
                        entry_list[j].timestamp = ts.tv_sec * 1000000000l + (ts.tv_nsec);

                        for (int x = 0; x < locked_count; x++) {
                            pthread_mutex_unlock(&lock_list[locked_indices[x]]);
                        }
                        found_slot = 1;
                        break; // Move to next entry
                    }
                }

                if (found_slot) {
                    break;
                } else {
                    for (int x = 0; x < locked_count; x++) {
                        pthread_mutex_unlock(&lock_list[locked_indices[x]]);
                    }
                    c++;
                }
            }
        }
    }
    
    free(locked_indices);
    return NULL;
}

int parallel_h_2() {
    pthread_t threads[t];
    thread_arg_t args[t];
    int chunk_size = m / t;

    for (int i = 0; i < t; i++) {
        args[i].thread_id = i;
        args[i].start_index = i * chunk_size;
        args[i].end_index = (i == t - 1) ? m : (i + 1) * chunk_size;
        pthread_create(&threads[i], NULL, worker_h_2, &args[i]);
    }

    for (int i = 0; i < t; i++) {
        pthread_join(threads[i], NULL);
    }
    return 0;
}

int speedup_comparison_h_1() {
    long start, end;
    struct timespec ts;
    double time_seq, time_par;

    for (int i = 0; i < n; i++) hash_array[i] = NULL;

    clock_gettime(CLOCK_MONOTONIC, &ts);
    start = ts.tv_sec * 1000000l + (ts.tv_nsec / 1000);
    parallel_h_1();
    clock_gettime(CLOCK_MONOTONIC, &ts);
    end = ts.tv_sec * 1000000l + (ts.tv_nsec / 1000);
    time_par = (double)(end - start) / 1000000;

    for (int i = 0; i < n; i++) hash_array[i] = NULL;

    clock_gettime(CLOCK_MONOTONIC, &ts);
    start = ts.tv_sec  * 1000000l + (ts.tv_nsec / 1000);
    sequential_h_1();
    clock_gettime(CLOCK_MONOTONIC, &ts);
    end = ts.tv_sec * 1000000l + (ts.tv_nsec / 1000);
    time_seq = (double)(end - start) / 1000000;



    // 3. Calculate Speedup
    if (time_par > 0) {
        h_1_speedup = time_seq / time_par;
    } else {
        h_1_speedup = 0.0;
    }
    
    printf("Sequential: %f s, Parallel: %f s, Speedup: %f\n", time_seq, time_par, h_1_speedup);
    return 0;
}