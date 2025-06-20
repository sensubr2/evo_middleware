/*****************************************************************************
*  Copyright (c) 2004-2005  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  EPGServices
*  Task/Module Name    :  EPGServices
*  File Name           :  UtilSetupCWrapper.cpp
*  Author              :  mrochkin
*  Originated          :  2005/04/13 14:34:06 GMT
*
******************************************************************************/

#include <string.h>
extern "C" {
#include "xtv1_037.h"
#include "p37_setup.h"
#include "epgs_ver.h"
#ifdef FEATURE_MR_DVR_SERVER
#include "ara_server.h"
#endif
}

/////////////////////////////////   XSETUP part //////////////////////////////

PUBFUNC XSTATUS XSETUP_SetTimeBeforeReminder(_in_ XDURATION duration)
{
  XSTATUS xstatus = XSTATUS_ERROR;

  xstatus = PSETUP_SetTimeBeforeReminder(duration);

  return xstatus;
}

PUBFUNC XSTATUS XSETUP_GetTimeBeforeReminder(_out_ XDURATION *pDuration)
{
  XSTATUS xstatus = XSTATUS_ERROR;

  xstatus = PSETUP_GetTimeBeforeReminder(pDuration);

  return xstatus;
}

PUBFUNC XSTATUS XSETUP_SetConflictIntervalTime(_in_ XDURATION duration)
{
  XSTATUS xstatus = XSTATUS_ERROR;

  xstatus = PSETUP_SetConflictIntervalTime(duration);

  return xstatus;
}

PUBFUNC XSTATUS XSETUP_GetConflictIntervalTime(_out_ XDURATION *pDuration)
{
  XSTATUS xstatus = XSTATUS_ERROR;

  xstatus = PSETUP_GetConflictIntervalTime(pDuration);

  return xstatus;
}

////////////////////////////  XUTIL part of the inteface /////////////////////


PUBFUNC XSTATUS XUTIL_DiskFormat(void)
{
  return XSTATUS_ERROR;
}

PUBFUNC XSTATUS XUTIL_Restart(void)
{
  return XSTATUS_ERROR;
}

XSTATUS XUTIL_GetCaHandleByCaServiceId (_in_ XDATA /*caServiceId*/, _out_ XDATA * /*pCaHandle*/)
{
  return XSTATUS_ERROR;
}

XSTATUS XUTIL_GetVersionString (_out_ XSTRING version_string )
{
  strcpy((char *)version_string, PSCLITE_VER);
  return XSTATUS_OK;
}

PUBFUNC XSTATUS XUTIL_XTV_Term(void)
{
  return XSTATUS_ERROR;
}


////////////////  All these will not be implemented in PSC Lite ////////////////

PKGFUNC XSTATUS XUTIL_DiskSizeInSeconds (_out_ XDURATION * /*pDuration*/)
{
  return XSTATUS_ERROR;
}

PKGFUNC XSTATUS XUTIL_DiskUsedSizeInSeconds (_out_ XDURATION * /*pDuration*/)
{
  return XSTATUS_ERROR;
}

PKGFUNC XSTATUS XUTIL_DiskFreeSizeInSeconds (_out_ XDURATION * /*pDuration*/)
{
  return XSTATUS_ERROR;
}

PUBFUNC XSTATUS XUTIL_DiskSizeInKB (_out_ XULONG * /*pSize*/)
{
	/*Returns unavailable status to confim that this call is made for Zapper*/
  return XSTATUS_NOT_AVAILABLE;
}

PUBFUNC XSTATUS XUTIL_DiskFreeSizeInKB (_out_ XULONG * /*pSize*/)
{
  return XSTATUS_ERROR;
}


PUBFUNC XSTATUS XUTIL_DiskUsedSizeInKB (_out_ XULONG * /*pSize*/)
{
  return XSTATUS_ERROR;
}

PUBFUNC XSTATUS XUTIL_DiskCleanUp(void)
{
  return XSTATUS_ERROR;
}


PUBFUNC XSTATUS XUTIL_Delay(_in_ XULONG /*value*/)
{
  return XSTATUS_ERROR;
}


PUBFUNC XSTATUS XUTIL_GetFatalErrorStatus (_in_out_ XDATA* pFatal_error_status)
{
	return XSTATUS_ERROR;
}

#ifdef FEATURE_DEBUG_DIAGNOSTICS

PUBFUNC XSTATUS XUTIL_DiagnosticInfo( _in_ XUTILS_DIAGNOSTIC_FEATURE_ID feature_id,_in_ _out_ XDATA diag_info)
{
	return XSTATUS_ERROR;
}
#endif

//////////////////////  XSETUP part which is not implemented /////////////////
/*===========================================================================*/
PUBFUNC XSTATUS XSETUP_SetFavoriteAudioLanguage (_in_out_ XDATA * /*pLangs*/ )
{
  return XSTATUS_PARAM_ERROR;
}

PUBFUNC XSTATUS XSETUP_GetFavoriteAudioLanguage (_in_out_ XDATA * /*pLangs*/ )
{
  return XSTATUS_PARAM_ERROR;
}

PUBFUNC XSTATUS XSETUP_SetFavoriteSubtitleLanguage (_in_out_ XDATA * /*pLangs*/)
{
  return XSTATUS_PARAM_ERROR;
}

PUBFUNC XSTATUS XSETUP_GetFavoriteSubtitleLanguage (_in_out_ XDATA * /*pLangs*/ )
{
  return XSTATUS_PARAM_ERROR;
}

PUBFUNC XSTATUS XSETUP_SetClosedCaptions( _in_ XBOOL /*on*/ )
{
  return XSTATUS_PARAM_ERROR;
}

PUBFUNC XSTATUS XSETUP_GetClosedCaptions (_out_  XBOOL * /*pOn*/ )
{
  return XSTATUS_PARAM_ERROR;
}

PUBFUNC XSTATUS XSETUP_SetShowRedundantSubtitle( _in_ XBOOL /*show*/ )
{
  return XSTATUS_PARAM_ERROR;
}

PUBFUNC XSTATUS XSETUP_GetShowRedundantSubtitle ( _out_ XBOOL * /*pShow*/ )
{
  return XSTATUS_PARAM_ERROR;
}

PUBFUNC XSTATUS XSETUP_SetDiskSizeLimit ( _in_ XDURATION /*duration*/ )
{
  return XSTATUS_ERROR;
}

PUBFUNC XSTATUS XSETUP_GetDiskSizeLimit ( _out_ XDURATION * /*pDuration*/ )
{
  return XSTATUS_ERROR;
}

PUBFUNC XSTATUS XSETUP_SetDefaultAverageBitrate ( _in_ XULONG /*bitrate*/ )
{
  return XSTATUS_PARAM_ERROR;
}

PUBFUNC XSTATUS XSETUP_GetDefaultAverageBitrate ( _out_ XULONG * /*pBitrate*/ )
{
  return XSTATUS_PARAM_ERROR;
}

PUBFUNC XSTATUS XSETUP_SetAllowedLatency ( _in_ XDURATION /*duration*/ )
{
  return XSTATUS_PARAM_ERROR;
}

PUBFUNC XSTATUS XSETUP_GetAllowedLatency ( _out_ XDURATION * /*pDuration*/ )
{
  return XSTATUS_PARAM_ERROR;
}

PUBFUNC XSTATUS XSETUP_SetDeletionMode ( _in_ XDEL_MODE /*mode*/)
{
  return XSTATUS_ERROR;
}

PUBFUNC XSTATUS XSETUP_GetDeletionMode (_out_ XDEL_MODE * /*pMode*/)
{
  return XSTATUS_ERROR;
}

PUBFUNC XSTATUS XSETUP_SetLedMode (_in_ XLED_MODE /*mode*/)
{
  return XSTATUS_PARAM_ERROR;
}

PUBFUNC XSTATUS XSETUP_GetLedMode (_out_ XLED_MODE * /*pMode*/)
{
  return XSTATUS_PARAM_ERROR;
}

PUBFUNC XSTATUS XSETUP_GetLastPlayedProg (_out_ XPROGRAM_ID * /*pProgId*/)
{
  return XSTATUS_PARAM_ERROR;
}

PUBFUNC XSTATUS XSETUP_SetEndRecordGuardTime (_in_ XDURATION /*duration*/)
{
  return XSTATUS_ERROR;
}

PUBFUNC XSTATUS XSETUP_GetEndRecordGuardTime (XDURATION * /*pDuration*/)
{
  return XSTATUS_ERROR;
}

PUBFUNC XSTATUS XSETUP_SetStartRecordGuardTime (_in_ XDURATION /*duration*/)
{
  return XSTATUS_ERROR;
}

PUBFUNC XSTATUS XSETUP_GetStartRecordGuardTime (_out_ XDURATION * /*pDuration*/)
{
  return XSTATUS_ERROR;
}

PUBFUNC XSTATUS XSETUP_SetGracePeriod (_in_ XDURATION /*duration*/)
{
  return XSTATUS_ERROR;
}

PUBFUNC XSTATUS XSETUP_GetGracePeriod (_out_ XDURATION * /*pDuration*/)
{
  return XSTATUS_ERROR;
}

PUBFUNC XSTATUS XSETUP_SetReviewBufferDuration (_in_ XDURATION /*duration*/)
{
  return XSTATUS_PARAM_ERROR;
}

PUBFUNC XSTATUS XSETUP_GetReviewBufferDuration (_out_ XDURATION * /*pDuration*/)
{
  return XSTATUS_ERROR;
}

PUBFUNC XSTATUS XSETUP_SetNumAvailableTuners (_in_ XULONG /*num_tuners*/)
{
  return XSTATUS_ERROR;
}

PUBFUNC XSTATUS XSETUP_GetNumAvailableTuners (_in_ XULONG * pNum_tuners)
{
	*pNum_tuners = 1;
	return XSTATUS_OK;
}

PUBFUNC XSTATUS XSETUP_SetEntitlement (_in_ XSETUP_FEATURE feature, _in_ XBOOL isEntitled)
{
	return XSTATUS_ERROR;
}

PUBFUNC XSTATUS XSETUP_SetTimeBeforeRecord (_in_ XDURATION /*duration*/)
{
	return XSTATUS_ERROR;
}

///////////////////////////////  XQUOTA and XKEYWORDS /////////////////////////

/*===========================================================================*/
/** @brief	This function sets pIs_present to XTRUE if quota quota_id is defined.
    @param[in] quota_id     Quota`s identifier
    @param[out] pIs_present  	XTRUE if the quota is present, otherwise XFALSE
    @return #XSTATUS_OK             Upon successful completion.
	@return #XQUOTA_ERR_OUT_OF_RANGE if quota id is outside quota ids range.
    @return Other #XSTATUS value if an error occurred.

	This function will be accessible even if the disk is currently in sleep mode.
*/
PUBFUNC XSTATUS XQUOTA_IsPresent (_in_ XQUOTA_ID quota_id,
                                  _out_ XBOOL* pIs_present    /* \XRPC OUT */ )
{
  /*As this is the part of the XTV App Initialisation we should return OK*/
  return XSTATUS_OK;
}
/*==========================================================================*/

PUBFUNC XSTATUS XQUOTA_GetMaxSizeInKB(XQUOTA_ID /*id*/, XULONG* /*pSize*/)
{
  return XSTATUS_ERROR;
}
PUBFUNC XSTATUS XQUOTA_GetFreeSizeInKB(XQUOTA_ID /*id*/, XULONG* /*pSize*/)
{
  return XSTATUS_ERROR;
}
PUBFUNC XSTATUS XQUOTA_GetUsedSizeInKB(XQUOTA_ID /*id*/, XULONG* /*pSize*/)
{
  return XSTATUS_ERROR;
}
PUBFUNC XSTATUS XQUOTA_GetMaxSizeInSeconds(XQUOTA_ID /*id*/, XDURATION* /*pDuration*/)
{
  return XSTATUS_ERROR;
}
PUBFUNC XSTATUS XQUOTA_GetFreeSizeInSeconds(XQUOTA_ID /*id*/, XDURATION* /*pDuration*/)
{
  return XSTATUS_ERROR;
}
PUBFUNC XSTATUS XQUOTA_GetUsedSizeInSeconds(XQUOTA_ID /*id*/, XDURATION* /*pDuration*/)
{
  return XSTATUS_ERROR;
}

PUBFUNC XSTATUS XQUOTA_UTILS_ConvertKBToSeconds(_in_ XQUOTA_PART_HANDLE id, _in_ XULONG size,
										  		_out_ XDURATION *pDuration)
{
	return XSTATUS_ERROR;

}

PUBFUNC XSTATUS XQUOTA_UTILS_ConvertSecondsToKB(_in_ XQUOTA_PART_HANDLE part, _in_ XDURATION duration,
										  		_out_ XULONG *pSize)
{
	return XSTATUS_ERROR;
}

PUBFUNC XSTATUS XKEYWORDS_Open ( _in_		XKEYWORDS_TABLE		/*keywords_table*/,
                                _in_out_	XKEYWORDS_HANDLE	* /*p_keywords_handle*/,
                                _in_		XCHAR				* /*keywords_name*/)
{
  return XSTATUS_ERROR;
}
PUBFUNC XSTATUS XKEYWORDS_Close ( _in_ XKEYWORDS_HANDLE /*keywords_handle*/)
{
  return XSTATUS_ERROR;
}
PUBFUNC XSTATUS XKEYWORDS_AddKeyword (
			_in_	XKEYWORDS_HANDLE	/*keywords_handle*/,
			_in_	XKEYWORDS_DATA		* /*p_keyword_data*/,
			_out_	XKEYWORDS_KEY		* /*p_keyword_key*/)
{
  return XSTATUS_ERROR;
}
PUBFUNC XSTATUS XKEYWORDS_DeleteKeyword (
			_in_	XKEYWORDS_HANDLE	/*keywords_handle*/,
			_in_	XKEYWORDS_KEY		* /*p_keyword_key*/)
{
  return XSTATUS_ERROR;
}
PUBFUNC XSTATUS XKEYWORDS_GetKeyword (
			_in_	XKEYWORDS_HANDLE	/*keywords_handle*/,
			_in_	XKEYWORDS_KEY		* /*p_keyword_key*/,
			_out_	XKEYWORDS_DATA		* /*p_keyword_data*/)
{
  return XSTATUS_ERROR;
}
PUBFUNC XSTATUS XKEYWORDS_SetFilterSortData(
			_in_ XKEYWORDS_HANDLE		/*keywords_handle*/,
			_in_ XKEYWORDS_FILTER_DATA	* /*p_filter_data*/,
			_in_ XKEYWORDS_SORT_DATA	* /*p_sort_data*/)
{
  return XSTATUS_ERROR;
}
PUBFUNC XSTATUS  XKEYWORDS_FindNextInView (
			_in_  XKEYWORDS_HANDLE	/*keywords_handle*/,
			_in_  XKEYWORDS_KEY		* /*p_prev_keyword_key*/,
			_out_ XKEYWORDS_KEY		* /*p_next_keyword_key*/,
			_out_ XKEYWORDS_DATA	* /*p_next_keyword_data*/)
{
  return XSTATUS_ERROR;
}
/*
PUBFUNC XSTATUS XCATALOG_SetMultiEventPPV (
            _in_    XCATHANDLE ,
		    _in_    XPROGHANDLE ,
			_out_   XDURATION )
{
    return XSTATUS_ERROR;
}
*/

PUBFUNC XSTATUS XINIT_XTV_Shutdown(void)
{
	return XSTATUS_ERROR;
}

PUBFUNC XSTATUS XSCHED_GetNextRecordingInfo(_in_ XCATHANDLE hCatalog,
											_out_ XPROGRAM_ID *pNextProgID,
											_out_ XTIME *pNextTriggerTime)
{
	return XSTATUS_ERROR;
}

PUBFUNC XSTATUS XSETUP_SetMaxSR(_in_ XULONG max_sr)
{
 	return XSTATUS_OK ;
}

PUBFUNC XSTATUS XSETUP_GetMaxSR(_out_ XULONG *max_sr)
{
 	return XSTATUS_OK ;
}

PUBFUNC XSTATUS XSETUP_SetMaxSRforFrontEnd(_in_ XFRONTEND_TYPE type,
                                            _in_ XULONG frontend_max_sr)
{
	return XSTATUS_OK ;
}

PUBFUNC XSTATUS XSETUP_GetMaxSRforFrontEnd (_in_ XFRONTEND_TYPE type,
                                            _out_    XULONG *frontend_max_sr)
{
	return XSTATUS_OK ;
}

PUBFUNC XSTATUS XSETUP_SetTunerReservedForLive(_in_ XBOOL is_tuner_reserved)
{
    return XSTATUS_OK ;
}

PUBFUNC XSTATUS XSETUP_GetTunerReservedForLive(_out_ XBOOL *is_tuner_reserved)
{
    return XSTATUS_OK ;
}

#ifdef FEATURE_MR_DVR_SERVER
/********************************************************************************/
/*************************                            ***************************/
/*************************  ARA Module Related Stubs  ***************************/
/*************************                            ***************************/
/********************************************************************************/
/* When MRDVR server support for DVR Lite Box is enabled the below API calls
   need to be routed via XWRAP API's */
PUBFUNC XSTATUS ARA_RegisterClient(XLONG *pclientID, void *callbackfunction,XULONG grouplist)
{
    return XSTATUS_OK;
}

PUBFUNC XSTATUS ARA_UnRegisterClient(XLONG clientID)
{
    return XSTATUS_OK;
}

PUBFUNC XSTATUS ARA_GetRemoteStreamingClients(ARA_STREAMING_SESSION_INFO *pstreaming_sessions,XULONG *psessions_count)
{
    return XSTATUS_OK;
}
#endif


