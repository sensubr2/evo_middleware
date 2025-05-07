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
*  Project Name        : Core
*  Task/Module Name    : Compacting Memory Manager
*  File Name           : PRelease.c
*  Author              : LokeshB
*  Originated          : 
*
*  Description         : Removes the partition from the existing partition list.
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   lokeshb  $$Date:   Mar 22 2007 18:25:30  $
*
******************************************************************************/


#include "cmm_part.h"

extern PARTITION_TAG start_of_partition_list;	/* declared in cmm_task.c */
extern STATUS DestroyMutualExclusiveSemaphore(OS_EVENT *sem_info); /*Declared in sempool.c*/
/******************************************************************************
 *	Function Name	: CMIPartitionRelease
 *
 *	Description		: Releases the partition table information.
 *					  Currently implemented only in user heap.
 *					  But the statically/globally declared array will still exist.
 *
 *	Arguments		: partition tag.
 *					  
 *	Output			: p_tag will be assigned NULL.
 *					  List of existing partitions will be updated.
 ******************************************************************************/
STATUS CMIPartitionRelease(PARTITION_TAG p_tag)
{
    PARTITION_BLOCK *to_be_deleted;
    PARTITION_BLOCK *search_node;
    PARTITION_BLOCK *free_node;
    UBYTE err;
    STATUS status = NOT_OK;
    
    to_be_deleted = (PARTITION_BLOCK *) p_tag;
    free_node = (PARTITION_BLOCK *) p_tag;
    search_node = start_of_partition_list;

    OSSemPend(to_be_deleted->p_CMM_event, 0, &err); /* pend on partition's semaphore */
    
    if(to_be_deleted == (PARTITION_BLOCK *)start_of_partition_list)
    {
        start_of_partition_list = to_be_deleted->next_partition;    /* update start */
        OSSemPost(to_be_deleted->p_CMM_event);
        to_be_deleted = NULL;   /* delete the partition */
        p_tag = NULL;           /* release the partition */
        status = OK;
    }
    else
    {   
        /* CQ870053: Sushi Bar navigation is not smooth under both categories and Subcategories after performing Wrap around */    
        while(search_node->next_partition != NULL)
        {               
            if(search_node->next_partition == to_be_deleted)
            {
               break;
            }
            search_node = search_node->next_partition;      
        }        
        if(search_node == NULL)
        {
            OSSemPost(to_be_deleted->p_CMM_event);
            status =  ERROR;       /* search failed */
        }
        else    /* search success, now release the partition, update the list */
        {
            search_node->next_partition = to_be_deleted->next_partition;
            OSSemPost(to_be_deleted->p_CMM_event);
            to_be_deleted = NULL;
            p_tag = NULL;           /* release the partition */
            status = OK;
        }
    }
    /*CQ 953924: [Stress]No output seen on TV and STB timer stuck in front panel  on continous entry/exit on iTV*/
    if(status == OK)
    {
        status = DestroyMutualExclusiveSemaphore(free_node->p_CMM_event);
    }
    return (status);          /* return success */
}


