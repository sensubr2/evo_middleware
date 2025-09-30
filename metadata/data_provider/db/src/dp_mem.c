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
*  Task/Module Name    : Memory Interfaces Implementation
*  File Name           : dp_mem.c
*  Author              : Sirajbabu S
*  Originated          :
*
*  Description         : Implementation of Memory interfaces.
*
******************************************************************************/
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72*/

#include <stdint.h>
#include <string.h>
#include <stdlib.h>

/* cmcf includes */
#include "diag_log.h"
#include "memman.h"
#include "memman_api.h"
#include "system_common.h"
#include "systemutil_common.h"
#include "systemutil_ctx.h"

/* VWS Includes */
#include "vws_mem.h"

/* Internal Includes */
#include "dp_mem.h"
#include "dp_log.h"
#include "dp_api.h"
/*lint +e19 +e612* +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72*/

#define DP_MEMPOOL_NAME   "DP_POOL"

#ifdef DP_MEM_POOL_SIZE
#define DP_MEMPOOL_SIZE   (DP_MEM_POOL_SIZE * 1024U)
#else
/* pool size is considered based on
 *    1. planner/vod listing
 *    2. Background work of Service DB
 *    3. Background work of Event DB
 *    4. and Misc ( like application, pvr pool during event expire ...)
 */
#define DP_MEMPOOL_SIZE   (1.5 * 1024 * 1024U)
#endif /* DP_MEM_POOL_SIZE */

static MEMMAN_API_MemoryPoolHandle *f_dp_mempool_handle = NULL;

#ifdef DP_MEM_TRACE
MEM_CHECK_NODE *f_mem_tracer_head = NULL;
/** DP Memory Logs routing to file */
static const char f_dp_mem_log_filename[] = "dp_mem_log.txt";
static FILE *f = NULL;
#endif /* DP_MEM_TRACE */

#define DP_MEM_SIZE_32  (32)
#define DP_MEM_SIZE_64  (64)
#define DP_MEM_SIZE_128 (128)

/* Function Definitions */
/******************************************************************************
*
*  Function Name : DP_MemInit
*
******************************************************************************/
/*!
*  \brief         This function will initialise memory pool for DP.
*
*  \param[in]     None
*  \param[out]    None
*
*  \return        DP_API_STATUS_OK - successful
*                 DP_API_STATUS_NOT_OK - failure
*
******************************************************************************/
SYSTEM_STATUS DP_MemInit(void)
{
    SYSTEM_STATUS int_status = DP_API_STATUS_NOT_OK;
    SYSTEM_STATUS sys_status = MEMMAN_API_STATUS_FAILURE;

    DP_DECLARE_FUNCTION(("DP_MemInit"));
    DP_LOG_FN_ENTRY();

    sys_status = MEMMAN_API_Init();

    if (MEMMAN_API_STATUS_OK == sys_status)
    {
        sys_status = MEMMAN_API_MemoryPoolCreateP(&f_dp_mempool_handle,
                                                  (char *)DP_MEMPOOL_NAME,
                                                  0U,
                                                  NULL,
                                                  DP_MEMPOOL_SIZE,
                                                  MEMMAN_API_MEMORY_POOL_NO_CHUNK,
                                                  0U);

        if ((sys_status != MEMMAN_API_STATUS_OK) && (sys_status != MEMMAN_API_STATUS_POOL_EXISTS))
        {
            DP_LOG_ERROR(("Failed to create DP mem pool sys_status 0x%X", sys_status));
        }
        else
        {
            DP_LOG_INFO1(("Mem pool initialized f_dp_mempool_handle = %d", f_dp_mempool_handle));
            int_status = DP_API_STATUS_OK;
        }
    }

#ifdef DP_MEM_TRACE
    f = fopen(f_dp_mem_log_filename,"a");
#endif
    DP_LOG_FN_EXIT(int_status);
    return(int_status);
}

/******************************************************************************
*
*  Function Name : DP_MemTerm
*
******************************************************************************/
/*!
*  \brief         This function will terminate memory pool for DP.
*
*  \param[in]     None
*  \param[out]    None
*
*  \return        DP_API_STATUS_OK - successful
*                 DP_API_STATUS_NOT_OK - failure
*
******************************************************************************/
SYSTEM_STATUS DP_MemTerm(void)
{
    SYSTEM_STATUS int_status = DP_API_STATUS_NOT_OK;
    SYSTEM_STATUS sys_status = SYSTEMUTIL_STATUS_FAILED;

    DP_DECLARE_FUNCTION(("DP_MemTerm"));
    DP_LOG_FN_ENTRY();

    sys_status = MEMMAN_API_MemoryPoolDestroyP(f_dp_mempool_handle);
    if (MEMMAN_API_STATUS_OK != sys_status)
    {
        DP_LOG_ERROR(("MEMMAN_API_MemoryPoolDestroyP failed sys_status 0x%X", sys_status));
    }
    else
    {
        int_status = DP_API_STATUS_OK;
    }

    if (DP_API_STATUS_OK == int_status)
    {
        f_dp_mempool_handle = NULL;

        sys_status = MEMMAN_API_Term();

        if (MEMMAN_API_STATUS_OK != sys_status)
        {
            DP_LOG_ERROR(("MEMMAN_API_Term failed sys_status 0x%X", sys_status));
        }
        else
        {
            int_status = DP_API_STATUS_OK;
        }
    }

#ifdef DP_MEM_TRACE
    if (f)
    {
        fclose(f);
    }
#endif

    DP_LOG_FN_EXIT(int_status);
    return(int_status);
}

#ifndef DP_MEM_TRACE
/******************************************************************************
*
*  Function Name : DP_Malloc
*
******************************************************************************/
/*!
*  \brief         This function will allocate memory from DP memory pool.
*
*  \param[in]     size -- how mach memory needs to be allocated
*  \param[out]    void*-- valid if memory allocation is success full
*
*  \return        valid if memory allocation  is success
*                 NULL pointer incase of  - failure
*
******************************************************************************/
void *DP_Malloc(uint32_t size)
{
    uint32_t *ptr = NULL;

    DP_DECLARE_FUNCTION(("DP_Malloc"));
    DP_LOG_FN_ENTRY();

    /* Round the allocation size into nearest big size to avoid fragmenation !!!! */
    if(size <= DP_MEM_SIZE_32)
    {
        size = DP_MEM_SIZE_32;
    }
    else if(size <= DP_MEM_SIZE_64)
    {
        size = DP_MEM_SIZE_64;
    }
    else if(size <= DP_MEM_SIZE_128)
    {
        size = DP_MEM_SIZE_128;
    }

    ptr = MEMMAN_API_AllocStaticP(f_dp_mempool_handle, size);

    if (!ptr)
    {
        printf("\n Failed to allocate memory \n ");
    }
    else
    {
        memset(ptr, 0x0U, size);
    }

    DP_LOG_FN_EXIT(("ptr = %p", ptr));
    return (void *)ptr;
}

/******************************************************************************
*
*  Function Name : DP_Free
*
******************************************************************************/
/*!
*  \brief         This function will deallocate memory from DP memory pool.
*
*  \param[in]     ptr --> valid pointer which is already allocated via DP_Malloc( )
*  \param[out]    None
*
*  \return        DP_API_STATUS_OK - successful
*                 DP_API_STATUS_NOT_OK - failure
*
******************************************************************************/
void DP_Free(void *ptr)
{
    SYSTEM_STATUS sys_status;

    DP_DECLARE_FUNCTION(("DP_Free"));
    DP_LOG_FN_ENTRY();

    DP_LOG_INFO1(("ptr = %p", ptr));

    sys_status = MEMMAN_API_FreeStaticP(f_dp_mempool_handle, ptr);

    if (MEMMAN_API_STATUS_OK != sys_status)
    {
        DP_LOG_ERROR(("Failed to free memory sys_status 0x%X", sys_status));
    }

    DP_LOG_FN_EXIT(SYSTEM_STATUS_GET_STATUS(sys_status));
}
#else
/* need to map this api with some key in keyhandling.c to listdown all the leaked memory */
void DP_ListAllLeakedMemory( )
{
    MEM_CHECK_NODE *temp_node = f_mem_tracer_head;
    UBYTE           err;
    MEMORY_STATISTICS memory_statistics = {0};

    printf("\n *********************** START ************************** \n");

    while(temp_node != NULL)
    {
        printf("\n size:%u line:%u file:%s task:%u address:0x%X Not freed since:%u Seconds\n",
            temp_node->size,
            temp_node->line_no,
            temp_node->allocated_file,
            temp_node->allocated_task_id,
            temp_node->allocated_buffer,
            ((DP_API_GetMilliSeconds( ) - temp_node->allocated_time )/ 1000));

        temp_node = temp_node->next;
    }

    printf("\n ************************* END ************************ \n");
    DP_Memory_PrintStats(&memory_statistics);
}

/******************************************************************************
*
*  Function Name : DP_Free
*
******************************************************************************/
/*!
*  \brief         This function will deallocate memory from DP memory pool.
*
*  \param[in]     None
*  \param[out]    None
*
*  \return        DP_API_STATUS_OK - successful
*                 DP_API_STATUS_NOT_OK - failure
*
******************************************************************************/
void* DP_Free_Track(void *ptr, uint8_t*  filename, uint32_t  line_no)
{
    SYSTEM_STATUS sys_status;
    MEMORY_STATISTICS memory_statistics = {0};
#if 0
    MEM_CHECK_NODE *temp_node = f_mem_tracer_head;
    MEM_CHECK_NODE *prev_node = NULL;
#endif

    DP_DECLARE_FUNCTION(("DP_Free"));
    DP_LOG_FN_ENTRY();

    DP_LOG_INFO1(("MEMORY_PROFILE: DP_Free() Called from File[%d]:%s\n",
        line_no, filename));

/* Enable the below code snippet to check for memory leak using linked list.
   By default this macro is disabled, since observed crash issue at
   boot-up time while accessing the below list due to synchronization issue.
*/
#if 0
    while(temp_node != NULL)
    {
        if(temp_node->allocated_buffer == ptr)
        {
            if(temp_node == f_mem_tracer_head)
            {
                f_mem_tracer_head = f_mem_tracer_head->next;
            }
            else
            {
                prev_node->next = temp_node->next;
            }
            free(temp_node->allocated_file);
            free(temp_node);
            break;
        }
        prev_node = temp_node;
        temp_node = temp_node->next;
    }

    if( (temp_node == NULL) && (ptr!=NULL))
    {
        printf("\n !!!!!!!!!! Illegal Free called .....!!!! file:%s Line:%u \n", filename, line_no);
    }
#endif

    sys_status = MEMMAN_API_FreeStaticP(f_dp_mempool_handle, ptr);

    if (f)
    {
        if (MEMMAN_API_STATUS_OK != sys_status)
        {
            fprintf(f, "MEMORY_PROFILE: DP_Free[FAIL] Called from File[%s] Line:[%u]=> Free Addr:%p\n",
                        filename, line_no, ptr);
        }
        else
        {
            fprintf(f, "MEMORY_PROFILE: DP_Free[SUCCESS] Called from File[%s] Line:[%u]=> Free Addr:%p\n",
                        filename, line_no, ptr);
        }

        DP_Memory_PrintStats(&memory_statistics);

        fprintf(f, "MEMORY_PROFILE: DP Memory stats: Free:%u, Total:%u, Head:%u, Allocated:%u\n",
            memory_statistics.free_size, memory_statistics.total_size,
            memory_statistics.header_size, memory_statistics.allocated_size);
    }

    DP_LOG_FN_EXIT(SYSTEM_STATUS_GET_STATUS(sys_status));
}

/******************************************************************************
*
*  Function Name : DP_Malloc_Track
*
******************************************************************************/
/*!
*  \brief         This function will allocate memory from DP memory pool.
*
*  \param[in]     None
*  \param[out]    None
*
*  \return        DP_API_STATUS_OK - successful
*                 DP_API_STATUS_NOT_OK - failure
*
******************************************************************************/
void *DP_Malloc_Track(uint32_t size, uint8_t*  filename, uint32_t  line_no)
{
    uint32_t *ptr = NULL;
    MEMORY_STATISTICS memory_statistics = {0};
#if 0
    MEM_CHECK_NODE *temp_node = NULL;
#endif

    DP_DECLARE_FUNCTION(("DP_Malloc_Track"));
    DP_LOG_FN_ENTRY();

    ptr = MEMMAN_API_AllocStaticP(f_dp_mempool_handle, size);

    DP_LOG_INFO1(("MEMORY_PROFILE: DP_Malloc() Called from File[%d]:%s\n Malloc Size:%d",
        line_no, filename, size));

#if 0
    if (!ptr)
    {
        DP_LOG_ERROR(("Failed to allocate memory"));
        DP_ListAllLeakedMemory( );
    }
    else
    {
        memset(ptr, 0x0U, size);

        temp_node = malloc(sizeof(MEM_CHECK_NODE));
        if (NULL == temp_node)
        {
            DP_ListAllLeakedMemory();
        }
        temp_node->allocated_time = DP_API_GetMilliSeconds( );

        temp_node->size = size;
        temp_node->line_no= line_no;
        temp_node->allocated_file = malloc(strlen(filename) +1 );
        if(temp_node->allocated_file != NULL)
        {
            memset(temp_node->allocated_file,0x00, (strlen(filename)  +1 ));
            strcpy(temp_node->allocated_file,filename);
        }
        temp_node->allocated_buffer = ptr;
        temp_node->allocated_task_id = OSGetTaskID( );
        temp_node->next = f_mem_tracer_head;
        f_mem_tracer_head = temp_node;
    }
#endif

    if (f)
    {
        if (!ptr)
        {
            fprintf(f, "MEMORY_PROFILE: DP_Malloc[FAIL] Called from File[%s] Line:[%u]=> Malloc Size:%d\n",
            filename, line_no, size);
        }
        else
        {
            fprintf(f, "MEMORY_PROFILE: DP_Malloc[SUCCESS] Called from File[%s] Line:[%u]=> Malloc Size:%d Allocated Addr:%p\n",
            filename, line_no, size, ptr);
            memset(ptr, 0x0U, size);
        }

        DP_Memory_PrintStats(&memory_statistics);

        fprintf(f, "MEMORY_PROFILE: DP Memory stats: Free:%u, Total:%u, Head:%u, Allocated:%u\n",
            memory_statistics.free_size, memory_statistics.total_size,
            memory_statistics.header_size, memory_statistics.allocated_size);
    }


    DP_LOG_FN_EXIT(("ptr = %p", ptr));
    return (void *)ptr;
}
#endif /* DP_MEM_TRACE */
void DP_Memory_PrintStats(MEMORY_STATISTICS *memory_statistics)
{
    uint32_t mem_value1 = 0;
    uint32_t mem_value2 = 0;
    uint32_t mem_value3 = 0;
    uint32_t mem_value4 = 0;
    FILE *f=NULL;

    DP_LOG_FN_ENTRY();

    mem_value1 = MEMMAN_API_GetMemorySizeP(f_dp_mempool_handle, MEMMAN_API_MemInfoPoolFreeSize);
    mem_value2 = MEMMAN_API_GetMemorySizeP(f_dp_mempool_handle, MEMMAN_API_MemInfoPoolTotalSize);
    mem_value3 = MEMMAN_API_GetMemorySizeP(f_dp_mempool_handle, MEMMAN_API_MemInfoBlockHeaderSize);
    mem_value4 = MEMMAN_API_GetMemorySizeP(f_dp_mempool_handle, MEMMAN_API_MemInfoMaxAllocatedSize);

    DP_LOG_INFO1(("MEMORY_PROFILE: DP Memory stats: Free:%u, Total:%u, Head:%u, Allocated:%u",
        mem_value1, mem_value2, mem_value3, mem_value4));

    if (NULL != memory_statistics)
    {
        memory_statistics->free_size        = mem_value1;
        memory_statistics->total_size       = mem_value2;
        memory_statistics->header_size      = mem_value3;
        memory_statistics->allocated_size   = mem_value4;
    }

    DP_LOG_FN_EXIT(DP_API_STATUS_OK);
}