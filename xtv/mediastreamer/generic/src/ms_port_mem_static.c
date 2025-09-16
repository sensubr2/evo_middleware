/*****************************************************************************\
  Copyright (C) 2005  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: Implements MS_PORT_MEM using static memory allocation
  should be used when other memory allocators are not available.
 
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
#include "ms_xdebug.h"

/* XDEBUG file id - for filtering of debug output for this source file */
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_PORT_MEM_STATIC_FILE_ID, "MS_PORT_MEM_STATUIC");

/* for DISKCOPY chain, calc is:
   item's list (item_mgr) 2 * 19372   =   ?K
   buffer (buffer_pump)               = 245K
   disksrc, bufpump, diskdest (total) =   3K 
                                      ------
                                          ?K
*/

#define MEMORYBUFFER_SIZE  3541016 /* for PDL buffers */ 

/*#define MEMORYBUFFER_SIZE 262000 *//* = 253K */
/* #define MEMORYBUFFER_SIZE 148480 /\* 145K *\/ */

static char MemoryBuffer[MEMORYBUFFER_SIZE];

/*****************************************************************************\
\Functions bodies
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC void* MS_PORT_MEM_Alloc(XULONG size)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_PORT_MEM_Alloc");
    
    /* sanity: checking not requesting to allocate more than staticly allocated
       memory. Allocating on OpenTV platform using malloc  */
    if (size > MEMORYBUFFER_SIZE) 
    {
	XDEBUG_ERR1_2("requested: %d, max size: %d", size, MEMORYBUFFER_SIZE);
	MS_ASSERT_ZERO("size requested bigger than maximum allowed");
	return NULL;
    }
    return MemoryBuffer;
}

/*===========================================================================*/
PUBFUNC void MS_PORT_MEM_Free(void *ptr)
{
    return;
}





