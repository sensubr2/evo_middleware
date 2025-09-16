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
  \Implementation details: Review buffer Test resource based stub functions 
  
  
\*****************************************************************************/
  
/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */

/* project include files */
#include "xutil_low_tr_iface.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/

static TEST_RESOURCE_COMP_ID XUTIL_LOW_CompID = ILLEGAL_RESOURCE_UNIQUE_ID;

static TEST_RESOURCE_TYPE_ID XUTIL_LOW_TypeID = ILLEGAL_RESOURCE_UNIQUE_ID;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/



/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/
/*===========================================================================*/
PUBFUNC TEST_RESOURCE_COMP_ID XUTIL_LOW_RES_GetCompID(void)
{
	return XUTIL_LOW_CompID;
}
/*===========================================================================*/
PUBFUNC TEST_RESOURCE_TYPE_ID XUTIL_LOW_RES_GetTypeID(void)
{
	return XUTIL_LOW_TypeID;
}


/*===========================================================================*/
PUBFUNC void XUTIL_LOW_RES_TestsInitialize(void)
{
	XUTIL_LOW_RES_INFO info;

	XUTIL_LOW_CompID = TEST_RESOURCE_AddComponent();

	XUTIL_LOW_TypeID = TEST_RESOURCE_AddType(XUTIL_LOW_CompID);

	TEST_RESOURCE_AddEntry(XUTIL_LOW_RES_GetCompID(), XUTIL_LOW_RES_GetTypeID(), 
		&info, sizeof(info));
}

/*===========================================================================*/
PUBFUNC void XUTIL_LOW_RES_TestsFree(void)
{
	TEST_RESOURCE_FreeType(XUTIL_LOW_RES_GetCompID(), XUTIL_LOW_RES_GetTypeID());
}

/*===========================================================================*/
PUBFUNC XUTIL_LOW_RES_INFO* XUTIL_LOW_RES_GetInfo()
{
	void* pos=0;
	return TEST_RESOURCE_GetFirstEntry(XUTIL_LOW_RES_GetCompID(), 
		XUTIL_LOW_RES_GetTypeID(), &pos);
}
