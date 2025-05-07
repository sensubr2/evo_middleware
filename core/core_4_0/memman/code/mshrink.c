/*****************************************************************************
*  Copyright (c) 1996  : NDS - News Digital Systems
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
*  File Name           : MShrink.c
*  Author              : LokeshB
*  Originated          :
*
*  Description         : Internal CMM header file.
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   lokeshb  $$Date:   Mar 22 2007 18:25:30  $
*
******************************************************************************/

#include <assert.h>
#include <string.h>
#include "type.h"
#include "apitype.h"
#include "ucos.h"

#include "cmm_int.h"
#include "cmi_cmm.h"
#include "cmm_part.h"

/*Function Prototypes*/
static STATUS CMIMemoryShrinkInPartition(PARTITION_TAG *in_p_tag, MEMORY_TAG *tag_in, USHORT shrink_amount);


/* This has been added to be called ONLY as part of the EIT dynamic storage system */

/*******************************************************************************
 *
 *  Function Name : CMIMemoryShrinkInPartition
 *  Description   : Core, memory shrink function
 *  Parameters    : in_p_tag (describing partition tag)
 *					tag_in
 *                  shrink amount - size to reduce the block size by
 *  Returns       : STATUS result - OK if new size >= 0 else ERROR
 *    
 ******************************************************************************/
static STATUS CMIMemoryShrinkInPartition(PARTITION_TAG *in_p_tag, MEMORY_TAG *tag_in, USHORT shrink_amount)
{
	PARTITION_BLOCK *p_head;
    UBYTE error;
    BLOCK_LOG *tag;
    STATUS status;
    LONG new_size;
    size_t old_size;
    
    #ifdef _DEBUG
    UBYTE* ptr_struct;
    #endif

    /*cast void* to BLOCK_LOG* */
    tag = (BLOCK_LOG*)(*tag_in);
	p_head = (PARTITION_BLOCK *)in_p_tag;
    
    /*Pend CMM semophore*/
    OSSemPend(p_head->p_CMM_event, 0, &error);

    old_size = tag->size;
    new_size = ((ULONG)tag->size) - shrink_amount; 

#ifdef _DEBUG /* has to stay - used all over the CMM! */
    if (new_size >= (HEADER_SIZE + FOOTER_SIZE))
#else
    if (new_size >= 0)   
#endif
    {
        /*Maintain word alignmemt*/
        if( (new_size % WORD_MODULUS) != 0 )
        {
        	new_size += (WORD_MODULUS - (new_size % WORD_MODULUS));
        }

        tag->size = (size_t)new_size;
        
#ifdef _DEBUG

        /*Get pointer to bottom of footer*/
        ptr_struct = tag->ptr;          
        /*reset Memory header*/
        memset(ptr_struct + (tag->size - HEADER_SIZE), HEADER_SET, HEADER_SIZE);        
#endif
        p_head->total_free_space += (old_size - tag->size) ;
        status = OK;
    }  
    else
    {
        status = ERROR;
    }
    OSSemPost(p_head->p_CMM_event);
    return status;
}


