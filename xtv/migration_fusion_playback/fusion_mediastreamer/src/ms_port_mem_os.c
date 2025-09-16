/*****************************************************************************\
  Copyright (C) 2005  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: Implements MS_PORT_MEM using regular malloc 
                           and free.
 
  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: Ybarros $    $Date: $    $Modtime: $
  
\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */
#include <stdlib.h> /* for malloc */

/* project include files */
#include "ms_port_mem.h"

/*****************************************************************************\
\Functions bodies
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC void* MS_PORT_MEM_Alloc(XULONG size)
{
    return malloc(size);
}

/*===========================================================================*/
PUBFUNC void MS_PORT_MEM_Free(void *ptr)
{
    free(ptr);
}





