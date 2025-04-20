#include <stdio.h>
#include <stdlib.h>
#include "../include/queue.h"

int empty(struct queue_t * q) {
        if (q == NULL) return 1;
	return (q->size == 0);
}

void enqueue(struct queue_t * q, struct pcb_t * proc) {
        /* TODO: put a new process to queue [q] */
        if(q->size == MAX_QUEUE_SIZE){
                //printf("FULL QUEUE\n");
                return;
        }
        q->proc[q->size] = proc;
        q->size++;

}

struct pcb_t * dequeue(struct queue_t * q) {
        /* TODO: return a pcb whose prioprity is the highest
         * in the queue [q] and remember to remove it from q
         * */
        if(q->size == 0){
               // printf("EMPTY QUEUE\n");
                return NULL;
        }
        int highest_prior_index = 0;
        for(int i = 1; i< q->size; i++){
                if(q->proc[i]->priority < q->proc[highest_prior_index]->priority){
                        highest_prior_index = i;
                }
        }
        struct pcb_t * result = q->proc[highest_prior_index];
        for(int i = highest_prior_index + 1; i< q->size; i++){
                q->proc[i-1] = q->proc[i];
        }
                q->proc[q->size - 1] = NULL;
                q->size--;
        return result;

}