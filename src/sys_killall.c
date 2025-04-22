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

/* Ensure the full definition of struct sc_regs is included */

int __sys_killall(struct pcb_t *caller, struct sc_regs* regs)
{
    char proc_name[100];
    uint32_t data = 0;

    uint32_t reg_index = regs->a1;
    uint32_t memrg = caller->regs[reg_index];
    
    /* TODO: Get name of the target proc */
    //proc_name = libread..
    int i = 0;
    while (data != (BYTE)-1 && i < (int)(sizeof(proc_name) - 1)) {
        libread(caller, memrg, i, &data);
        if (data == (uint32_t)-1 || data == (BYTE)-1)
            break;
        proc_name[i] = (char)data;
        i++;
    }
    proc_name[i] = '\0';  
    printf("The procname retrieved from memregionid %d is \"%s\"\n", reg_index, proc_name);
    /* TODO: Traverse proclist to terminate the proc
    *       stcmp to check the process match proc_name
    */
    #ifdef MLQ_SCHED
    int killed_count = 0;
    for (int p = 0; p < MAX_PRIO; p++) {
        struct queue_t *q = &caller->mlq_ready_queue[p];
        if (empty(q))
            continue;
        
        int i = 0;
        while (i < q->size) {
            if (q->proc[i] == NULL) {
                i++;
                continue;
            }
            int match = 1;
            int j = 0;
            while (proc_name[j] != '\0' || q->proc[i]->path[j] != '\0') {
                if (proc_name[j] != q->proc[i]->path[j]) {
                    match = 0;
                    break;
                }
                j++;
            }
            if (match) {
                printf("Terminating process PID: %d, name: %s\n", q->proc[i]->pid, q->proc[i]->path);
                for (int k = i; k < q->size - 1; k++) {
                    q->proc[k] = q->proc[k + 1];
                }
                q->size--;
                killed_count++;
            } else {
                i++;
            }
        }
    }
    printf("Total %d processes terminated with name \"%s\"\n", killed_count, proc_name);
#endif
    return 0; 
}