/*****************************************************************************
*  Copyright (c) 2020  : Synamedia, All rights reserved
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in Synamedia Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :
*  Task/Module Name    : Compacting Memory Manager
*  File Name           : APImem.c
*  Author              : Nick Howroyd
*  Originated          :
*
*  Description         :API interface to memory manager
*                      :See Tech Pubs 1134
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.6  $$Author:   vimaladhithank  $$Date:   Jul 18 2007 14:52:50  $
*
******************************************************************************/

/* ANSI includes */
#include <assert.h>
#include <string.h>

/* General includes */
#include "type.h"
#include "ucos.h"

/* API includes */
#include "apitype.h"
#include "apiofs.h"
#include "api_cmm.h"
#include "apixdbg.h"

/* Intermodule includes */
#include "cmi_cmm.h"
#ifdef HTTPC_USED
#include "ip_util.h"
#endif
#include "ofs.h"
#include "ofsevent.h"
#include "coretask.h"
#include "coredbg.h"

/* Intramodule includes */
#include "cmm_int.h"
#include "cmm_part.h"
#include "cmm_stat.h"

#ifdef FEATURE_PERSIST_CRITICAL_ERROR
#include "diag_error_logging.h"
#endif

/****Function prototypes****/
void PrintModuleMemoryUsage(void);
#define MIN(a,b) ((a) < (b))? (a) : (b)
/*******************************************************************************
 *
 *  Function Name : APIMemoryRequest
 *  Description   : API Interface to memory request functionality
 *
 *  Parameters    : *p_tag (pointer to unint tag)
 *                    request_discard
 *                    request_size
 *  Changes       : linked list, discard_size, total_free_memory, *p_top_log
 *  Returns       : STATUS result and *p_tag (initialised tag describing requested block)
 *
 ******************************************************************************/
#ifdef MEMORY_LEAK_ANALYSIS
STATUS APIMemoryRequest_Debug(MEMORY_TAG *p_tag, UBYTE discard, size_t size, char* file_name, ULONG line_no)
#else
STATUS APIMemoryRequest(MEMORY_TAG *p_tag, UBYTE discard, size_t size)
#endif
{
    STATUS result=NOT_OK;
    OFS_PL_PURGE_CACHE payload;
    ULONG ret_ev;
    STATUS post_status=NOT_OK;
    OFS_PL_SYNC_RETURN returned_payload;
    CMM_STATS cmm_stats;
#ifdef FEATURE_PERSIST_CRITICAL_ERROR
	UBYTE err[CRITICAL_ERROR_MSG_SIZE] = {0};
#endif

    if(NULL !=p_tag)
    {
           /*Request */
#ifdef MEMORY_LEAK_ANALYSIS
        result = CMIMemoryRequest_Debug(p_tag, discard, size, file_name, line_no);
#else
        result = CMIMemoryRequest(p_tag, discard, size);
#endif
        if(result != OK)
        {
        /*Malloc may fail sometimes because of the old OFS objects residing
        in CMM Memory. So clear them and try again */
            payload.size_to_free = size;
               post_status = OSQEasyPostSync(&payload, sizeof(OFS_PL_PURGE_CACHE),\
                   OFS_EV_QUEUE, 0xFF, OFS_TASK, OFS_EV_PURGE_CACHE,\
                   &ret_ev, &returned_payload, sizeof(returned_payload));
               if(post_status == OK)
               {
                   if(returned_payload.status == OK)
                   {
#ifdef MEMORY_LEAK_ANALYSIS
                    result = CMIMemoryRequest_Debug(p_tag, discard, size, file_name, line_no);
#else
                       result = CMIMemoryRequest(p_tag, discard, size);
#endif
                   }
               }
        }
        MEM_USAGE_PARAMS_DBG("ThreadId{Krnl[%lu]ucos[%u]} p_tag:0x%X, *p_tag:0x%X, discard:%u, size:0x%X, result:%u",
            pthread_self(), OSGetTaskID(), p_tag, *p_tag, discard, size, result);
    }

    if(result != OK)
    {
        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"APIMemoryRequest","Failed size %ld priority %d", size, discard));

        CMIMemoryGetStats(&cmm_stats);

        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"APIMemoryRequest","CMM Mem Statistics Total Free Memory", cmm_stats.total_free_memory));

        PrintModuleMemoryUsage();

#ifdef FEATURE_PERSIST_CRITICAL_ERROR
		sprintf(err, "APIMemoryRequest Failed. Requested=%d, Priority=%d, Free Memory=%ld",
			size, discard, cmm_stats.total_free_memory);

		STORE_CRITICAL_ERROR(err, TRUE);
#endif /*FEATURE_PERSIST_CRITICAL_ERROR*/
    }

    return result;
}

/*******************************************************************************
 *
 *  Function Name : PrintModuleMemoryUsage
 *  Description   : Function to print module memory usage.
 *
 *  Parameters    : void
 *  Changes       : NA
 *  Returns       : void
 *
 ******************************************************************************/
void PrintModuleMemoryUsage(void)
{
    ULONG memory_used;

    memory_used = GetModuleMemoryUsage(APP_AND_ENG_MODULE);
    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PrintModuleMemoryUsage","CMM ITV_MODULE Used Memory %ld", memory_used));

    memory_used = GetModuleMemoryUsage(EIT_MODULE);
    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PrintModuleMemoryUsage","CMM EIT_MODULE Used Memory %ld", memory_used));

    memory_used = GetModuleMemoryUsage(OFS_DSMCC_MODULE);
    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PrintModuleMemoryUsage","CMM CORE_MODULE Used Memory %ld", memory_used));
}

/*******************************************************************************
 *
 *  Function Name : APIMemorySetDiscard
 *  Description   : API Interface to discard change functionality
 *
 *  Parameters    : tag ( describing block), discard (new discard level)
 *  Changes       : tag's log
 *  Returns       : STATUS result
 *
 ******************************************************************************/
STATUS APIMemorySetDiscard(MEMORY_TAG tag, UBYTE discard)
{
    STATUS status = CMIMemorySetDiscard(tag, discard);
    MEM_USAGE_PARAMS_DBG("ThreadId{Krnl[%lu]ucos[%u]} tag:0x%X, discard:%u, status:%u", pthread_self(), OSGetTaskID(), tag, discard, status);
    return status;
}

/*******************************************************************************
 *
 *  Function Name : APIGetDiscard
 *  Description   : API interface to get discard level functionality
 *
 *  Parameters    : tag ( describing block)
 *                    *discard ( pointer to var)
 *  Changes       : None
 *  Returns       : STATUS result and *discard (present discard level of block)
 *
 ******************************************************************************/
STATUS APIMemoryGetDiscard(MEMORY_TAG tag, UBYTE *discard)
{
    return (CMIMemoryGetDiscard(tag, discard));
}

/*******************************************************************************
 *
 *  Function Name : APIMemoryRelease
 *  Description   : API interaface to release functionality
 *
 *  Parameters    : tag (describing block)
 *  Changes       : linked list, total_free_memory, discard_size
 *  Returns       : STATUS result
 *
 ******************************************************************************/
STATUS APIMemoryRelease(MEMORY_TAG *tag)
{
    MEM_USAGE_PARAMS_DBG("ThreadId{Krnl[%lu]ucos[%u]} tag:0x%X, *tag:0x%X", pthread_self(), OSGetTaskID(), tag, *tag);
    return (CMIMemoryRelease(tag));
}

/*******************************************************************************
 *
 *  Function Name : APIMemoryLock
 *  Description   : API Interface to lock functionality
 *
 *  Parameters    : tag (describing allocated block)
 *                    point (pointer to pointer)
 *  Changes       : tag's log and discard_size
 *  Returns       : *point (pointer to present location of block)
 *
 ******************************************************************************/
STATUS APIMemoryLock(MEMORY_TAG tag, void **ptr)
{
    MEM_USAGE_PARAMS_DBG("ThreadId{Krnl[%lu]ucos[%u]} tag:0x%X, ptr:0x%X, *ptr:0x%X", pthread_self(), OSGetTaskID(), tag, ptr, *ptr);
    return (CMIMemoryLock(tag, ptr));
}


/*******************************************************************************
 *
 *  Function Name : APIMemoryUnlock
 *  Description   : API Interafce to unlock functionality.
 *
 *  Parameters    : tag ( describing block )
 *  Changes       : tag's log, discard_size
 *  Returns       : STATUS result
 *
 ******************************************************************************/
STATUS APIMemoryUnlock(MEMORY_TAG tag)
{
    MEM_USAGE_PARAMS_DBG("ThreadId{Krnl[%lu]ucos[%u]} tag:0x%X", pthread_self(), OSGetTaskID(), tag );
    return (CMIMemoryUnlock(tag));
}


/*******************************************************************************
 *
 *  Function Name : APIMemoryBecomeOwner
 *  Description   : API Interface to owner change functionality.
 *
 *  Parameters    : tag; describing block
 *  Changes       : tag's log
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS APIMemoryBecomeOwner(MEMORY_TAG tag)
{
    MEM_USAGE_PARAMS_DBG("ThreadId{Krnl[%lu]ucos[%u]} tag:0x%X", pthread_self(), OSGetTaskID(), tag);
    return (CMIMemoryBecomeOwner(tag));
}

/*******************************************************************************
 *
 *  Function Name : APIMemoryGetStats
 *  Description   : Gets stats
 *
 *  Parameters    : cmm_stats; pointer to destination structure of stats
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS APIMemoryGetStats(CMM_STATS *cmm_stats)
{
    return (CMIMemoryGetStats(cmm_stats));
}

/*******************************************************************************
 *
 *  Function Name : APIGetTotalModuleMemory
 *  Description   : Gets stats
 *
 *  Parameters    : cmm_stats; pointer to destination structure of stats
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/

STATUS APIGetTotalModuleMemory(MEMORY_MODULE module, ULONG *size)
{
    STATUS status  = NOT_OK;
     if(NULL != size)
     {
#ifdef ENABLE_MEMORY_RESTRICTIONS
        if(module <  APP_AND_ENG_MODULE || module >  UNKNOWN_MODULE)
        {
           module = FindModuleFromTaskId(OSGetTaskID());
        }
        switch(module)
            {
                case APP_AND_ENG_MODULE:        /*Fall through intentional*/
                case OFS_DSMCC_MODULE:
                     *size = OFS_MAX_CACHE_SIZE * 1024;
                     status = OK;
                     break;

                 case EIT_MODULE:
                    *size = EIT_MAX_CMM_MEM_BYTES;
                    status = OK;
                    break;

                 case UNKNOWN_MODULE:
                    *size = (HEAP_SIZE * 1024) - (EIT_MAX_CMM_MEM_BYTES + OFS_MAX_CACHE_SIZE * 1024);
                    status = OK;
                    break;

                default:
                    break;
            }
#else
    *size = (HEAP_SIZE * 1024);
       status = OK;
#endif /*ENABLE_MEMORY_RESTRICTIONS*/
     }
     return status;
}

/*******************************************************************************
 *
 *  Function Name : APIModuleMemoryGetStats
 *  Description      : Gets Module memory statistics which includes total, used and free size of the
 *                Module memory.
 *  Parameters     :  IN -> MEMORY_MODULE module
 *                OUT ->MODULE_MEM_STATS *module_mem_stats
 *  Changes         : none
 *  Returns           : STATUS - OK/NOT_OK
 *
 ******************************************************************************/

STATUS APIModuleMemoryGetStats(MEMORY_MODULE module, MODULE_MEM_STATS *module_mem_stats)
{
        STATUS status  = NOT_OK;
#ifndef ENABLE_MEMORY_RESTRICTIONS
    CMM_STATS cmm_stats;
#endif

         if(NULL != module_mem_stats)
         {
#ifdef ENABLE_MEMORY_RESTRICTIONS
            if(module <  APP_AND_ENG_MODULE || module >  UNKNOWN_MODULE)
            {
                   module = FindModuleFromTaskId(OSGetTaskID());
            }
            switch(module)
            {
                    case APP_AND_ENG_MODULE:        /*Fall through intentional*/
                    case OFS_DSMCC_MODULE:
                         module_mem_stats->total_module_memory = OFS_MAX_CACHE_SIZE * 1024;
                         status = OK;
                         break;

                     case EIT_MODULE:
                           module_mem_stats->total_module_memory = EIT_MAX_CMM_MEM_BYTES;
                        status = OK;
                        break;

                     case UNKNOWN_MODULE:
                        module_mem_stats->total_module_memory = (HEAP_SIZE * 1024) - (EIT_MAX_CMM_MEM_BYTES + OFS_MAX_CACHE_SIZE * 1024);
                        status = OK;
                        break;

                    default:
                        break;
            }
            if (status == OK)
            {
                module_mem_stats->used_module_memory = GetModuleMemoryUsage(module);
                module_mem_stats->free_module_memory = GetModuleFreeMemory(module);
            }
#else
        CMIMemoryGetStats(&cmm_stats);

        module_mem_stats->total_module_memory = (HEAP_SIZE * 1024);
        module_mem_stats->free_module_memory = cmm_stats.total_free_memory;
        module_mem_stats->used_module_memory = (module_mem_stats->total_module_memory) - (module_mem_stats->free_module_memory);

        status = OK;
#endif /*ENABLE_MEMORY_RESTRICTIONS*/
         }
     return status;
}

/*******************************************************************************
 *
 *  Function Name   : APIPartitionRequest
 *  Description     : Initializes the partition table info.
 *                    All the global information that is pertaining to memory
 *                    blocks will exist in this partition control block.
 *
 *  Parameters      : p_tag - partition tag, output
 *                    size  - size of the partition
 *                    base_addr - base address of the partition array
 *
 *  Changes         :none
 *  Returns         : OK STATUS result and *p_tag (initialised tag describing requested block)
 *
 ******************************************************************************/
STATUS APIPartitionRequest(PARTITION_TAG *p_tag, size_t  size, void *base_addr)
{
    STATUS status  = NOT_OK;

    status = CMIPartitionRequest(p_tag, size, base_addr);
    MEM_USAGE_PARAMS_DBG("ThreadId{Krnl[%lu]ucos[%u]} size:0x%X, base_addr:0x%X, p_tag:0x%X, *p_tag:0x%X, status:%u",
        pthread_self(), OSGetTaskID(), size, base_addr, p_tag, *p_tag, status);

    return status;
}
/*******************************************************************************
 *
 *  Function Name   : APIPartitionRequestWithBaseAlignment
 *  Description     : Initializes the partition table info.
 *                    All the global information that is pertaining to memory
 *                    blocks will exist in this partition control block.
 *
 *  Parameters      : p_tag - partition tag, output
 *                    size  - size of the partition
 *                    base_addr - base address of the partition array
 *                    baseAlignment - The required base alignment for memory
 *                                    block in bytes, i.e, first link address
 *                                    are expected to be in multiples of "baseAlignment".
 *  Changes         :none
 *  Returns         : OK STATUS result and *p_tag (initialised tag describing requested block)
 *
 ******************************************************************************/
/* How to use      :   declare PARTITION_TAG p_tag = NULL; // single pointer
 *                      then call using
 *                      APIPartitionRequestWithBaseAlignment(&p_tag, size, base_addr, baseAlignment);
 *                      if the partition is no more required then release it with following API
 *                      APIPartitionRelease(PARTITION_TAG p_tag)
 ******************************************************************************/
STATUS APIPartitionRequestWithBaseAlignment(PARTITION_TAG *p_tag, size_t  size, void *base_addr, size_t baseAlignment)
{
    STATUS status  = NOT_OK;
    status = CMIPartitionRequestWithBaseAlignment(p_tag, size, base_addr, baseAlignment);
    MEM_USAGE_PARAMS_DBG("ThreadId{Krnl[%lu]ucos[%u]} size:0x%X, base_addr:0x%X, p_tag:0x%X, *p_tag:0x%X, baseAlignment %u status:%u",
        pthread_self(), OSGetTaskID(), size, base_addr, p_tag, *p_tag, baseAlignment, status);

    return status;
}

/*******************************************************************************
 *
 *  Function Name   : APIPartitionOverrideMemmove
 *  Description     : Overrides memmove function used for 
 *                    Compaction with client move function
 *
 *  Parameters      : p_tag - partition tag
 *                    override_memmove  - client move function
 *  Returns         : OK / NOT_OK 
 *
 ******************************************************************************/
 /* CAUTION         : Application should call this API immediately after 
 *                    partition creation 
 ******************************************************************************/
STATUS  APIPartitionOverrideMemmove(PARTITION_TAG p_tag, OVERRIDE_MEMMOVE override_memmove)
{
    STATUS status  = OK;

    if(p_tag == NULL)
    {
        status = NOT_OK;
    }
    else
    {
        MEM_USAGE_PARAMS_DBG("ThreadId{Krnl[%lu]ucos[%u]} p_tag:0x%X, override_memmove:0x%X", pthread_self(), OSGetTaskID(), p_tag , override_memmove);
        CMIPartitionOverrideMemmove(p_tag, override_memmove);
    }

    return status;
}

/* CQ870053:Sushi Bar navigation is not smooth under both categories and Subcategories after performing Wrap around */
/*******************************************************************************
 *
 *  Function Name   : APIPartitionBackgroundCompactionControl
 *  Description        : To disable or enable the partition from compaction                               
 *  Parameters        : partition_tag - partition tag
 *                   	   compaction_control_info  - Background compaction control parameters to enable, 
 *				   enable with threshold or disable the partition from compaction
 *  Changes            : none
 *  Returns              : OK / NOT_OK 
 *
 ******************************************************************************/
STATUS APIPartitionBackgroundCompactionControl (PARTITION_TAG partition_tag, COMPACTION_CONTROL_INFO compaction_control_info)
{
    STATUS status  = OK;
    PARTITION_BLOCK *p_head;

    if(partition_tag == NULL)
    {
        status = NOT_OK;
    }
    else
    {
        MEM_USAGE_PARAMS_DBG("ThreadId{Krnl[%lu]ucos[%u]} partition_tag:0x%X, compaction_control_type:0x%X",
            pthread_self(), OSGetTaskID(), partition_tag, compaction_control_info.compaction_control_type );
        p_head = (PARTITION_BLOCK *)partition_tag;       
        switch(compaction_control_info.compaction_control_type)
        {
            case COMPACTION_CONTROL_TYPE_ENABLE:
                p_head->threshold = MAX_COMPACTION_THRESHOLD;
                break;
                
            case COMPACTION_CONTROL_TYPE_DISABLE:
                p_head->threshold = MIN_COMPACTION_THRESHOLD;
                break;
                
            case COMPACTION_CONTROL_TYPE_ENABLE_WITH_THRESHOLD:
                if(((compaction_control_info.compaction_control_type == COMPACTION_CONTROL_TYPE_ENABLE_WITH_THRESHOLD)&&
                    (compaction_control_info.compaction_control_params.comp_ctrl_threshold == NULL))||
                    (compaction_control_info.compaction_control_params.comp_ctrl_threshold->threshold > MAX_ALLOWED_COMPACTION_THRESHOLD))
                {                
                    status = NOT_OK;
                }
                else
                {
                    p_head->threshold = compaction_control_info.compaction_control_params.comp_ctrl_threshold->threshold;
                }
                break;
                
            default:
                status = NOT_OK;
                break;
        }
    }
    return status;
}


/*******************************************************************************
 *
 *  Function Name : APIPartitionRelease
 *  Description   : Releases the partition table information.
 *
 *  Parameters    : partition tag.
 *  Changes       : none
 *  Returns       : OK on success
 *                  NOT_OK otherwise.
 *
 ******************************************************************************/
STATUS APIPartitionRelease(PARTITION_TAG p_tag)
{
    STATUS status  = NOT_OK;
    MEM_USAGE_PARAMS_DBG("ThreadId{Krnl[%lu]ucos[%u]} p_tag:0x%X", pthread_self(), OSGetTaskID(), p_tag);

    status = CMIPartitionRelease(p_tag);
    return status;
}

/*******************************************************************************
 *
 *  Function Name : APIMemoryRequestInPartition
 *  Description   : Requests memory block within a partition.
 *
 *  Arguments     : p_tag (partition tag)
 *                  m_tag (memory tag)
 *                  discard,
 *                  size
 *  Changes       : none
 *  Returns       : OK on success
 *                  NOT_OK otherwise
 *
 ******************************************************************************/
STATUS APIMemoryRequestInPartition(PARTITION_TAG p_tag,  MEMORY_TAG *m_tag, UBYTE   discard,  size_t  size)
{
    STATUS status  = NOT_OK;

    status = CMIMemoryRequestInPartition(p_tag, m_tag, discard, size);
    MEM_USAGE_PARAMS_DBG("ThreadId{Krnl[%lu]ucos[%u]} p_tag:0x%X, m_tag:0x%X, *m_tag:0x%X, discard:%u, size:0x%X, status:%u",
        pthread_self(), OSGetTaskID(), p_tag, m_tag, *m_tag, discard, size, status);

    return status;
}

/*******************************************************************************
 *
 *  Function Name : APIMemoryReleaseInPartition
 *  Description   :Frees the memory block and places the corresponding log

 *  Parameters    : in_p_tag (partition tag)
 *                  m_tag ( describing memory block)
 *  Changes       : none
 *  Returns       : OK on success
 *                  NOT_OK otherwise
 *
 ******************************************************************************/
STATUS APIMemoryReleaseInPartition(PARTITION_TAG p_tag,  MEMORY_TAG m_tag)
{
    STATUS status  = NOT_OK;
    MEM_USAGE_PARAMS_DBG("ThreadId{Krnl[%lu]ucos[%u]} p_tag:0x%X, m_tag:0x%X", pthread_self(), OSGetTaskID(), p_tag, m_tag);

    status = CMIMemoryReleaseInPartition(p_tag, m_tag);
    return status;
}

/*******************************************************************************
 *
 *  Function Name : APIGetUnfragSizeInPartition
 *  Description   : Gets the unfragmented size of the partition
 *
 *  Parameters    : p_tag (partition tag)
 *  Changes       : none
 *  Returns       : returns the unfragmented size of the partition on success.
 *
 ******************************************************************************/
ULONG APIGetUnfragSizeInPartition(PARTITION_TAG p_tag)
{
    ULONG unfragSizeOfPartition = 0;

    unfragSizeOfPartition = (ULONG)GetUnfragSizeInPartition(p_tag);
    MEM_USAGE_PARAMS_DBG("ThreadId{Krnl[%lu]ucos[%u]} p_tag:0x%X, unfragSizeOfPartition:0x%X", pthread_self(), OSGetTaskID(), p_tag, unfragSizeOfPartition);

    return unfragSizeOfPartition;
}

/*******************************************************************************
 *
 *  Function Name   : APIDiscardInPartition
 *  Description     : Discards appropriate block
 *  Parameters      : p_tag (partition tag)
 *                    request_size
 *                    request_discard
 *  Changes         : none
 *  Returns         : BOOLEAN result
 *
 ******************************************************************************/
BOOLEAN APIDiscardInPartition(PARTITION_TAG *p_tag,  size_t request_size, UBYTE request_discard)
{
    MEM_USAGE_PARAMS_DBG("ThreadId{Krnl[%lu]ucos[%u]} p_tag:0x%X, *p_tag:0x%X, request_size:0x%X, request_discard:%u",
        pthread_self(), OSGetTaskID(), p_tag, *p_tag, request_size, request_discard);
    return DiscardInPartition(p_tag, request_size, request_discard);
}

/*******************************************************************************
 *
 *  Function Name   : APIMemoryLockInPartition
 *  Description     : Locks block, preventing its discard and movement.
 *
 *  Parameters      : p_tag (partition tag)
 *                    tag (describing allocated block)
 *                    point (pointer to pointer),pointer to beginning of the block
 *  Changes         : none
 *  Returns         : OK on success
 *                    NOT_OK otherwise
 ******************************************************************************/
STATUS APIMemoryLockInPartition(PARTITION_TAG p_tag, MEMORY_TAG tag_in, void **point)
{
    STATUS status  = NOT_OK;

    status = CMIMemoryLockInPartition(p_tag, tag_in, point);
    return status;
}

/*******************************************************************************
 *
 *  Function Name   : APIMemoryUnlockInPartition
 *  Description     : Allows effective compaction and efficient requests by
 *                    permitting block movement and discarding.
 *  Parameters      : p_tag (partition tag)
 *                    tag ( describing block )
 *
 *  Changes         : none
 *  Returns         : OK on success
 *                    NOT_OK otherwise
 ******************************************************************************/
STATUS APIMemoryUnlockInPartition( PARTITION_TAG p_tag, MEMORY_TAG tag_in)
{
    STATUS status  = NOT_OK;

    status = CMIMemoryUnlockInPartition(p_tag, tag_in);
    return status;
}

/*******************************************************************************
 *
 *  Function Name   : APIMemoryGetStatsInPartition
 *  Description     : Gets status.
 *
 *  Parameters      : p_tag (partition tag)
 *                    cmm_stats; Pointer to destination structure of stats
 *  Changes         : none
 *  Returns         : OK on success
 *                    NOT_OK otherwise
 ******************************************************************************/
STATUS APIMemoryGetStatsInPartition(PARTITION_TAG p_tag, CMM_STATS *cmm_stats)
{
    STATUS status  = NOT_OK;

    status = CMIMemoryGetStatsInPartition(p_tag, cmm_stats);
    MEM_USAGE_PARAMS_DBG("ThreadId{Krnl[%lu]ucos[%u]} p_tag:0x%X, unfrag_memory:0x%X, total_free_memory:0x%X, status:%u",
        pthread_self(), OSGetTaskID(), p_tag, cmm_stats->unfrag_memory, cmm_stats->total_free_memory, status);
    return status;
}



/*******************************************************************************
 *
 *  Function Name   : APIPseudoMallocInPartition
 *  Description     : Allocates memory of specified size.
 *
 *  Parameters      : p_tag (partition tag)
 *                    size, number of bytes requested.
 *  Changes         : none
 *  Returns         : Tag as void pointer.
 *
 ******************************************************************************/
void *APIPseudoMallocInPartition(PARTITION_TAG p_tag, size_t size)
{
    BLOCK_LOG *m_tag;
    STATUS stat = NOT_OK;
    UBYTE *ptr = NULL;

    do
    {
        /*Include extra memory to accomodate embedded tag*/
        size += TAG_SIZE;

        stat = CMIMemoryRequestInPartition(p_tag, (void**)&m_tag, 0, size);

        if (stat != OK)
        {
            break;
        }

        stat = CMIMemoryLockInPartition(p_tag, m_tag, (void**)&ptr);
        if (stat != OK)
        {
            CMIMemoryReleaseInPartition(p_tag, (void**)m_tag);
            ptr = NULL;
            break;
        }
        /*NOTE:ptr will point to bottom of block (or just above footer if in debug)*/
        /*Store tag in the extra requested memory just above footer*/

        *((BLOCK_LOG**)ptr) = m_tag;
        ptr += TAG_SIZE;

    }while(FALSE);
    MEM_USAGE_PARAMS_DBG("ThreadId{Krnl[%lu]ucos[%u]} p_tag:0x%X, size:0x%X, ptr:0x%X", pthread_self(), OSGetTaskID(), p_tag, size, ptr );

    return (ptr);
}

/*******************************************************************************
 *
 *  Function Name   : APIPseudoReallocInPartition
 *  Description     : reallocates the memory to the specified size.
 *
 *  Parameters      : p_tag (partition tag)
 *                    oldptr, pointer to the memory.
 *
 *  Changes         : none
 *  Returns         : Tag as void pointer.
 ******************************************************************************/
void *APIPseudoReallocInPartition(PARTITION_TAG p_tag, void *oldptr, size_t size)
{
    BLOCK_LOG *tag_old;
    UBYTE *newptr = NULL;
    size_t copy_size;

    do
    {

        newptr = APIPseudoMallocInPartition (p_tag, size);

        if (NULL == newptr)
        {
            break;
        }

        if (NULL == oldptr)
        {
            break;
        }

        /*Extract embedded tag from old block*/
        tag_old = *( (BLOCK_LOG**)((UBYTE*)oldptr - TAG_SIZE) );

        /********************************Debug trap***********************************/
#ifdef _DEBUG

        /*Check tag_old pointer is pointer stored in log*/
        CMMAssert(((UBYTE*)(tag_old->ptr) == ((UBYTE*)oldptr - (TAG_SIZE + FOOTER_SIZE))),TAGER,5,1);

#endif /*(_DEBUG)*/
            /****************************************************************************/
        copy_size = MIN(size,(tag_old->size - TAG_SIZE));

#ifdef _DEBUG
        /*
        * We should subtract header & footer size only when realloc
        * called for increase in size than previously allocated size.
        * when realloc is being called for decrease in size the copy_size
        * will be equal to newly requested size which is excluding header
        * footer size.
        */
        if(size > (tag_old->size - TAG_SIZE))
        {
            copy_size -= (HEADER_SIZE + FOOTER_SIZE);
        }
#endif

        memcpy( newptr, oldptr, copy_size);

        APIPseudoFreeInPartition(p_tag, oldptr);

    } while(FALSE);
    MEM_USAGE_PARAMS_DBG("ThreadId{Krnl[%lu]ucos[%u]} p_tag:0x%X, size:0x%X, oldptr:0x%X, newptr:0x%X", pthread_self(), OSGetTaskID(), p_tag, size, oldptr, newptr );

    return (newptr);
}


/*******************************************************************************
 *
 *  Function Name   : APIPseudoFreeInPartition
 *  Description     : Frees the given memory.
 *
 *  Parameters      : p_tag (partition tag)
 *                    base_address fo the memory.
 *  Changes         : none
 *  Returns         : void
 *
 ******************************************************************************/
void APIPseudoFreeInPartition(PARTITION_TAG p_tag, void *base_address)
{
    BLOCK_LOG *tag;
    MEM_USAGE_PARAMS_DBG("ThreadId{Krnl[%lu]ucos[%u]} p_tag:0x%X, base_address:0x%X", pthread_self(), OSGetTaskID(), p_tag, base_address );

    /*Extract tag from block*/
    tag = *( (BLOCK_LOG**)((UBYTE*)base_address - TAG_SIZE) );

/**********************************************Debug trap**********************/
#ifdef _DEBUG

    /*Check passed pointer is pointer stored in tag's log*/
     CMMAssert(((UBYTE*)(tag->ptr) == ((UBYTE*)base_address - (TAG_SIZE + FOOTER_SIZE))),TAGER,5,2);

#endif /*(_DEBUG)*/
/******************************************************************************/

    /*Release old block*/
    CMIMemoryReleaseInPartition(p_tag, (MEMORY_TAG*)&tag);

}


/*******************************************************************************
 *
 *  Function Name   : APIGetLargestFreeMemoryInPartition
 *  Description        : Gives the largest free memory block size in a partition
 *
 *  Parameters       : [in] p_tag -partition tag
 *                   	  [out] free_memory_info -pointer to the memory info
 *  Changes           : none
 *  Returns            : OK/ILLEGAL_PARAMETER/NOT_OK
 *
 ******************************************************************************/
STATUS APIGetLargestFreeMemoryInPartition (PARTITION_TAG p_tag, MEMORY_INFO *free_memory_info)
{
    STATUS ret_status = NOT_OK;
    
    if((p_tag == NULL) || (free_memory_info == NULL))
    {
        ret_status = ILLEGAL_PARAMETER;
    }
    else
    {
        ret_status = CMIGetLargestFreeMemoryInPartition(p_tag, free_memory_info);       
        MEM_USAGE_PARAMS_DBG("ThreadId{Krnl[%lu]ucos[%u]} p_tag:0x%X, largest_free_block:0x%X", pthread_self(), OSGetTaskID(), p_tag, free_memory_info->largest_free_block);
    }
    return ret_status;
}

/*******************************************************************************
 *
 *  Function Name   : APIGetLargestFreeMemory
 *  Description        : Gives the largest free CMI memory block size
 *
 *  Parameters       : [out] free_memory_info -pointer to the memory info
 *                    
 *  Changes           : none
 *  Returns            : OK/ILLEGAL_PARAMETER/NOT_OK
 *
 ******************************************************************************/
STATUS APIGetLargestFreeMemory (MEMORY_INFO *free_memory_info)
{
    STATUS ret_status = NOT_OK;
    
    if(free_memory_info == NULL)
    {
        ret_status = ILLEGAL_PARAMETER;        
    }
    else
    {
        ret_status = CMIGetLargestFreeMemory(free_memory_info);     
        MEM_USAGE_PARAMS_DBG("ThreadId{Krnl[%lu]ucos[%u]} largest_free_block:0x%X", pthread_self(), OSGetTaskID(), free_memory_info->largest_free_block);
    }
    return ret_status;
}

