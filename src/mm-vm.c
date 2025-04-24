 //#ifdef MM_PAGING
/*
 * PAGING based Memory Management
 * Virtual memory module mm/mm-vm.c
 */

#include "string.h"
#include "mm.h"
#include <stdlib.h>
#include <stdio.h>
#include <pthread.h>

/*get_vma_by_num - get vm area by numID
 *@mm: memory region
 *@vmaid: ID vm area to alloc memory region
 *
 */
struct vm_area_struct *get_vma_by_num(struct mm_struct *mm, int vmaid)
{
  if (mm == NULL ) {
    printf("Error: mm or mm->mmap is NULL\n");
    return NULL;
  }
  if (mm->mmap == NULL) {
    printf("Error: mm or mm->mmap is NULL\n");
    return NULL;
  }
  struct vm_area_struct *pvma = mm->mmap;
  int vmait = pvma->vm_id;
  while (vmait < vmaid)
  {
    if (pvma == NULL)
      return NULL;

    pvma = pvma->vm_next;
    vmait = pvma->vm_id;
  }

  return pvma;
}

int __mm_swap_page(struct pcb_t *caller, int vicfpn , int swpfpn)
{
    __swap_cp_page(caller->mram, vicfpn, caller->active_mswp, swpfpn);
    return 0;
}

/*get_vm_area_node - get vm area for a number of pages
 *@caller: caller
 *@vmaid: ID vm area to alloc memory region
 *@incpgnum: number of page
 *@vmastart: vma end
 *@vmaend: vma end
 *
 */
struct vm_rg_struct *get_vm_area_node_at_brk(struct pcb_t *caller, int vmaid, int size, int alignedsz)
{
  //printf("\t Get node at brk:\n");
  //printf("\t\t vmaid: %d size: %d alignedsz: %d\n", vmaid, size, alignedsz);
  struct vm_rg_struct * newrg;
  /* TODO retrive current vma to obtain newrg, current comment out due to compiler redundant warning*/
  struct vm_area_struct *cur_vma = get_vma_by_num(caller->mm, vmaid);
  if (!cur_vma) return NULL;
  
  newrg = malloc(sizeof(struct vm_rg_struct));

  /* TODO: update the newrg boundary
  // newrg->rg_start = ...
  // newrg->rg_end = ...
  */
  int temp = cur_vma->sbrk + alignedsz;
  if (temp > cur_vma->vm_end) {
    cur_vma->vm_end +=  alignedsz;
  }
  
  newrg->rg_start = cur_vma->sbrk;
  newrg->rg_end = newrg->rg_start + size;
  cur_vma->sbrk += alignedsz;
  
  if (newrg->rg_end > cur_vma->vm_end){
    return NULL;
  }

  return newrg;
}

/*validate_overlap_vm_area
 *@caller: caller
 *@vmaid: ID vm area to alloc memory region
 *@vmastart: vma end
 *@vmaend: vma end
 *
 */
int validate_overlap_vm_area(struct pcb_t *caller, int vmaid, int vmastart, int vmaend)
{
  struct vm_area_struct *vma = get_vma_by_num(caller->mm, vmaid);
  /* TODO validate the planned memory area is not overlapped */
  if (vma == NULL){
      return 1;
  }
  return 0;
 
}

/*inc_vma_limit - increase vm area limits to reserve space for new variable
 *@caller: caller
 *@vmaid: ID vm area to alloc memory region
 *@inc_sz: increment size
 *
 */
int inc_vma_limit(struct pcb_t *caller, int vmaid, int inc_sz)
{
  //printf("ALLOC: inc_vma_limit\n");
  struct vm_rg_struct * newrg = malloc(sizeof(struct vm_rg_struct));
  int inc_amt = PAGING_PAGE_ALIGNSZ(inc_sz);
  int incnumpage = inc_amt / PAGING_PAGESZ;
  //printf("\t inc_amt: %d, incnumpage: %d \n", inc_amt, incnumpage);
  struct vm_area_struct *cur_vma = get_vma_by_num(caller->mm, vmaid);
  int old_end = cur_vma->sbrk;
  //printf("oldend: %i\n",old_end);
  struct vm_rg_struct *area = get_vm_area_node_at_brk(caller, vmaid, inc_sz, inc_amt);
 // printf("\t\t area start: %ld \t area end: %ld \n", area->rg_start, area->rg_end);

  
  struct vm_rg_struct *free_rg = init_vm_rg(area->rg_end, cur_vma->sbrk-1);
 // printf("\t\t\t freerg start: %ld \t freerg end: %ld \n", free_rg->rg_start, free_rg->rg_end);
  enlist_vm_rg_node(&cur_vma->vm_freerg_list, free_rg);
  
  struct vm_rg_struct *add_rg = init_vm_rg(area->rg_start, area->rg_end-1);
  //printf("\t\t\t addrg start: %ld \t addrg end: %ld \n", add_rg->rg_start, add_rg->rg_end);
  enlist_vm_rg_node(&cur_vma->vm_freerg_list, add_rg);


  /*Validate overlap of obtained region */
  if (validate_overlap_vm_area(caller, vmaid, area->rg_start, area->rg_end-1) != 0)
    return -1; /*Overlap and failed allocation */
  
  /* TODO: Obtain the new vm area based on vmaid */
  //cur_vma->vm_end... 
  // inc_limit_ret...
  //cur_vma->vm_freerg_list->rg_end += inc_sz;

  if (vm_map_ram(caller, area->rg_start, area->rg_end-1, 
                    old_end, incnumpage , newrg) < 0)
    return -1; /* Map the memory to MEMRAM */
  return 0;
}

//#endif
