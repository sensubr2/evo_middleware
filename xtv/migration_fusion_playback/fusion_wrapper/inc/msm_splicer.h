/* 
   Copyright (c) NDS Limited 2011 
   P R O P R I E T A R Y  & C O N F I D E N T I A L 
   The copyright of this code and related documentation together with 
   any other associated intellectual property rights are vested in 
   NDS Limited and may not be used except in accordance with the terms 
   of the licence that you have entered into with NDS Limited. 
   Use of this material without an express licence from NDS Limited 
   shall be an infringement of copyright and any other intellectual 
   property rights that may be incorporated with this material. 
*/

/** @addtogroup msm_substitution msm_substitution
 * @{
 */
/**
 * 
 * @file   msm_substitution.h
 * @author Netanel Lipschuitz, Keren Tal
 * @date   Tue Dec 28 14:17:53 2010
 * 
 * @brief  MSM SPLICER API for AdSmart substitution splicing
 * 
 */

#ifndef MSM_SPLICER_H
#define MSM_SPLICER_H

/*****************************************************************************\
 \Include files								    
 \*****************************************************************************/
/* system include files */							    

/* project include files */						    
#include "msm_common.h"
#include "msm_types.h"
#include "nds/xstd.h"	   /* for xint64_t */
#include "mcm_mediaconn.h" /* for MCM_MEDIACONN_HANDLE */
#include "systemtime.h" /* for SYSTEMTIME_TIMEDATE */ 
/*****************************************************************************\
\Definitions								    
\*****************************************************************************/
#define MSM_SPLICER_INVALID_ENTRY_ID                 0xFFFFFFFF

/** @brief MSM_SPLICER_STATUS different values */
enum MSM_SPLICER_STAT_VAL
{
    MSM_SPLICER_STAT_VAL_OK = 0,
    MSM_SPLICER_STAT_VAL_OUT_PTS_TIMEOUT, 
    MSM_SPLICER_STAT_VAL_IN_PTS_TIMEOUT, 
    MSM_SPLICER_STAT_VAL_ERROR,
};

/* @brief return status for MSM_SPLICER */
#define MSM_SPLICER_STATUS_OK	(SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_SPLICER_IF_ID, SEVERITY_NONE, MSM_SPLICER_STAT_VAL_OK))	/*!< @brief Success status */
#define MSM_SPLICER_STATUS_OUT_PTS_TIMEOUT (SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_SPLICER_IF_ID, SEVERITY_SEVERE, MSM_SPLICER_STAT_VAL_OUT_PTS_TIMEOUT))	/*!< @brief Out PTS timeout status */
#define MSM_SPLICER_STATUS_IN_PTS_TIMEOUT (SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_SPLICER_IF_ID, SEVERITY_SEVERE, MSM_SPLICER_STAT_VAL_IN_PTS_TIMEOUT))	/*!< @brief In PTS timeout status */
#define MSM_SPLICER_STATUS_ERROR	(SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_SPLICER_IF_ID, SEVERITY_SEVERE, MSM_SPLICER_STAT_VAL_ERROR)) /*!< @brief General failure status */

/*
  @brief MSM_SPLICER_TRANSITION_POINT_DATA_TYPE bitmask identifying the data
  supplied in the transition point definition
 */
typedef enum MSM_SPLICER_TRANSITION_POINT_DATA_TYPE_TAG
{
    MSM_SPLICER_TRANSITION_POINT_DATA_TYPE_INVALID           = 0x00,
    MSM_SPLICER_TRANSITION_POINT_DATA_TYPE_PTS               = 0x01,
    MSM_SPLICER_TRANSITION_POINT_DATA_TYPE_PACKET_NUMBER     = 0x02,
    MSM_SPLICER_TRANSITION_POINT_DATA_TYPE_VFILE_TIME_OFFSET = 0x04,
    MSM_SPLICER_TRANSITION_POINT_DATA_TYPE_SHREC_TIME_OFFSET = 0x08,
	MSM_SPLICER_TRANSITION_POINT_DATA_TYPE_IS_ESTIMATED_PACKET_TIME  = 0x10,
    MSM_SPLICER_TRANSITION_POINT_DATA_TYPE_LAST                      = 0x20
} MSM_SPLICER_TRANSITION_POINT_DATA_TYPE;

#define MSM_SHREC_POSITION_MSEC xint64_t
#define MSM_SHREC_POSITION_PACKET_NUM xint64_t
#define MSM_PTS xint64_t
/** @brief defines a switch point*/
typedef struct MSM_SPLICER_TRANSITION_POINT_DEFINITION_TAG
{
    MSM_PTS                                pts;			/*!< @brief The in or out PTS of the switch point */
    MSM_VFILE_POSITION		               vfile_msec_position;	/*!< @brief offset in milli seconds in the vfile of the switch point*/
    MSM_SHREC_POSITION_MSEC                shrec_msec_position;	/*!< @brief Absolute position in SHREC of the switch point */
    MSM_SHREC_POSITION_PACKET_NUM          shrec_packet_number;	/*!< @brief The packet number of the switch point*/
    MSM_SPLICER_TRANSITION_POINT_DATA_TYPE data_type_bitmask; /*!< @brief Defines which of the above fields has a legal value */
    bool                                   is_estimated_packet_time;  /*!< @brief states if the time was estimated */
} MSM_SPLICER_TRANSITION_POINT_DEFINITION;

/** @brief The switch data definition*/
typedef struct MSM_SPLICER_SWITCH_DEFINITION_TAG
{
    uint32_t				    from_playlist_entry_id;/*!< @brief The outgoing entry id in playlist 
								   (for reverse MSM will use this as the incoing)*/
    uint32_t				    to_playlist_entry_id;  /*!< @brief The incoming entry id in playlist 
								     (for reverse MSM will use this as the outgoing)*/
    MCM_MEDIACONN_HANDLE		    from_mcon;		   /*!< @brief The outgoing mcon 
								   (for reverse MSM will use this as the incoing)*/
    MCM_MEDIACONN_HANDLE		    to_mcon;		   /*!< @brief The incoming mcon 
								     (for reverse MSM will use this as the outgoing)*/
    MSM_SPLICER_TRANSITION_POINT_DEFINITION from_transition_point; /*!< @brief The out-point of the switch
								     (for reverse MSM will use this as the in-point)*/
    MSM_SPLICER_TRANSITION_POINT_DEFINITION to_transition_point;   /*!< @brief The in-point of the switch
								    (for reverse MSM will use this as the out-point)*/
    MSM_SPLICER_TRANSITION_POINT_DEFINITION main_transition_point; /*!< @brief The underlying out-point in the main asset 
								    (in case of main to ad transition it will have the 
								    same values as from_transition_point)*/
    MSM_SPLICER_TRANSITION_POINT_DEFINITION to_asset_estimated_end_transition_point;   /*!< @brief  The estimated transition point to main from the "to" asset, 
											                                                if the "to" asset is an ad. Only duration should be
											                                                given here. */
    MSM_SPLICER_TRANSITION_POINT_DEFINITION from_asset_estimated_start_transition_point;	/*!< @brief The estimated transition point to main from the "from" asset, 
											                                                if the "from" asset is an ad. Only duration should be
											                                                given here. */     
} MSM_SPLICER_SWITCH_DEFINITION;

/** @brief The switch notification */
typedef struct MSM_SPLICER_SWITCH_NOTIFICATION_DATA_TAG
{
    uint32_t		 from_playlist_entry_id; /*!< @brief The entry id in playlist that was switched out*/
    uint32_t		 to_playlist_entry_id;	 /*!< @brief The entry id in playlist that was switched in*/
    MCM_MEDIACONN_HANDLE from_mcon;		 /*!< @brief The outgoing mcon */
    MCM_MEDIACONN_HANDLE to_mcon;		 /*!< @brief The incoming mcon */
    int32_t		 speed;			 /*!< @brief The speed while doing the trasition */
    /* TBD currently we will notify only about the switch, 
       once we will have requirements to add more data we will add it */
} MSM_SPLICER_SWITCH_NOTIFICATION_DATA;

typedef enum _MSM_SPLICER_EVENT 
{
	MSM_SPLICER_EVENT_INVALID = 0, 
	MSM_SPLICER_EVENT_START_DISPLAYING_ASSET,  /*!< @brief This is relevant for all displayed assets except starting live with live - live start event is out of MS hands.
	                                                       this event will be raised only if the start of displaying the asset was not because of splice or set position */ 
	MSM_SPLICER_EVENT_STOP_DISPLAYING_ASSET,   /*!< @brief This is relevant for all displayed assets except stopping live in live - live stop event is out of MS hands.
                                                      this event will be raised only if the stop of displaying the asset was not because of splice or set position */ 
	MSM_SPLICER_EVENT_SET_POSITION,            /*!< @brief raised in set position event.*/
	MSM_SPLICER_EVENT_SPLICE,                  /*!< @brief raised in splice event.*/
	MSM_SPLICER_EVENT_SPEED_CHANGE,            /*!< @brief raised in speed change event.*/ 
	MSM_SPLICER_EVENT_MISSED,                  /*!< @brief raised when a switch that was defined by estimation was performed.*/ 
	MSM_SPLICER_EVENT_TOO_LATE,                /*!< @brief raised when a switch definition arrived too late and can not be performed.*/  
	MSM_SPLICER_EVENT_TOO_CLOSE_TO_LIVE,       /*!< @brief raised when a switch definition of start live in substitution arrived too close to subst end, or even after the end, and thus 
                                                           start live in substitution scenario can not be completed. */  
	MSM_SPLICER_EVENT_LAST, 
} MSM_SPLICER_EVENT; 

typedef struct _MSM_ASSET_INFORMATION
{
	uint32_t               displayed_playlist_entry_id;    /*!< @brief   The displayed playlist entry id */
	MCM_MEDIACONN_HANDLE   media_connection;               /*!< @brief   The xcon of the playlist entry id*/
	xint64_t               position_in_entry;              /*!< @brief   The position relative to the playlist entry id */
    xint64_t               abs_main_position_in_entry;     /*!< @brief   The position relative to the main entry */
} MSM_ASSET_INFORMATION;

typedef struct _MSM_SWITCH_POINT_DEF_ID
{
	uint32_t              to_playlist_entry_id;	             
	uint32_t              from_playlist_entry_id;	         
} MSM_SWITCH_POINT_DEF_ID; 

typedef struct _MSM_SPLICER_EVENT_PARAMS_SINGLE_ASSET
{
     MSM_ASSET_INFORMATION current_asset; 
} MSM_SPLICER_EVENT_PARAMS_SINGLE_ASSET;

typedef struct _MSM_SPLICER_EVENT_PARAMS_MULTI_ASSET
{
     MSM_ASSET_INFORMATION current_asset; 
     MSM_ASSET_INFORMATION previous_asset; 
} MSM_SPLICER_EVENT_PARAMS_MULTI_ASSET;

typedef struct _MSM_SPLICER_EVENT_PARAMS_SPEED_CHANGE
{
    MSM_ASSET_INFORMATION current_asset;
    int32_t               new_speed; 
} MSM_SPLICER_EVENT_PARAMS_SPEED_CHANGE;

typedef struct _MSM_SPLICER_EVENT_PARAMS_TOO_LATE
{
    MSM_SWITCH_POINT_DEF_ID too_late_switch_point_def_id;  
} MSM_SPLICER_EVENT_PARAMS_TOO_LATE;

typedef union _MSM_SPLICER_EVENT_PARAMS_UNION 
{
	MSM_SPLICER_EVENT_PARAMS_SINGLE_ASSET  start_displaying_asset_params; 
	MSM_SPLICER_EVENT_PARAMS_SINGLE_ASSET  stop_displaying_asset_params;
	MSM_SPLICER_EVENT_PARAMS_MULTI_ASSET   set_position_params; 
	MSM_SPLICER_EVENT_PARAMS_MULTI_ASSET   splice_params; 
	MSM_SPLICER_EVENT_PARAMS_MULTI_ASSET   missed_params;                  
	MSM_SPLICER_EVENT_PARAMS_SPEED_CHANGE  speed_change_params; 
	MSM_SPLICER_EVENT_PARAMS_TOO_LATE      too_late_params ;
} MSM_SPLICER_EVENT_PARAMS_UNION; 
	
typedef struct _MSM_SPLICER_EVENT_MESSAGE 
{
    /* the following will be sent at every notification */
    MSM_SPLICER_EVENT     event_type;                                /*!< @brief    event type */
    MCM_MEDIACONN_HANDLE  main_asset_media_connection;               /*!< @brief    main asset media connection for the displayed asset*/
    int32_t               speed;                                     /*!< @brief    current speed of the displayed asset   */
    SYSTEM_STATUS         event_status;                              /*!< @brief    status - relevant only for SPLICE events*/  
    uint32_t              milliseconds;                              /*!< @brief    millisec of time stamp of the event in SYSTEMTIME_GetTimeMillis*/
    SYSTEMTIME_TIMEDATE   systemtime;                                /*!< @brief    system time of time stamp of the event in SYSTEMTIME_GetTimeMillis*/	
	
    /* This union holds the parameters for each of the defined event types*/ 
	MSM_SPLICER_EVENT_PARAMS_UNION u;
	
    /* requested values  */
	uint32_t              cur_displayed_playlist_entry_id;           /*!< @brief    deprecated the current displayed playlist entry id  as defined in the switch point definition */
    MCM_MEDIACONN_HANDLE  cur_media_connection; 	                 /*!< @brief    deprecated the current displayed media connection                                             */
    xint64_t              position_in_cur_entry;                     /*!< @brief    deprecated position is given in milliseconds relative to current asset. If live is the asset of relevant entry, position will be zero*/
    
    /* the following entries (previous displayed asset) are used in SET_POSITION and SPLICE */
    uint32_t              previous_displayed_play_list_entry_id;     /*!< @brief    deprecated the previous playlist entry id that was displayed   */
    MCM_MEDIACONN_HANDLE  previous_media_connection;                 /*!< @brief    deprecated the previous media connection that was displayed    */ 
    xint64_t              position_in_prev_entry;                    /*!< @brief    deprecated position in milli of the previously displayed asset. If live is the asset of relevant entry, position will be zero */ 

	/* The too late switch point id   */
	uint32_t              to_playlist_entry_id_too_late;	         /*!< @brief    deprecated to playlist entry id of the switch point that was too late */ 
	uint32_t              from_playlist_entry_id_too_late;	         /*!< @brief    deprecated from playlist entry id of the switch point that was too late */ 
	
    /* These will be sent at each notification  */    
} MSM_SPLICER_EVENT_MESSAGE ; 
	
/** 
 * @brief Callback definition, MSM notifies when halt has ended
 * @pre MSM_SPLICER_Halt was called.
 *
 * @temporal synchronous, immediate
 */
typedef void (*MSM_SPLICER_HALT_CALLBACK)(MCM_MEDIACONN_HANDLE	    main_asset_mcon,
					    SYSTEM_STATUS		           switch_status,
					    const void			          *p_private_data);

/** 
 * @brief Callback definition, MSM notifies result of IsSwitchPointDefTooLate 
 * @pre MSM_SPLICER_IsSwitchPointDefTooLate was called.
 *
 * @temporal synchronous, immediate
 */
						
typedef void (*MSM_SPLICER_IS_TOO_LATE_CALLBACK)(MCM_MEDIACONN_HANDLE	    main_asset_mcon,
                                                 SYSTEM_STATUS		        status,
												 uint32_t                   from_playlist_entry_id, 
 												 uint32_t                   to_playlist_entry_id,
												 int32_t                    speed,
												 bool                       is_too_late); 
/** 
 * @brief A callback which is called for various events related to splicing in MS.
 *
 * @temporal synchronous, immediate
 */
						
typedef void (*MSM_SPLICER_EVENT_LISTENER) (MSM_SPLICER_EVENT_MESSAGE message); 

/*****************************************************************************/
/** @name Public Functions                                                   */
/* @{                                                                        */
/*****************************************************************************/
/*===========================================================================*/
/**  @brief Inits MSM_SPLICER API
  *
  *  @return MSM_SPLICER_STATUS_OK upon successful completion
  *  @return MSM_SPLICER_STATUS_ERROR on any error
  */
/*===========================================================================*/
SYSTEM_STATUS MSM_SPLICER_Init(void);

/*===========================================================================*/
/**  @brief Terminate MSM_SPLICER API
  *
  *  @return #MSM_SPLICER_STATUS_OK upon successful completion
  *  @return #MSM_SPLICER_STATUS_ERROR on any error
  */
/*===========================================================================*/
SYSTEM_STATUS MSM_SPLICER_Term(void);

/*===========================================================================*/
/**  @brief register the event listener callback. The list of event is in the
   *        enum MSM_SPLICER_EVENT.             
  *
  *  @return #MSM_SPLICER_STATUS_OK upon successful completion
  *  @return #MSM_SPLICER_STATUS_ERROR on any error
  */
/*===========================================================================*/
SYSTEM_STATUS MSM_SPLICER_RegisterEventListener(MSM_SPLICER_EVENT_LISTENER event_listener); 

/** 
 * @brief informs MSM that a substitution is about to start on the mcon
 * 
 * @param[in] main_asset_mcon The main asset mcon of the substitution
 * @param[in] mc_type The main asset mcon type whether it is live or playback
 * 
 * @return  #MSM_SPLICER_STATUS_OK If successful
 * @return  #MSM_SPLICER_STATUS_ERROR In case of failure
 * 
 * @temporal synchronous, long
 * @sa MSM_SPLICER_SubstitutionEnd
 */
SYSTEM_STATUS MSM_SPLICER_SubstitutionStart(MCM_MEDIACONN_HANDLE main_asset_mcon,
					    MCM_MEDIACONN_TYPE   mc_type);

/** 
 * @brief informs MSM that a substitution is about to end on the mcon
 * @pre MSM_SPLICER_SubstitutionStart
 * 
 * @param[in] main_asset_mcon The main asset mcon of the substitution
 * 
 * @return #MSM_SPLICER_STATUS_OK If successful
 * @return #MSM_SPLICER_STATUS_ERROR In case of failure
 * 
 * @temporal synchronous, long 
 * @sa MSM_SPLICER_SubstitutionStart
 */
SYSTEM_STATUS MSM_SPLICER_SubstitutionEnd(MCM_MEDIACONN_HANDLE main_asset_mcon);

/** 
 * @brief Add substitution splice point to MSM. 
 * @pre MSM_SPLICER_SubstitutionStart
 * 
 * @param[in] main_asset_mcon The main asset mcon of the substitution
 * @param[in] p_switch_point_def Swich point definition and params
 * @param[in] privateData Client's private data that will be returned with the callback
 * 
 * @return #MSM_SPLICER_STATUS_OK If successful
 * @return #MSM_SPLICER_STATUS_ERROR In case of failure
 * 
 * @temporal synchronous, immediate
 */
SYSTEM_STATUS MSM_SPLICER_SwitchPointDef(MCM_MEDIACONN_HANDLE		main_asset_mcon,
					                     MSM_SPLICER_SWITCH_DEFINITION *p_switch_point_def);

					 
/** 
 * @brief Cancels a substitution point.  
 * 
 * @param[in] main_asset_mcon The main asset mcon of the substitution. 
 * @param[in] from_playlist_entry_id The from playlist item id of the switch point to cancel.
 * @param[in] to_playlist_entry_id The to playlist item id of the switch point to cancel.
 * 
 * @return #MSM_SPLICER_STATUS_OK If successful
 * @return #MSM_SPLICER_STATUS_ERROR In case of failure
 * 
 * @temporal synchronous, immediate
 */
SYSTEM_STATUS MSM_SPLICER_CancelSwitchPointDef(MCM_MEDIACONN_HANDLE		main_asset_mcon,
								         	   uint32_t from_playlist_entry_id,
                                               uint32_t to_playlist_entry_id);

 /** 
 * @brief Resets a substitution session. After calling reset, there will be 
 * no switch points defined. 
 *
 * @param[in] main_asset_mcon The main asset mcon of the substitution
 * 
 * @return #MSM_SPLICER_STATUS_OK If successful
 * @return #MSM_SPLICER_STATUS_ERROR In case of failure
 * 
 * @temporal synchronous, immediate
 */
SYSTEM_STATUS MSM_SPLICER_SubstitutionReset(MCM_MEDIACONN_HANDLE		main_asset_mcon);

 /** 
 * @brief Halts a connection. This will tell Media Streamer to stop the decoding. 
 *
 * @param[in] main_asset_mcon The main asset mcon of the substitution. 
 * @param[in] halt_ended_callback The callback function that notifies halt has ended.  
 * @param[in] p_private_data Private data returned with the registered callback.  
 * 
 * @return #MSM_SPLICER_STATUS_OK If successful
 * @return #MSM_SPLICER_STATUS_ERROR In case of failure
 * 
 * @temporal asynchronous, immediate
 */
  SYSTEM_STATUS MSM_SPLICER_Halt(MCM_MEDIACONN_HANDLE	main_asset_mcon, MSM_SPLICER_HALT_CALLBACK halt_ended_callback, const void *p_private_data);

  /** 
 * @brief Resumes a halted connection. This will tell Media Streamer to start the decoding. 
 *
 * @param[in] main_asset_mcon The main asset mcon of the substitution. 
 * 
 * @return #MSM_SPLICER_STATUS_OK If successful
 * @return #MSM_SPLICER_STATUS_ERROR In case of failure
 * 
 * @temporal synchronous, immediate
 */
  SYSTEM_STATUS MSM_SPLICER_Resume(MCM_MEDIACONN_HANDLE	main_asset_mcon);

  /** 
 * @brief Validates if a switch point definition is not too late. If too late is returned, it is too late for sure
 *        Otherwise, it may or may not be too late. 
 *
 *        Only one such query can be done at a time.  
 * 
 * @param[in] main_asset_mcon The main asset mcon of the substitution
 * @param[in] from_playlist_entry_id The from play list entry id to identify the switch point def
 * @param[in] to_playlist_entry_id The to play list entry id to identify the switch point def
 * @param[in] shrec_msec_position The position of the switch point def in the main asset in milli
 * @param[in] shrec_packet_number The packet number of the switch point definition in the main asset
 * @param[in] callback The callback on which the answer will return. 
 * 
 * @return #MSM_SPLICER_STATUS_OK If successful
 * @return #MSM_SPLICER_STATUS_ERROR In case of failure
 * 
 * @temporal synchronous, immediate
 */

  SYSTEM_STATUS MSM_SPLICER_IsSwitchPointDefTooLate(MCM_MEDIACONN_HANDLE		     main_asset_mcon,
												    uint32_t                         from_playlist_entry_id,
                                                    uint32_t                         to_playlist_entry_id,
                                                    MSM_SHREC_POSITION_MSEC          shrec_msec_position,
													MSM_SHREC_POSITION_PACKET_NUM    shrec_packet_number, 
													MSM_SPLICER_IS_TOO_LATE_CALLBACK callback);


  /** 
 * @brief Tells MS that the system is in start live in substitution. If the ad was already seen in RB,  
 *        an offset is given to state how much from the ad was viewed.  
 *          
 *        This function must be called after StartSubstitution was called, and before the first SwitchDef 
 *        has been given to MS. 
 *        This function can only be called when the main asset is live 
 * 
 * @param[in] main_asset_mcon The live main asset mcon of the substitution
 * @param[in] starting_subst_entry_id The entry id of the first substitution
 * @param[in] is_start_subst_offset_valid indicates if the ad offset valid 
 * @param[in] shrec_msec_position The position inside the first ad asset MS is required to start from 
 * 
 * @return #MSM_SPLICER_STATUS_OK If successful
 * @return #MSM_SPLICER_STATUS_ERROR In case of failure
 * 
 * @temporal synchronous, immediate
 */

  SYSTEM_STATUS MSM_SPLICER_SetStartLiveInSubstitionParameters(MCM_MEDIACONN_HANDLE	     main_asset_mcon,
							       uint32_t                      starting_subst_entry_id, 
							       bool                         is_start_subst_offset_valid, 
							       MSM_SHREC_POSITION_MSEC       shrec_msec_position);  

/*****************************************************************************/
/* @}                                                                        */
/* End of Public Functions                                                   */
/*****************************************************************************/

/** @} end addtogroup msm_substitution
 */

#endif /* MSM_SPLICER_H */

