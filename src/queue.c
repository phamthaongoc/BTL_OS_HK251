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

uint32_t get_priority(struct pcb_t *proc) {
        #ifdef MLQ_SCHED
            return proc->prio;
        #else
            return proc->priority;
        #endif
}

struct pcb_t * dequeue(struct queue_t * q) {
        /* TODO: return a pcb whose prioprity is the highest
         * in the queue [q] and remember to remove it from q
         * */

        if (empty(q)|| q->size == 0) return NULL;

        //int min = 0;
        // uint32_t min_prio = get_priority(q->proc[0]);
        // for (int i = 0 ; i < MAX_QUEUE_SIZE; i++){
        //         int cur_prio = get_priority(q->proc[i]);
        //         if (cur_prio < min_prio){
        //                 min_prio = cur_prio;
        //                 min = i;
        //         }
        // }
        // struct pcb_t *temp = q->proc[min];
        // for (int i = min ; i < MAX_QUEUE_SIZE; i++){
        //         q->proc[i] = q->proc[i+1];
        // }
        //get pcb
        struct pcb_t * temp = q->proc[0];
        
        //arrange again:
        for(int i = 0; i < q->size - 1; i++){
                q->proc[i] = q->proc[i+1];
        }
        q->size--;
	return temp;
}

