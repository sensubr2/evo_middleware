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
  \Implementation details: Record Test resource based stub functions 
  
  
\*****************************************************************************/
  
/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */

/* project include files */
#include "record_tr_iface.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/


/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/

static TEST_RESOURCE_COMP_ID Rec_Res_CompID = ILLEGAL_RESOURCE_UNIQUE_ID;

static TEST_RESOURCE_TYPE_ID Rec_Res_TypeID = ILLEGAL_RESOURCE_UNIQUE_ID;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/



/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/
/*===========================================================================*/
PUBFUNC void REC_RES_TestsInitialize(void)
{
	Rec_Res_CompID=TEST_RESOURCE_AddComponent();

	Rec_Res_TypeID = TEST_RESOURCE_AddType(Rec_Res_CompID);
}

/*===========================================================================*/
PUBFUNC TEST_RESOURCE_COMP_ID REC_RES_GetCompID(void)
{
	return Rec_Res_CompID;
}
/*===========================================================================*/
PUBFUNC TEST_RESOURCE_TYPE_ID REC_RES_GetTypeID(void)
{
	return Rec_Res_TypeID;
}

/*===========================================================================*/
PUBFUNC void Rec_RES_TestsFree(void)
{
	TEST_RESOURCE_FreeType(REC_RES_GetCompID(), REC_RES_GetTypeID());
}


/*===========================================================================*/
PUBFUNC REC_RES_INFO* REC_RES_FindEntry(RECORD_HANDLE handle, void** ppPos)
{
	REC_RES_INFO* pRec = 0;
	pRec = TEST_RESOURCE_GetFirstEntry(REC_RES_GetCompID(), REC_RES_GetTypeID(), ppPos);
	while(pRec != 0)
	{
		if(handle == pRec->m_hRecord)
		{
			return pRec;
		}

		pRec = TEST_RESOURCE_GetNextEntry(REC_RES_GetCompID(), REC_RES_GetTypeID(), ppPos);
	}

	return 0;
}

