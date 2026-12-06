#define _DEFAULT_SOURCE
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define BUCKETS 101

typedef enum { NEW, READY, RUNNING, WAITING, TERMINATED } State;

typedef struct PCB {
    char name[64];
    int pid, burst, io_start, io_duration;
    int executed, io_left, completion, killed;
    State state;
    struct PCB *hash_next;
    struct PCB *q_next;
    struct PCB *order_next;
} PCB;

typedef struct { PCB *head, *tail; } Queue;
typedef struct Kill { int pid, time; struct Kill *next; } Kill;

static PCB *table[BUCKETS];
static PCB *first, *last;
static Kill *kills;
static Queue ready, waiting, terminated;
static PCB *running;
static int alive;

static void *xalloc(size_t n) {
    void *p = calloc(1, n);
    if (!p) { perror("calloc"); exit(EXIT_FAILURE); }
    return p;
}

static PCB *lookup(int pid) {
    for (PCB *p = table[(unsigned)pid % BUCKETS]; p; p = p->hash_next)
        if (p->pid == pid) return p;
    return NULL;
}

static void insert(PCB *p) {
    unsigned h = (unsigned)p->pid % BUCKETS;
    p->hash_next = table[h];
    table[h] = p;
}

static void enqueue(Queue *q, PCB *p) {
    p->q_next = NULL;
    if (q->tail) q->tail->q_next = p;
    else q->head = p;
    q->tail = p;
}

static void unlink_pcb(Queue *q, PCB *p) {
    PCB *prev = NULL;
    for (PCB *c = q->head; c; prev = c, c = c->q_next) {
        if (c != p) continue;
        if (prev) prev->q_next = c->q_next;
        else q->head = c->q_next;
        if (q->tail == c) q->tail = prev;
        c->q_next = NULL;
        return;
    }
}

static PCB *dequeue(Queue *q) {
    PCB *p = q->head;
    if (p) unlink_pcb(q, p);
    return p;
}

static void add_process(const char *name, int pid, int burst, int start, int dur) {
    if (pid <= 0 || burst <= 0 || start < 0 || dur < 0) {
        fprintf(stderr, "Skipped %s: invalid values\n", name);
        return;
    }
    if (lookup(pid)) {
        fprintf(stderr, "Skipped %s: duplicate PID %d\n", name, pid);
        return;
    }
    PCB *p = xalloc(sizeof *p);
    snprintf(p->name, sizeof p->name, "%s", name);
    p->pid = pid;
    p->burst = burst;
    p->io_start = start;
    p->io_duration = dur;
    p->state = NEW;
    insert(p);
    if (last) last->order_next = p;
    else first = p;
    last = p;
    p->state = READY;
    enqueue(&ready, p);
    alive++;
}

static int parse_field(const char *s, int *out) {
    char *end;
    if (strcmp(s, "-") == 0) { *out = 0; return 1; }
    long v = strtol(s, &end, 10);
    if (*end || end == s || v < 0 || v > 1000000) return 0;
    *out = (int)v;
    return 1;
}

static void read_input(void) {
    char line[256];
    puts("Enter: <name> <pid> <burst> <io_start> <io_duration>");
    puts("       KILL <pid> <time>");
    puts("Finish with END or Ctrl+D.");
    while (fgets(line, sizeof line, stdin)) {
        char f[5][64];
        int n = sscanf(line, "%63s %63s %63s %63s %63s",
                       f[0], f[1], f[2], f[3], f[4]);
        if (n <= 0) continue;

        char word[64];
        size_t i;
        for (i = 0; f[0][i]; i++) word[i] = (char)toupper((unsigned char)f[0][i]);
        word[i] = '\0';

        if (n == 1 && strcmp(word, "END") == 0) break;

        int a, b, c, d;
        if (n == 3 && strcmp(word, "KILL") == 0 &&
            parse_field(f[1], &a) && parse_field(f[2], &b)) {
            Kill *k = xalloc(sizeof *k);
            k->pid = a;
            k->time = b;
            k->next = kills;
            kills = k;
        } else if (n == 5 && parse_field(f[1], &a) && parse_field(f[2], &b) &&
                   parse_field(f[3], &c) && parse_field(f[4], &d)) {
            add_process(f[0], a, b, c, d);
        } else {
            fprintf(stderr, "Skipped invalid line: %s", line);
        }
    }
}

static void terminate(PCB *p, int time, int killed) {
    p->state = TERMINATED;
    p->completion = time;
    p->killed = killed;
    enqueue(&terminated, p);
    alive--;
}

static void apply_kills(int t) {
    for (Kill *k = kills; k; k = k->next) {
        if (k->time != t) continue;
        PCB *p = lookup(k->pid);
        if (!p || p->state == TERMINATED) {
            printf("[t=%d] KILL %d ignored (not active)\n", t, k->pid);
            continue;
        }
        if (p == running) running = NULL;
        else if (p->state == READY) unlink_pcb(&ready, p);
        else if (p->state == WAITING) unlink_pcb(&waiting, p);
        terminate(p, t, 1);
        printf("[t=%d] %s (%d) KILLED\n", t, p->name, p->pid);
    }
}

static void update_io(int end_time) {
    PCB *p = waiting.head;
    while (p) {
        PCB *next = p->q_next;
        if (--p->io_left == 0) {
            unlink_pcb(&waiting, p);
            p->state = READY;
            enqueue(&ready, p);
            printf("[t=%d] %s (%d) finished I/O -> READY\n",
                   end_time, p->name, p->pid);
        }
        p = next;
    }
}

static void simulate(int delay) {
    for (int t = 0; alive > 0; t++) {
        apply_kills(t);
        if (alive == 0) break;

        if (!running && (running = dequeue(&ready)) != NULL) {
            running->state = RUNNING;
            printf("[t=%d] %s (%d) -> RUNNING\n", t, running->name, running->pid);
        }

        if (delay) sleep(1);
        if (running) {
            running->executed++;
            printf("  tick %d: %s %d/%d\n", t, running->name,
                   running->executed, running->burst);
        } else {
            printf("  tick %d: CPU idle\n", t);
        }

        update_io(t + 1);

        if (!running) continue;
        PCB *p = running;
        if (p->executed == p->burst) {
            terminate(p, t + 1, 0);
            running = NULL;
            printf("[t=%d] %s (%d) TERMINATED\n", t + 1, p->name, p->pid);
        } else if (p->io_duration > 0 && p->executed == p->io_start) {
            p->state = WAITING;
            p->io_left = p->io_duration;
            enqueue(&waiting, p);
            running = NULL;
            printf("[t=%d] %s (%d) -> WAITING\n", t + 1, p->name, p->pid);
        }
        fflush(stdout);
    }
}

static void report(void) {
    int any_killed = 0;
    while (dequeue(&terminated)) {}
    for (PCB *p = first; p; p = p->order_next) any_killed |= p->killed;

    printf("\n%-6s %-12s %-5s %-4s ", "PID", "Name", "CPU", "IO");
    if (any_killed) printf("%-14s ", "Status");
    printf("%-11s %s\n", "Turnaround", "Waiting");

    for (PCB *p = first; p; p = p->order_next) {
        printf("%-6d %-12s %-5d %-4d ", p->pid, p->name, p->burst, p->io_duration);
        if (any_killed) {
            char status[32] = "OK";
            if (p->killed)
                snprintf(status, sizeof status, "KILLED at %d", p->completion);
            printf("%-14s ", status);
        }
        if (p->killed)
            printf("%-11s %s\n", "-", "-");
        else
            printf("%-11d %d\n", p->completion, p->completion - p->burst);
    }
}

static void cleanup(void) {
    while (first) { PCB *n = first->order_next; free(first); first = n; }
    while (kills) { Kill *n = kills->next; free(kills); kills = n; }
}

int main(int argc, char **argv) {
    int delay = !(argc > 1 && strcmp(argv[1], "--fast") == 0);
    read_input();
    if (!first) { puts("No processes."); cleanup(); return 0; }
    simulate(delay);
    report();
    cleanup();
    return 0;
}