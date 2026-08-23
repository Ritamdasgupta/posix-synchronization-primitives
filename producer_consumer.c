#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <unistd.h>

#define BUFFER_SIZE 100

unsigned int buffer[BUFFER_SIZE];
int count = 0;
int in = 0, out = 0;
pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;
pthread_cond_t not_full = PTHREAD_COND_INITIALIZER;
pthread_cond_t not_empty = PTHREAD_COND_INITIALIZER;
int producer_done = 0; // Flag to indicate if producer is done

void *producer(void *arg)
{
    (void)arg;
    FILE *input = fopen("input-part1.txt", "r");
    unsigned int item;

    while (fscanf(input, "%u", &item) == 1)
    {
        pthread_mutex_lock(&mutex);

        while (count == BUFFER_SIZE)
        {
            pthread_cond_wait(&not_full, &mutex);
        }

        if (item == 0) // Check for termination condition
        {
            producer_done = 1;               // Set flag to indicate producer is finished
            pthread_cond_signal(&not_empty); // Wake consumer if it’s waiting
            pthread_mutex_unlock(&mutex);
            break; // Stop producing after 0 is added
        }

        buffer[in] = item; // Add item to buffer
        in = (in + 1) % BUFFER_SIZE;
        count++;

        pthread_cond_signal(&not_empty);
        pthread_mutex_unlock(&mutex);
    }

    fclose(input);
    pthread_exit(NULL);
}

void *consumer(void *arg)
{
    (void)arg;
    FILE *output = fopen("output-part1.txt", "w");
    unsigned int item;

    while (1)
    {
        pthread_mutex_lock(&mutex);

        while (count == 0 && !producer_done)
        {
            pthread_cond_wait(&not_empty, &mutex);
        }

        if (count == 0 && producer_done)
        {
            pthread_mutex_unlock(&mutex);
            break; // Exit if producer is done and buffer is empty
        }

        // Store the item to be consumed
        item = buffer[out];

        // **Important Change: Move out increment before printing the buffer state**
        out = (out + 1) % BUFFER_SIZE; // Move the out pointer
        count--;                       // Decrease count

        // Print the consumption and buffer state to the output file
        fprintf(output, "Consumed:[%u],Buffer-State:[", item);

        // Print the buffer state after the item has been removed
        for (int i = 0; i < count; i++)
        {
            int index = (out + i) % BUFFER_SIZE; // Calculate index for remaining items
            fprintf(output, "%u%s", buffer[index], (i == count - 1) ? "" : ",");
        }

        fprintf(output, "]\n");

        pthread_cond_signal(&not_full);
        pthread_mutex_unlock(&mutex);

        // Exit after consuming 0
        if (item == 0)
            break;
    }

    fclose(output);
    pthread_exit(NULL);
}

int main()
{
    pthread_t prod, cons;
    pthread_create(&prod, NULL, producer, NULL);
    pthread_create(&cons, NULL, consumer, NULL);
    pthread_join(prod, NULL);
    pthread_join(cons, NULL);
    return 0;
}
