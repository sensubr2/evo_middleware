/*****************************************************************************
*  Copyright (c) 2001  : NDS
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  XTV Core
*  Task/Module Name    :  DB Manager: Section Memory
*  File Name           :  smem.h
*  Author              :  C Baudouin
*  Originated          :  23/01/96
*
*  Description         :  Memory pool definition and prototypes to initialise
*                         allocate and free.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.4  $$Author:   CERQUEIA  $$Date:   Feb 14 2002 11:18:30  $
*
******************************************************************************/

/* memory Header */

typedef struct mem_header
{
    struct mem_header *next_m_head;
    ULONG             size;
} MEM_HEADER;

/* CQ 899281 */
typedef enum MEMORY_POOL_PROTECTION_METHOD
{
    MEMORY_POOL_PROTECTION_METHOD_USE_CRITICAL_SECTION = 0U,
    MEMORY_POOL_PROTECTION_METHOD_USE_MUTUAL_EXCLUSION = 1U
} MEMORY_POOL_PROTECTION_METHOD;

typedef struct memory_pool
{
    MEM_HEADER                      *pool_bottom;
    MEM_HEADER                      *pool_top;
    volatile MEM_HEADER             *pool_key;
    volatile BOOLEAN                quiescent; /* CQ 1107768 */
    MEMORY_POOL_PROTECTION_METHOD   mem_pool_protection;
    OS_EVENT                        *freelist_protection_sem; /* CQ959963 */
} MEMORY_POOL;

void MemoryInitialise(MEMORY_POOL *new_pool, void **pool_base, ULONG pool_size, MEMORY_POOL_PROTECTION_METHOD mem_pool_protection);
MEM_HEADER *MemoryAllocate(MEMORY_POOL *pool_data, unsigned size);
void MemoryFreeOnFailure(MEMORY_POOL *pool, TAG buffer_tag);
/* The next function is a debugging aid only. */
ULONG MemoryLeft(MEM_HEADER *pool_key);

