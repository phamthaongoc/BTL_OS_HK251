/*
 * Copyright (C) 2025 pdnguyen of HCMC University of Technology VNU-HCM
 */

/* Sierra release
 * Source Code License Grant: The authors hereby grant to Licensee
 * personal permission to use and modify the Licensed Source Code
 * for the sole purpose of studying while attending the course CO2018.
 */

// #ifdef MM_PAGING
/*
 * System Library
 * Memory Module Library libmem.c
 */

 #include "string.h"
 #include "../include/mm.h"
 #include "../include/syscall.h"
 #include "../include/libmem.h"
 #include "../include/mem.h"
 #include <stdlib.h>
 #include <stdio.h>
 #include <pthread.h>
 static pthread_mutex_t mmvm_lock = PTHREAD_MUTEX_INITIALIZER;

 int pg_setval(struct mm_struct *mm, int addr, BYTE value, struct pcb_t *caller);


 /*enlist_vm_freerg_list - add new rg to freerg_list
  *@mm: memory region
  *@rg_elmt: new region
  *
  */
 int enlist_vm_freerg_list(struct mm_struct *mm, struct vm_rg_struct *rg_elmt)
 {
   struct vm_rg_struct *rg_node = mm->mmap->vm_freerg_list;
   //struct vm_rg_struct* nrgit = mm->mmap->vm_freerg_list;
   // while(nrgit!=NULL){
   //   printf("start: %i\t end: %i\n",nrgit->rg_start,nrgit->rg_end);
   //   nrgit = nrgit->rg_next;
   // }
   if (rg_elmt->rg_start >= rg_elmt->rg_end)
     return -1;
 
   if (rg_node != NULL)
     rg_elmt->rg_next = rg_node;
 
   /* Enlist the new region */
   mm->mmap->vm_freerg_list = rg_elmt;
   // struct vm_rg_struct* nnrgit = mm->mmap->vm_freerg_list;
   // while(nnrgit!=NULL){
   //   printf("nstart: %i\t nend: %i\n",nnrgit->rg_start,nnrgit->rg_end);
   //   nnrgit = nnrgit->rg_next;
   // }
   return 0;
 }
 
 /*get_symrg_byid - get mem region by region ID
  *@mm: memory region
  *@rgid: region ID act as symbol index of variable
  *
  */
 struct vm_rg_struct *get_symrg_byid(struct mm_struct *mm, int rgid)
 {
   if (rgid < 0 || rgid > PAGING_MAX_SYMTBL_SZ || mm == NULL)
     return NULL;
   //printf("rgid: %i\n", rgid);
   struct vm_rg_struct * ret = &mm->symrgtbl[rgid];
   return ret;
 }
 
 /*__alloc - allocate a region memory
  *@caller: caller
  *@vmaid: ID vm area to alloc memory region
  *@rgid: memory region ID (used to identify variable in symbole table)
  *@size: allocated size
  *@alloc_addr: address of allocated memory region
  *
  */
 int __alloc(struct pcb_t *caller, int vmaid, int rgid, int size, int *alloc_addr)
 {
   //int inc_sz = PAGING_PAGE_ALIGNSZ(size);
   //int incnumpage = inc_sz / PAGING_PAGESZ;
   //init mm if none
   if (caller->mm == NULL)
   {
     caller->mm = malloc(sizeof(struct mm_struct));
     if (init_mm(caller->mm, caller) != 0)
     {
       printf("CAN NOT INIT MM!\n");
       return -1;
     }
   }
   //init mram if none
   if (caller->mram == NULL)
   {
     caller->mram = malloc(sizeof(struct memphy_struct));
     int rdmflag = 1;
     init_memphy(caller->mram, 1048576, rdmflag);
   }
 
   //init swap
   if (caller->mswp == NULL){
     caller->mswp = malloc(PAGING_MAX_MMSWP * sizeof(struct memphy_struct *));
     for (int i = 0; i < PAGING_MAX_MMSWP; i++) {
       caller->mswp[i] = malloc(sizeof(struct memphy_struct));
       if (caller->mswp[i] == NULL) {
           for (int j = 0; j < i; j++) {
               free(caller->mswp[j]);
           }
           free(caller->mswp);
           caller->mswp = NULL;
           //return;
       }
       init_memphy(caller->mswp[i], 2048, 1);
     }
     caller->active_mswp = caller->mswp[0];
     caller->active_mswp_id = 0;        
   }
 
   //free if exist alloc at reg 1
   if(!(caller->mm->symrgtbl[rgid].rg_start ==0 && caller->mm->symrgtbl[rgid].rg_end ==0 )){
     //printf("free\n");
     __free(caller, vmaid, rgid);
     
   }
 
    //Check if exist space at free rgion
   struct vm_area_struct *cur_vma = get_vma_by_num(caller->mm, vmaid);
   struct vm_rg_struct *rgnode = malloc(sizeof(struct vm_rg_struct));

   if (get_free_vmrg_area(caller, vmaid, size, rgnode) == 0)
   {
     //printf("area:rgnode->rg_start:%d \t rgnode->rg_end :%d  \n",rgnode->rg_start, rgnode->rg_end);
     caller->mm->symrgtbl[rgid].rg_start = rgnode->rg_start;

     caller->mm->symrgtbl[rgid].rg_end = rgnode->rg_end;
     *alloc_addr = rgnode->rg_start;
     caller->regs[rgid] = *alloc_addr;
     //printf("caller->regs[rgid]: %d\n", caller->regs[rgid]);
     free(rgnode);
     pthread_mutex_unlock(&mmvm_lock); 
     //printf("Exist free area..\n");
     return 0;
   }
   //printf("---\n");
   //If not exist free region area, call syscall 17 inc limit area
   struct sc_regs regs;
   regs.a1 = SYSMEM_INC_OP;
   regs.a2 = vmaid;
   regs.a3 = size;
 
   if (syscall(caller, 17, &regs) < 0)
   {
     pthread_mutex_unlock(&mmvm_lock);
     return -1;
   }
   
   //Get the new region
   struct vm_rg_struct *nrgnode = cur_vma->vm_freerg_list;
   if (get_free_vmrg_area(caller, vmaid, size, nrgnode) == 0)
   {
     caller->mm->symrgtbl[rgid].rg_start = nrgnode->rg_start;
     caller->mm->symrgtbl[rgid].rg_end = nrgnode->rg_end;
     *alloc_addr = nrgnode->rg_start;
     caller->regs[rgid] = *alloc_addr;
     //printf("caller1->regs[rgid]: %d\n", caller->regs[rgid]);
     free(nrgnode);
    pthread_mutex_unlock(&mmvm_lock);
     return 0;
   }
   return -1;
 }
 
 /*__free - remove a region memory
  *@caller: caller
  *@vmaid: ID vm area to alloc memory region
  *@rgid: memory region ID (used to identify variable in symbole table)
  *@size: allocated size
  *
  */
 int __free(struct pcb_t *caller, int vmaid, int rgid)
 {
   //printf("free:\n");
   struct vm_rg_struct *rgnode = get_symrg_byid(caller->mm, rgid);
   //printf("call rgnode start: %d, rgnode end : %d \n", rgnode->rg_start, rgnode->rg_end);
   if (rgnode == NULL)
   {
    pthread_mutex_unlock(&mmvm_lock);
     return -1;
   }
   if (rgid < 0 || rgid > PAGING_MAX_SYMTBL_SZ){
    pthread_mutex_unlock(&mmvm_lock);
    return -1;
   }
     
   
   struct vm_area_struct* cur_vma = get_vma_by_num(caller->mm, vmaid);
   struct vm_rg_struct* nrgnode = malloc(sizeof(struct vm_rg_struct));
   nrgnode->rg_start = rgnode->rg_start;
   nrgnode->rg_end = rgnode->rg_end;
   struct vm_rg_struct* rgit = cur_vma->vm_freerg_list;
   struct vm_rg_struct* prev_rgit = NULL; 

   for(int i = rgnode->rg_start; i <= rgnode->rg_end; i++){
      pg_setval(caller->mm, i, 0, caller);
   }
 
   /* TODO: Manage the collect freed region to freerg_list */
   // printf("rgnode\n");
   
   
   //printf("\t free rg start: %ld \t end: %ld\n",rgnode->rg_start, rgnode->rg_end);
   // struct vm_rg_struct* nrgit = cur_vma->vm_freerg_list;
   // while(nrgit!=NULL){
   //   printf("start: %i\t end: %i\n",nrgit->rg_start,nrgit->rg_end);
   //   nrgit = nrgit->rg_next;
   // }
 
   while(rgit!=NULL){
     //printf("\t free rgit start: %ld \t end: %ld\n",rgit->rg_start, rgit->rg_end);
     //if (prev_rgit != NULL) {
       //printf("\t free prevrgit start: %ld \t end: %ld\n",prev_rgit->rg_start, prev_rgit->rg_end);
     //}
     if (rgnode->rg_start == rgit->rg_end){
       nrgnode->rg_start = rgit->rg_start;
       if (prev_rgit != NULL) {
         prev_rgit->rg_next = rgit->rg_next;
       }
       else{
         cur_vma->vm_freerg_list = rgit->rg_next;
       }
     }
     else if(rgnode->rg_end == rgit->rg_start){
       nrgnode->rg_end = rgit->rg_end;
       if (prev_rgit != NULL){
         prev_rgit->rg_next = rgit->rg_next;
       }
       else{
         cur_vma->vm_freerg_list = rgit->rg_next;
       }
     }
     else{
       prev_rgit = rgit;
     }
     rgit = rgit->rg_next;
   }
   //printf("rgo start: %d rgo end: %d\n",nrgnode->rg_start, nrgnode->rg_end);
   if (enlist_vm_freerg_list(caller->mm, nrgnode) < 0){
    pthread_mutex_unlock(&mmvm_lock);
     return -1;
   }
 
   caller->mm->symrgtbl[rgid].rg_start = 0;
   caller->mm->symrgtbl[rgid].rg_end = 0;
   return 0;
 }
 
 /*liballoc - PAGING-based allocate a region memory
  *@proc:  Process executing the instruction
  *@size: allocated size
  *@reg_index: memory region ID (used to identify variable in symbole table)
  */
 int liballoc(struct pcb_t *proc, uint32_t size, uint32_t reg_index)
 {
   /* TODO Implement allocation on vm area 0 */
   
   //printf("LIBALLOC: PROC size: %d, reg: %d\n",size, reg_index);
   int addr = proc->regs[reg_index];
    pthread_mutex_lock(&mmvm_lock);
   int ret = __alloc(proc, 0, reg_index, size, &addr);
   printf("===== PHYSICAL MEMORY AFTER ALLOCATION =====\n");
   #ifdef IODUMP
     printf("PID=%i - Region=%i - Address= %08X - Size= %u byte\n",proc->pid,reg_index,proc->regs[reg_index],size);
   #ifdef PAGETBL_DUMP
     print_pgtbl(proc, 0, -1);
   #endif
   
     //MEMPHY_dump(proc->mram);
   #endif
   pthread_mutex_unlock(&mmvm_lock);
   printf("================================================================\n");
   
   return ret;
 }
 
 /*libfree - PAGING-based free a region memory
  *@proc: Process executing the instruction
  *@size: allocated size
  *@reg_index: memory region ID (used to identify variable in symbole table)
  */
 
 int libfree(struct pcb_t *proc, uint32_t reg_index)
 {
   /* TODO Implement free region */
   pthread_mutex_lock(&mmvm_lock);
   printf("===== PHYSICAL MEMORY AFTER DEALLOCATION =====\n");
   printf("PID=%i - Region=%i\n",proc->pid,reg_index);
   if (proc == NULL || reg_index >= PAGING_MAX_SYMTBL_SZ)
   {
     return -1;
   }
   __free(proc, 0, reg_index);
   #ifdef PAGETBL_DUMP
     print_pgtbl(proc, 0, -1);
   #endif
  
   /* By default using vmaid = 0 */
    pthread_mutex_unlock(&mmvm_lock);
   printf("================================================================\n");
  
   return 0;
 }
 
 /*pg_getpage - get the page in ram
  *@mm: memory region
  *@pagenum: PGN
  *@framenum: return FPN
  *@caller: caller
  *
  */
 int pg_getpage(struct mm_struct *mm, int pgn, int *fpn, struct pcb_t *caller)
 {
   uint32_t pte = mm->pgd[pgn];
   //printf("pte\n");
   if (!PAGING_PAGE_PRESENT(pte))
   { /* Page is not online, make it actively living */
     //printf("not present!\n");
     int vicpgn, swpfpn;
     int vicfpn;
     uint32_t vicpte;
     
     // int tgtfpn = PAGING_PTE_SWP(pte);//the target frame storing our variable
 
     /* TODO: Play with your paging theory here */
     /* Find victim page */
     if (find_victim_page(caller->mm, &vicpgn) < 0)
     { // find_victim page is to find the free page
       printf("no victimpage");
       return -1;
     }
     vicpte = mm->pgd[vicpgn];
     //printf("vicpte: %d\n",vicpte);
     vicfpn = PAGING_PTE_FPN(vicpte);
     //printf("vicfpn: %d\n",vicfpn);
     /* Get free frame in MEMSWP */
     if (MEMPHY_get_freefp(caller->active_mswp, &swpfpn)!=0)
     {
       return -1;
     }
 
     /* TODO: Implement swap frame from MEMRAM to MEMSWP and vice versa*/
 
     /* TODO copy victim frame to swap
      * SWP(vicfpn <--> swpfpn)
      * SYSCALL 17 sys_memmap
      * with operation SYSMEM_SWP_OP
      */
     // struct sc_regs regs;
     // regs.a1 =...
     // regs.a2 =...
     // regs.a3 =..
     /* Swap victim frame to swap space */
     //printf("vicfpn: %d swapfpn: %d\n", vicfpn, swpfpn);
     struct sc_regs regs;
     regs.a1 = SYSMEM_SWP_OP; // Operation type: Swap
     regs.a2 = vicfpn;        // Victim frame in MEMRAM
     regs.a3 = swpfpn;        // Free frame in MEMSWP
     /* SYSCALL 17 sys_memmap */
     if (syscall(caller, 17, &regs) < 0)
       return -1;
     
     //printf("vicfpn: %d swapfpn: %d\n", vicfpn, swpfpn);
     /* TODO copy target frame form swap to mem
      * SWP(tgtfpn <--> vicfpn)
      * SYSCALL 17 sys_memmap
      * with operation SYSMEM_SWP_OP
      */
     pte_set_swap(&mm->pgd[vicpgn], 0, swpfpn);
 
     int tgtfpn = PAGING_PTE_SWP(pte);
     //printf("tgtfpn: %d\n", tgtfpn);
     /* TODO copy target frame form swap to mem
     //regs.a1 =...
     //regs.a2 =...
     //regs.a3 =..
     */
     //printf("tgtfpn: %d vicfpn: %d\n", tgtfpn, vicfpn);
     regs.a1 = SYSMEM_SWP_OP; // Operation type: Swap
     regs.a2 = tgtfpn;        // Target frame in MEMSWP
     regs.a3 = vicfpn;        // Free frame in MEMRAM
 
     /* SYSCALL 17 sys_memmap */
     if (syscall(caller, 17, &regs) < 0)
       return -1;
     //printf("tgtfpn: %d vicfpn: %d\n", tgtfpn, vicfpn);
     /* Update page table */
     // pte_set_swap()
     // mm->pgd;
     pte_set_fpn(&mm->pgd[pgn], vicfpn);
     /* Update its online status of the target page */
     // pte_set_fpn() &
     // mm->pgd[pgn];
     // pte_set_fpn();
    enlist_pgn_node(&caller->mm->fifo_pgn, pgn);
   }
   //printf("fpn: %i\n", *fpn);
   *fpn = PAGING_FPN(mm->pgd[pgn]);
  // printf("fpn: %i\n", *fpn);
   //printf("ok\n");
   return 0;
 }
 
 /*pg_getval - read value at given offset
  *@mm: memory region
  *@addr: virtual address to acess
  *@value: value
  *
  */
 int pg_getval(struct mm_struct *mm, int addr, BYTE *data, struct pcb_t *caller)
 {
   int pgn = PAGING_PGN(addr);
   int off = PAGING_OFFST(addr);
   int fpn;
 
   //printf("pgn: %d, off: %d\n",pgn, off);
 
   /* Get the page to MEMRAM, swap from MEMSWAP if needed */
   if (pg_getpage(mm, pgn, &fpn, caller) != 0)
     return -1; /* invalid page access */
   //int phyaddr = (fpn << OFFSET_LEN) | off;
   /* TODO
    *  MEMPHY_read(caller->mram, phyaddr, data);
    *  MEMPHY READ
    *  SYSCALL 17 sys_memmap with SYSMEM_IO_READ
    */
    int phyaddr = (fpn << PAGING_ADDR_FPN_LOBIT) + off;
   // struct sc_regs regs;
   // regs.a1 = ...
   // regs.a2 = ...
   // regs.a3 = ...
   /* SYSCALL 17 sys_memmap */
 
   // Update data
   // data = (BYTE)
   struct sc_regs regs;
   regs.a1 = SYSMEM_IO_READ; // Operation type: Read
   regs.a2 = phyaddr;        // Physical address to read from
   regs.a3 = 0;      // Pointer to store the read data
   
   /* SYSCALL 17 sys_memmap */
   if (syscall(caller, 17, &regs) < 0)
     return -1; /* System call failed */
   *data = regs.a3;
   //printf("data:%d\n",*data);
   return 0;
 }
 
 /*pg_setval - write value to given offset
  *@mm: memory region
  *@addr: virtual address to acess
  *@value: value
  *
  */
 int pg_setval(struct mm_struct *mm, int addr, BYTE value, struct pcb_t *caller)
 {
   int pgn = PAGING_PGN(addr);
   int off = PAGING_OFFST(addr);
   int fpn;
   //printf("\t write in pgn: %d, off: %d\n",pgn,off);
   //printf("pgn: %i, off: %i\n");
 
   /* Get the page to MEMRAM, swap from MEMSWAP if needed */
   if (pg_getpage(mm, pgn, &fpn, caller) != 0)
     return -1; /* invalid page access */
 
    int fp = (fpn << PAGING_ADDR_FPN_LOBIT) + off;
  // int fp = fpn * PAGE_SIZE + off;
   //int fpt = PAGING_FPN(fp);
   /* TODO
    *  MEMPHY_write(callerv->mram, phyaddr, value);
    *  MEMPHY WRITE
    *  SYSCALL 17 sys_memmap with SYSMEM_IO_WRITE
    */
   struct sc_regs regs;
   regs.a1 = SYSMEM_IO_WRITE; // Operation type: Write
   regs.a2 = fp;         // Physical address to write to
   regs.a3 = value;           // Value to write
   /* SYSCALL 17 sys_memmap */
   if (syscall(caller, 17, &regs) < 0)
     return -1;

   // Update data
   // data = (BYTE)
 
   return 0;
 } 
 
 /*__read - read value in region memory
  *@caller: caller
  *@vmaid: ID vm area to alloc memory region
  *@offset: offset to acess in memory region
  *@rgid: memory region ID (used to identify variable in symbole table)
  *@size: allocated size
  *
  */
 int __read(struct pcb_t *caller, int vmaid, int rgid, int offset, BYTE *data)
 {
  //  struct vm_rg_struct *currg = get_symrg_byid(caller->mm, rgid);
  //  struct vm_area_struct *cur_vma = get_vma_by_num(caller->mm, vmaid);
  //  printf("READ: currg start: %d, currg end: %d\n",currg->rg_start, currg->rg_end);
  //  if (currg == NULL || cur_vma == NULL) /* Invalid memory identify */
  //    return -1;
  int addr = caller->regs[rgid] + offset;
   pg_getval(caller->mm, addr, data, caller);
 
   return 0;
 }
 
 /*libread - PAGING-based read a region memory */
 int libread(
     struct pcb_t *proc, // Process executing the instruction
     uint32_t source,    // Index of source register
     uint32_t offset,    // Source address = [source] + [offset]
     uint32_t *destination)
 {
  pthread_mutex_lock(&mmvm_lock);
   printf("===== PHYSICAL MEMORY AFTER READING =====\n");
   BYTE data;
   int val = __read(proc, 0, source, offset, &data);
 // printf("destination:%d\n", *destination);
  proc->regs[*destination] = data;
   /* TODO update result of reading action*/
    *destination = data;
 #ifdef IODUMP
   printf("read region=%d offset=%d value=%d ", source, offset, data);
 #ifdef PAGETBL_DUMP
   print_pgtbl(proc, 0, -1); // print max TBL
   printf("================================================================\n");

   pthread_mutex_unlock(&mmvm_lock);
 #endif
   MEMPHY_dump(proc->mram);
 #endif

   return val;
 }
 
 /*__write - write a region memory
  *@caller: caller
  *@vmaid: ID vm area to alloc memory region
  *@offset: offset to acess in memory region
  *@rgid: memory region ID (used to identify variable in symbole table)
  *@size: allocated size
  *
  */
 int __write(struct pcb_t *caller, int vmaid, int rgid, int offset, BYTE value)
 { 
  //struct vm_rg_struct *currg = get_symrg_byid(caller->mm, rgid);
  int addr;
  // if (currg== NULL || (currg->rg_start ==0 && currg->rg_end==0)){
     addr = caller->regs[rgid] + offset;
  // }
  // else {
  //  addr = currg->rg_start + offset;
  // }
   //printf("addr: %i\n",addr+offset);
   pg_setval(caller->mm, addr, value, caller);

  // int pgn = PAGING_PGN(addr&offset);
  // int fpn;
   //printf("page: %d fpn: %d\n");
   //if (pg_getpage(caller->mm, pgn, &fpn, caller) != 0) return -1;
  // caller->regs[rgid] = (fpn << PAGING_ADDR_FPN_LOBIT) + offset;
   //printf("caller->regs[rgid]: %i\n", caller->regs[rgid]);
   return 0;
 }
 
 /*libwrite - PAGING-based write a region memory */
 int libwrite(
     struct pcb_t *proc,   // Process executing the instruction
     BYTE data,            // Data to be wrttien into memory
     uint32_t destination, // Index of destination register
     uint32_t offset)
 {
  pthread_mutex_lock(&mmvm_lock);
 printf("===== PHYSICAL MEMORY AFTER WRITING =====\n");
 #ifdef IODUMP
   printf("write region=%d offset=%d value=%d\n", destination, offset, data);
 #endif
   int ret = __write(proc, 0, destination, offset, data);
   //printf("physic: %d\n",proc->regs[destination]);
 #ifdef PAGETBL_DUMP
   // printf("got");
   print_pgtbl(proc, 0, -1); // print max TBL
   printf("================================================================\n");
   pthread_mutex_unlock(&mmvm_lock);
   MEMPHY_dump(proc->mram);
 #endif

   return ret;
 }
 
 /*free_pcb_memphy - collect all memphy of pcb
  *@caller: caller
  *@vmaid: ID vm area to alloc memory region
  *@incpgnum: number of page
  */
 int free_pcb_memph(struct pcb_t *caller)
 {
   int pagenum, fpn;
   uint32_t pte;
 
   for (pagenum = 0; pagenum < PAGING_MAX_PGN; pagenum++)
   {
     pte = caller->mm->pgd[pagenum];
 
     if (!PAGING_PAGE_PRESENT(pte))
     {
       fpn = PAGING_PTE_FPN(pte);
       MEMPHY_put_freefp(caller->mram, fpn);
     }
     else
     {
       fpn = PAGING_PTE_SWP(pte);
       MEMPHY_put_freefp(caller->active_mswp, fpn);
     }
   }
 
   return 0;
 }
 
 /*find_victim_page - find victim page
  *@caller: caller
  *@pgn: return page number
  *
  */
 int find_victim_page(struct mm_struct *mm, int *retpgn)
 {
   struct pgn_t *pg = mm->fifo_pgn;
   if(pg==NULL){
     printf("no fifo pg\n");
     return -1;
   }
   /* TODO: Implement the theorical mechanism to find the victim page */
 
   *retpgn = pg->pgn;
   //printf("retpgn: %i\n", retpgn);
   mm->fifo_pgn = pg->pg_next;
   free(pg);
   //------------------------------
   return 0;
 }
 
 /*get_free_vmrg_area - get a free vm region
  *@caller: caller
  *@vmaid: ID vm area to alloc memory region
  *@size: allocated size
  *
  */
 int get_free_vmrg_area(struct pcb_t *caller, int vmaid, int size, struct vm_rg_struct *newrg)
 {
   //int inc_sz = PAGING_PAGE_ALIGNSZ(size);
   struct vm_area_struct *cur_vma = get_vma_by_num(caller->mm, vmaid);
   if (cur_vma == NULL)
     return -1;
   struct vm_rg_struct *rgit = cur_vma->vm_freerg_list;
   struct vm_rg_struct *prev_rgit = NULL;
   if (rgit == NULL)
     return -1;
    //  struct vm_rg_struct *crgit = cur_vma->vm_freerg_list;
    //  while (crgit != NULL){
    //   printf("rgit start: %i rgit end: %i\n", crgit->rg_start, crgit->rg_end);
    //   crgit = crgit->rg_next;
    //  }
   while (rgit != NULL)
   {
     int gap = rgit->rg_end - rgit->rg_start + 1 ;
     //printf("sizez: %d, gap: %d\n",size, gap);
    // printf("rgit start: %i rgit end: %i\n", rgit->rg_start, rgit->rg_end);
     if (size <= gap)
     {
      //printf("siza<gap\n");
       //printf("\t\trg_start: %d, rg_end: %d\n", rgit->rg_start, rgit->rg_end);
       newrg->rg_start =rgit->rg_start;
       newrg->rg_end =rgit->rg_start+size-1;
       if (newrg->rg_end == rgit->rg_end){
           if (prev_rgit == NULL) cur_vma->vm_freerg_list = rgit->rg_next;
           else prev_rgit->rg_next = rgit->rg_next;
       }
       else {
           rgit->rg_start += (size - 1);
       }
       //printf("\t\tnewrg->rg_start: %d, newrg->rg_end: %d\n", newrg->rg_start, newrg->rg_end);
       //printf("\t\tend:%d \n",cur_vma->vm_freerg_list->rg_end);
       return 0;
     }
     prev_rgit = rgit;
     rgit = rgit->rg_next;
   }
   //--------------------------------------------------
   return -1;
 }
 
 // #endif