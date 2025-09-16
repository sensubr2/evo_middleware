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
#include "rb_tr_stubs.h"
#include "rb_tr_iface.h"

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
PUBFUNC XSTATUS RB_TR_STUB_GetHandles(	_in_  XULONG max_num,
									  _out_ RB_HANDLE * pRb_handles,
									  _out_ XULONG *pNum_handles)
{
	void* pos=0;
	RB_RES_INFO* pRB = 0;
	*pNum_handles=0;

	pRB = TEST_RESOURCE_GetFirstEntry(RB_RES_GetCompID(), RB_RES_GetTypeID(), &pos);
	while(pRB != 0)
	{
		pRb_handles[*pNum_handles]=pRB->handle;
		(*pNum_handles)++;
		pRB = TEST_RESOURCE_GetNextEntry(RB_RES_GetCompID(), RB_RES_GetTypeID(), &pos);
	}

	return XSTATUS_OK;
}

/*===========================================================================*/
PUBFUNC XSTATUS RB_TR_STUB_GetTotalDiskSize(_in_ RB_HANDLE rbHandle,
											_in_ XULONG *rbDiskSize)
{
	void* pPos = XNULL;
	RB_RES_INFO* pRB = 0;
	pRB = RB_RES_FindEntry(rbHandle, &pPos);
	if(pRB!=0)
	{
		*rbDiskSize=pRB->m_nTotalSize;
	}
	else
	{
		*rbDiskSize=0;
	}
	return XSTATUS_OK;
}

/*===========================================================================*/
PUBFUNC XSTATUS RB_TR_STUB_GetRbDiskLabel(_in_ RB_HANDLE rbHandle,
										  _out_ XUCHAR *rbDiskLabel)
{
	void* pPos = XNULL;
	RB_RES_INFO* pRB = 0;
	pRB = RB_RES_FindEntry(rbHandle, &pPos);
	if(pRB!=0)
	{
		strcpy(rbDiskLabel, pRB->m_pcDisklabel);
	}
	else
	{
		strcpy(rbDiskLabel,"");
	}
	return XSTATUS_OK;
}

