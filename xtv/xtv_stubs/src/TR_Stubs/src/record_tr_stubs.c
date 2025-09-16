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
  \Implementation details: Stub
  
  
\*****************************************************************************/
  
/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */

/* project include files */
#include "record_tr_stubs.h"
#include "record_tr_iface.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

XDEBUG_DEFINE_FILE(__FILE__, STUB)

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
PUBFUNC XSTATUS Record_TR_STUB_GetProgram(_in_  RECORD_HANDLE rec_handle,
										  _out_ XPROGRAM_ID *pProg_id)
{
	void* pPos = 0;
	REC_RES_INFO * pRec = 0;
	pRec = REC_RES_FindEntry(rec_handle, &pPos);
	if(pRec != 0)
	{
		*pProg_id=pRec->m_nProgramID;
		return XSTATUS_OK;
	}
	XDEBUG_ASSERT(0);
	return XSTATUS_OK;
}

/*===========================================================================*/
PUBFUNC XSTATUS Record_TR_STUB_GetHandles(_in_  XULONG max_num,
										  _out_ RECORD_HANDLE * pRec_handles,
										  _out_ XULONG *pNum_handles)
{
	void* pos=0;
	REC_RES_INFO* pRec = 0;
	*pNum_handles=0;
	pRec = TEST_RESOURCE_GetFirstEntry(REC_RES_GetCompID(), REC_RES_GetTypeID(), &pos);
	while(pRec != 0)
	{
		pRec_handles[*pNum_handles]=pRec->m_hRecord;
		(*pNum_handles)++;
		pRec = TEST_RESOURCE_GetNextEntry(REC_RES_GetCompID(), REC_RES_GetTypeID(), &pos);
	}
	return XSTATUS_OK;
}

