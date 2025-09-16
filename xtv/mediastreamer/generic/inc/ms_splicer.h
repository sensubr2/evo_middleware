/*
  Copyright (c) NDS Limited 2005

  P R O P R I E T A R Y  & C O N F I D E N T I A L

  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  NDS Limited and may not be used except in accordance with the terms
  of the licence that you have entered into with NDS Limited.
  Use of this material without an express licence from NDS Limited
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.
*/

/**
 * @brief Defines function to be used in MediaStreamer only in Fusion 
 *
 */

#ifndef MS_SPLICER_H_
#define MS_SPLICER_H_

#include "msm_splicer.h"

/*===========================================================================*/
/**  @brief Inits MediaStreamer's APIs for Fusion
 *
 *  @return MS_STATUS_OK upon successful completion
 *  @return MS_STATUS_ERROR on any error
 */
/*===========================================================================*/
SYSTEM_STATUS MS_SPLICER_Init(void);

/*===========================================================================*/
/**  @brief Terminate MediaStreamer's APIs for Fusion
 *
 *  @return #MS_STATUS_OK upon successful completion
 *  @return #MS_STATUS_ERROR on any error
 */
/*===========================================================================*/
SYSTEM_STATUS MS_SPLICER_Term(void);

/*===========================================================================*/
/** 
 * @brief Removes a substitution splice point in MS. 
 * @pre the switch points must not be from or to the current item.
 * 
 * @param[in] main_asset_mcon The main asset mcon of the substitution
 * @param[in] from_playlist_entry_id the from playlist entry id to identify the switch point
 * @param[in] to_playlist_entry_id the to playlist entry id to identify the switch point
 * 
 * @return #MSM_SPLICER_STATUS_OK If successful
 * @return #MSM_SPLICER_STATUS_ERROR In case of failure
 * 
 * @temporal synchronous, immediate
 */
/*===========================================================================*/
SYSTEM_STATUS MS_SPLICER_CancelSwitchPointDef(MCM_MEDIACONN_HANDLE main_asset_mcon, 
					      uint32_t             from_playlist_entry_id, 
					      uint32_t             to_playlist_entry_id); 

/*===========================================================================*/
/** @brief  halt a connection. Calling this function will stop injecting current 
 *          asset, and will stop decoding video and audio. After calling this 
 *          function, no SPLICE event (switching between assets) will be sent.
 *
 *  @return #MS_STATUS_OK upon successful completion
 *  @return #MS_STATUS_ERROR on any error
 */
/*===========================================================================*/
SYSTEM_STATUS MS_SPLICER_Halt(MCM_MEDIACONN_HANDLE main_asset_mcon,
                              MSM_SPLICER_HALT_CALLBACK halt_callback,
                              const void *p_private_data); 
/*===========================================================================*/
/** @brief  resumes injecting and decoding. Will start at the asset which 
 *          is defined by the switch point definitions that were received. 
 *
 *  @return #MS_STATUS_OK upon successful completion
 *  @return #MS_STATUS_ERROR on any error
 */
/*===========================================================================*/
SYSTEM_STATUS MS_SPLICER_Resume(MCM_MEDIACONN_HANDLE main_asset_mcon); 

/*===========================================================================*/
/** @brief  register the event listener callback, for splice events. 
 *
 *  @return #MS_STATUS_OK upon successful completion
 *  @return #MS_STATUS_ERROR on any error
 */
/*===========================================================================*/
SYSTEM_STATUS MS_SPLICER_RegisterEventListener(MSM_SPLICER_EVENT_LISTENER event_listener); 

/** 
 * @brief Add substitution splice point to MS. 
 * @pre all connection in switch def are open
 * 
 * @param[in] main_asset_mcon The main asset mcon of the substitution
 * @param[in] p_switch_point_def Swich point definition and params
 * 
 * @return #MSM_SPLICER_STATUS_OK If successful
 * @return #MSM_SPLICER_STATUS_ERROR In case of failure
 * 
 * @temporal synchronous, immediate
 */
SYSTEM_STATUS MS_SPLICER_SwitchPointDef(
    MCM_MEDIACONN_HANDLE           main_asset_mcon,
    MSM_SPLICER_SWITCH_DEFINITION *p_switch_point_def); 

/** 
 * @brief Resets a substitution session. 
 * @pre substitution session is closed.
 * 
 * @param[in] main_asset_mcon The main asset mcon of the substitution
 * 
 * @return #MSM_SPLICER_STATUS_OK If successful
 * @return #MSM_SPLICER_STATUS_ERROR In case of failure
 * 
 * @temporal synchronous, immediate
 */

SYSTEM_STATUS MS_SPLICER_SubstitutionReset(MCM_MEDIACONN_HANDLE main_asset_mcon); 

/** 
 * @brief Checks if a splice def that will be given in a certain packet and position 
 *        is too late, or it may be valid.
 * @pre substitution session is closed.
 * 
 * @param[in] main_asset_mcon The main asset mcon of the substitution
 * @param[in] from_playlist_entry_id the from playlist entry id to identify the switch point
 * @param[in] to_playlist_entry_id the to playlist entry id to identify the switch point
 * @param[in] shrec_msec_position the position of the splice point to check
 * @param[in] shrec_packet_number the packet number of the splice point to check
 * @param[in] callback the callback to call 
 * 
 * @return #MSM_SPLICER_STATUS_OK If successful
 * @return #MSM_SPLICER_STATUS_ERROR In case of failure
 * 
 * @temporal synchronous, immediate
 */
SYSTEM_STATUS MS_SPLICER_IsSwitchPointDefTooLate(MCM_MEDIACONN_HANDLE             main_asset_mcon,
						 uint32_t                         from_playlist_entry_id,
						 uint32_t                         to_playlist_entry_id,
						 MSM_SHREC_POSITION_MSEC          shrec_msec_position,
						 MSM_SHREC_POSITION_PACKET_NUM    shrec_packet_number,
						 MSM_SPLICER_IS_TOO_LATE_CALLBACK callback); 


/** 
 * @brief Set the parameters to 
 *        
 * @pre substitution session is closed.
 * 
 * @param[in] main_asset_mcon The main asset mcon of the substitution
 * @param[in] from_playlist_entry_id the from playlist entry id to identify the switch point
 * @param[in] to_playlist_entry_id the to playlist entry id to identify the switch point
 * @param[in] shrec_msec_position the position of the splice point to check
 * @param[in] shrec_packet_number the packet number of the splice point to check
 * @param[in] callback the callback to call 
 * 
 * @return #MSM_SPLICER_STATUS_OK If successful
 * @return #MSM_SPLICER_STATUS_ERROR In case of failure
 * 
 * @temporal synchronous, immediate
 */

SYSTEM_STATUS MS_SPLICER_SetStartLiveInSubstitionParameters(MCM_MEDIACONN_HANDLE     main_asset_mcon,
							    uint32_t                 starting_subst_entry_id,
							    XBOOL                    is_start_subst_offset_valid, 
							    MSM_SHREC_POSITION_MSEC  shrec_msec_position); 


#endif  /* MS_SPLICER_H_ */




