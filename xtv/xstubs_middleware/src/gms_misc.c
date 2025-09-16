/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: 

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $
  
\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <stdio.h>
#include <string.h>

/* project include files */
#include "xdebug_ng.h" 
#include "xt_t048.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

XDEBUG_DEFINE_FILE(__FILE__, GMS)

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

/*****************************************************************************/
/***********************		API functions	  	   ***********************/
/*****************************************************************************/

/*===========================================================================*/
XSTATUS XMW_GetPlatformInfo (_out_ XPLATFORM_INFO *pPlatform_info)
{
	XDEBUG_DEFINE_FUNC(XMW_GetPlatformInfo)
	XDEBUG_ASSERT(0);
	return (XSTATUS_OK);
}

/*===========================================================================*/
void XMW_Printf (_in_ XUCHAR*	string)
{
	XDEBUG_DEFINE_FUNC(XMW_Printf)
	XDEBUG_LOW_REPORT_1(0u, "%s", string);
}

/*===========================================================================*/
void XMW_WarmBoot(void)
{
	XDEBUG_DEFINE_FUNC(XMW_WarmBoot)
	XDEBUG_ASSERT(0);
	XDEBUG_LOW_REPORT_0(0u, "Do Nothing");
}

/*===========================================================================*/
XSTATUS XMW_CreateVirtualPMT (_in_	   XCDATA	*pOriginal_pmt,
							  _in_out_ XDATA	*pVirtual_pmt)
{
	XDEBUG_DEFINE_FUNC(XMW_CreateVirtualPMT)
	XDEBUG_ASSERT(0);
	return (XSTATUS_OK);
}

/*===========================================================================*/
XSTATUS XMW_LED_Request(_in_ XLED_REQUEST	request)
{
	XDEBUG_DEFINE_FUNC(XMW_LED_Request)
	XDEBUG_ASSERT(0);
	return (XSTATUS_OK);
}

/*===========================================================================*/
XSTATUS XMW_ActivateIdleTuningMode (void)
{
	XDEBUG_DEFINE_FUNC(XMW_ActivateIdleTuningMode)
	XDEBUG_ASSERT(0);
	return (XSTATUS_OK);
}

/*===========================================================================*/
void XMW_XTVServicesMWShutdownComplete(_in_ void *reserved)
{
	XDEBUG_DEFINE_FUNC(XMW_XTVServicesMWShutdownComplete)
	XDEBUG_LOW_REPORT_0(0u, "Do Nothing");
}
XSTATUS XMW_GetExpectedTranscodeSize (_in_ XULONG tc_profile_id, _in_ XULONG src_duration, _out_ XULONG *expected_size_kb)
{
	return 0;
}

XSTATUS XMW_SetXconnExtendedInfo (_in_ XCONNECTION xconnection, 
									_in_ XCONN_EXT_INFO_TYPE info_type,
									_in_ XCONN_EXT_INFO *xconn_ext_info)
{
return 0;
}
XSTATUS XMW_GetXconnExtendedInfo (_in_ XCONNECTION xconnection, 
										_in_ XCONN_EXT_INFO_TYPE info_type,
										_out_ XCONN_EXT_INFO *xconn_ext_info)
{
	return 0;
}
XSTATUS XMW_CONN_StopEx (_in_ XCONNECTION    connection,
                       _in_ XSTOP_MODE     stop_mode, _in_ XULONG stop_reason)
{
	return 0;
}

