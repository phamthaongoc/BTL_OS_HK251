
#include "mem.h"
#include "stdlib.h"
#include "string.h"
#include <pthread.h>
#include <stdio.h>

static BYTE _ram[RAM_SIZE];

static struct {
	uint32_t proc;	// ID of process currently uses this page
	int index;	// Index of the page in the list of pages allocated
			// to the process.
	int next;	// The next page in the list. -1 if it is the last
			// page.
} _mem_stat [NUM_PAGES];

static pthread_mutex_t mem_lock;

void init_mem(void) {
	memset(_mem_stat, 0, sizeof(*_mem_stat) * NUM_PAGES);
	memset(_ram, 0, sizeof(BYTE) * RAM_SIZE);
	pthread_mutex_init(&mem_lock, NULL);
}

/* get offset of the virtual address */
static addr_t get_offset(addr_t addr) {
	return addr & ~((~0U) << OFFSET_LEN);
}

/* get the first layer index */
static addr_t get_first_lv(addr_t addr) {
	return addr >> (OFFSET_LEN + PAGE_LEN);
}

/* get the second layer index */
static addr_t get_second_lv(addr_t addr) {
	return (addr >> OFFSET_LEN) - (get_first_lv(addr) << PAGE_LEN);
}

/* Search for page table table from the a segment table */
static struct trans_table_t * get_trans_table(
		addr_t index, 	// Segment level index
		struct page_table_t * page_table) { // first level table
	
	/* DO NOTHING HERE. This mem is obsoleted */

	int i;
	for (i = 0; i < page_table->size; i++) {
		// Enter your code here
		if (page_table -> table[i].v_index == index ){
			return page_table->table[i].next_lv;
		}
	}
	return NULL;

}

/* Translate virtual address to physical address. If [virtual_addr] is valid,
 * return 1 and write its physical counterpart to [physical_addr].
 * Otherwise, return 0 */
static int translate(
		addr_t virtual_addr, 	// Given virtual address
		addr_t * physical_addr, // Physical address to be returned
		struct pcb_t * proc) {  // Process uses given virtual address

	/* Offset of the virtual address */
	addr_t offset = get_offset(virtual_addr);
        offset++; offset--;
	/* The first layer index */
	addr_t first_lv = get_first_lv(virtual_addr);
	/* The second layer index */
	addr_t second_lv = get_second_lv(virtual_addr);
	
	/* Search in the first level */
	struct trans_table_t * trans_table = get_trans_table(first_lv, proc->page_table);
	if (trans_table == NULL) {
		return 0;
	}

	int i;
	for (i = 0; i < trans_table->size; i++) {
		if (trans_table->table[i].v_index == second_lv) {
			/* DO NOTHING HERE. This mem is obsoleted */
			*physical_addr = (trans_table->table[i].p_index << OFFSET_LEN) | offset;
			return 1;
		}
	}
	return 0;	
}

addr_t alloc_mem(uint32_t size, struct pcb_t * proc) {
	addr_t ret_mem = 0;
	/* DO NOTHING HERE. This mem is obsoleted */
	pthread_mutex_lock(&mem_lock);
	uint32_t num_pages = (size % PAGE_SIZE) ? size / PAGE_SIZE :
		size / PAGE_SIZE + 1; // Number of pages we will use
	int mem_avail = 0; // We could allocate new memory region or not?

	/* First we must check if the amount of free memory in
	 * virtual address space and physical address space is
	 * large enough to represent the amount of required 
	 * memory. If so, set 1 to [mem_avail].
	 * Hint: check [proc] bit in each page of _mem_stat
	 * to know whether this page has been used by a process.
	 * For virtual memory space, check bp (break pointer).
	 * */

	//TODO: check available pages.
	int empty_pages = 0;
	for (int i = 0; i < NUM_PAGES; i++){
		if (_mem_stat[i].proc < 0){
			empty_pages ++;
		}
	}
	if (empty_pages <= num_pages || proc->bp + num_pages * PAGE_SIZE >= RAM_SIZE) {
		pthread_mutex_unlock(&mem_lock);
		return 1;
	}
	mem_avail = 1;

	//------------------------
	
	if (mem_avail) {
		/* We could allocate new memory region to the process */
		ret_mem = proc->bp;//-------?
		proc->bp += num_pages * PAGE_SIZE;
		/* Update status of physical pages which will be allocated
		 * to [proc] in _mem_stat. Tasks to do:
		 * 	- Update [proc], [index], and [next] field
		 * 	- Add entries to senumgment table page tables of [proc]
		 * 	  to ensure accesses to allocated memory slot is
		 * 	  valid. */
		//TODO:
		int allocated_pages = 0;
		int prev_page = -1;
		for (int i = 0; i< NUM_PAGES && allocated_pages < num_pages; i++){
			if (_mem_stat[i].proc < 0){
				_mem_stat[i].proc = proc->pid;
				_mem_stat[i].index = allocated_pages;
				_mem_stat[i].next = -1;
			}

			if (prev_page != -1){
				_mem_stat[prev_page].next = i;
			}
			prev_page = i;
			
			addr_t virtual_addr = ret_mem /*+ allocated_pages * PAGE_SIZE*/;
			addr_t first_lv = get_first_lv(virtual_addr);
			addr_t second_lv = get_second_lv(virtual_addr);

			struct trans_table_t *trans_table = get_trans_table(first_lv, proc->page_table);
			if (trans_table == NULL) {
				/* Create a new translation table if it doesn't exist */
				struct trans_table_t *new_trans_table = (struct trans_table_t *)malloc(sizeof(struct trans_table_t));
				new_trans_table->size = 0;
				proc->page_table->table[proc->page_table->size].v_index = first_lv;
				proc->page_table->table[proc->page_table->size].next_lv = new_trans_table;
				proc->page_table->size++;
				trans_table = new_trans_table;
			}

			/* Add the mapping to the translation table */
			trans_table->table[trans_table->size].v_index = second_lv;
			trans_table->table[trans_table->size].p_index = i;
			trans_table->size++;

			allocated_pages++;
		}


		//---------------------------


	}
	pthread_mutex_unlock(&mem_lock);
	return ret_mem;
}

int free_mem(addr_t address, struct pcb_t * proc) {
	/* DO NOTHING HERE. This mem is obsoleted */

	pthread_mutex_unlock(&mem_lock);
    addr_t first_lv = get_first_lv(address);
    addr_t second_lv = get_second_lv(address);

    struct trans_table_t *trans_table = get_trans_table(first_lv, proc->page_table);
    if (trans_table == NULL) {
        pthread_mutex_unlock(&mem_lock);
        return 1; // Address not found in the page table
    }

    int page_index = -1;
    for (int i = 0; i < trans_table->size; i++) {
        if (trans_table->table[i].v_index == second_lv) {
            page_index = trans_table->table[i].p_index;
            // Remove the entry from the translation table
            for (int j = i; j < trans_table->size - 1; j++) {
                trans_table->table[j] = trans_table->table[j + 1];
            }
            trans_table->size--;
            break;
        }
    }

    if (page_index == -1) {
        pthread_mutex_unlock(&mem_lock);
        return 1; // Address not found in the page table
    }

    // Free the physical pages
    while (page_index != -1) {
        _mem_stat[page_index].proc = -1;
        int next_page = _mem_stat[page_index].next;
        _mem_stat[page_index].index = -1;
        _mem_stat[page_index].next = -1;
        page_index = next_page;
    }

    pthread_mutex_unlock(&mem_lock);
	return 0;
}

int read_mem(addr_t address, struct pcb_t * proc, BYTE * data) {
	addr_t physical_addr;
	if (translate(address, &physical_addr, proc)) {
		*data = _ram[physical_addr];
		return 0;
	}else{
		return 1;
	}
}

int write_mem(addr_t address, struct pcb_t * proc, BYTE data) {
	addr_t physical_addr;
	if (translate(address, &physical_addr, proc)) {
		_ram[physical_addr] = data;
		return 0;
	}else{
		return 1;
	}
}

void dump(void) {
	int i;
	for (i = 0; i < NUM_PAGES; i++) {
		if (_mem_stat[i].proc != 0) {
			printf("%03d: ", i);
			printf("%05x-%05x - PID: %02d (idx %03d, nxt: %03d)\n",
				i << OFFSET_LEN,
				((i + 1) << OFFSET_LEN) - 1,
				_mem_stat[i].proc,
				_mem_stat[i].index,
				_mem_stat[i].next
			);
			int j;
			for (	j = i << OFFSET_LEN;
				j < ((i+1) << OFFSET_LEN) - 1;
				j++) {
				
				if (_ram[j] != 0) {
					printf("\t%05x: %02x\n", j, _ram[j]);
				}
					
			}
		}
	}
}


