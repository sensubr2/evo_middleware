/*****************************************************************************\
  Copyright (C) 2008  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Purpose: 

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $
  
\*****************************************************************************/

#ifndef _xutil_disk_tr_iface_h_
#define _xutil_disk_tr_iface_h_

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */
#include "xtvtypes.h"
#include "TestResource_test_support.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

typedef struct _XUD_DISK
{
	char drvString[20];
	unsigned long DiskSize;
	unsigned long FreeSize;

}XUD_DISK;


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC void XUD_RES_TestsInitialize(void);

/*===========================================================================*/
PUBFUNC void XUD_RES_TestsFree(void);

/*===========================================================================*/
PUBFUNC TEST_RESOURCE_COMP_ID XUD_RES_GetCompID(void);

/*===========================================================================*/
PUBFUNC TEST_RESOURCE_TYPE_ID XUD_RES_GetDiskTypeID(void);

/*===========================================================================*/
PUBFUNC XUD_DISK* XUD_RES_FindEntry(char *drvString, void** ppPos);

#endif /*_xutil_disk_tr_iface_h_*/
