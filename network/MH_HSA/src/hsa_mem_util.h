/*****************************************************************************
*  Copyright (c) 2013  : Cisco
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in Cisco Systems Inc. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
*
******************************************************************************/

#ifndef _INCLUDE_HSA_MEM_UTIL_DEFINED_
#define _INCLUDE_HSA_MEM_UTIL_DEFINED_

#include <stdlib.h>

/* Add C Linkage if compiling with a C++ compiler */
#ifdef __cplusplus
extern "C" {
#endif

/*******************************************************************************
 *
 *  Function Name : HSA_MEM_UTIL_Init
 *  Description   : Initializes HSA memory 
 *  Parameters    : 
 *  Changes       : None
 *  Returns       : HSA_INT_STATUS
 *
 ******************************************************************************/
HSA_INT_STATUS HSA_MEM_UTIL_Init (void);


/*******************************************************************************
 *
 *  Function Name : HSA_MEM_UTIL_Term
 *  Description   : Terminates HSA memory 
 *  Parameters    : 
 *  Changes       : None
 *  Returns       : HSA_INT_STATUS
 *
 ******************************************************************************/
HSA_INT_STATUS HSA_MEM_UTIL_Term (void);


/*******************************************************************************
 *
 *  Function Name : HSA_MEM_UTIL_Malloc
 *  Description   : Allocates requested bytes in the HSA memory pool
 *  Parameters    : 
 *  Changes       : None
 *  Returns       : pointer to memory
 *
 ******************************************************************************/
void* HSA_MEM_UTIL_Malloc (size_t size);


/*******************************************************************************
 *
 *  Function Name : HSA_MEM_UTIL_Free
 *  Description   : Frees the pointer in the HSA memory pool
 *  Parameters    : 
 *  Changes       : None
 *  Returns       : void
 *
 ******************************************************************************/
void HSA_MEM_UTIL_Free (void *ptr);

#ifdef __cplusplus
}
#endif


#endif /* _INCLUDE_HSA_MEM_UTIL_DEFINED_ */

