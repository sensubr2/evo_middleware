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
#include "xsetup_tr_iface.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/

static TEST_RESOURCE_COMP_ID XSETUP_CompID = ILLEGAL_RESOURCE_UNIQUE_ID;

static TEST_RESOURCE_TYPE_ID XSETUP_TypeID = ILLEGAL_RESOURCE_UNIQUE_ID;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/



/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/
/*===========================================================================*/
PUBFUNC TEST_RESOURCE_COMP_ID XSETUP_RES_GetCompID(void)
{
	return XSETUP_CompID;
}
/*===========================================================================*/
PUBFUNC TEST_RESOURCE_TYPE_ID XSETUP_RES_GetTypeID(void)
{
	return XSETUP_TypeID;
}


/*===========================================================================*/
PUBFUNC void XSETUP_RES_TestsInitialize(void)
{
	XSETUP_RES_INFO info;

	XSETUP_CompID=TEST_RESOURCE_AddComponent();

	XSETUP_TypeID = TEST_RESOURCE_AddType(XSETUP_CompID);

	TEST_RESOURCE_AddEntry(XSETUP_RES_GetCompID(), XSETUP_RES_GetTypeID(), 
		&info, sizeof(info));
}

/*===========================================================================*/
PUBFUNC void XSETUP_RES_TestsFree(void)
{
	TEST_RESOURCE_FreeType(XSETUP_RES_GetCompID(), XSETUP_RES_GetTypeID());
}

/*===========================================================================*/
PUBFUNC XSETUP_RES_INFO* XSETUP_RES_GetConfiguration()
{
	void* pos=0;
	return TEST_RESOURCE_GetFirstEntry(XSETUP_RES_GetCompID(), 
		XSETUP_RES_GetTypeID(), &pos);
}
