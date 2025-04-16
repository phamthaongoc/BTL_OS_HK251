#include "../include/common.h"
#include "../include/syscall.h"
#include "stdio.h"

int __sys_mycallhandler(struct pcb_t *caller, struct sc_regs* reg)
{
    /* TODO: implement syscall job
    if (reg == NULL || caller == NULL) {
        printf("Error: Invalid parameter!\n");
        return -1;
    }*/

    printf("The first system call parameter %d\n", reg->a1);
    return 0;
}