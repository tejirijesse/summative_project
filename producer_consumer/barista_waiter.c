/*
 * Multithreaded Producer-Consumer Simulation: Barista and Waiter
 * 
 * This program simulates a coffee shop scenario where:
 * - Barista (producer) prepares drinks and adds them to a shared queue
 * - Waiter (consumer) serves drinks by removing them from the queue
 * 
 * Synchronization:
 * - Mutex protects the shared queue from race conditions
 * - Condition variables signal queue state changes:
 *   - queue_not_full: Signals when space becomes available
 *   - queue_not_empty: Signals when drinks become available
 * 
 * Queue Constraints:
 * - Maximum capacity: 8 orders
 * - Barista waits when queue is full
 * - Waiter waits when queue is empty
 * 
 * Compilation: gcc -pthread -o barista_waiter barista_waiter.c
 * Usage: ./barista_waiter
 */

#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <unistd.h>
#include <time.h>
#include <string.h>

/* Queue Configuration */
#define MAX_QUEUE_SIZE 8
#define NUM_ORDERS 20        /* Total drinks to prepare and serve */

/* Drink Types */
const char *drink_types[] = {
    "Espresso", "Cappuccino", "Latte", "Americano",
    "Mocha", "Macchiato", "Flat White", "Cortado"
};
#define NUM_DRINK_TYPES 8

/* Shared Queue Structure */
typedef struct {
    char orders[MAX_QUEUE_SIZE][50];  /* Array of drink orders */
    int front;                         /* Index of front element */
    int rear;                          /* Index of rear element */
    int count;                         /* Current number of items */
} Queue;

/* Shared Data */
Queue shared_queue = {{}, 0, 0, 0};
pthread_mutex_t queue_mutex = PTHREAD_MUTEX_INITIALIZER;
pthread_cond_t queue_not_full = PTHREAD_COND_INITIALIZER;
pthread_cond_t queue_not_empty = PTHREAD_COND_INITIALIZER;

/* Counters */
int drinks_prepared = 0;
int drinks_served = 0;

/*
 * Queue Operations
 */

/* Check if queue is full */
int is_queue_full() {
    return shared_queue.count == MAX_QUEUE_SIZE;
}

/* Check if queue is empty */
int is_queue_empty() {
    return shared_queue.count == 0;
}

/* Add item to queue (called by producer) */
void enqueue(const char *drink) {
    strcpy(shared_queue.orders[shared_queue.rear], drink);
    shared_queue.rear = (shared_queue.rear + 1) % MAX_QUEUE_SIZE;
    shared_queue.count++;
}

/* Remove item from queue (called by consumer) */
void dequeue(char *drink) {
    strcpy(drink, shared_queue.orders[shared_queue.front]);
    shared_queue.front = (shared_queue.front + 1) % MAX_QUEUE_SIZE;
    shared_queue.count--;
}

/*
 * Barista Thread (Producer)
 * 
 * Responsibilities:
 * 1. Prepare drinks (simulated with sleep)
 * 2. Add drinks to shared queue
 * 3. Wait when queue is full
 * 4. Signal waiter when drinks are available
 */
void *barista_thread(void *arg) {
    int order_num = 1;
    
    while (drinks_prepared < NUM_ORDERS) {
        /* Simulate drink preparation time (0.5-1.5 seconds) */
        usleep(500000 + (rand() % 1000000));
        
        /* Select random drink type */
        const char *drink = drink_types[rand() % NUM_DRINK_TYPES];
        char order[50];
        snprintf(order, sizeof(order), "%s #%d", drink, order_num++);
        
        /* === CRITICAL SECTION START === */
        pthread_mutex_lock(&queue_mutex);
        
        /* Wait while queue is full */
        while (is_queue_full()) {
            printf("[BARISTA] Queue full (%d/%d). Waiting for space...\n",
                   shared_queue.count, MAX_QUEUE_SIZE);
            pthread_cond_wait(&queue_not_full, &queue_mutex);
        }
        
        /* Add drink to queue */
        enqueue(order);
        drinks_prepared++;
        
        printf("[BARISTA] ☕ Prepared: %-20s | Queue: %d/%d\n",
               order, shared_queue.count, MAX_QUEUE_SIZE);
        
        /* Signal that queue is not empty */
        pthread_cond_signal(&queue_not_empty);
        
        pthread_mutex_unlock(&queue_mutex);
        /* === CRITICAL SECTION END === */
    }
    
    printf("\n[BARISTA] All drinks prepared (%d total). Closing...\n", 
           NUM_ORDERS);
    
    return NULL;
}

/*
 * Waiter Thread (Consumer)
 * 
 * Responsibilities:
 * 1. Remove drinks from shared queue
 * 2. Serve drinks to customers (simulated with sleep)
 * 3. Wait when queue is empty
 * 4. Signal barista when space becomes available
 */
void *waiter_thread(void *arg) {
    char order[50];
    
    while (drinks_served < NUM_ORDERS) {
        /* === CRITICAL SECTION START === */
        pthread_mutex_lock(&queue_mutex);
        
        /* Wait while queue is empty and not all drinks prepared */
        while (is_queue_empty() && drinks_prepared < NUM_ORDERS) {
            printf("[WAITER]  Queue empty. Waiting for drinks...\n");
            pthread_cond_wait(&queue_not_empty, &queue_mutex);
        }
        
        /* Check if we should exit (queue empty and all drinks prepared) */
        if (is_queue_empty() && drinks_prepared >= NUM_ORDERS) {
            pthread_mutex_unlock(&queue_mutex);
            break;
        }
        
        /* Remove drink from queue */
        dequeue(order);
        drinks_served++;
        
        printf("[WAITER]  🍵 Serving:  %-20s | Queue: %d/%d\n",
               order, shared_queue.count, MAX_QUEUE_SIZE);
        
        /* Signal that queue is not full */
        pthread_cond_signal(&queue_not_full);
        
        pthread_mutex_unlock(&queue_mutex);
        /* === CRITICAL SECTION END === */
        
        /* Simulate serving time (0.3-0.8 seconds) */
        usleep(300000 + (rand() % 500000));
    }
    
    printf("\n[WAITER]  All drinks served (%d total). Shift complete!\n",
           NUM_ORDERS);
    
    return NULL;
}

/*
 * Main Function
 */
int main() {
    pthread_t barista, waiter;
    
    /* Seed random number generator */
    srand(time(NULL));
    
    printf("╔════════════════════════════════════════════════════════════╗\n");
    printf("║     Producer-Consumer Simulation: Barista & Waiter        ║\n");
    printf("╠════════════════════════════════════════════════════════════╣\n");
    printf("║  Queue Size: %d orders                                     ║\n", MAX_QUEUE_SIZE);
    printf("║  Total Orders: %d                                          ║\n", NUM_ORDERS);
    printf("╚════════════════════════════════════════════════════════════╝\n\n");
    
    /* Create barista thread (producer) */
    if (pthread_create(&barista, NULL, barista_thread, NULL) != 0) {
        perror("Failed to create barista thread");
        return 1;
    }
    
    /* Create waiter thread (consumer) */
    if (pthread_create(&waiter, NULL, waiter_thread, NULL) != 0) {
        perror("Failed to create waiter thread");
        return 1;
    }
    
    /* Wait for both threads to complete */
    pthread_join(barista, NULL);
    pthread_join(waiter, NULL);
    
    /* Final statistics */
    printf("\n╔════════════════════════════════════════════════════════════╗\n");
    printf("║                     Session Summary                        ║\n");
    printf("╠════════════════════════════════════════════════════════════╣\n");
    printf("║  Drinks Prepared: %d                                       ║\n", drinks_prepared);
    printf("║  Drinks Served:   %d                                       ║\n", drinks_served);
    printf("║  Queue Status:    %d/%d (should be 0)                      ║\n", 
           shared_queue.count, MAX_QUEUE_SIZE);
    printf("╚════════════════════════════════════════════════════════════╝\n");
    
    /* Cleanup */
    pthread_mutex_destroy(&queue_mutex);
    pthread_cond_destroy(&queue_not_full);
    pthread_cond_destroy(&queue_not_empty);
    
    return 0;
}

/*
 * SYNCHRONIZATION EXPLANATION
 * 
 * 1. MUTEX (queue_mutex):
 *    - Ensures only one thread accesses the queue at a time
 *    - Prevents race conditions when modifying queue state
 *    - Must be locked before accessing shared_queue, drinks_prepared, drinks_served
 * 
 * 2. CONDITION VARIABLE (queue_not_full):
 *    - Used by barista to wait when queue is full
 *    - Signaled by waiter after removing an item
 *    - Prevents barista from overwriting queue data
 * 
 * 3. CONDITION VARIABLE (queue_not_empty):
 *    - Used by waiter to wait when queue is empty
 *    - Signaled by barista after adding an item
 *    - Prevents waiter from accessing non-existent data
 * 
 * CRITICAL SECTIONS:
 * - All queue operations (enqueue/dequeue) happen inside mutex locks
 * - Condition waits atomically release mutex and wait
 * - Upon waking, condition wait reacquires mutex
 * 
 * DEADLOCK PREVENTION:
 * - Consistent lock ordering
 * - No nested locks
 * - Condition variables properly paired with predicates
 * 
 * QUEUE MANAGEMENT:
 * - Circular buffer implementation (indices wrap using modulo)
 * - front: Points to next item to remove
 * - rear: Points to next empty slot
 * - count: Tracks number of items (easier than calculating from front/rear)
 */
