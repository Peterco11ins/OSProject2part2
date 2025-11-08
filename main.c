#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <pthread.h>
#include <time.h>

#include "BENSCHILLIBOWL.h"

// Tunables
#define BENSCHILLIBOWL_SIZE 100
#define NUM_CUSTOMERS 90
#define NUM_COOKS 10
#define ORDERS_PER_CUSTOMER 3
#define EXPECTED_NUM_ORDERS (NUM_CUSTOMERS * ORDERS_PER_CUSTOMER)

// Global
BENSCHILLIBOWL *bcb;

/* Customer: alloc order, pick item, set ids, add */
void* BENSCHILLIBOWLCustomer(void* tid) {
    int customer_id = (int)(long) tid;

    for (int i = 0; i < ORDERS_PER_CUSTOMER; i++) {
        Order *o = (Order*)malloc(sizeof(Order));
        if (!o) continue;
        o->menu_item = PickRandomMenuItem();
        o->customer_id = customer_id;
        o->order_number = 0;
        o->next = NULL;

        int onum = AddOrder(bcb, o);
        (void)onum; // could printf if you want
        // e.g., printf("Customer %d placed order #%d (%s)\n", customer_id, onum, o->menu_item);
        // Cook will free 'o' after fulfilling.
        // short pause to mix timings (optional)
        // usleep(1000);
    }
    return NULL;
}

/* Cook: get orders until NULL, fulfill (free) */
void* BENSCHILLIBOWLCook(void* tid) {
    int cook_id = (int)(long) tid;
    int orders_fulfilled = 0;

    for (;;) {
        Order *o = GetOrder(bcb);
        if (o == NULL) break;       // nothing left to do
        // fulfill the order (nothing to compute here)
        free(o);
        orders_fulfilled++;
    }

    printf("Cook #%d fulfilled %d orders\n", cook_id, orders_fulfilled);
    return NULL;
}

int main() {
    srand((unsigned)time(NULL));

    bcb = OpenRestaurant(BENSCHILLIBOWL_SIZE, EXPECTED_NUM_ORDERS);
    if (!bcb) {
        fprintf(stderr, "Failed to open restaurant\n");
        return 1;
    }

    pthread_t customers[NUM_CUSTOMERS], cooks[NUM_COOKS];

    // Start cooks first (so they can wait on work)
    for (int i = 0; i < NUM_COOKS; i++) {
        pthread_create(&cooks[i], NULL, BENSCHILLIBOWLCook, (void*)(long)(i+1));
    }
    // Start customers (producers)
    for (int i = 0; i < NUM_CUSTOMERS; i++) {
        pthread_create(&customers[i], NULL, BENSCHILLIBOWLCustomer, (void*)(long)(i+1));
    }

    // Wait for customers to finish producing all orders
    for (int i = 0; i < NUM_CUSTOMERS; i++) {
        pthread_join(customers[i], NULL);
    }

    // Wake any waiting cooks so they can notice completion condition
    pthread_mutex_lock(&bcb->mutex);
    pthread_cond_broadcast(&bcb->can_get_orders);
    pthread_mutex_unlock(&bcb->mutex);

    // Wait for all cooks to drain the queue and exit
    for (int i = 0; i < NUM_COOKS; i++) {
        pthread_join(cooks[i], NULL);
    }

    CloseRestaurant(bcb);
    return 0;
}