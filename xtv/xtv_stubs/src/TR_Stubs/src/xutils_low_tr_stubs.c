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
#include "xutils_low_ci_stubs.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC XUTIL_TR_STUB_SetTimeAvailable()
{
	XUTIL_LOW_RES_INFO* pInfo = XNULL;

	pInfo = XUTIL_LOW_RES_GetInfo();

	if(pInfo != XNULL)
	{
		pInfo->m_bTimeIsAvailable = XTRUE;
		return X_OK;
	}

	return X_ERROR;
}

/*===========================================================================*/
PUBFUNC XSTATUS XUTIL_TR_STUB_IsTimeAvailable (XBOOL *is_init)
{
	XUTIL_LOW_RES_INFO* pInfo = XNULL;

	*is_init = XFALSE;
	pInfo = XUTIL_LOW_RES_GetInfo();

	if(pInfo != XNULL)
	{
		*is_init = pInfo->m_bTimeIsAvailable;
		return X_OK;
	}

	return X_ERROR;
}

/*===========================================================================*/
PUBFUNC XUTIL_TR_STUB_SetTuningInfoAvailable()
{
	XUTIL_LOW_RES_INFO* pInfo = XNULL;

	pInfo = XUTIL_LOW_RES_GetInfo();

	if(pInfo != XNULL)
	{
		pInfo->m_bStreamIsAvailable = XTRUE;
		return X_OK;
	}

	return X_ERROR;
}

/*===========================================================================*/
PUBFUNC XSTATUS XUTIL_TR_STUB_IsTuningInfoAvailable (XBOOL *is_init)
{
	XUTIL_LOW_RES_INFO* pInfo = XNULL;

	*is_init = XFALSE;
	pInfo = XUTIL_LOW_RES_GetInfo();

	if(pInfo != XNULL)
	{
		*is_init = pInfo->m_bStreamIsAvailable;
		return X_OK;
	}

	return X_ERROR;
}