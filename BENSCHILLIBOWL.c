#include "BENSCHILLIBOWL.h"

#include <assert.h>
#include <stdlib.h>
#include <time.h>

bool IsEmpty(BENSCHILLIBOWL* bcb);
bool IsFull(BENSCHILLIBOWL* bcb);
void AddOrderToBack(Order **orders, Order *order);

/* -------- Menu -------- */
MenuItem BENSCHILLIBOWLMenu[] = {
    "BensChilli",
    "BensHalfSmoke",
    "BensHotDog",
    "BensChilliCheeseFries",
    "BensShake",
    "BensHotCakes",
    "BensCake",
    "BensHamburger",
    "BensVeggieBurger",
    "BensOnionRings",
};
int BENSCHILLIBOWLMenuLength = 10;

/* Select a random item from the Menu and return it */
MenuItem PickRandomMenuItem() {
    int idx = rand() % BENSCHILLIBOWLMenuLength;
    return BENSCHILLIBOWLMenu[idx];
}

/* Allocate memory and init the Restaurant */
BENSCHILLIBOWL* OpenRestaurant(int max_size, int expected_num_orders) {
    BENSCHILLIBOWL *bcb = (BENSCHILLIBOWL*)malloc(sizeof(BENSCHILLIBOWL));
    if (!bcb) return NULL;

    bcb->orders = NULL;
    bcb->current_size = 0;
    bcb->max_size = max_size;
    bcb->next_order_number = 1;
    bcb->orders_handled = 0;
    bcb->expected_num_orders = expected_num_orders;

    pthread_mutex_init(&bcb->mutex, NULL);
    pthread_cond_init(&bcb->can_add_orders, NULL);
    pthread_cond_init(&bcb->can_get_orders, NULL);

    printf("Restaurant is open! (max_size=%d, expected=%d)\n",
           max_size, expected_num_orders);
    return bcb;
}

/* Close the Restaurant */
void CloseRestaurant(BENSCHILLIBOWL* bcb) {
    // At close, queue should be empty and we should have handled all expected orders
    assert(bcb->current_size == 0);
    assert(bcb->orders_handled == bcb->expected_num_orders);

    // Free any stray nodes just in case (defensive)
    Order *cur = bcb->orders;
    while (cur) {
        Order *nxt = cur->next;
        free(cur);
        cur = nxt;
    }

    pthread_mutex_destroy(&bcb->mutex);
    pthread_cond_destroy(&bcb->can_add_orders);
    pthread_cond_destroy(&bcb->can_get_orders);

    free(bcb);
    printf("Restaurant is closed!\n");
}

/* Add an order to the back of queue */
int AddOrder(BENSCHILLIBOWL* bcb, Order* order) {
    pthread_mutex_lock(&bcb->mutex);

    while (IsFull(bcb)) {
        pthread_cond_wait(&bcb->can_add_orders, &bcb->mutex);
    }

    // Assign order number and enqueue
    order->order_number = bcb->next_order_number++;
    order->next = NULL;
    AddOrderToBack(&bcb->orders, order);
    bcb->current_size++;

    // Wake cooks
    pthread_cond_signal(&bcb->can_get_orders);

    pthread_mutex_unlock(&bcb->mutex);
    return order->order_number;
}

/* Get an order from the front of the queue (or NULL when all done) */
Order *GetOrder(BENSCHILLIBOWL* bcb) {
    pthread_mutex_lock(&bcb->mutex);

    // Wait while queue empty but not all expected orders have been handled yet
    while (IsEmpty(bcb) && bcb->orders_handled < bcb->expected_num_orders) {
        pthread_cond_wait(&bcb->can_get_orders, &bcb->mutex);
    }

    // If empty AND we've completed all expected orders, return NULL to stop.
    if (IsEmpty(bcb) && bcb->orders_handled >= bcb->expected_num_orders) {
        pthread_mutex_unlock(&bcb->mutex);
        return NULL;
    }

    // Pop from head
    Order *front = bcb->orders;
    bcb->orders = front->next;
    front->next = NULL;
    bcb->current_size--;
    bcb->orders_handled++;

    // Let customers add more if they were blocked
    pthread_cond_signal(&bcb->can_add_orders);

    pthread_mutex_unlock(&bcb->mutex);
    return front;
}

/* ---------- Helpers ---------- */
bool IsEmpty(BENSCHILLIBOWL* bcb) {
    return (bcb->current_size == 0);
}

bool IsFull(BENSCHILLIBOWL* bcb) {
    return (bcb->current_size >= bcb->max_size);
}

/* Append to singly-linked tail */
void AddOrderToBack(Order **orders, Order *order) {
    if (!*orders) {
        *orders = order;
        return;
    }
    Order *cur = *orders;
    while (cur->next) cur = cur->next;
    cur->next = order;
}