/*****************************************************************************
*  Copyright (c) 2003  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name     : EPG Engine
*  Task/Module Name :
*  File Name        : natdata_stdutil.c
*  Author           : Sarathkumar S
*
*  Description      : Implementation of memory methods
*
*
******************************************************************************/
#include <stdio.h>
#include "type.h"
#include "device.h"
#include "xtv1_037.h"

/* Middleware specific headers */
#include "apitype.h"
#include "apisvm.h"
#include "apievent.h"
#include "apierror.h"
#include "apisienq.h"
#include "apigui.h"
#include "api_cmm.h"

typedef unsigned long int u32;
void * PDalloc(u32 num_bytes);
void PDfree(void *mem);
//extern void *APIMalloc(u32 num_bytes);

/******************************************************************************
  *
  *  Function Name 	: 	PDalloc
  *  Description   	: 	 to allocate a chunk of memory of a given size.
  *
  *  Parameters     :
     type				param			description
     ------------------------------------------------------------
     u32                      num_bytes                number of bytes of desired memory
  *
  *  Returns       	: 	Pointer to memory block allocated
  *
  ******************************************************************************/
void * PDalloc(u32 num_bytes)
{
	void *ptr;
	ptr = APIMalloc((size_t)num_bytes);
	if (ptr == NULL)
	{
		JNI_DBG(("PDalloc : failed to allocate %d bytes",num_bytes));
	}
	return ptr;
}

/******************************************************************************
  *
  *  Function Name 	: 	PDfree
  *  Description   	: 	o free a chunk of memory previously allocated with PDalloc
  *
  *  Parameters     :
     type				param			description
     ------------------------------------------------------------
    void *		               mem		Pointer to start of memory block allocated by PDalloc()
  *
  *  Returns       	: 	nothing
  *
  ******************************************************************************/
void PDfree(void *mem)
{
	if (mem != NULL)
	{
		APIFree(mem);
	}
}


