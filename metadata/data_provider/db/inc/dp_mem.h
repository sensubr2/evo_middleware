/*****************************************************************************
*  Copyright (c) 2012  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : METADATA SERVICE
*  Task/Module Name    : Memory interfaces prototypes
*  File Name           : dp_mem.h
*  Author              : Sirajbabu S
*  Originated          :
*
*  Description         : DP Memory interfaces prototypes.
*
******************************************************************************/

#ifndef _DP_MEM_H_
#define _DP_MEM_H_

/* to trace all memory leak and memory corruption */
/* #define DP_MEM_TRACE */

#define DP_FREE(p)                     \
    DP_Free(p); (p) = NULL

#define DP_SAFE_FREE(p)                \
    if (p != NULL) { DP_FREE(p); }

SYSTEM_STATUS  DP_MemInit(void);
SYSTEM_STATUS DP_MemTerm(void);

#ifndef DP_MEM_TRACE
void *DP_Malloc(uint32_t size);
void DP_Free(void *ptr);
#else
#define DP_Malloc(size) \
        DP_Malloc_Track(size,__FILE__,__LINE__)

void *DP_Malloc_Track(uint32_t size, uint8_t*  filename, uint32_t  line_no);

#define DP_Free(ptr) \
        DP_Free_Track(ptr,__FILE__,__LINE__)

void *DP_Free_Track(void *ptr, uint8_t*  filename, uint32_t  line_no);

/* Memory Header */
typedef struct mem_header
{
    struct mem_header *next_m_head;
    size_t size;
} MEM_HEADER;

typedef struct _MEM_CHECK_NODE_
{
    struct _MEM_CHECK_NODE_ *next;
    unsigned long int   size;
    unsigned long int   line_no;
    unsigned long int   allocated_time;
    unsigned long int   allocated_task_id;
    void *              allocated_buffer;
    unsigned char*      allocated_file;
} MEM_CHECK_NODE;

void DP_ListAllLeakedMemory( );

#endif /* DP_MEM_TRACE */
void DP_Memory_PrintStats(MEMORY_STATISTICS *memory_statistics);

#endif /* _DP_MEM_H_ */

