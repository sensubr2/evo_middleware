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
#include "xsetup_tr_stubs.h"
#include "xsetup_tr_iface.h"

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
PUBFUNC XSTATUS XSETUP_TR_STUB_GetMinimumRecordingSizeLimit (_out_ XDURATION *pDuration)
{
	XSETUP_RES_INFO* pInfo = XNULL;

	pInfo = XSETUP_RES_GetConfiguration();

	if(pInfo != XNULL)
	{
		*pDuration = pInfo->m_nMinimumRecordingSizeLimit;
		return XSTATUS_OK;
	}
	else
	{
		*pDuration = 0;
		XDEBUG_ASSERT_ZERO("Value is not supplied!!!");
		return X_ERROR;
	}
}
                                                                
/*===========================================================================*/
PUBFUNC XSTATUS XSETUP_TR_STUB_GetMinimumRecordingDiskSize (_out_ XULONG *pSize)
{
	XULONG    max_bitrate, average_bitrate;
    XDURATION duration;

	XSETUP_GetMinimumRecordingSizeLimit (&duration);
	XSETUP_GetDefaultMaxBitrate (&max_bitrate);
	XSETUP_GetDefaultAverageBitrate(&average_bitrate);
    XUTIL_DISK_ComputeApproxSizeByBitrate(duration, max_bitrate,average_bitrate, pSize);

	return XSTATUS_OK;
}

/*===========================================================================*/
PUBFUNC XSTATUS XSETUP_TR_STUB_GetDefaultMaxBitrate (_out_ XULONG *pBitrate)
{
	XSETUP_RES_INFO* pInfo = XNULL;

	pInfo = XSETUP_RES_GetConfiguration();

	if(pInfo != XNULL)
	{
		*pBitrate = pInfo->m_nDefaultMaxBitrate;
		return XSTATUS_OK;
	}
	else
	{
		*pBitrate = 0;
		XDEBUG_ASSERT_ZERO("Value is not supplied!!!");
		return X_ERROR;
	}
}

/*===========================================================================*/
PUBFUNC XSTATUS XSETUP_TR_STUB_GetDefaultAverageBitrate(XULONG *pBitrate)
{
	XSETUP_RES_INFO* pInfo = XNULL;

	pInfo = XSETUP_RES_GetConfiguration();

	if(pInfo != XNULL)
	{
		*pBitrate = pInfo->m_nDefaultAverageBitrate;
		return XSTATUS_OK;
	}
	else
	{
		*pBitrate = 0;
		XDEBUG_ASSERT_ZERO("Value is not supplied!!!");
		return X_ERROR;
	}
}

/*===========================================================================*/
PUBFUNC XSTATUS XSETUP_TR_STUB_GetDiskSizeLimit (XDURATION *pDuration)
{
	XSETUP_RES_INFO* pInfo = XNULL;

	pInfo = XSETUP_RES_GetConfiguration();

	if(pInfo != XNULL)
	{
		*pDuration = pInfo->m_nDiskSizeLimit;
		return XSTATUS_OK;
	}
	else
	{
		*pDuration = 0;
		XDEBUG_ASSERT_ZERO("Value is not supplied!!!");
		return X_ERROR;
	}
}

