/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  Girgit Manager                                      *
*  Task/Module Name    :  Girgit Utility                                      *
*  File Name           :  MemTracer.c                                         *
*  Author              :  Gokulakrishnan R                                    *
*  Originated          :                                                      *
*                                                                             *
*  Description         :                                                      *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*                                                                             *
******************************************************************************/
#include "string.h"
#include "type.h"
#include "apitype.h"

#include "memtracer.h"
#include "applog.h"

#undef APIMalloc
#undef APIFree
#undef APIRealloc

#include "api_cmm.h"

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params)  EPGE_MEMTRACER_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

/*============================GLOBAL VARIBALE START===================================*/

static MEMTRACER_MEMALLOC_INFO *pstHead  = NULL;

/*============================GLOBAL VARIBALE END=====================================*/

static MEMTRACER_MEMALLOC_INFO *MEMTRACER_CreateNode(void);
static STATUS MEMTRACER_AddToList(MEMTRACER_MEMALLOC_INFO **ppstHead, int size,
    void *Address, char *FileName, int LineNumber);
static STATUS MEMTRACER_RemoveFromList(MEMTRACER_MEMALLOC_INFO **ppstHead, void *Address,
    char *FileName, int LineNumber);
static USHORT MEMTRACER_DisplayList(void);
static void MEMTRACER_DeleteList(void);

void ENGAPIMemtracerInit()
{
    EPGE_ENTRY_DBG(("ENGAPIMemtracerInit"));

    MEMTRACER_DeleteList();

    EPGE_EXIT_DBG(("ENGAPIMemtracerInit"));
}    

USHORT ENGAPIMemtracerGetResult()
{
    USHORT number_of_mem_leak = 0;

    EPGE_ENTRY_DBG(("ENGAPIMemtracerGetResult"));
    
    number_of_mem_leak = MEMTRACER_DisplayList();

    EPGE_EXIT_DBG(("ENGAPIMemtracerGetResult"));

    return number_of_mem_leak;
}    

static MEMTRACER_MEMALLOC_INFO *MEMTRACER_CreateNode(void)
{
    MEMTRACER_MEMALLOC_INFO *node = NULL;

    node = (MEMTRACER_MEMALLOC_INFO *)APIMalloc(sizeof(MEMTRACER_MEMALLOC_INFO));
    if (NULL != node)
    {
        node->next = NULL;
    }
    return node;
}

static STATUS MEMTRACER_AddToList(MEMTRACER_MEMALLOC_INFO **ppstHead, int size,
    void *Address, char *FileName, int LineNumber)
{
    STATUS                  status  = ERROR;
    MEMTRACER_MEMALLOC_INFO *node   = NULL;
   
    if (NULL != ppstHead)
    {
        node = MEMTRACER_CreateNode();
        if (node != NULL)
        {
            node->size          = size;
            node->Address       = Address;
            node->FileName      = FileName;
            node->LineNumber    = LineNumber;

            /* adding at the beginning of the list */
            node->next          = *ppstHead;
            *ppstHead           = node;

            status = OK;
        }
    }
    return status;
}

static STATUS MEMTRACER_RemoveFromList(MEMTRACER_MEMALLOC_INFO **ppstHead,
    void *Address, char *FileName, int LineNumber)
{
    STATUS                  status          = ERROR;
    MEMTRACER_MEMALLOC_INFO *current_node   = NULL;
    MEMTRACER_MEMALLOC_INFO *prev_node      = NULL;

    current_node = *ppstHead;

    while (NULL != current_node)
    {
        if (current_node->Address == Address)
        {
            if (current_node == *ppstHead)
            {
                /* reset the list of the head */
                *ppstHead = current_node->next;
            }
            else
            {
                /* re link the list around this node that will be removed */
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
        EPGE_DBG(("!!!!!!!!!!!!!!!!!!!!!!!!!!Data not found!!!!!!!!!!!!!!!!!!!!!!!"));
        EPGE_DBG(("\t %s\t %d\t\t 0x%X\n", FileName, LineNumber, Address));
    }
    return status;
}

static USHORT MEMTRACER_DisplayList(void)
{
    MEMTRACER_MEMALLOC_INFO *node = NULL;
    USHORT                  count = 0;

    node = pstHead;

    if (NULL == node)
    {
        EPGE_DBG(("!!!!!!!!!!!!!!!!!!!!!!!!!!!!!list is empty!!!!!!!!!!!!!!!!!!!!!!!"));
    }
    else
    {
        EPGE_DBG(("SlNo. \t File Name \t Line number \t\t Size\n"));
        while (NULL != node)
        {
            ++count;
            EPGE_DBG(("%04u \t %s\t %d\t\t %u\n", count, node->FileName, node->LineNumber,
                node->size));
            node = node->next;
        }
    }
    return count;
}

static void MEMTRACER_DeleteList(void)
{
    MEMTRACER_MEMALLOC_INFO *node         = NULL;
    MEMTRACER_MEMALLOC_INFO *temp_node    = NULL;

    node = pstHead;

    if (NULL == node)
    {
        EPGE_DBG(("!!!!!!!!!!!!!!!!!!!!!!!!!!!!!list is empty!!!!!!!!!!!!!!!!!!!!!!!"));
        return;
    }

    while( NULL != node )
    {
        temp_node = node->next;
        APIFree(node);
        node = temp_node;
    }
    pstHead = NULL;
}

void *MEMTRACER_Malloc(size_t size, char *filename, int line)
{
    void *addr = NULL;

    addr = APIMalloc(size);

    MEMTRACER_AddToList(&pstHead, size, addr, filename, line);

    return addr;
}

void *MEMTRACER_Realloc(void *old_addr, size_t new_size, char* filename, int line)
{
    void *new_addr = NULL;

    new_addr = APIMalloc(new_size);
    if (new_addr)
    {
        if (old_addr)
        {
            size_t old_size = APIMemsize(old_addr);
            new_size = APIMemsize(new_addr);

            memcpy(new_addr, old_addr, old_size < new_size ? old_size : new_size);
            MEMTRACER_RemoveFromList(&pstHead, old_addr, filename, line);

            APIFree(old_addr);
        }

        MEMTRACER_AddToList(&pstHead, new_size, new_addr, filename, line);
    }
    return new_addr;
}

void MEMTRACER_Free(void *addr, char* filename, int line)
{
    MEMTRACER_RemoveFromList(&pstHead, addr, filename, line);

    APIFree(addr);
}

