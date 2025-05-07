/*****************************************************************************
*  Copyright (c) 2003  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Core 3.1
*  Task/Module Name    : Compacting Memory Manager
*  File Name           : shrink.c
*  Author                : Lee Edwards
*  Originated          : 29/01/03
*
*  Description         : shrinks a memory block
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.1  $$Author:   vimaladhithank  $$Date:   Apr 20 2007 13:46:22  $
*
******************************************************************************/

/* ANSI includes */
#include <string.h>
#include <assert.h>

/* General includes */
#include "type.h"
#include "ucos.h"

/* API includes */
#include "apitype.h"

/* Intermodule includes */
#include "cmi_cmm.h"

/* Intramodule includes */
#include "cmm_int.h"



/* This has been added to be called ONLY as part of the EIT dynamic storage system */

/*******************************************************************************
 *
 *  Function Name : CMIMemoryShrink
 *  Description   : Core, memory shrink function
 *
 *  Parameters    : tag_in
 *                         shrink amount - size to reduce the block size by
 *  Changes       : tag->size, total_free_memory
 *  Returns       : STATUS result - OK if new size >= 0 else ERROR
 *
 ******************************************************************************/
STATUS CMIMemoryShrink(MEMORY_TAG *tag_in, USHORT shrink_amount)
{
    UBYTE error;
    BLOCK_LOG *tag;
    STATUS status = ERROR;
    LONG new_size;
    size_t old_size;


    #ifdef _DEBUG
    UBYTE* ptr_struct;
    #endif

    /*cast void* to BLOCK_LOG* */
    tag = (BLOCK_LOG*)(*tag_in);

	status = CMITagValid(tag);

	if(status == OK)
	{
	    /*Pend CMM semophore*/
	    OSSemPend(p_CMM_event, 0, &error);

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

	        total_free_memory += (old_size - tag->size) ;
		    DecrementModuleUsageCount((old_size - tag->size), tag->module_owner);
	        status = OK;
	    }
	    else
	    {
	        status = ERROR;
	    }
	    OSSemPost( p_CMM_event);
	}
	
    return status;
}

