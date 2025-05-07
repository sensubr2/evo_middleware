/* ***************************************************************************

      Q U I C K S I L V E R   ( c ) 2 0 0 4   N D S   L t d

  Project:			daVinci CDI
  Component:		daVinci Graphics Library for CDI Builds
  CVS Module		middleware/davinciCDI

  $Id: memtracer.c,v 1.3 2010/12/6 11:38:19 Gokul   Exp $

*************************************************************************** */


#include "string.h"
#include "type.h"
#include "apitype.h"

#include "api_cmm.h"
#include "davinciconfig.h"
#include "davinciapi.h"
#include "davinciheap.h"
#include "davinci_memtracer.h"



/* Global variables  start*/
MEMALLOC_INFO *g_ppstHead  = NULL;
MEMALLOC_INFO *g_cpstHead  = NULL;
/* Global variables  end*/

static long heap_users[DAVINCI_HEAP_NUM_USERS];
static long cmm_heap_users[DAVINCI_HEAP_NUM_USERS];
static int alloc_counter;
static int cmm_alloc_counter;
static const char *heap_user_names[DAVINCI_HEAP_NUM_USERS] = {
    "UNKNOWN",
    "WINDOW",
    "CANVAS_DRIVER",
    "CANVAS_BITMAP",
    "CANVAS_LINE_CACHE",
    "CANVAS_CACHE",
    "SCRATCH",
    "UNICODE_BUFFER",
    "FONT_MANAGER",
    "STRUCT_FONT",
    "STRUCT_CANVAS",
    "POLYGON",
    "BLITTER",
    "STRUCT_LAYER",
    "LAYER_DATA",
    "STRUCT_TILED_LAYER",
    "HAL",
    "ANIMAGIK",
    "THIRD_PARTY_FONT_ENGINE",
    "LEGACY_GRAPHICS",
    "SUBTITLE",
    "FINGERPRINT",
    "ASYNC_IMAGE_DECODE_REQUEST",
    "IMAGE_DECODE",
    "PROFILING",
    "PLANE",
    "BITMAP_LOADER_3D",
    "IPC"
};

#define EXTRA_ALLOC (3 * sizeof(long))
#define HEAP_START_MARKER (0xaa55aa00)
#define HEAP_END_MARKER (0xbb66bb66)
#ifdef ENABLE_LP64_SUPPORT
#define WORD_ALIGNMENT 8
#define WORD_ALIGNMENT_MINUS_ONE 7
#else
#define WORD_ALIGNMENT 4
#define WORD_ALIGNMENT_MINUS_ONE 3
#endif /* ENABLE_LP64_SUPPORT */

static MEMALLOC_INFO *CreateNode(void);



USHORT memtracer_DisplayList()
{
    MEMALLOC_INFO *node = NULL;
    USHORT count = 0;
    node = g_ppstHead;
    if( NULL == node )
    {
        DBG((CVR_ERR, MOD_MEM, "!!!!!!!!!!!!!!!!!!!!!!!!!!!!!list is empty!!!!!!!!!!!!!!!!!!!!!!!"));
    }
    else
    {
        DBG((CVR_FRQ, MOD_MEM, "SlNo. \t File Name \t\t Line number  Size\t user\t\t adress\n\n"));
        while( NULL != node )
        {
             DBG((CVR_FRQ, MOD_MEM, "%04u \t %s %d\t %u\t %-18s %p\n\n", ++count, node->fileName, node->lineNumber, node->size, heap_user_names[node->user],node->Address));
             node = node->next;
        }
    }
    return count;
}
USHORT memtracer_DisplayCMMList()
{
    MEMALLOC_INFO *node = NULL;
    USHORT count = 0;
    node = g_cpstHead;
    if( NULL == node )
    {
        DBG((CVR_ERR, MOD_MEM, "!!!!!!!!!!!!!!!!!!!!!!!!!!!!!CMM list is empty!!!!!!!!!!!!!!!!!!!!!!!"));
    }
    else
    {
        DBG((CVR_FRQ, MOD_MEM, "SlNo. \t File Name \t\t Line number  Size\t user\t\t adress\n\n"));
        while( NULL != node )
        {
             DBG((CVR_FRQ, MOD_MEM, "%04u \t %s %d\t %u\t %-18s %p\n\n", ++count, node->fileName, node->lineNumber, node->size, heap_user_names[node->user],node->Address));
             node = node->next;
        }
    }
    return count;
}

static MEMALLOC_INFO *CreateNode(void)
{
    MEMALLOC_INFO *node = NULL;
    node = (MEMALLOC_INFO *)APIMalloc(sizeof(MEMALLOC_INFO));
    if( NULL != node )
    {
       node->next = NULL;
    }
    else
    {
        DBG((CVR_ERR, MOD_MEM, "running short of memory\n"));
    }
    return node;
}

 STATUS memtracer_AddToList(MEMALLOC_INFO **g_gpstHead, int size, long **mem1, char* fileName, int lineNumber, int user)
{
    STATUS status  = ERROR;
    MEMALLOC_INFO *node   = NULL;
    long *mem;
    mem = *mem1;
    if( NULL != g_gpstHead )
    {
        node = CreateNode();
        if(node != NULL)
        {
            node->size          = size;
            node->Address       = mem;
            node->fileName      = fileName;
            node->lineNumber    = lineNumber;
            node->user          = user;
            node->next          = *g_gpstHead;
            *g_gpstHead         = node;
            status = OK;
        }
     }
   return status;
}

STATUS memtracer_RemoveFromList(MEMALLOC_INFO **g_gpstHead, long **mem1, char* fileName, int lineNumber)
{
    STATUS status = ERROR;
    MEMALLOC_INFO *current_node   = NULL;
    MEMALLOC_INFO *prev_node      = NULL;
    long *mem = *mem1;
    current_node = *g_gpstHead ;

    while( NULL != current_node )
    {
        if( current_node->Address == mem  )
        {
            if( current_node == *g_gpstHead )
            {
              *g_gpstHead = current_node->next;
            }
            else
            {
               prev_node->next = current_node->next;
            }
            APIFree(current_node);
            current_node    = NULL;
            status          = OK;
            break;
        }
        prev_node       = current_node;
        current_node    = current_node->next;
     }
    if (status != OK)
    {
        DBG((CVR_ERR, MOD_MEM, "!!!!!!!!!!!!!!!!!!!!!!!!!!Data not found!!!!!!!!!!!!!!!!!!!!!!!"));
        DBG((CVR_ERR, MOD_MEM, "\t %s\t %d\t\t 0x%X\n", fileName, lineNumber, mem));
    }
  return status;
}
void memtracer_DeleteList()
{
    MEMALLOC_INFO *node         = NULL;
    MEMALLOC_INFO *temp_node    = NULL;
    node = g_ppstHead;
    if(NULL == node)
    {
        DBG((CVR_FRQ, MOD_MEM, "!!!!!!!!!!!!!!!!!!!!!!!!!!!!!list is empty!!!!!!!!!!!!!!!!!!!!!!!"));
    }
    else
    {
        while( NULL != node )
        {
            temp_node = node->next;
            APIFree(node);
            node = temp_node;
        }
        g_ppstHead = NULL;
    }
}
void memtracer_stats(UBYTE logSeverity)
{
    int i;
    int total = 0;
    DBG((logSeverity, MOD_MEM, "daVinci heap usage:"));

    for(i = 0; i < DAVINCI_HEAP_NUM_USERS; i++)
    {
        DBG((logSeverity, MOD_MEM, "  %-18s: %d", heap_user_names[i], heap_users[i]));
        total += heap_users[i];
    }
    DBG((logSeverity, MOD_MEM, "  %-18s: %d", "TOTAL HEAP USAGE",total));
}
void memtracercmm_stats(UBYTE logSeverity)
{
    int i;
    int cmm_total = 0;
    DBG((logSeverity, MOD_MEM, "daVinci CMM heap usage:"));

    for(i = 0; i < DAVINCI_HEAP_NUM_USERS; i++)
    {
        DBG((logSeverity, MOD_MEM, "  %-18s: %d", heap_user_names[i], cmm_heap_users[i]));
        cmm_total += cmm_heap_users[i];
    }
    DBG((logSeverity, MOD_MEM, "  %-18s: %d", "TOTAL CMM HEAP USAGE",cmm_total));
}
/* To find the total size of the memory to be allocated - including alignment bytes and
-bytes for debugging */
 long memtracer_getTotalSize(long size)
{
    size += EXTRA_ALLOC;
    size = ((size + WORD_ALIGNMENT_MINUS_ONE) / WORD_ALIGNMENT) * WORD_ALIGNMENT; /* otherwise byte calculation will go wrong */
    return size;
}
void *memtracer_reallocate(void *addr, int newsize, char* fileName, int lineNumber)
{
  long * mem = NULL;
  int user = 0;
  newsize = memtracer_getTotalSize(newsize);
  mem = APIMalloc( newsize);
  if(mem == NULL)
  {
    DBG((CVR_ERR, MOD_MEM, "daVinciHEAP_reallocate failed"));
    memtracer_stats(CVR_ERR);
  }
   else if (addr != NULL)
   {
        long *base =(long *)addr;
        int oldsize = 0;
        base -= 2;
        oldsize = base[1];
        user = base[0] & 0xff;
        if (base != NULL)
        {
            memcpy(mem, base, (oldsize < newsize) ? oldsize : newsize);
        }
        daVinciHEAP_free(base+2);
   }   
   mem[0] = user | HEAP_START_MARKER;
   mem[1] = newsize;
   mem[newsize/WORD_ALIGNMENT - 1] = HEAP_END_MARKER;
   heap_users[user] +=newsize;
   memtracer_AddToList(&g_ppstHead, newsize, &mem, fileName, lineNumber, user);
   mem += 2;
   return mem;
 }

#undef daVinciHEAP_allocate
#undef daVinciHEAP_reallocate
#undef daVinciHEAP_free
#undef daVinciHEAP_allocateMoveableBlock
#undef daVinciHEAP_releaseMoveableBlock
#undef daVinciHEAP_lock

void *memtracer_allocate(int size, int user, char* fileName, int lineNumber)
{
    long *mem = NULL;
    size = memtracer_getTotalSize(size);
    mem = daVinciHEAP_allocate(size,user);
    if (mem == NULL)
    {
        DBG((CVR_ERR, MOD_MEM, "daVinciHEAP_allocate(%d, %d) failed", size, user));
        memtracer_stats(CVR_ERR);
    }
    else
    {
        mem[0] = user | HEAP_START_MARKER;
        mem[1] = size;
        mem[size/WORD_ALIGNMENT - 1] = HEAP_END_MARKER;
        heap_users[user] += size;
        if ((++alloc_counter & 0x7f) == 0x7f)
        {
            memtracer_stats(CVR_FRQ);
            alloc_counter = 0;
        }
        memtracer_AddToList(&g_ppstHead, size, &mem, fileName, lineNumber, user);
        mem += 2;
    }
  return mem;
}
void memtracer_free(void *p, char* fileName, int lineNumber)
{
    long *mem = (long *)p;
    int msize,user;
    if(mem != NULL)
    {
        mem -= 2;
        memtracer_RemoveFromList(&g_ppstHead, &mem, fileName, lineNumber);
        user = mem[0] & 0xff;
        msize = mem[1];
        DAVINCI_ASSERT((mem[0] & 0xffffff00) == HEAP_START_MARKER);
        DAVINCI_ASSERT(user >= 0 && user < DAVINCI_HEAP_NUM_USERS);
        DAVINCI_ASSERT(heap_users[user] > 0);
        mem[0] = user | 0xdead0000;
        if(user >= 0 && user < DAVINCI_HEAP_NUM_USERS)
        {
            heap_users[user] -= msize;
        }
    }
    daVinciHEAP_free(mem);
}

void * memtracer_lock(DAVINCI_MEM_HANDLE h)
{
      long * mem = daVinciHEAP_lock(h);
      mem += 2;
      return mem;
}
DAVINCI_MEM_HANDLE memtracer_allocateMoveableBlock(int size,  int user, char* fileName, int lineNumber)
{
    MEMORY_TAG tag;
    long * tag1;
    long *mem = NULL;
    size = memtracer_getTotalSize(size);
    tag= daVinciHEAP_allocateMoveableBlock(size, user);
    if(tag != INVALID_DAVINCI_MEM_HANDLE)
    {
        cmm_heap_users[user] += size;

        if((++cmm_alloc_counter & 0xf) == 0xf)
        {
            memtracercmm_stats(CVR_FRQ);
            cmm_alloc_counter = 0;
        }
        mem = memtracer_lock(tag);
        tag1 =(long *)tag;
        if (mem != NULL)
        {
            mem -= 2;
            mem[0] = user | HEAP_START_MARKER;
            mem[1] = size;
            mem[size/WORD_ALIGNMENT - 1] = HEAP_END_MARKER;
            memtracer_AddToList(&g_cpstHead, size, &tag1, fileName, lineNumber, user);
            daVinciHEAP_unlock(tag);
        }
    }
    else
    {
        memtracercmm_stats(CVR_ERR);
    }
    return (DAVINCI_MEM_HANDLE) tag;
}


STATUS memtracer_releaseMoveableBlock(DAVINCI_MEM_HANDLE h, char* fileName, int lineNumber)
{
     long * h1;
     STATUS  status = OK;
     long *mem = NULL;
     int msize,user;
     mem  = memtracer_lock(h);
     h1 = (long *)h;
     if(mem != NULL)
    {
         mem -= 2; 
         memtracer_RemoveFromList(&g_cpstHead, &h1, fileName,lineNumber);
         user = mem[0] & 0xff;
         msize = mem[1];
         DAVINCI_ASSERT((mem[0] & 0xffffff00) == HEAP_START_MARKER);
         DAVINCI_ASSERT(user >= 0 && user < DAVINCI_HEAP_NUM_USERS);
         DAVINCI_ASSERT(mem[msize/WORD_ALIGNMENT - 1] == HEAP_END_MARKER);
         DAVINCI_ASSERT(cmm_heap_users[user] > 0);
         mem[0] = user | 0xdead0000;
         if (user >= 0 && user < DAVINCI_HEAP_NUM_USERS)
         {
            cmm_heap_users[user] -= msize;
         }
         daVinciHEAP_unlock(h);
    }
    status = daVinciHEAP_releaseMoveableBlock(h);
    return status;
} 







