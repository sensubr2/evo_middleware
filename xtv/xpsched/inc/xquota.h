/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Purpose: 

  ===========================================================================
  VSS file:    $Workfile: xquota.h $    $Revision: 4 $
  VSS last change:    $Author: Rnimrod $    $Date: 6/03/04 7:22p $    $Modtime: 6/03/04 7:18p $
  
\*****************************************************************************/


#ifndef XQUOTA_H
#define XQUOTA_H

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */

#include "x37_psched.h"
#include "xquota_common.h"
#include "xquota_utils.h"
#include "xtvser_common.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#define MSG_XQUOTA_PART			info.l[0]
#define MSG_XQUOTA_ACTUAL_SIZE	info.l[1]

#define XQUOTA_FOR_REVIEW_BUFFER	XQUOTA_ID_USER

#define DEFAULT_XQUOTA_TIMER (30 * MILI_PER_SEC) /* 30 seconds*/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
/** @brief initializes XQUOTA module
  * @returns XSTATUS
  */
PUBFUNC XSTATUS XQUOTA_Init(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief terminates XQUOTA module
  * @returns XSTATUS
  */
PUBFUNC XSTATUS XQUOTA_Term(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief display info about quotas
  * @returns XSTATUS
  */
PUBFUNC XSTATUS XQUOTA_Display(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief check whether is enough space on the disk on the current moment
  * @param[in] part Handle of quota part
  * @returns XSTATUS
  */
PUBFUNC XSTATUS XQUOTA_Check(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Gets current limit of the quota for recording
  * @param[in] part Handle of quota part
  * @param[out] limit Current limit for the quota in KB
  * @returns XSTATUS
  * @returns XQUOTA_ERR_INVALID_PARAMS if a quota id is not present
  */
PUBFUNC XSTATUS XQUOTA_GetWarningLimit(	_in_ XQUOTA_PART_HANDLE part,
										_out_ XULONG* pLimit);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Computes limit according to program bitrate, and disk limit
  * @param[in] cat_handle Catalog handle
  * @param[in] prog_handle Program handle
  * @param[out] pLimitPerProgram Warning limit for the quota part per one program
  * @returns XSTATUS
  */
PUBFUNC XSTATUS XQUOTA_GetLimitPerProgram(_in_ XCATHANDLE cat_handle,
										  _in_ XPROGHANDLE prog_handle,
										  _out_ XULONG *pLimitPerProgram);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Check whether there is enough space in the quota to initiate a recording.
  *	Note: this number is checked when initiating the recording and is much smaller 
  * than the size that makes the PSC notify EPG about disk conflict.
  * @param[in] part Handle of quota part
  * @param[out] is_allowed Return whether recording is allowed or no.
  * @returns XSTATUS
  */
PUBFUNC XSTATUS XQUOTA_IsRecordingAllowed (	_in_ XQUOTA_PART_HANDLE part,
											_out_ XBOOL *pIsAllowed);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Searches to which quota part the program refers 
  * @param[in] prog_id program ID
  * @param[out] part Handle of quota part
  * @returns XSTATUS
  */
PUBFUNC XSTATUS XQUOTA_GetQuotaByProgramInternal(_in_ XPROGRAM_ID prog_id, 
												 _out_ XQUOTA_PART_HANDLE *part);
/*===========================================================================*/


/*===========================================================================*/
/** @brief Receives notification of device activate or deactivate from devman
  * @param[in] msg Pointer to the message structure 
  * @param[out] b_used Is not 'b' used
  * @returns XSTATUS
  */
PUBFUNC XSTATUS XQUOTA_ReceiveMessage (XMSG *msg, XBOOL *b_used);
/*===========================================================================*/

/*===========================================================================*/
/**  @brief Sets time interval between disk monitorings
  *
  *  @param[in] newTimeOffset Interval in seconds, which is when QUOTA will 
  *    recalculate the quota usages
  *
  *  @return XSTATUS_OK if succeded, another status code otherwise 
  */
PUBFUNC XSTATUS XQUOTA_SetMonitoringTimeInterval(XDURATION newTimeOffset);
/*===========================================================================*/


#ifdef XTVSER_FEATURE_HDD_EXTENDER

/*===========================================================================*/
/**  @brief Activate/Deactivate an eHDD device
  *
  *  @param[in] devicehandle
  *  @param[in] device state
  *
  *  @return XSTATUS_OK if succeded, another status code otherwise 
  */
PUBFUNC XSTATUS XQUOTA_SetDeviceActiveState(_in_ XDEVMAN_LOGICAL_DEVICE_HANDLE DeviceHandle, _in_ XBOOL DeviceReady);

/*===========================================================================*/

/*===========================================================================*/

/*!<
  @brief Register xquota client for configuring monitor events.
  *  @param[in] clientname
  *  @param[in] client specific data
  *  @param[in] cb_func
  *  @param[out] client_id 
  *
  *  @return XSTATUS_OK if succeded, another status code otherwise 
  */

PUBFUNC XSTATUS XQUOTA_RegisterClient(_in_ char* client_name, _in_ void* client_data, _in_ MonitorCallback callback, _out_ XULONG* client_id);
/*===========================================================================*/

/*===========================================================================*/

/*!<
  @brief Unregister xquota client for configuring monitor events.
  *  @param[in] client_id
  *
  *  @return XSTATUS_OK if succeded, another status code otherwise
  */

PUBFUNC XSTATUS XQUOTA_UnregisterClient(_in_ XULONG client_id);
/*===========================================================================*/

/*===========================================================================*/

/*!<
  @brief Enable/disble the requested event monitoring for a part.
  *  @param[in] client_id
  *  @param[in] monitoring part details
  *
  *  @return XSTATUS_OK if succeded, another status code otherwise 
 */ 
PUBFUNC XSTATUS XQUOTA_MonitorPart(_in_ XULONG client_id, _in_ XQUOTA_MONITOR_PART* monitor_part);
/*===========================================================================*/

#endif

/*===========================================================================*/
/**  @brief Notifies Xquota that device is going to disconnected
  *
  *  @param[in] hDevice the device handle
  *  @param[in] reason
  *  @param[in] cb_func
  *  @param[in] compTag
  *
  *  @return XSTATUS_OK if succeded, another status code otherwise 
  */
PUBFUNC XSTATUS XQUOTA_StopDeviceActivity(XDEVMAN_LOGICAL_DEVICE_HANDLE	hDevice,
										  XSTOP_DEVICE_REASON reason,
										  XINIT_STOP_DEVICE_CALLBACK cb_func,
										  XULONG compTag);
/*===========================================================================*/

/*===========================================================================*/
/**  @brief Commands Xquota to enter LIVE/PVR mode.
  *         This API will be called after for each device the was a call to
  *			XQUOTA_StopDeviceActivity, and thus nothing needs to be done here.
  *
  *  @param[in] mode LIVE/PVR mode.
  *  @param[in] action PREPARE/RUN.
  *  @param[in] cb_func
  *  @param[in] compTag
  *
  *  @return XSTATUS_OK if succeded, another status code otherwise 
  */
PUBFUNC XSTATUS XQUOTA_EnterMode(XSYSTEM_MODE_BITMASK mode,
								 XSYSTEM_MODE_ACTION action,
								 XINIT_CHANGE_MODE_CALLBACK cb_func,
								 XULONG compTag);
/*===========================================================================*/

/*===========================================================================*/
/**  @brief Used by XTV Services to notify the XQuota module that time from stream is available
  *
  *  After the time is arrived we have reliable time in the STB. 
  *  The function starts the quotas space monitoring based on internal timer
  *
  *  @return XSTATUS_OK if succeded, another status code otherwise 
  */
PUBFUNC XSTATUS XQUOTA_TimeArrived (void);
/*===========================================================================*/

#endif

