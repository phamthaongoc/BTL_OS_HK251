/*
 * Copyright (C) 2025 pdnguyen of HCMC University of Technology VNU-HCM
 */

/* Sierra release
 * Source Code License Grant: The authors hereby grant to Licensee
 * personal permission to use and modify the Licensed Source Code
 * for the sole purpose of studying while attending the course CO2018.
 */

#include "../include/common.h"
#include "../include/syscall.h"
#include "stdio.h"
#include "../include/libmem.h"
#include "../include/queue.h"
#include "pthread.h"
#include "string.h"
pthread_mutex_t queue_lock = PTHREAD_MUTEX_INITIALIZER;

/* Ensure the full definition of struct sc_regs is included */

void removeproc(struct queue_t *queue, struct pcb_t *proc) {
    if (queue == NULL || proc == NULL) {
        return; 
    }
    int found = 0;
    for (int i = 0; i < queue->size; i++) {
        if (queue->proc[i] == proc) {
            found = 1;
        }
        if (found && i < queue->size - 1) {
            queue->proc[i] = queue->proc[i + 1]; 
        }
    }

    if (found) {
        queue->size--; 
        queue->proc[queue->size] = NULL;
    }
}

int __sys_killall(struct pcb_t *caller, struct sc_regs* regs)
{
    char proc_name[100];
    uint32_t data = 0;

    uint32_t reg_index = regs->a1;
    uint32_t memrg = caller->regs[reg_index];
 
    struct pcb_t* proc;
    /* TODO: Get name of the target proc */
    //proc_name = libread..
    pthread_mutex_lock(&queue_lock);
    int i = 0;
    uint32_t pi = reg_index + 1;
    while (data != (BYTE)-1 && i < (int)(sizeof(proc_name) - 1)) {
        BYTE val = libread(caller, memrg, i , &pi);
        if (val == (uint32_t)-1 || val == (BYTE)-1)
            break;
        proc_name[i] = (char)val;
        i++;
    }
    proc_name[i] = '\0';  
    printf("The procname retrieved from memregionid %d is \"%s\"\n", reg_index, proc_name);
    /* TODO: Traverse proclist to terminate the proc
    *       stcmp to check the process match proc_name
    */ 
   
    #ifdef MLQ_SCHED
    int j = 0; 
    while(j < caller->running_list->size){
   //     printf("caller->running_list->proc[j]: %i\n", caller->running_list->proc[j]->pid);
       proc = caller->running_list->proc[j];
       j++;
       if (proc->pc == proc->code->size) continue;
       char *pathsp = strrchr(proc->path, '/');
       char *cname = pathsp ? pathsp + 1 : proc->path;
       if (strcmp(cname, proc_name) == 0) {
           printf("Process %d terminated with name \"%s\"\n", proc->pid, proc_name);
           proc->pc = proc->code->size;
           removeproc(caller->running_list, proc); 
           continue;
       }
    }
    #endif
    #ifdef MLQ_SCHED
    for (int prio = 0; prio < MAX_PRIO; prio++) {
        for (int i = 0; i < caller->mlq_ready_queue[prio].size; ) {
            proc = caller->mlq_ready_queue[prio].proc[i];
            char *pathsp = strrchr(proc->path, '/');
            char *cname = pathsp ? pathsp + 1 : proc->path;
 
            if (strcmp(cname, proc_name) == 0) {
                printf("Process name \"%s\" pid %d terminated from priority %d queue\n",proc_name, proc->pid, prio);
                proc->pc = proc->code->size;
                removeproc(&caller->mlq_ready_queue[prio], proc);
                continue; 
            }
            i++;
        }
       
    }
    
    #endif
    pthread_mutex_unlock(&queue_lock);
    return 0; 
}


