/*****************************************************************************\
  Copyright (C) 2005  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details:
  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author:  $    $Date: $    $Modtime: $
  
\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */

/* project include files */
#include "ms_port_ce_info.h"
#include "ms_xdebug.h" 
#include "msm_acq_ms.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
/* XDEBUG file id - for filtering of debug output for this source file */
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_PORT_CE_INFO_FILE_ID, "MS_PORT_CE_INFO_FUSION");

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*****************************************************************************\
  \Private methods
\*****************************************************************************/
PRVFUNC void ConvertMsCeStatusToMsmAcqCeStatus(
    _in_  MS_PORT_CE_INFO_CONTENT_STATUS      ms_ce_status,
    _out_ MSM_ACQ_MS_CE_AV_CONTENT_STATUS *msm_acq_ce_status);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC MS_PORT_CE_INFO_STATUS MS_PORT_CE_INFO_OpenSession(
    _in_  XCONNECTION                xcon,
    _in_  MS_PORT_CE_INFO_SessionNfy         session_nfy_func,
    _in_  MS_PORT_CE_INFO_ContentEventUpdate ce_update_func,
    _in_  void*                      p_user_data,
    _in_  XBOOL                      is_during_reset)
{
	if (MSM_ACQ_MS_OpenSession(xcon,
		                       (MSM_ACQ_NFY_MS_SessionNfy)session_nfy_func,
							   (MSM_ACQ_NFY_MS_ContentEventUpdate)ce_update_func,
							   p_user_data) == MSM_ACQ_STATUS_OK)
	{
		return MS_PORT_CE_INFO_STATUS_OK;
	}
	return MS_PORT_CE_INFO_STATUS_ERROR;
}

/*===========================================================================*/

PUBFUNC MS_PORT_CE_INFO_STATUS MS_PORT_CE_INFO_CloseSession(
    _in_ MS_PORT_CE_INFO_HANDLE handle,
    _in_  XBOOL                 is_during_reset)
{
	if (MSM_ACQ_MS_CloseSession(handle)== MSM_ACQ_STATUS_OK)
	{
		return MS_PORT_CE_INFO_STATUS_OK;
	}
	return MS_PORT_CE_INFO_STATUS_ERROR;
}

/*===========================================================================*/
PUBFUNC MS_PORT_CE_INFO_STATUS MS_PORT_CE_INFO_NotifyCeStatus(
    _in_ MS_PORT_CE_INFO_HANDLE    handle, 
    _in_ XULONG             cid,
    _in_ MS_PORT_CE_INFO_CONTENT_STATUS ce_status)
{
	XDEBUG_DEFINE_FUNC_INFO("MS_PORT_CE_INFO_MS_NotifyCeStatus");

	MSM_ACQ_MS_CE_AV_CONTENT_STATUS msm_acq_ce_status = MSM_ACQ_MS_CE_AV_CONTENT_STATUS_INVALID;

	ConvertMsCeStatusToMsmAcqCeStatus(ce_status, &msm_acq_ce_status);
	MS_XERR_AB(msm_acq_ce_status != MSM_ACQ_MS_CE_AV_CONTENT_STATUS_INVALID);

	if (MSM_ACQ_MS_NotifyCeStatus(handle,
		                          cid,
								  msm_acq_ce_status)== MSM_ACQ_STATUS_OK)
	{
		return MS_PORT_CE_INFO_STATUS_OK;
	}

XDEBUG_EXIT_POINT:
	return MS_PORT_CE_INFO_STATUS_ERROR;
}

/*===========================================================================*/
/** 
 * @brief convert ms porting ce status to msm acq ce status
 * 
 * @param ms_ce_status given ms porting ce status 
 * @param msm_acq_ce_status returned msm acq ce status
 * 
 * @temporal synchronous, immediate 
 */
/*===========================================================================*/
PRVFUNC void ConvertMsCeStatusToMsmAcqCeStatus(
    _in_  MS_PORT_CE_INFO_CONTENT_STATUS      ms_ce_status,
    _out_ MSM_ACQ_MS_CE_AV_CONTENT_STATUS *msm_acq_ce_status)
{
	XDEBUG_DEFINE_FUNC_INFO("ConvertMsCeStatusToMsmAcqCeStatus");

    switch(ms_ce_status)
    {
	case MS_PORT_CE_INFO_CONTENT_STATUS_INVALID:
	    *msm_acq_ce_status = MSM_ACQ_MS_CE_AV_CONTENT_STATUS_INVALID;
	    return;
	case MS_PORT_CE_INFO_CONTENT_STATUS_STARTING:
	    *msm_acq_ce_status = MSM_ACQ_MS_CE_AV_CONTENT_STATUS_STARTING;
	    return;
	case MS_PORT_CE_INFO_CONTENT_STATUS_STARTED:
	    *msm_acq_ce_status = MSM_ACQ_MS_CE_AV_CONTENT_STATUS_STARTED;
	    return;
	case MS_PORT_CE_INFO_CONTENT_STATUS_COMPLETED:
	    *msm_acq_ce_status = MSM_ACQ_MS_CE_AV_CONTENT_STATUS_COMPLETED;
	    return;
	case MS_PORT_CE_INFO_CONTENT_STATUS_STOPPING:
	    *msm_acq_ce_status = MSM_ACQ_MS_CE_AV_CONTENT_STATUS_STOPPING;
	    return;
	case MS_PORT_CE_INFO_CONTENT_STATUS_STOPPED:
	    *msm_acq_ce_status = MSM_ACQ_MS_CE_AV_CONTENT_STATUS_STOPPED;
	    return;
	case MS_PORT_CE_INFO_CONTENT_STATUS_FILES_CLOSED:
	    *msm_acq_ce_status = MSM_ACQ_MS_CE_AV_CONTENT_STATUS_FILES_CLOSED;
	    return;
	case MS_PORT_CE_INFO_CONTENT_STATUS_ERROR:
	    *msm_acq_ce_status = MSM_ACQ_MS_CE_AV_CONTENT_STATUS_ERROR;
	    return;
	case MS_PORT_CE_INFO_CONTENT_STATUS_LAST:
	    *msm_acq_ce_status = MSM_ACQ_MS_CE_AV_CONTENT_STATUS_LAST;
	    return;
    }
    
    MS_ASSERT_ZERO("Unknown CE status");

    return;
}
