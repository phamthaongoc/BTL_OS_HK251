
#include "mem.h"
#include "cpu.h"
#include "../include/loader.h"
#include <stdio.h>

int main() {
	//printf("hi! canh\n");
	struct pcb_t * ld = load("input/proc/m0s");
	//struct pcb_t * proc = load("input/proc/m1s");
	unsigned int i;
	for (i = 0; i < ld->code->size; i++) {
		//run(proc);
		run(ld);
	}
	dump();
	return 0;
}

