#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>

#define MAX_ELEMENTS 100000
#define MAX_THREADS 10
#define MAX_CAPACITY 1000
#define STOP_VALUE 0

typedef struct {
    int *data;
    int capacity;
    int front;
    int rear;
    int count;
    pthread_mutex_t mutex;
    pthread_cond_t not_full;
    pthread_cond_t not_empty;
} BoundedBuffer;

typedef struct {
    const int *values;
    int length;
} ProducerTask;

static BoundedBuffer buffer;
static pthread_mutex_t stats_mutex = PTHREAD_MUTEX_INITIALIZER;
static long long total_count = 0;
static long long total_sum = 0;

static void check(int status, const char *operation)
{
    if (status != 0) {
        fprintf(stderr, "Error: %s failed (code %d)\n", operation, status);
        exit(EXIT_FAILURE);
    }
}

static void initializeBuffer(int capacity)
{
    buffer.data = malloc((size_t)capacity * sizeof *buffer.data);
    if (buffer.data == NULL) {
        fprintf(stderr, "Error: memory allocation failed\n");
        exit(EXIT_FAILURE);
    }
    buffer.capacity = capacity;
    buffer.front = 0;
    buffer.rear = 0;
    buffer.count = 0;
    check(pthread_mutex_init(&buffer.mutex, NULL), "pthread_mutex_init");
    check(pthread_cond_init(&buffer.not_full, NULL), "pthread_cond_init");
    check(pthread_cond_init(&buffer.not_empty, NULL), "pthread_cond_init");
}

static void insert(int value)
{
    pthread_mutex_lock(&buffer.mutex);
    while (buffer.count == buffer.capacity) {
        pthread_cond_wait(&buffer.not_full, &buffer.mutex);
    }
    buffer.data[buffer.rear] = value;
    buffer.rear = (buffer.rear + 1) % buffer.capacity;
    buffer.count++;
    pthread_cond_signal(&buffer.not_empty);
    pthread_mutex_unlock(&buffer.mutex);
}

static int removeItem(void)
{
    pthread_mutex_lock(&buffer.mutex);
    while (buffer.count == 0) {
        pthread_cond_wait(&buffer.not_empty, &buffer.mutex);
    }
    int value = buffer.data[buffer.front];
    buffer.front = (buffer.front + 1) % buffer.capacity;
    buffer.count--;
    pthread_cond_signal(&buffer.not_full);
    pthread_mutex_unlock(&buffer.mutex);
    return value;
}

static void destroyBuffer(void)
{
    pthread_mutex_destroy(&buffer.mutex);
    pthread_cond_destroy(&buffer.not_full);
    pthread_cond_destroy(&buffer.not_empty);
    free(buffer.data);
    buffer.data = NULL;
}

static void *produce(void *arg)
{
    const ProducerTask *task = arg;
    for (int i = 0; i < task->length; i++) {
        insert(task->values[i]);
    }
    return NULL;
}

static void *consume(void *arg)
{
    (void)arg;
    long long count = 0;
    long long sum = 0;
    int value;

    while ((value = removeItem()) != STOP_VALUE) {
        count++;
        sum += value;
    }

    pthread_mutex_lock(&stats_mutex);
    total_count += count;
    total_sum += sum;
    pthread_mutex_unlock(&stats_mutex);
    return NULL;
}

int main(void)
{
    int n, p, c, s;

    if (scanf("%d %d %d %d", &n, &p, &c, &s) != 4 ||
        n < 1 || n > MAX_ELEMENTS ||
        p < 1 || p > MAX_THREADS ||
        c < 1 || c > MAX_THREADS ||
        s < 1 || s > MAX_CAPACITY) {
        fprintf(stderr, "Error: invalid N, P, C or S\n");
        return EXIT_FAILURE;
    }

    int *input = malloc((size_t)n * sizeof *input);
    if (input == NULL) {
        fprintf(stderr, "Error: memory allocation failed\n");
        return EXIT_FAILURE;
    }

    for (int i = 0; i < n; i++) {
        if (scanf("%d", &input[i]) != 1 || input[i] <= 0) {
            fprintf(stderr, "Error: expected %d positive integers\n", n);
            free(input);
            return EXIT_FAILURE;
        }
    }

    initializeBuffer(s);

    pthread_t producers[MAX_THREADS];
    pthread_t consumers[MAX_THREADS];
    ProducerTask tasks[MAX_THREADS];

    for (int i = 0; i < c; i++) {
        check(pthread_create(&consumers[i], NULL, consume, NULL), "pthread_create");
    }

    int offset = 0;
    for (int i = 0; i < p; i++) {
        tasks[i].values = input + offset;
        tasks[i].length = n / p + (i < n % p ? 1 : 0);
        offset += tasks[i].length;
        check(pthread_create(&producers[i], NULL, produce, &tasks[i]), "pthread_create");
    }

    for (int i = 0; i < p; i++) {
        check(pthread_join(producers[i], NULL), "pthread_join");
    }

    for (int i = 0; i < c; i++) {
        insert(STOP_VALUE);
    }

    for (int i = 0; i < c; i++) {
        check(pthread_join(consumers[i], NULL), "pthread_join");
    }

    printf("Total elements consumed: %lld\n", total_count);
    printf("Sum of elements: %lld\n", total_sum);

    destroyBuffer();
    pthread_mutex_destroy(&stats_mutex);
    free(input);
    return EXIT_SUCCESS;
}