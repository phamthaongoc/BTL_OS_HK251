 //#ifdef MM_PAGING
/*
 * PAGING based Memory Management
 * Memory physical module mm/mm-memphy.c
 */

#include "mm.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
 #include <pthread.h>
/*
 *  MEMPHY_mv_csr - move MEMPHY cursor
 *  @mp: memphy struct
 *  @offset: offset
 */

static pthread_mutex_t dump_lock = PTHREAD_MUTEX_INITIALIZER;
int MEMPHY_mv_csr(struct memphy_struct *mp, int offset)
{
   int numstep = 0;

   mp->cursor = 0;
   while (numstep < offset && numstep < mp->maxsz)
   {
      /* Traverse sequentially */
      
      mp->cursor = (mp->cursor + 1) % mp->maxsz;
      numstep++;
   }

   return 0;
}

/*
 *  MEMPHY_seq_read - read MEMPHY device
 *  @mp: memphy struct
 *  @addr: address
 *  @value: obtained value
 */
int MEMPHY_seq_read(struct memphy_struct *mp, int addr, BYTE *value)
{
   if (mp == NULL)
      return -1;

   if (!mp->rdmflg)
      return -1; /* Not compatible mode for sequential read */

   MEMPHY_mv_csr(mp, addr);
   *value = (BYTE)mp->storage[addr];

   return 0;
}

/*
 *  MEMPHY_read read MEMPHY device
 *  @mp: memphy struct
 *  @addr: address
 *  @value: obtained value
 */
int MEMPHY_read(struct memphy_struct *mp, int addr, BYTE *value)
{
   if (mp == NULL){
      return -1;
   }
   if (mp->rdmflg){
      *value = mp->storage[addr];
      //printf("read addr: %d push value: %d\n",addr,*value);
   }
   else /* Sequential access device */
      return MEMPHY_seq_read(mp, addr, value);

   return 0;
}

/*
 *  MEMPHY_seq_write - write MEMPHY device
 *  @mp: memphy struct
 *  @addr: address
 *  @data: written data
 */
int MEMPHY_seq_write(struct memphy_struct *mp, int addr, BYTE value)
{

   if (mp == NULL)
      return -1;

   if (!mp->rdmflg)
      return -1; /* Not compatible mode for sequential read */

   MEMPHY_mv_csr(mp, addr);
   mp->storage[addr] = value;
  // printf("dump!\n");
   return 0;
}

/*
 *  MEMPHY_write-write MEMPHY device
 *  @mp: memphy struct
 *  @addr: address
 *  @data: written data
 */
int MEMPHY_write(struct memphy_struct *mp, int addr, BYTE data)
{
   if (mp == NULL)
   return -1;
   if (mp->rdmflg){
      mp->storage[addr] = data;
     // printf("Write %d to addr %d\n", (int)data, addr);
   }
   else {/* Sequential access device */
      return MEMPHY_seq_write(mp, addr, data);
   }
   return 0;
}

/*
 *  MEMPHY_format-format MEMPHY device
 *  @mp: memphy struct
 */
int MEMPHY_format(struct memphy_struct *mp, int pagesz)
{
   /* This setting come with fixed constant PAGESZ */
   //printf("\t MEMPHY_format\n");
   int numfp = mp->maxsz / pagesz;
   //printf("\t\t numfp: %i\n", numfp);
   struct framephy_struct *newfst;
   int iter = numfp;

   if (numfp <= 0)
      return -1;

   /* Init head of free framephy list */

   /* We have list with first element, fill in the rest num-1 element member*/
   for (iter = numfp-1; iter >= 0; iter--)
   {
      newfst = malloc(sizeof(struct framephy_struct));
      newfst->fpn = iter;
      newfst->fp_next = mp->free_fp_list;
      mp->free_fp_list = newfst;
   }

   return 0;
}

int MEMPHY_get_freefp(struct memphy_struct *mp, int *retfpn)
{
   //printf("freefp\n");
   if (mp == NULL){
      printf("NULL\n");
      return -1;
   }
   if(mp->free_fp_list == NULL){
      printf("NULL\n");
      return -1;
   }
   struct framephy_struct *fp = mp->free_fp_list;
   if (fp == NULL){
      printf("Np fp\n");
      return -1;
   }
   //printf("\t\t\t\tnumpage: %d\n", fp->fpn);
   *retfpn = fp->fpn;

   mp->free_fp_list = fp->fp_next;
   fp->fp_next = NULL;  
   fp->fp_next = mp->used_fp_list;  
   mp->used_fp_list = fp;
   //printf("numpage1: %d\n", mp->free_fp_list->fpn);
   /* MEMPHY is iteratively used up until its exhausted
    * No garbage collector acting then it not been released
    */
   //free(fp);
   //printf("fp->fpn:%d\n", fp->fpn);
   return 0;
}

int MEMPHY_dump(struct memphy_struct *mp)
{
  /*TODO dump memphy contnt mp->storage
   *     for tracing the memory content
   */
if (mp == NULL || mp->storage == NULL) {
   return -1;
}

   pthread_mutex_lock(&dump_lock);
   printf("===== PHYSICAL MEMORY DUMP =====\n");
    BYTE* word_storage = (BYTE*)mp->storage;
    int i;
    for (i = 0; i < mp->maxsz/4; i++){
        if (word_storage[i] != 0 && word_storage[i] != 255){
         printf("BYTE %08x: %d\n", i, (BYTE)word_storage[i]);
        }
	}
   printf("===== PHYSICAL MEMORY END-DUMP =====\n");
   printf("================================================================\n");
   pthread_mutex_unlock(&dump_lock);
   return 0;

}
int MEMPHY_put_freefp(struct memphy_struct *mp, int fpn)
{
   struct framephy_struct *fp = mp->free_fp_list;
   struct framephy_struct *newnode = malloc(sizeof(struct framephy_struct));

   /* Create new node with value fpn */
   newnode->fpn = fpn;
   newnode->fp_next = fp;
   mp->free_fp_list = newnode;

   return 0;
}

/*
 *  Init MEMPHY struct
 */
int init_memphy(struct memphy_struct *mp, int max_size, int randomflg)
{
   //printf("ALLOC: init memphy\n");
   mp->storage = (BYTE *)malloc(max_size * sizeof(BYTE));
   mp->maxsz = max_size;
   memset(mp->storage, 0, max_size * sizeof(BYTE));

   MEMPHY_format(mp, PAGING_PAGESZ);

   mp->rdmflg = (randomflg != 0) ? 1 : 0;

   if (!mp->rdmflg) /* Not Ramdom acess device, then it serial device*/
      mp->cursor = 0;

   return 0;
}

 //#endif
