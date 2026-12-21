#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define TABLE_SIZE 2003

typedef struct Node {
    int key;
    char *data;
    struct Node *prev;
    struct Node *next;
    struct Node *chain;
} Node;

typedef struct {
    int capacity;
    int size;
    Node *head;
    Node *tail;
    Node *table[TABLE_SIZE];
} LRUCache;

static void *checked(void *ptr) {
    if (ptr == NULL) {
        fprintf(stderr, "Out of memory\n");
        exit(EXIT_FAILURE);
    }
    return ptr;
}

static char *copyString(const char *s) {
    char *copy = checked(malloc(strlen(s) + 1));
    strcpy(copy, s);
    return copy;
}

static unsigned int hashKey(int key) {
    return (unsigned int)key % TABLE_SIZE;
}

LRUCache *createCache(int capacity) {
    LRUCache *cache = checked(calloc(1, sizeof(LRUCache)));
    cache->capacity = capacity;
    return cache;
}

static Node *findNode(LRUCache *cache, int key) {
    Node *node = cache->table[hashKey(key)];
    while (node != NULL && node->key != key)
        node = node->chain;
    return node;
}

static void unlinkNode(LRUCache *cache, Node *node) {
    if (node->prev != NULL)
        node->prev->next = node->next;
    else
        cache->head = node->next;

    if (node->next != NULL)
        node->next->prev = node->prev;
    else
        cache->tail = node->prev;
}

static void pushFront(LRUCache *cache, Node *node) {
    node->prev = NULL;
    node->next = cache->head;

    if (cache->head != NULL)
        cache->head->prev = node;
    else
        cache->tail = node;

    cache->head = node;
}

static void removeFromTable(LRUCache *cache, Node *node) {
    Node **link = &cache->table[hashKey(node->key)];
    while (*link != node)
        link = &(*link)->chain;
    *link = node->chain;
}

static void evict(LRUCache *cache) {
    Node *lru = cache->tail;
    unlinkNode(cache, lru);
    removeFromTable(cache, lru);
    free(lru->data);
    free(lru);
    cache->size--;
}

const char *get(LRUCache *cache, int key) {
    Node *node = findNode(cache, key);
    if (node == NULL)
        return NULL;

    unlinkNode(cache, node);
    pushFront(cache, node);
    return node->data;
}

void put(LRUCache *cache, int key, const char *value) {
    Node *node = findNode(cache, key);

    if (node != NULL) {
        char *copy = copyString(value);
        free(node->data);
        node->data = copy;
        unlinkNode(cache, node);
        pushFront(cache, node);
        return;
    }

    if (cache->size == cache->capacity)
        evict(cache);

    node = checked(malloc(sizeof(Node)));
    node->key = key;
    node->data = copyString(value);

    unsigned int index = hashKey(key);
    node->chain = cache->table[index];
    cache->table[index] = node;

    pushFront(cache, node);
    cache->size++;
}

void freeCache(LRUCache *cache) {
    if (cache == NULL)
        return;

    Node *node = cache->head;
    while (node != NULL) {
        Node *next = node->next;
        free(node->data);
        free(node);
        node = next;
    }
    free(cache);
}

int main(void) {
    LRUCache *cache = NULL;
    char command[20];
    char value[1024];
    int key, capacity;

    while (scanf("%19s", command) == 1 && strcmp(command, "exit") != 0) {
        if (strcmp(command, "createCache") == 0) {
            if (scanf("%d", &capacity) != 1 || capacity < 1 || capacity > 1000)
                break;
            freeCache(cache);
            cache = createCache(capacity);
        } else if (strcmp(command, "put") == 0) {
            if (scanf("%d %1023[^\r\n]", &key, value) != 2)
                break;
            if (cache != NULL)
                put(cache, key, value);
        } else if (strcmp(command, "get") == 0) {
            if (scanf("%d", &key) != 1)
                break;
            if (cache != NULL) {
                const char *result = get(cache, key);
                printf("%s\n", result != NULL ? result : "NULL");
            }
        }
    }

    freeCache(cache);
    return 0;
}