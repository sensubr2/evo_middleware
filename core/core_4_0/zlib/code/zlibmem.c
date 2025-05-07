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
*  Task/Module Name    : Compacting Memory Manager (heap)
*  File Name           : zlibmem.c
*  Author              : Akash R
*  Originated          :
*
*  Description         : All the memory for zlib operations are implemented
*                        in this file
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0   $$Author:   akashr    $$Date:   June 26 2013 11:526:00  $
*
******************************************************************************/
/* ANSI Includes */
#include <string.h>

/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"

/* API includes */
#include "apitype.h"
#include "api_cmm.h"

/* Intermodule includes */
#include "cmi_cmm.h"


void* ZLibMalloc(size_t size);
void *ZLibCalloc(size_t nelem, size_t elem_size);
void ZLibFree(void* ptr);

/*******************************************************************************
 *
 *  Function Name : ZLibMalloc
 *  Description   : This function is a wrapper for malloc functionality in zlib.
 *                  Currently, it is mapped to PsuedoMalloc(), can be changed later
 *                  if required.
 *  Parameters    : size
 *  Changes       : None
 *  Returns       : pointer to the allocated memory
 *
  ******************************************************************************/
void* ZLibMalloc(size_t size)
{
    return PseudoMalloc(size);
}

/*******************************************************************************
 *
 *  Function Name : ZLibCalloc
 *  Description   : This function is a wrapper for calloc functionality in zlib.
 *                  Currently, it is mapped to PsuedoMalloc(), can be changed later
 *                  if required.
 *  Parameters    : size
 *                  nelem
 *  Changes       : None
 *  Returns       : pointer to the allocated memory with the whole memory set to '0'
 *
  ******************************************************************************/
void *ZLibCalloc(size_t nelem, size_t elem_size)
{
    void *ptr = NULL;
    
    if ( ( ptr = PseudoMalloc(nelem * elem_size) ) != NULL )
    {
        memset (ptr, 0, nelem * elem_size);
    }
    
    return ptr;
}

/*******************************************************************************
 *
 *  Function Name : ZLibFree
 *  Description   : This function is a wrapper for free functionality in zlib.
 *                  Currently, it is mapped to PsuedoFree(), can be changed later
 *                  if required.
 *  Parameters    : pointer to the allocated memory
 *  Changes       : None
 *  Returns       : None
 *
  ******************************************************************************/
void ZLibFree(void* ptr)
{
    PseudoFree(ptr);
}

