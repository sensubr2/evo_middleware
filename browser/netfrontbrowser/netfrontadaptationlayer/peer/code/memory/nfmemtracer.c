/*****************************************************************************
*  Copyright(c) 2000  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  NetFront Browser
*  Task/Module Name    :
*  File Name           :  nfmemtracer.c
*  Author              :  kannanm
*
*  Description         :  NetFront Memory trace peer
*
******************************************************************************
*
*  Last Modification (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*
******************************************************************************/

#include "type.h"

#include "apitype.h"
#include "api_cmm.h"

#include "nfengine.h"
#include "netappdef.h"
#include "netfrontdebug.h"

#ifdef ENABLE_NF_MEMTRACER

#ifdef NF_DEBUG
    #define NF_DBG(params)  NF_MEMTRACER_DBG(params)
#else
    #define NF_DBG(params)
#endif /* NF_DEBUG */

static NFMEMTRACER_INFO *f_memtrace_head    = NULL,
                        *f_memtrace_tail    = NULL;

static void ClearList(void);
static USHORT DisplayList(void);
static STATUS AddToList(void *allocated_ptr, slim_int allocated_size,
    UBYTE *file_name, USHORT line_no);
static STATUS RemoveFromList(void *allocated_ptr, UBYTE *file_name,
    USHORT line_no);

void *NFMEMTRACER_Malloc(slim_int in_size, UBYTE* file_name, USHORT line_number)
{
    void *ptr = NULL;

    ptr = APIMalloc(in_size);

    if(NULL != ptr)
    {
    AddToList(ptr, in_size, file_name, line_number);
    }
    else
    {
        NF_ERROR_DBG(("NFMEMTRACER_Malloc: Memory Allocation failed"));
    }

    return(ptr);
}

void NFMEMTRACER_Free(void **ptr, UBYTE *file_name, USHORT line_number)
{
    if((NULL != ptr) && (NULL != *ptr))
    {
        RemoveFromList(*ptr, file_name, line_number);
        APIFree(*ptr);
        *ptr = NULL;
    }
}

void NFMEMTRACER_Init(void)
{
    ClearList();
}

USHORT NFMEMTRACER_DisplayResult(void)
{
    USHORT mem_leak_count = 0;

    mem_leak_count = DisplayList();

    return(mem_leak_count);
}

void NFMEMTRACER_Finalize(void)
{
    ClearList();
}

/********************Internal function definition******************************/
static STATUS AddToList(void *allocated_ptr, slim_int allocated_size,
    UBYTE *file_name, USHORT line_no)
{
    STATUS              status      = ERROR;
    NFMEMTRACER_INFO    *temp_node  = NULL;

    temp_node = (NFMEMTRACER_INFO*) APIMalloc(sizeof(NFMEMTRACER_INFO));

    if(NULL != temp_node)
    {
        temp_node->next = NULL;
        temp_node->alloc_ptr    = allocated_ptr;
        temp_node->size         = allocated_size;
        temp_node->file_name    = file_name;
        temp_node->line_number  = line_no;

        if(NULL == f_memtrace_head)
        {
            f_memtrace_head = temp_node;
            f_memtrace_tail = temp_node;
        }
        else
        {
            f_memtrace_tail->next = temp_node;
            f_memtrace_tail = temp_node;
        }

        status = OK;
    }
    else
    {
        NF_ERROR_DBG(("AddToList: Memory Allocation failed"));
    }

    return(status);
}

static STATUS RemoveFromList(void *allocated_ptr, UBYTE *file_name,
    USHORT line_no)
{
    STATUS              status      = ERROR;
    NFMEMTRACER_INFO    *cur_node   = NULL,
                        *prev_node  = NULL;

    cur_node = f_memtrace_head;

    while(NULL != cur_node)
    {
        if(cur_node->alloc_ptr  == allocated_ptr)
        {
            if(cur_node == f_memtrace_head)
            {
                f_memtrace_head = cur_node->next;
            }
            else if(cur_node == f_memtrace_tail)
            {
                f_memtrace_tail = prev_node;
                f_memtrace_tail->next   = NULL;
            }
            else
            {
                prev_node->next = cur_node->next;
            }

            APIFree(cur_node);
            cur_node = NULL;
            status = OK;
            break;
        }

        prev_node   = cur_node;
        cur_node    = cur_node->next;
    }

    if(status != OK)
    {
        NF_DBG(("!!!!!!!!!!!!!!!!!!!!!!Data not found!!!!!!!!!!!!!!!!!!!!!!!"));
        NF_DBG(("%s\t %d\t\t %p\n", file_name, line_no, allocated_ptr));
    }

    return(status);
}

static void ClearList(void)
{
    NFMEMTRACER_INFO    *cur_node   = NULL,
                        *next_node  = NULL;

    cur_node = f_memtrace_head;

    if(NULL == cur_node)
    {
        NF_DBG(("!!!!!!!!!!!!!!!!!!!!!!!List is empty !!!!!!!!!!!!!!!!!!!!!!!"));
        return;
    }

    while(NULL != cur_node)
    {
        next_node = cur_node->next;
        APIFree(cur_node);
        cur_node = next_node;
    }

    f_memtrace_head = NULL;
    f_memtrace_tail = NULL;
}

static USHORT DisplayList(void)
{
    NFMEMTRACER_INFO    *node   = NULL;
    USHORT              count   = 0;

    node = f_memtrace_head;

    if(NULL == node)
    {
        NF_DBG(("!!!!!!!!!!!!!!!!!!!!!!!!List is empty!!!!!!!!!!!!!!!!!!!!!!!"));
    }
    else
    {
        NF_DBG(("File Name \t Line number \t\t Size\n"));

        while(NULL != node)
        {
            NF_DBG(("%s\t %d\t\t %d\n", node->file_name, node->line_number,
                node->size));

            node = node->next;
            ++count;
        }
    }

    return(count);
}

#endif /* ENABLE_NF_MEMTRACER */

