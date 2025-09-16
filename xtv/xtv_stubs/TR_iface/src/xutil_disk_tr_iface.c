/*****************************************************************************\
  Copyright (c) NDS Limited 2007
  
  P R O P R I E T A R Y & C O N F I D E N T I A L
  
  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  NDS Limited and may not be used except in accordance with the terms
  of the licence that you have entered into with NDS Limited
  Use of this material without an express licence from NDS Limited
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.
  */
/*****************************************************************************\
  \Implementation details: XUtil disk Test resource based stub functions 
  
  
\*****************************************************************************/
  
/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */

/* project include files */
#include "xutil_disk_tr_iface.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/


/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/

static TEST_RESOURCE_COMP_ID XUD_CompID = ILLEGAL_RESOURCE_UNIQUE_ID;

static TEST_RESOURCE_TYPE_ID XUD_DiskTypeID = ILLEGAL_RESOURCE_UNIQUE_ID;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/



/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC TEST_RESOURCE_COMP_ID XUD_RES_GetCompID(void)
{
	return XUD_CompID;
}
/*===========================================================================*/
PUBFUNC TEST_RESOURCE_TYPE_ID XUD_RES_GetDiskTypeID(void)
{
	return XUD_DiskTypeID;
}


/*===========================================================================*/
PUBFUNC void XUD_RES_TestsInitialize(void)
{
	XUD_CompID=TEST_RESOURCE_AddComponent();

	XUD_DiskTypeID = TEST_RESOURCE_AddType(XUD_CompID);
}

/*===========================================================================*/
PUBFUNC void XUD_RES_TestsFree(void)
{
	TEST_RESOURCE_FreeType(XUD_RES_GetCompID(), XUD_RES_GetDiskTypeID());
}

/*===========================================================================*/
PUBFUNC XUD_DISK* XUD_RES_FindEntry(char *drvString, void** ppPos)
{
	XUD_DISK* pDisk = 0;
	pDisk = TEST_RESOURCE_GetFirstEntry(XUD_RES_GetCompID(), XUD_RES_GetDiskTypeID(), ppPos);
	while(pDisk != 0)
	{
		if(strcmp(drvString, pDisk->drvString)==0)
		{
			return pDisk;
		}

		pDisk = TEST_RESOURCE_GetNextEntry(XUD_RES_GetCompID(), XUD_RES_GetDiskTypeID(), ppPos);
	}

	return 0;
}

