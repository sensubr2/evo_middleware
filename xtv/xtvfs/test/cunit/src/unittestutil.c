/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: Utils for Unit tests

  =========================================================================== 
\*****************************************************************************/
/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <stdlib.h>
#ifdef _MSC_VER
#include <windows.h>
#endif
/* project include files */
#include "UnitTestUtil.h"
#include "TestXtvfs.h"
/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE("unittestutil.c", XFS)

/*****************************************************************************\
  \Constants
\*****************************************************************************/
/*****************************************************************************\
  \Variables
\*****************************************************************************/
/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/
/*===========================================================================*/

int *XtvfsUnitGetSectorAllignedBuffer( void )
/*!<
  \Description: get Sector Alligned buffer of size 6160384 bytes (4 clusters)
\*===========================================================================*/
{
#ifdef _MSC_VER
	int *buf;
	buf = VirtualAlloc( NULL, 6160384, MEM_COMMIT, PAGE_READWRITE);
	if(!buf){
		XDEBUG_ASSERT(buf);
		return 0;
	}
	return buf;
#else
	static int  buf1[6160384+512];                  //buffer size = 128 integers = 512 bytes = 1 sector size
	unsigned long	i, l;
	i = (int)buf1;
	l = (i + 511) & ~511;
	return (int*) l;
#endif
}


