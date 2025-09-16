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
#include "rb_tr_iface.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/


/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/

static TEST_RESOURCE_COMP_ID RB_Res_CompID = ILLEGAL_RESOURCE_UNIQUE_ID;

static TEST_RESOURCE_TYPE_ID RB_Res_TypeID = ILLEGAL_RESOURCE_UNIQUE_ID;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/



/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/
/*===========================================================================*/
PUBFUNC void RB_RES_TestsInitialize(void)
{
	RB_Res_CompID=TEST_RESOURCE_AddComponent();

	RB_Res_TypeID = TEST_RESOURCE_AddType(RB_Res_CompID);
}

/*===========================================================================*/
PUBFUNC TEST_RESOURCE_COMP_ID RB_RES_GetCompID(void)
{
	return RB_Res_CompID;
}
/*===========================================================================*/
PUBFUNC TEST_RESOURCE_TYPE_ID RB_RES_GetTypeID(void)
{
	return RB_Res_TypeID;
}

/*===========================================================================*/
PUBFUNC void RB_RES_TestsFree(void)
{
	TEST_RESOURCE_FreeType(RB_RES_GetCompID(), RB_RES_GetTypeID());
}

/*===========================================================================*/
PUBFUNC RB_RES_INFO* RB_RES_FindEntry(RB_HANDLE handle, void** ppPos)
{
	RB_RES_INFO* pRB = 0;
	pRB = TEST_RESOURCE_GetFirstEntry(RB_RES_GetCompID(), RB_RES_GetTypeID(), ppPos);
	while(pRB != 0)
	{
		if(handle == pRB->handle)
		{
			return pRB;
		}

		pRB = TEST_RESOURCE_GetNextEntry(RB_RES_GetCompID(), RB_RES_GetTypeID(), ppPos);
	}

	return 0;
}

