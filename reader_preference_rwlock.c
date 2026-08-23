#include <stdio.h>
#include <pthread.h>
#include <stdbool.h>
#include <stdlib.h>
#include <unistd.h>

// Define the reader-writer lock structure
typedef struct _rwlock_t
{
    pthread_mutex_t g;       // Mutex lock to protect shared variables
    pthread_cond_t cond;     // Condition variable for signaling threads
    int num_readers_active;  // Count of active readers
    int num_writers_waiting; // Count of writers waiting
    bool writer_active;      // Flag indicating if a writer is active
} rwlock_t;

rwlock_t rwlock; // Global reader-writer lock

// Initialize the reader-writer lock
void rwlock_init(rwlock_t *rw)
{
    rw->num_readers_active = 0;
    rw->num_writers_waiting = 0;
    rw->writer_active = false;
    pthread_mutex_init(&rw->g, NULL);
    pthread_cond_init(&rw->cond, NULL);
}

// Acquire read lock (Begin Read)
int rwlock_acquire_readlock(rwlock_t *rw)
{
    pthread_mutex_lock(&rw->g);
    while (rw->writer_active)
    { // Wait if a writer is active
        pthread_cond_wait(&rw->cond, &rw->g);
    }
    rw->num_readers_active++;     // Increment active readers count
    int active_reader_count = rw->num_readers_active;
    pthread_mutex_unlock(&rw->g); // Unlock g to allow other readers
    return active_reader_count;
}

// Release read lock (End Read)
void rwlock_release_readlock(rwlock_t *rw)
{
    pthread_mutex_lock(&rw->g);
    rw->num_readers_active--; // Decrement active readers count
    if (rw->num_readers_active == 0)
    { // Last reader signals waiting writers
        pthread_cond_broadcast(&rw->cond);
    }
    pthread_mutex_unlock(&rw->g);
}

// Acquire write lock (Begin Write)
void rwlock_acquire_writelock(rwlock_t *rw)
{
    pthread_mutex_lock(&rw->g);
    rw->num_writers_waiting++; // Increment waiting writers count
    while (rw->num_readers_active > 0 || rw->writer_active)
    { // Wait if readers are active or writer is active
        pthread_cond_wait(&rw->cond, &rw->g);
    }
    rw->num_writers_waiting--; // Decrement waiting writers count
    rw->writer_active = true;  // Set writer active flag
    pthread_mutex_unlock(&rw->g);
}

// Release write lock (End Write)
void rwlock_release_writelock(rwlock_t *rw)
{
    pthread_mutex_lock(&rw->g);
    rw->writer_active = false;         // Reset writer active flag
    pthread_cond_broadcast(&rw->cond); // Notify all waiting threads
    pthread_mutex_unlock(&rw->g);
}

// Reader function
void *reader(void *arg)
{
    (void)arg;
    int active_reader_count = rwlock_acquire_readlock(&rwlock);

    // Now that the lock is acquired, log the reading start to output-reader-pref.txt
    FILE *output = fopen("output-reader-pref.txt", "a");
    if (output != NULL)
    {
        // Log the number of active readers after acquiring the lock
        fprintf(output, "Reading,Number-of-readers-present:[%d]\n", active_reader_count);
        fclose(output);
    }

    // Perform reading operation from shared-file.txt
    FILE *shared = fopen("shared-file.txt", "r");
    if (shared != NULL)
    {
        char line[256];
        while (fgets(line, sizeof(line), shared))
        {
            // Simulate processing each line of the shared file
        }
        fclose(shared);
    }

    rwlock_release_readlock(&rwlock);
    return NULL;
}
// Writer function
void *writer(void *arg)
{
    (void)arg;
    rwlock_acquire_writelock(&rwlock);

    // Log the writing start to output-reader-pref.txt
    FILE *output = fopen("output-reader-pref.txt", "a");
    if (output != NULL)
    {
        fprintf(output, "Writing,Number-of-readers-present:[0]\n");
        fclose(output);
    }

    // Perform writing operation to shared-file.txt
    FILE *shared = fopen("shared-file.txt", "a");
    if (shared != NULL)
    {
        fprintf(shared, "Hello world!\n");
        fclose(shared);
    }

    rwlock_release_writelock(&rwlock);
    return NULL;
}

int main(int argc, char **argv)
{
    if (argc != 3)
        return 1;
    int n = atoi(argv[1]);
    int m = atoi(argv[2]);
    pthread_t readers[n], writers[m];

    // Initialize the reader-writer lock
    rwlock_init(&rwlock);

    // Create reader and writer threads
    for (long i = 0; i < n; i++)
        pthread_create(&readers[i], NULL, reader, NULL);
    for (long i = 0; i < m; i++)
        pthread_create(&writers[i], NULL, writer, NULL);

    // Wait for all threads to complete
    for (int i = 0; i < n; i++)
        pthread_join(readers[i], NULL);
    for (int i = 0; i < m; i++)
        pthread_join(writers[i], NULL);

    // Destroy mutex and condition variable
    pthread_mutex_destroy(&rwlock.g);
    pthread_cond_destroy(&rwlock.cond);

    return 0;
}