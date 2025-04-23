#include <stdio.h>
#include <stdlib.h>
#include "queue.h"

int empty(struct queue_t * q) {
        if (q == NULL ) return 1;
	return (q->size == 0);
}

void enqueue(struct queue_t * q, struct pcb_t * proc) {
        /* TODO: put a new process to queue [q] */
        if (!q || !proc || q->size >= MAX_QUEUE_SIZE) return;
        q->proc[q->size] = proc;
        q->size++;
}

struct pcb_t * dequeue(struct queue_t * q) {
        /* TODO: return a pcb whose prioprity is the highest
         * in the queue [q] and remember to remove it from q
         * */
        // check q is empty or not
        if (empty(q)) return NULL;
#ifdef MLQ_SCHED
        struct pcb_t *temp = q->proc[0];
        for (int i = 0 ; i < q->size - 1; i++){
                q->proc[i] = q->proc[i+1];
        }
#else
        uint32_t highest = MAX_QUEUE_SIZE;
        int pos = 0;
        for (int i = 0 ; i < q->size; i++){
                if (highest > q->proc[i]->priority){
                        highest = q->proc[i]->priority;
                        pos = i;
                }
        }
        struct pcb_t *temp = q->proc[pos];
        for (int j = pos ; j < q->size - 1; j ++){
                q->proc[j] = q->proc[j+1];
        }
#endif
        q->proc[q->size] = NULL;
        q->size--;
	return temp;
}

