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

/*!<
  \Description:
  \Parameters:
  \Returns: status of fatal error if exist , or X_OK
\*===========================================================================*/
#include "rcm.h"
#include "xutils.h"
#include "xca.h"
#include "pscca.h"


PKGFUNC XSTATUS PSC_GetFatalError (void){
	return 0;
}

/*!<
  \Description: Is user entitled to XTV services
  \Parameters:
  \Returns:
\*===========================================================================*/
PUBFUNC XSTATUS PSCCA_IsXTVEntitled(_out_ XBOOL *is_entitled){
	*is_entitled = XTRUE;
	return 0;
}

/*!<
  \Description: set fatal error status and string
				string up to 20 characters
  \Parameters:
  \Returns:
\*===========================================================================*/
PKGFUNC XSTATUS PSC_SetFatalErrorInfo (XSTATUS stat, XSTRING str){
	return 0;
}

/*!<
  \Description: set ca when play starts and stops
  \Parameters:
  \Returns:
\*===========================================================================*/
PUBFUNC XSTATUS PSCCA_Play  (XCATHANDLE cat_handle,
							XPROGHANDLE prog_handle,
							XCONNECTION play_xcon,
							XBOOL is_start){
	return 0;
}

/** @brief	This function is used to get the part of type id on the device 
	referenced by devID.
    @param[in] devHandle     Handle of the device
    @param[in] id     Quota type identifier
    @param[out] part Reference to quota part if present
    @return #XSTATUS_OK             Upon successful completion.
	@return #XSTATUS_ERROR if the part doesn't exist
*/
PUBFUNC XSTATUS XQUOTA_GetPartHandle(_in_ XDEVMAN_LOGICAL_DEVICE_HANDLE devHandle,
									_in_ XQUOTA_ID id,
									_out_ XQUOTA_PART_HANDLE *part  /* \XRPC OUT */ ){
	return 0;
}

/** @brief	This function is used to get the device handle of the named part 
    @param[in] part Handle of the quota part
    @param[out] devHandle Reference to the device handle
    @return #XSTATUS_OK    Upon successful completion.
	@return #XSTATUS_ERROR if the part doesn't exist
*/
PUBFUNC XSTATUS XQUOTA_GetPartDeviceHandle(_in_ XQUOTA_PART_HANDLE part,
										_out_ XDEVMAN_LOGICAL_DEVICE_HANDLE *devHandle  /* \XRPC OUT */ ){
	return 0;
}

/** @brief Check whether there is enough space in the quota to initiate a recording.
  *	Note: this number is checked when initiating the recording and is much smaller 
  * than the size that makes the PSC notify EPG about disk conflict.
  * @param[in] part Handle of quota part
  * @param[out] is_allowed Return whether recording is allowed or no.
  * @returns XSTATUS
  */
PUBFUNC XSTATUS XQUOTA_IsRecordingAllowed (	_in_ XQUOTA_PART_HANDLE part,
											_out_ XBOOL *pIsAllowed){
	return 0;
}

/** @brief check whether is enough space on the disk on the current moment
  * @param[in] part Handle of quota part
  * @returns XSTATUS
  */
PUBFUNC XSTATUS XQUOTA_Check(void){
	return 0;
}

/** @brief     Retrieves the size of the free space in the quota (in KB).
    @param[in] id 		The identifier for the quota part.
    @param[out] pSize 		The Free size of the quota (in KB).
    @return #XSTATUS_OK             Upon successful completion.
	@return #XQUOTA_ERR_OBSOLETE_PART Quota part is no longer available.
	@return #XQUOTA_ERR_OUT_OF_RANGE Quota part is illegal
    @return #XQUOTA_ERR_OVER_SIZE    Quota part contains more content than its size.
    @return Other #XSTATUS value An error occurred.
    @see  XQUOTA_GetFreeSizeInSeconds()
*/
PUBFUNC XSTATUS XQUOTA_GetFreeSizeInKB(_in_ XQUOTA_PART_HANDLE id,
				       _out_ XULONG* pSize                                    /* \XRPC OUT */ ){
	return 0;
}

/**  @brief Returns trigger time for a given program.
  *
  *  @param[in] prog_id Identifier of program to get triggering time for 
  *  @param[out] trigger_time Time, when this program needs to be triggered by the scheduler {SIZECONST(1)}
  *
  *  @return XSTATUS_OK if succeded, another status code otherwise 
  *
  *  @see SCHEDULER_GetNextRecordingInfo
  */
PUBFUNC XSTATUS SCHEDULER_GetProgramTriggerTime (_in_ XPROGRAM_ID prog_id,
											_out_ XTIME *trigger_time){
	return 0;
}

/**  @brief Requires from the scheduler to retry recording for a given program
  *
  *  @param[in] prog_id Identifier of program to retry recording
  *
  *  @return XSTATUS_OK if succeded, another status code otherwise 
  */
PUBFUNC XSTATUS SCHEDULER_RetryRecording( _in_ XPROGRAM_ID prog_id)
{
	return 0;
}
/**  @brief Enables/Disables the scheduler's activity
  *
  *  Disabled scheduler does not perform required operations for programs when 
  *  their time arrives
  *
  *  @param[in] new_value If given parameter is XTRUE, the scheduler stops program execution,
  *  if the parameter is XFALSE then the schedulers activates the program execution
  *
  *  @return XSTATUS_OK if succeded, another status code otherwise 
  *
  *  @see SCHEDULER_GetIsSchedulerDisabled
  */
PUBFUNC XSTATUS SCHEDULER_SetIsSchedulerDisabled( _in_ XBOOL new_value){
	return 0;
}

/**  @brief Updates the scheduler task
  *
  *  Update the scheduler - remove old task and sets the new one the most appropriate at the moment
  *  NOTE: must be called in a locked session
  *
  *  @return XSTATUS_OK if succeded, another status code otherwise 
  *
  *  @see SCHEDULER_UpdateSort
  */
PUBFUNC XSTATUS SCHEDULER_Update (void){
	return 0;
}

PUBFUNC XSTATUS XCA_MonitorService (XCONNECTION play_xcon, XBOOL isStart _in_, XBOOL isManualRecord _in_, XBOOL is_recording _in_, XCA_HANDLE_TYPE xcaHandle _in_)
{
	return 0;
}