
/*****************************************************************************\
Copyright (c) NDS Limited 2005

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/
/*****************************************************************************\
 \Purpose: for interaction between ATMLIB and it's sub components
\*****************************************************************************/

#ifndef _ATMLIB_COMMON_H_
#define _ATMLIB_COMMON_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include "nds/xstd.h"
#include "system_common.h"

/* project include files */
#include "atm_common.h"
#include "atm_internal.h"
#include "atm_api.h"

#ifdef __cplusplus
extern          "C" {
#endif

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
typedef enum ATMLIB_IF_INT_ID_
{
	E_ATMLIB_IF_INT_ID_DPG  = E_ATM_IF_ID_LAST + 1,
	E_ATMLIB_IF_INT_ID_DPE,
	E_ATMLIB_IF_INT_ID_CAMPMAN,
    E_ATMLIB_IF_INT_ID_MPL_CAT_API,
    E_ATMLIB_IF_INT_ID_MPL_PS,			/* ATMLIB_MPL_PROFILE_STORAGE_H */
    E_ATMLIB_IF_INT_ID_MPL_DISK_MAN,		
    E_ATMLIB_IF_INT_ID_MPL_CONTENT_API,
	E_ATMLIB_IF_INT_ID_MPL_PM, 			/*ATMLIB_MPL_PROFILE_MESSAGE_H*/
	E_ATMLIB_IF_INT_ID_MPL_REPORT,
	E_ATMLIB_IF_INT_ID_MPL_BLACKLIST,
    E_ATMLIB_IF_INT_ID_LAST,
} ATMLIB_IF_INT_ID;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
/**  @brief To be called upon run-level request completion
  *
  *  @param[in] run_level_request 		run level request
  *  @param[in] comp_handle				The sub component handle 
  *  @param[in] status					ATM_STATUS_OK if completed successfully
  *  
  *  @return None
*/
void ATMLIB_NotifyRunLevelChanged(ATM_RUN_LEVEL_REQUEST_STATE	run_level_request, 
                                  uint8_t sub_comp_handle, 
                                  SYSTEM_STATUS return_status);
/*===========================================================================*/
            
/*===========================================================================*/
/**
 * @brief Whether evaluate data rules request has been aborted by the client
 * 
 * @param[in] playlist_handle 					handle of playlist
 *
 * @retval  #ATM_STATUS_OK				function has successfully been terminated
  * @retval  #ATM_STATUS_ERROR       			general error
 *
*/
bool ATMLIB_API_IsRulesDataEvaluationAborted(ATM_COMMON_HANDLE playlist_handle);
/*===========================================================================*/

/*===========================================================================*/
/**
 * @brief Notify that evaluation of rules data has been completed 
 *  To be called always (because client calling this API will need to release resources) :
 * 	(1) when successfully completed evaluating data rules 
 * 	(2) request has been aborted
 *  (3) an error has occured during the process
 * 
 * @param[in] phPlaylist 						handle of playlist
 * @param[in] state 						request state
*/
SYSTEM_STATUS ATMLIB_API_NotifyEvalRulesDataCompletion(ATM_COMMON_HANDLE playlist_handle,
												   ATM_COMMON_REQUEST_STATE request_state);
/*===========================================================================*/  

/*===========================================================================*/
/**
 * @brief Notify that campman state change is completed
 *
 * @param[in] state :                       requested state
*/
void ATMLIB_API_NotifyCampmanEnableStateCompleted(bool state);

/*===========================================================================*/

/*===========================================================================*/
/** @brief  Returns whether to check for empty metadata, i.e. empty camiagn manifest
            zero ADTs, and zero TPTs.
    @return None
*/
bool ATMLIB_GetEmptyMetadataCheckState(void);
/*===========================================================================*/



#ifdef __cplusplus
}
#endif
      
#endif      /* _ATMLIB_COMMON_H_ */

