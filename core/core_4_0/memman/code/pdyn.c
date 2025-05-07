/*****************************************************************************
*  Copyright (c) 1998  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :
*  Task/Module Name    : Compacting Memory Manager
*  File Name           : pdyn.c
*  Author              : Nick Howroyd
*  Originated          :
*
*  Description         :Use for direct replacements of Malloc, Realloc and Free.
*                      :See Tech Pubs 1134
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.6  $$Author:   vimaladhithank  $$Date:   Apr 20 2007 13:46:22  $
*
******************************************************************************/
/* WARNING :This temporary functionality has a high overhead of block_log_size + tag_size bytes
 and prevents effective compaction!
 Therefore it should only be used if the replacement of exisiting dynamic memory calls would prove too difficult.*/

/* ANSI includes */
#include <string.h>
#include <assert.h>

/* General includes */
#include "type.h"

/* API includes */
#include "apitype.h"
#include "api_cmm.h"
#include "apiofs.h"

/* Intermodule includes */
#include "cmm_int.h"

/* Intramodule includes */
#include "cmi_cmm.h"
#include "coretask.h"
#ifdef HTTPC_USED
#include "ip_util.h"
#endif
#include "ofs.h"
#include "ofsevent.h"

/*******************************************************************************
 *
 *  Function Name : APIPseudoMalloc
 *  Description   : 'malloc' replacement. See abvoe warning
 *
 *  Parameters    : size
 *  Changes       : linked list, total_free_memory, discard_array, p_top_log
 *  Returns       : ptr to block start
 *
 ******************************************************************************/
#ifdef MEMORY_LEAK_ANALYSIS
void *APIPseudoMalloc_Debug (size_t size, char* file_name, ULONG line_no)
{
    return(PseudoMalloc_Debug(size, file_name, line_no));
}

#else

void *APIPseudoMalloc(size_t size)
{
    return(PseudoMalloc(size));
}
#endif



/*******************************************************************************
 *
 *  Function Name : APIPseudoRealloc
 *  Description   : 'realloc' replacement. See above warning
 *
 *  Parameters    : *oldptr
 *                    size (new request size)
 *  Changes       : linked list, total_free_memory, discard_array, p_top_log
 *  Returns       : ptr to new position
 *
 ******************************************************************************/
void *APIPseudoRealloc(void *oldptr, size_t size)
{
    return (PseudoRealloc(oldptr, size));
}


/*******************************************************************************
 *
 *  Function Name : APIPseudoFree
 *  Description   : 'free' replacement. See wabove warning
 *
 *  Parameters    : *ptr
 *  Changes       : linked list, total_free_memory, discard_array, p_top_log
 *  Returns       : None
 *
 ******************************************************************************/
void APIPseudoFree(void *ptr)
{
    PseudoFree(ptr);
}

/*******************************************************************************
 *
 *  Function Name : PseudoMalloc
 *  Description   : 'malloc' replacement. See abvoe warning
 *
 *  Parameters    : size
 *  Changes       : linked list, total_free_memory, discard_array, p_top_log
 *  Returns       : ptr to block start
 *
 ******************************************************************************/
#ifdef MEMORY_LEAK_ANALYSIS
void *PseudoMalloc_Debug(size_t size,char* file_name,ULONG line_no)
#else
void *PseudoMalloc(size_t size)
#endif
{
    BLOCK_LOG *tag;
    STATUS result = NOT_OK;
    UBYTE *ptr = NULL;
    OFS_PL_PURGE_CACHE payload;
    ULONG ret_ev;
    STATUS post_status =NOT_OK;
    OFS_PL_SYNC_RETURN returned_payload;
    /*Include extra memory to accomodate embedded tag*/
    size += TAG_SIZE;

    /*Request */
    #ifdef MEMORY_LEAK_ANALYSIS
    result = CMIMemoryRequest_Debug((void**)&tag, 0, size, file_name, line_no);
    #else
    result = CMIMemoryRequest((void**)&tag, 0, size);
    #endif
    if(result != OK)
    {
        /*Malloc may fail sometimes because of the old OFS objects residing
        in CMM Memory.  So clear them and try again */
        payload.size_to_free = size;
        post_status = OSQEasyPostSync(&payload, sizeof(OFS_PL_PURGE_CACHE), \
             OFS_EV_QUEUE, 0xFF, OFS_TASK, OFS_EV_PURGE_CACHE, \
             &ret_ev, &returned_payload, sizeof(returned_payload));
        if(post_status == OK)
        {
            if(returned_payload.status == OK)
            {
                #ifdef MEMORY_LEAK_ANALYSIS
                result = CMIMemoryRequest_Debug((void**)&tag, 0, size, file_name, line_no);
                #else
                result = CMIMemoryRequest((void**)&tag, 0, size);
                #endif
            }
            else
            {
                result = NOT_OK;
            }
        }
        else
        {
             result = NOT_OK;
        }
    }

    /*Lock*/
    if(result == OK)
    {
        result = CMIMemoryLock(tag, (void**)&ptr);
        if(result != OK)
        {
             CMIMemoryRelease((void**)&tag);
        }
    }
    /*NOTE:ptr will point to bottom of block (or just above footer if in debug)*/
    if(result == OK)
    {
        /*Store tag in the extra requested memory just above footer*/
        *((BLOCK_LOG**)ptr) = tag;

        /*Return pointer to byte above stored tag*/
        ptr += TAG_SIZE;
    }
    else
    {
       #ifdef MEMORY_LEAK_ANALYSIS
          CoreDebug("PseudoMalloc failed");
          CMIMemoryTagLogs(0);
       #endif
         return NULL;
    }

    return (ptr);
}
/*******************************************************************************
 *
 *  Function Name : PseudoFree
 *  Description   : 'free' replacement. See wabove warning
 *
 *  Parameters    : *ptr
 *  Changes       : linked list, total_free_memory, discard_array, p_top_log
 *  Returns       : None
 *
 ******************************************************************************/
void PseudoFree(void *ptr)
{
    BLOCK_LOG *tag;

    /*Extract tag from block*/
    tag = *( (BLOCK_LOG**)((UBYTE*)ptr - TAG_SIZE) );

/**********************************************Debug trap**********************/
#ifdef _DEBUG

    /*Check passed pointer is pointer stored in tag's log*/
     CMMAssert(((UBYTE*)(tag->ptr) == ((UBYTE*)ptr - (TAG_SIZE + FOOTER_SIZE))),TAGER,5,2);

#endif /*(_DEBUG)*/
/******************************************************************************/

    /*Release old block*/
    CMIMemoryRelease((MEMORY_TAG*)&tag);
}
/*******************************************************************************
 *
 *  Function Name : PseudoRealloc
 *  Description   : 'realloc' replacement. See above warning
 *
 *  Parameters    : *oldptr
 *                    size (new request size)
 *  Changes       : linked list, total_free_memory, discard_array, p_top_log
 *  Returns       : ptr to new position
 *
 ******************************************************************************/
void *PseudoRealloc(void *oldptr, size_t size)
{
    BLOCK_LOG *tag_old;
    BLOCK_LOG *tag_new;
    STATUS result;
    UBYTE *newptr;
    size_t copy_size = 0;

    /*If oldptr not NULL*/
    if(oldptr != NULL)
    {
        /*Extract embedded tag from old block*/
        tag_old = *( (BLOCK_LOG**)((UBYTE*)oldptr - TAG_SIZE) );

        /********************************Debug trap***********************************/
#ifdef _DEBUG

        /*Check tag_old pointer is pointer stored in log*/
        CMMAssert(((UBYTE*)(tag_old->ptr) == ((UBYTE*)oldptr - (TAG_SIZE + FOOTER_SIZE))),TAGER,5,1);

#endif /*(_DEBUG)*/
        /****************************************************************************/

        /*Include extra memory to accomodate embedded tag*/
        size += TAG_SIZE;

        /*Request*/
        result = CMIMemoryRequest((void**)&tag_new, 0, size);

        if(result != OK)
        {
            CMIMemoryRelease((MEMORY_TAG*)&tag_old);
            return (NULL);
        }
        /*lock*/
        result = CMIMemoryLock(tag_new, (void**)&newptr);
        if(result != OK)
        {
            CMIMemoryRelease((MEMORY_TAG*)&tag_old);
            return (NULL);
        }

        /*Store tag in the extra requested memory just above footer*/
        *((BLOCK_LOG**)newptr) = tag_new;
        newptr += TAG_SIZE;

        /* ULive02397536:Copy of data from old pointer to new pointer in PseudoRealloc is not proper. */
        copy_size = (tag_new->size) < (tag_old->size)?(tag_new->size):(tag_old->size);

        /*Copy from old to new*/
#ifdef _DEBUG

        /*Account for FOOTER_SIZE and HEADER_SIZE when debug*/
        memcpy( newptr, oldptr, (copy_size - TAG_SIZE - HEADER_SIZE - FOOTER_SIZE) );

#else

        /*Ignore FOOTER_SIZE and HEADER_SIZE when not debug*/
        memcpy( newptr, oldptr, (copy_size - TAG_SIZE) );

#endif

        /*Release old*/
        result = CMIMemoryRelease((MEMORY_TAG*)&tag_old);
    }
    else/*behave as malloc*/
    {
        /*Include extra memory to accomodate embedded tag*/
        size += TAG_SIZE;

        /*Request */
        result = CMIMemoryRequest((void**)&tag_new, 0, size);
        if(result != OK)
        {
            return (NULL);
        }
        /*Lock*/
        result = CMIMemoryLock(tag_new, (void**)&newptr);
        if(result != OK)
        {
            return (NULL);
        }

        /*NOTE:ptr will point to bottom of block (or just above footer if in debug)*/

        /*Store tag in the extra requested memory just above footer*/
        *((BLOCK_LOG**)newptr) = tag_new;

        /*Return pointer to byte above stored tag*/
        newptr += TAG_SIZE;
    }
    /*Return new ptr*/
    return (newptr);
}

/*******************************************************************************
 *
 *  Function Name : CORE_PseudoMallocInPartition
 *  Description   : 'malloc in partition' replacement. See abvoe warning
 *
 *  Parameters    : pasize
 *  Changes       : linked list, total_free_memory, discard_array, p_top_log
 *  Returns       : ptr to block start
 *
 ******************************************************************************/
void *CORE_PseudoMallocInPartition(PARTITION_TAG partition_tag, size_t size)
{
   BLOCK_LOG *tag;
   STATUS result = NOT_OK;
   UBYTE *ptr;

   /*Include extra memory to accomodate embedded tag*/
   size += TAG_SIZE;

   /*Request */
   result = CMIMemoryRequestInPartition( partition_tag, (void**)&tag, NO_DISCARD, size );

   /*Lock*/
   if(result == OK)
   {
      result = CMIMemoryLockInPartition( partition_tag, tag, (void**)&ptr );

      if(result != OK)
      {
           CMIMemoryReleaseInPartition( partition_tag, (void**)&tag );
      }
   }
   /*NOTE:ptr will point to bottom of block (or just above footer if in debug)*/
   if(result == OK)
   {
        /*Store tag in the extra requested memory just above footer*/
        *((BLOCK_LOG**)ptr) = tag;

        /*Return pointer to byte above stored tag*/
        ptr += TAG_SIZE;
   }
   else
   {
        return NULL;
   }

   return (ptr);
}

/*******************************************************************************
 *
 *  Function Name : CORE_PseudoFreeInPartition
 *  Description   : 'free' replacement. See wabove warning
 *
 *  Parameters    : *ptr
 *  Changes       : linked list, total_free_memory, discard_array, p_top_log
 *  Returns       : None
 *
 ******************************************************************************/

void CORE_PseudoFreeInPartition(PARTITION_TAG partition_tag, void *ptr)
{
   BLOCK_LOG *tag;

   /*Extract tag from block*/
   tag = *( (BLOCK_LOG**)((UBYTE*)ptr - TAG_SIZE) );

   /*Release old block*/
   CMIMemoryReleaseInPartition( partition_tag, (MEMORY_TAG*)&tag );
}

