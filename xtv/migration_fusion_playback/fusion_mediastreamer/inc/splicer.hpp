/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose:

   

\*****************************************************************************/

#ifndef SPLICER_HPP
#define SPLICER_HPP

#define MAX_SPLICER_ASSOCIATION_STRING (20)

/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */

/* project include files */
#include "ms_types.h"
#include "ms_utils.hpp"
#include "item.hpp"
#include "timer.hpp"
#include "filter.hpp"

namespace MSCPP
{
/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/* action done callback */
typedef void (*SPLICER_ACTION_LIST_DONE_CB)(
    _in_ SPLICER			*p_this,
    _in_ XCONNECTION        xcon,
    _in_ ITEM_ACTION_LIST	*p_action_list,
    _in_ ITEM_PARAMS		*p_out_params,
    _in_ MS_STATUS			result);

/* action undone callback */
typedef void (*SPLICER_ACTION_LIST_UNDONE_CB)(
    _in_ SPLICER			*p_this,
    _in_ XCONNECTION	   xcon,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ MS_STATUS         result);

/* get params callback */
typedef void (*SPLICER_GET_ITEM_PARAMS_CB)(
    _in_ SPLICER			*p_this,
    _in_ XCONNECTION	   xcon,
    _in_ ITEM_PARAMS      *p_params,
    _in_ MS_STATUS         result);

/* splicer unsolicited event callback */
typedef void (*SPLICER_ITEM_EVENT_CB)( 
    _in_ SPLICER *p_this, 
    _in_ ITEM *p_item, 
    _in_ XCONNECTION xcon, 
    _in_ ITEM_EVENT *p_event);

typedef enum _POLLING_MAIN_ASSET_EOF_STATE
{
    POLLING_MAIN_ASSET_EOF_STATE_INVALID = 0, 
    POLLING_MAIN_ASSET_EOF_STATE_IDLE,
    POLLING_MAIN_ASSET_EOF_STATE_POLLING,
    POLLING_MAIN_ASSET_EOF_STATE_LAST,
} POLLING_MAIN_ASSET_EOF_STATE; 
typedef enum _MS_SPLICER_EVENT
{
    MS_SPLICER_EVENT_INVALID = 0, 
    MS_SPLICER_EVENT_START_DISPLAYING_ASSET,
    MS_SPLICER_EVENT_STOP_DISPLAYING_ASSET,
    MS_SPLICER_EVENT_SET_POSITION,
    MS_SPLICER_EVENT_SPLICE,
    MS_SPLICER_EVENT_SPEED_CHANGE,
    MS_SPLICER_EVENT_MISSED,
    MS_SPLICER_EVENT_TOO_LATE,
    MS_SPLICER_EVENT_TOO_CLOSE_TO_LIVE, 
    MS_SPLICER_EVENT_LAST,
} MS_SPLICER_EVENT; 

/* splice event notification callback struct */
typedef struct _SPLICER_EVENT_NOTIFICATION_PARAMETERS
{
    uint32_t              cur_displayed_playlist_entry_id;
    XCONNECTION           cur_media_connection; 
    XI64                  position_in_cur_entry; 
    XI64                  abs_main_position_in_entry;
    uint32_t              previous_displayed_play_list_entry_id;
    XCONNECTION           previous_media_connection;
    XI64                  position_in_prev_entry; 
    int32_t               speed;
    MS_SPLICER_EVENT      event_type;
    XCONNECTION           main_asset_media_connection;
    MS_STATUS             event_status;
    uint32_t              to_playlist_entry_id_too_late; 
    uint32_t              from_playlist_entry_id_too_late; 
} SPLICER_EVENT_NOTIFICATION_PARAMETERS; 

/* Splice Events notificastion Callback */
typedef void (*SPLICER_EVENT_NOTIFICATION_CB)(SPLICER_EVENT_NOTIFICATION_PARAMETERS * p_notification_params); 

/* request handler fsm state */
typedef enum _SPLICER_REQ_HANDLER_FSM_STATE
{
    E_SPLICER_REQ_HANDLER_FSM_ST_INVALID,
    E_SPLICER_REQ_HANDLER_FSM_ST_IDLE,
    E_SPLICER_REQ_HANDLER_FSM_ST_HANDLING_REQ,
    E_SPLICER_REQ_HANDLER_FSM_ST_HANDLING_REQ_AND_SPLICING,
    E_SPLICER_REQ_HANDLER_FSM_ST_HANDLING_REQ_NEXT_QUEUED,
    E_SPLICER_REQ_HANDLER_FSM_ST_HANDLING_REQ_NEXT_QUEUED_AND_SPLICING,
    E_SPLICER_REQ_HANDLER_FSM_ST_HANDLING_REQ_SPLICE_PENDING,
    E_SPLICER_REQ_HANDLER_FSM_ST_HANDLING_REQ_NEXT_QUEUED_SPLICE_PENDING,
    E_SPLICER_REQ_HANDLER_FSM_ST_HANDLING_PENDED_SPLICE,
    E_SPLICER_REQ_HANDLER_FSM_ST_IDLE_NEXT_QUEUED,
    E_SPLICER_REQ_HANDLER_FSM_ST_LAST
} SPLICER_REQ_HANDLER_FSM_STATE;

/* User request */
typedef enum _SPLICER_REQUEST_TYPE
{
    E_SPLICER_REQ_TYPE_INVALID,
    E_SPLICER_REQ_TYPE_REMOVE_ITEM,
    E_SPLICER_REQ_TYPE_UPDATE_PARAMS,
    E_SPLICER_REQ_TYPE_GET_PARAMS,
    E_SPLICER_REQ_TYPE_DO_ACTION_LIST,
    E_SPLICER_REQ_TYPE_UNDO_ACTION_LIST,
    E_SPLICER_REQ_TYPE_ADD_SWITCH_DEF,
    E_SPLICER_REQ_TYPE_CANCEL_SWITCH_DEF,
    E_SPLICER_REQ_TYPE_UPDATE_SWITCH_DEF,
    E_SPLICER_REQ_TYPE_RESET,
    E_SPLICER_REQ_TYPE_SET_START_LIVE_IN_SUBST_PARAMS, 
    E_SPLICER_REQ_TYPE_LAST
} SPLICER_REQUEST_TYPE;


/*@brief a struct the describes the data struct for completing a do action list call*/
typedef struct _SPLICER_DO_ACTION_LIST_PARAMS
{
    XBOOL                        should_perform_item_switch; 
    ITEM_ACTION_LIST             action_list; 
    ITEM*                        p_item_to_run; 
    ITEM_PARAMS                  params; 
    ITEM_ACTION_LIST_DONE_CB     callback; 
} SPLICER_DO_ACTION_LIST_PARAMS; 

/*@brief a struct the describes the data struct for completing an undo action list call*/
typedef struct _SPLICER_UNDO_ACTION_LIST_PARAMS
{
    ITEM_ACTION_LIST             action_list; 
    ITEM*                        p_item_to_run; 
    ITEM_ACTION_LIST_UNDONE_CB   callback; 
    XBOOL                        should_stop_video_decoder_on_main; 
} SPLICER_UNDO_ACTION_LIST_PARAMS;    

/*
  @brief MS_SPLICER_TRANSITION_POINT_DATA_TYPE bitmask identifying the data
  supplied in the transition point definition
*/
typedef enum _SPLICER_TRANSITION_POINT_DATA_TYPE
{
    SPLICER_TRANSITION_POINT_DATA_TYPE_INVALID           = 0x00,
    SPLICER_TRANSITION_POINT_DATA_TYPE_PTS               = 0x01,
    SPLICER_TRANSITION_POINT_DATA_TYPE_PACKET_NUMBER     = 0x02,
    SPLICER_TRANSITION_POINT_DATA_TYPE_TIME	         = 0x04,
    SPLICER_TRANSITION_POINT_DATA_TYPE_LAST              = 0x08
} SPLICER_TRANSITION_POINT_DATA_TYPE;

/** @brief defines a switch point*/
typedef struct _SPLICER_TRANSITION_POINT_DEFINITION
{
    XI64                             pts;			/*!< @brief The in or out PTS of the switch point */
    XI64  		             packet_number;      	/*!< @brief The packet number of the switch point*/
    XI64                             pos_time;			/*!< @brief The absolute time of the transition point in milli*/
    XBOOL                            is_estimated_packet_time;  /*!< @brief indicates that the packet and time in the switch point def are estimated */
    uint32_t                         data_type_bitmask;	        /*!< @brief Defines which of the above fields has a legal value*/
} SPLICER_TRANSITION_POINT_DEFINITION;

/** @brief The switch data definition*/
typedef struct _SPLICER_SWITCH_POINT_DEFINITION
{
    uint32_t				    from_playlist_entry_id;/*!< @brief The outgoing entry id in playlist 
								     (for reverse MSM will use this as the incoing)*/
    uint32_t				    to_playlist_entry_id;	 /*!< @brief The incoming entry id in playlist 
									   (for reverse MSM will use this as the outgoing)*/
    XCONNECTION					from_xcon;		 /*!< @brief The outgoing mcon 
									   (for reverse MSM will use this as the incoing)*/
    XCONNECTION					to_xcon;		 /*!< @brief The incoming mcon 
									   (for reverse MSM will use this as the outgoing)*/
    SPLICER_TRANSITION_POINT_DEFINITION from_transition_point; /*!< @brief The out-point of the switch
								 (for reverse MSM will use this as the in-point)*/
    SPLICER_TRANSITION_POINT_DEFINITION to_transition_point;	 /*!< @brief The in-point of the switch
								   (for reverse MSM will use this as the out-point)*/
    SPLICER_TRANSITION_POINT_DEFINITION main_transition_point; /*!< @brief The underlying out-point in the main asset 
								 (in case of main to ad transition it will have the 
								 same values as from_transition_point)*/
    SPLICER_TRANSITION_POINT_DEFINITION to_asset_estimated_end_transition_point;

    SPLICER_TRANSITION_POINT_DEFINITION from_asset_estimated_start_transition_point; 

} SPLICER_SWITCH_POINT_DEFINITION;

typedef struct _SPLICER_SWITCH_DATA
{
    SPLICER_SWITCH_POINT_DEFINITION		switch_point;
    XBOOL					in_use;
}SPLICER_SWITCH_DATA;

typedef struct _SPLICER_REQUEST_ADD_ITEM
{
    XCONNECTION				xconnection;
    MS_XCON_TYPE			xcon_type;
    ITEM_PARAMS				*p_params;
    SPLICER_ITEM_EVENT_CB   splicer_item_event_callback;
} SPLICER_REQUEST_ADD_ITEM;

typedef struct _SPLICER_REQUEST_REMOVE_ITEM
{
    XCONNECTION				xconnection;
} SPLICER_REQUEST_REMOVE_ITEM;


typedef struct _SPLICER_REQUEST_UPDATE_PARAMS
{
    XCONNECTION	 xcon;
    ITEM_PARAMS  params;
} SPLICER_REQUEST_UPDATE_PARAMS;

typedef struct _SPLICER_REQUEST_GET_PARAMS
{
    XCONNECTION	 xcon;
    SPLICER_GET_ITEM_PARAMS_CB   callback;
} SPLICER_REQUEST_GET_PARAMS;

typedef struct _SPLICER_REQUEST_DO_ACTION_LIST
{
    XCONNECTION				  xcon;
    ITEM_ACTION_LIST	      action_list;
    ITEM_PARAMS               params;
    SPLICER_ACTION_LIST_DONE_CB  callback;
} SPLICER_REQUEST_DO_ACTION_LIST;

typedef struct _SPLICER_REQUEST_UNDO_ACTION_LIST
{
    XCONNECTION				  xcon;
    ITEM_ACTION_LIST	        action_list;
    SPLICER_ACTION_LIST_UNDONE_CB  callback;
} SPLICER_REQUEST_UNDO_ACTION_LIST;

typedef struct _SPLICER_REQUEST_SWITCH_DEF
{
    SPLICER_SWITCH_POINT_DEFINITION	switch_point_def;
} SPLICER_REQUEST_SWITCH_DEF;

typedef struct _SPLICER_REQUEST_CANCEL_SWITCH_DEF
{
    uint32_t from_playlist_entry_id; 
    uint32_t to_playlist_entry_id; 
} SPLICER_REQUEST_CANCEL_SWITCH_DEF;

typedef struct _SPLICER_REQUSET_SET_START_LIVE_IN_SUBST_PARAMS
{
    uint32_t                 starting_subst_entry_id ; 
    XBOOL                    is_start_subst_offset_valid ; 
    XI64                     shrec_msec_position  ; 
} SPLICER_REQUSET_SET_START_LIVE_IN_SUBST_PARAMS; 

typedef struct _SPLICER_REQUEST
{
    SPLICER_REQUEST_TYPE type;
    union
    {
        SPLICER_REQUEST_ADD_ITEM                       add_item;
        SPLICER_REQUEST_REMOVE_ITEM                    remove_item;
        SPLICER_REQUEST_UPDATE_PARAMS                  update_params;
        SPLICER_REQUEST_GET_PARAMS                     get_params;
        SPLICER_REQUEST_DO_ACTION_LIST                 do_action_list;
        SPLICER_REQUEST_UNDO_ACTION_LIST               undo_action_list;
        SPLICER_REQUEST_SWITCH_DEF                     switch_def;
        SPLICER_REQUEST_CANCEL_SWITCH_DEF              cancel_switch_def; 
        SPLICER_REQUSET_SET_START_LIVE_IN_SUBST_PARAMS set_start_live_in_subst_params; 
    } u;
} SPLICER_REQUEST;

typedef struct _SPLICER_XCON_DATA
{
    ITEM                  *p_item;
    XCONNECTION            xcon;
    SPLICER_ITEM_EVENT_CB  splicer_item_event_callback;
    uint32_t               delayed_actions_bit_map; /* store the actions that were delayed for this item*/
    uint32_t               done_delayed_actions_bit_map; /* store the delayed actions that were done for this item*/
} SPLICER_XCON_DATA;

typedef struct _SPLICER_ITEM_SWITCH_PARAM
{
    ITEM_PARAMS               item_params ;  /* parameters for running the item after stopping the source item  */
    ITEM_ACTION_LIST          action_list ;  /* the action list to perform when running the destination item */ 
    ITEM_ACTION_LIST          undo_action_list ; /* when we want to add actions to undo of the source item */
    ITEM_ACTION_LIST_DONE_CB  run_target_item_callback ; /* callback to call after running the action list on the destination item */
} SPLICER_ITEM_SWITCH_PARAM ; 

typedef struct _SPLICER_START_LIVE_IN_SUBST_PARAMS 
{
    ITEM_PARAMS               item_params ;
    uint32_t                  entry_id_of_subst; 
    XBOOL                     is_offset_valid ; 
    XI64                      offset_in_msec_in_entry ; 
} SPLICER_START_LIVE_IN_SUBST_PARAMS ; 

typedef struct _SPLICER_STOP_SUB_IN_LIVE_PARAMS
{
    ITEM_ACTION_LIST stop_request_action_list; 
    XCONNECTION      stop_request_xcon;
    uint32_t         stopped_entry_id; 
} SPLICER_STOP_SUB_IN_LIVE_PARAMS; 

/* too late data struct and callback definition */
typedef void (*IS_SWITCH_POINT_DEF_TOO_LATE_CB)(
    XCONNECTION main_asset_mcon, 
    uint32_t    from_playlist_entry_id,
    uint32_t    to_playlist_entry_id,
    MS_STATUS   status,
    int32_t     speed, 
    XBOOL       is_valid); 

typedef struct _SPLICER_IS_SWITCH_DEF_TOO_LATE_PARAMS
{
    uint32_t                        from_playlist_entry_id; 
    uint32_t                        to_playlist_entry_id; 
    XI64                            msec_position; 
    XI64                            packet_number; 
    IS_SWITCH_POINT_DEF_TOO_LATE_CB callback;
} SPLICER_IS_SWITCH_DEF_TOO_LATE_PARAMS; 

    class SPLICER : public TRACE_ASSOCIATION
{

public:
    /* it's public since it's needed in ms_mor.cpp */
    MS_XCON_TYPE					m_main_xcon_type;	/* xconnection type */
/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
/*===========================================================================*/
static MS_STATUS InitMemory(void);
/*!<
  \Description: Inits splicer memory declarations
  \Parameters:
  \Temporal properties: Synchronus, immediate
  \Returns: MS_STATUS_OK, MS_STATUS_ERROR
  \*===========================================================================*/

/*===========================================================================*/
static MS_STATUS Init(void);
/*!<
  \Description: Inits the splicer type
  \Parameters:
  \Temporal properties: Synchronus, immediate
  \Returns: MS_STATUS_OK, MS_STATUS_ERROR
  \*===========================================================================*/

/*===========================================================================*/
static void Term(void);
/*!<
  \Description: Terminates the splicer type
  \Temporal properties: Synchronus, immediate
  \*===========================================================================*/

/*===========================================================================*/
SPLICER(
    _in_ XCONNECTION                    main_asset_xcon,
    _in_ MS_XCON_TYPE                   xcon_type,
    _in_ MS_CONNECTION_ENCRYPTION_TYPE  encryption_type,
    _in_ ITEM_PARAMS                   *p_params,
    _in_ SPLICER_ITEM_EVENT_CB          splicer_item_event_callback,
    _in_ SPLICER_EVENT_NOTIFICATION_CB  splice_events_notification_callback);
/*!<
  \Description: Constructs the Splicer.
  \Parameters:
  \- p_this : Pointer to this item
  \- item_event_callback : callback which will be called whenever an event
  ocurrs in the item (EOF, network source running,
  etc.).
  \Temporal properties: Synchronus, immediate
  \Returns: MS_STATUS_OK, MS_STATUS_ERROR
  \*===========================================================================*/

/*===========================================================================*/
MS_STATUS Destruct(_in_ XCONNECTION     main_asset_xcon);
/*!<
  \Description: Destructs the Splicer.
  \Parameters:
  \- p_this : Pointer to this splicer
  \Temporal properties: Synchronus, immediate
  \Returns: MS_STATUS_OK, MS_STATUS_ERROR
  \*===========================================================================*/

XBOOL IsXconInSplicer(XCONNECTION	xcon);


/*===========================================================================*/
void ItemUpdateParams(
    _in_ XCONNECTION			 item_xcon,
    _in_ ITEM_PARAMS             *p_params);
/*!<
  \Description: Asks the splicer to update item parameters with the specified params
  The update will only be relevant for the next do/undo list request
  \Parameters:
  \- p_this : Pointer to this splicer
  \- item_xcon : the item to update 
  \- p_params : Pointer to a paramter bag that will the paramters that need
  to be updated.
  \Temporal properties: Synchronus, immediate
  \Returns: MS_STATUS_OK, MS_STATUS_NOT_ALLOWED
  \*===========================================================================*/

/*===========================================================================*/
void ItemGetParams(
    _in_ XCONNECTION				item_xcon,
    _in_ SPLICER_GET_ITEM_PARAMS_CB splicer_get_item_params_callback);
/*!<
  \Description: Retrieves the params in the p_params->params_bit_mask from item.
  \Parameters:
  \- p_this : Pointer to this splicer
  \- item_xcon : the xcon to get params from
  \- item_get_params_callback : callback function that will be called when params
  are retrieved. It will receive the ITEM_PARAMS struct.
  \Temporal properties:
  \Returns:
  \*===========================================================================*/


/*===========================================================================*/
void ItemDoActionList(
    _in_ XCONNECTION					item_xcon,
    _in_ ITEM_ACTION_LIST				*p_action_list,
    _in_ ITEM_PARAMS					*p_params,
    _in_ SPLICER_ACTION_LIST_DONE_CB	callback);
/*!<
  \Description: Asks the splicer to do a list of actions in a given item, and call the callback
  when done or if an error occurs. Splicer may buffer some of the actions until splice point
  \Parameters:
  \- p_this : Pointer to this splicer
  \- item_xcon : the xcon of the item that action should be done on.
  \- p_action_list : Pointer to the action list to do.
  \- p_params : Pointer to a paramter bag that will contain any paramters
  that are required to perform the specified action.
  \- callback : A callback function to call when the action is done.
  \Temporal properties: Asynchronus, immediate
  \Returns: MS_STATUS_OK, MS_STATUS_ERROR
  \*===========================================================================*/

/*===========================================================================*/
void ItemUndoActionList(
    _in_ XCONNECTION					item_xcon,
    _in_ ITEM_ACTION_LIST	     *p_action_list,
    _in_ SPLICER_ACTION_LIST_UNDONE_CB  callback);
/*!<
  \Description: Asks the splicer to undo a list of actions in Item and call the callback
  when finished.
  \Parameters:
  \- p_this : Pointer to this splicer
  \- item_xcon : the xcon of the item that action should be undone on.
  \- p_action_list : List of actions to undo
  \- callback : A callback function to call when the action is undone.
  \Temporal properties: Asynchronus, immediate
  \Returns: MS_STATUS_OK, MS_STATUS_ERROR
  \*===========================================================================*/

/*===========================================================================*/
MS_STATUS AddItem(
    _in_ XCONNECTION                    ad_xcon,
    _in_ MS_CONNECTION_ENCRYPTION_TYPE  encryption_type, 
    _in_ ITEM_PARAMS                   *p_params,
    _in_ SPLICER_ITEM_EVENT_CB          splicer_item_event_callback);
/*!<
  \Description: open item and add it to splicer(should be called only on ad xcon)
  \Parameters:
  \- p_this : Pointer to this splicer
  \- xcon : the xcon to check.
  \Temporal properties: Asynchronus, immediate
  \Returns: MS_STATUS_OK, MS_STATUS_ERROR
  \*===========================================================================*/


/*===========================================================================*/
MS_STATUS RemoveItem(_in_ XCONNECTION    ad_xcon);
/*!<
  \Description: close and remove item from splicer (should be called only on ad xcon)
  \Parameters:
  \- p_this : Pointer to this splicer
  \- xcon : the xcon to check.
  \Temporal properties: Asynchronus, immediate
  \Returns: MS_STATUS_OK, MS_STATUS_ERROR
  \*===========================================================================*/


/*===========================================================================*/
XBOOL IsMainAsset(_in_ XCONNECTION xcon);
/*!<
  \Description: check if the given xcon is the main asset
  \Parameters:
  \- p_this : Pointer to this splicer
  \- xcon : the xcon to check.
  \Temporal properties: Synchronus, immediate
  \Returns: XTRUE if is, XFALSE if not
  \*===========================================================================*/


/** 
 * @brief Add substitution splice point to MS. 
 * @pre all connection in switch def are open
 * 
 * @param[in] p_switch_point_def Switch point definition and params
 * @param[in] switch_listner Pointer to callback function that will be called by MSM when the switch occurs.
 * @param[in] privateData Client's private data that will be returned with the callback
 * 
 * @temporal synchronous, immediate
 */
MS_STATUS SwitchPointDef(
    _in_ SPLICER_SWITCH_POINT_DEFINITION		*p_switch_point_def); 

/** 
 * @brief cancels a switch point definition
 * @pre all connection in switch def are open
 * 
 * @param[in] p_this splicer object
 * @param[in] from_playlist_entry_id from playlist entry id.
 * @param[in] to_playlist_entry_id to playlist entry id.
 * 
 * @temporal synchronous, immediate
 */

MS_STATUS CancelSwitchPointDef(_in_ uint32_t from_playlist_entry_id,
	    		       _in_ uint32_t to_playlist_entry_id);
/** 
 * @brief Reset splicer
 * @pre splicer was closed
 * 
 * @param[in] p_this a pointer to the splicer object
 * 
 * @temporal synchronous, immediate
 */

void SubstitutionReset();

/** 
 * @brief Update item audio and video
 * @param[in] h_media_connection media connection
 * @param[in] video_pid video pid
 * @param[in] audio_pid audio pid
 * @param[in] video_encoding video encoding (MS type)
 * @temporal synchronous, immediate
 */

MS_STATUS UpdateItemPIDsAndEncoding(
    _in_ XCONNECTION h_media_connection,
    _in_ uint32_t video_pid,
    _in_ uint32_t audio_pid,
    _in_ uint32_t video_encoding);

/** 
 * @brief Set start live in substitution params 
 * @pre splicer was created
 * 
 * @param[in] starting_subst_entry_id the starting entry id of the substitution
 * @param[in] is_start_subst_offset_valid is the start offset given is valid 
 * @param[in] shrec_msec_position the last viewed position of the ad to start live with
 * 
 * @temporal synchronous, immediate
 */

void SetStartLiveInSubstParams(uint32_t                 starting_subst_entry_id, 
			       XBOOL                    is_start_subst_offset_valid,
			       XI64                     shrec_msec_position); 

/** 
 * @brief Checks if a stream position is valid for defining a splice point definition
 * 
 * @param[in] from_playlist_entry_id from asset id of the switch point def to check
 * @param[in] to_playlist_entry_id   from asset id of the switch point def to check
 * @param[in] msec_position          the msec position of the stream point
 * @param[in] packet_number          the packet number of the stream point
 * @param[in] callback               the callback on which to return the answer 
 * 
 * @temporal synchronous, immediate
 */

void IsSwitchPointDefTooLate(uint32_t from_playlist_entry_id, 
			     uint32_t to_playlist_entry_id, 
			     XI64     msec_position, 
			     XI64     packet_number, 
			     IS_SWITCH_POINT_DEF_TOO_LATE_CB callback); 
    
/** 
 * @brief callback function when a too event is raise from the esp filter
 * 
 * @param[in] main_asset_xcon the main asset xcon
 * 
 * @temporal synchronous, immediate
 */
static void SplicePointIsTooLate(XCONNECTION main_asset_xcon); 

/**
 * @brief function to be called from ESP filter while injecting ad asset
 * 
 * @param[in] ad_asset_xcon the xcon of the ad
 * @param[in] last_injection_time the time stamp of the first injected packet of current chunk in filter
 * 
 * @temporal synchronous, immediate
   
 */
static void SetLastInjectionData(_in_ XCONNECTION ad_asset_xcon, XI64 last_injection_time);

static XCONNECTION GetCurrentDisplayedXcon(_in_ XCONNECTION current_injected_xcon); 

/* Flag for making sure item is initialized before any call are made */
static XBOOL SplicerIsInitialized;

static XLONG MaxSubstitutedPlaybacks;
static XLONG MaxXconDataArray;
static XLONG MaxSwitchDefsArray;
static XLONG MaxSplicers;

protected:
    virtual const char *GetSelfAssociationContext() const;

private:

    XCONNECTION						m_main_asset_xcon;	/* main asset connection associated */
    SPLICER_REQ_HANDLER_FSM_STATE	                m_req_handler_fsm_state;
    SPLICER_REQUEST					m_requests_q[MAX_ACTIONS_PER_XCON_TYPE]; /* requests that are queued
												  since the item is busy
												  handling a previous request */
    XI64                                                m_last_position_set; /*last position that was set*/
    SPLICER_ITEM_SWITCH_PARAM                           m_item_switch_params; 
    uint32_t						m_first_in_q;
    uint32_t						m_num_in_q;
    uint32_t                                            m_prev_entry_id;
    uint32_t						m_curr_entry_id;
    uint32_t						m_next_entry_id;
    SPLICER_XCON_DATA                                  *m_p_prev_xcon_data;
    SPLICER_XCON_DATA				       *m_p_curr_xcon_data;
    SPLICER_XCON_DATA				       *m_p_next_xcon_data;
    XBOOL						m_is_splice_registered;
    XBOOL						m_is_waiting_for_display_switched_cb;
    XBOOL                                               m_should_ignore_frame_presented_event; 
    XBOOL                                               m_is_in_missed_state; 
    XBOOL                                               m_in_api_triggered_item_switch; 
    XBOOL                                               m_is_switch_stop; /* when splicing, this flag divides from stop and start parts, used for hadnling injection complete during switch */
    SPLICER_SWITCH_DATA				       *m_switch_data_array;
    SPLICER_XCON_DATA				       *m_xcon_data_array;	
    SPLICER_GET_ITEM_PARAMS_CB		                m_current_req_get_params_cb;
    SPLICER_ACTION_LIST_DONE_CB		                m_current_req_action_list_done_cb;
    XCONNECTION          		                m_current_req_action_list_done_xcon;
    SPLICER_ACTION_LIST_UNDONE_CB	                m_current_req_action_list_undone_cb;
    XCONNECTION                                         m_current_req_action_list_undone_xcon;
    SPLICER_EVENT_NOTIFICATION_CB                       m_splice_events_notification_callback;
    uint32_t						m_currnent_delayed_actions_bit_map;
    int32_t						m_speed;
    SPLICER_STOP_SUB_IN_LIVE_PARAMS                     m_stop_sub_in_live_params; 
    XI64                                                m_position_for_notification;
    uint32_t                                            m_get_position_stored_entry_id; 
    SPLICER_IS_SWITCH_DEF_TOO_LATE_PARAMS               m_is_switch_too_late_params;                        
    SPLICER_DO_ACTION_LIST_PARAMS                       m_complete_do_action_list_params;   
    SPLICER_UNDO_ACTION_LIST_PARAMS                     m_complete_undo_action_list_params;   
    POLLING_MAIN_ASSET_EOF_STATE                        m_polling_for_main_asset_EOF_state; 
    XBOOL                                               m_eof_bof_poll_timer_ticked ; 
    TIMER                                               m_timer_polling_main_asset_EOF; 
    XBOOL                                               m_is_in_start_live_in_substitution ; 
    SPLICER_START_LIVE_IN_SUBST_PARAMS                  m_start_live_in_subst_params; 
    char                                                m_self_association_context[MAX_SPLICER_ASSOCIATION_STRING];
    uint32_t                                            m_fsm_call_depth;

/*
  Request Handler FSM events
*/
typedef enum _SPLICER_REQ_HANDLER_FSM_EVENT_TYPE
{
    E_SPLICER_REQ_HANDLER_FSM_EV_TYPE_INVALID,
    E_SPLICER_REQ_HANDLER_FSM_EV_TYPE_NEW_REQ,
    E_SPLICER_REQ_HANDLER_FSM_EV_TYPE_REQ_COMPLETE,
    E_SPLICER_REQ_HANDLER_FSM_EV_TYPE_LAST
} SPLICER_REQ_HANDLER_FSM_EVENT_TYPE;
 
typedef struct _SPLICER_REQ_HANDLER_FSM_EVENT
{
    SPLICER_REQ_HANDLER_FSM_EVENT_TYPE  type; /* type of event */
    SPLICER_REQUEST                     user_request; /* user request in case
							 of HANDLE_REQ event */
} SPLICER_REQ_HANDLER_FSM_EVENT;


/* request handler fsm */
void RequestHandlerFsm(_in_ SPLICER_REQ_HANDLER_FSM_EVENT *p_event);

void RequestHandlerFsm_SetState(_in_ SPLICER_REQ_HANDLER_FSM_STATE  new_state);

void RequestHandlerFsm_HandleNewRequestEvent(_in_ SPLICER_REQUEST  *p_user_request);

void RequestHandlerFsm_HandleRequestCompletedEvent();

void RequestHandlerFsm_HandleStartSplicingEvent();

void RequestHandlerFsm_HandlePendSplicingEvent();

void ExecuteRequest(_in_ SPLICER_REQUEST  *p_user_request);

static void GetClockSyncCB(_in_ void                    *p_user_data,
			   _in_ XBOOL                    has_advanced,
			   _in_ FILTER_GET_POSITION_DATA data,
			   _in_ MS_STATUS                ms_status); 

static void GetPositionBeforeCompleteUndoActionList(_in_ ITEM             *p_item,
						    _in_ ITEM_ACTION_LIST *p_action_list,
						    _in_ ITEM_PARAMS      *p_out_params,
						    _in_ MS_STATUS         result); 

static void OnlyPrintDoActionListCallback(_in_ ITEM             *p_item,
					  _in_ ITEM_ACTION_LIST *p_action_list,
					  _in_ ITEM_PARAMS      *p_out_params,
					  _in_ MS_STATUS         result); 

static void GetPositionBeforeCompleteActionList(_in_ ITEM             *p_item,
						_in_ ITEM_ACTION_LIST *p_action_list,
						_in_ ITEM_PARAMS      *p_out_params,
						_in_ MS_STATUS         result); 

static void StopVideoDecoderOnMainBeforeCompleteUndoActionListCB(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ MS_STATUS         result); 

void CompleteUndoActionList(); 
void CompleteDoActionList(); 

void ExecuteStartLiveInSubstitution(); 

void StopSubstitutionWhenLiveIsMainAsset(SPLICER_XCON_DATA *p_xcon_data, const ITEM_ACTION_LIST* p_action_list_to_perform); 

void HandleSplicerRequestReset(); 

MS_STATUS SplicerAddItem(
    _in_ XCONNECTION                    xcon,
    _in_ MS_XCON_TYPE                   xcon_type,
    _in_ MS_CONNECTION_ENCRYPTION_TYPE  encryption_type, 
    _in_ SPLICER_ITEM_EVENT_CB          splicer_item_event_callback,
    _in_ ITEM_PARAMS                   *p_params,
    _in_ XBOOL	                        is_shared);

void HandleSplicerReqRemoveItem(_in_ const SPLICER_REQUEST  *p_user_request);

void HandleSplicerRemoveItem(_in_ XCONNECTION	 xcon);

void HandleSplicerRequestUpdateParams(_in_ SPLICER_REQUEST  *p_user_request);

void HandleSplicerRequestGetParams(_in_ const SPLICER_REQUEST  *p_user_request);

static void ItemGetParamsCB(_in_ ITEM             *p_item,
		     _in_ ITEM_PARAMS      *p_params,
		     _in_ MS_STATUS         result);

void HandleSplicerRequestDoActionList(_in_ SPLICER_REQUEST  *p_user_request);

void CheckAndHandleDoDelayedActions(
    _in_ SPLICER_XCON_DATA *p_xcon_data,
    _in_out_ ITEM_ACTION_LIST *p_action_list);

void StoreDoneDelayedActions(_in_ SPLICER_XCON_DATA	*p_xcon_data,
				     _in_ ITEM_ACTION_LIST	*p_action_list);

void CalculateAndNotifyOffsetFromMainAsset(SPLICER_SWITCH_DATA *p_switch_data,
					   XCONNECTION         last_xcon_that_was_offset_set); 


static void ItemActionListDoneSendCB(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result);

static void ItemSetSpeedNoFlushActionListDoneSendCB(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result); 

static void ItemSetOutPointDone(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result);

static void ItemSetOutPointOnCurrentAdDone(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result);

void HandleSplicerRequestUndoActionList(_in_ const SPLICER_REQUEST  *p_user_request);

void CheckAndHandleUndoDelayedActions(
    _in_ SPLICER_XCON_DATA *p_xcon_data,
    _in_out_ ITEM_ACTION_LIST *p_action_list );

static void ItemActionListUndoneSendCB(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ MS_STATUS         result);

static void ItemEventCallback(
    _in_ ITEM            *p_item,
    _in_ ITEM_EVENT      *p_event);



SPLICER_XCON_DATA *GetXconDataByXcon(_in_ XCONNECTION xcon);

SPLICER_XCON_DATA *AllocateXconData();

void InitXconData(SPLICER_XCON_DATA	*p_splicer_xcon_data);

static MS_STATUS LoadConfiguration(void);

static XULONG XconDataBufferSize(void);

static XULONG SwitchDefBufferSize(void);

SPLICER_SWITCH_DATA* GetSpliceDataByFromEntryId(uint32_t from_playlist_entry_id);
SPLICER_SWITCH_DATA* GetSpliceDataByToEntryId(uint32_t to_playlist_entry_id);


    SPLICER_SWITCH_DATA* GetSpliceDataByFromEntryIdAndSpeedEx(uint32_t from_playlist_entry_id, int given_speed);
SPLICER_SWITCH_DATA* GetSpliceDataByFromEntryIdAndSpeed(uint32_t from_playlist_entry_id);
SPLICER_SWITCH_DATA* GetSpliceDataByToEntryIdAndSpeed(uint32_t to_playlist_entry_id);

uint32_t GetFromPlaylistIdBySpeed(const SPLICER_SWITCH_DATA *p_switch_data);
uint32_t GetToPlaylistIdBySpeed(const SPLICER_SWITCH_DATA *p_switch_data);
XCONNECTION GetFromXconBySpeed(const SPLICER_SWITCH_DATA *p_switch_data);
XCONNECTION GetToXconBySpeed(const SPLICER_SWITCH_DATA *p_switch_data);
SPLICER_TRANSITION_POINT_DEFINITION* GetFromTransDefBySpeed(SPLICER_SWITCH_DATA *p_switch_data);
    SPLICER_TRANSITION_POINT_DEFINITION* GetFromTransDefBySpeedEx(SPLICER_SWITCH_DATA *p_switch_data, int given_speed);
SPLICER_TRANSITION_POINT_DEFINITION* GetToTransDefBySpeed(SPLICER_SWITCH_DATA *p_switch_data);
XBOOL IsMainAssetPlaybackStarted();

SPLICER_SWITCH_DATA* AllocateSpliceDataEntry();

void SetOutPoint();

void SetOutPointOnCurrentAd(); 

void CurrentOutPointIsTooLate(); 
void SetMainPlaybackTime(XCONNECTION ad_asset_xcon, XI64 last_injection_time); 
void CopySwitchOutItemParams(
    SPLICER_SWITCH_DATA  *p_switch_data,
    ITEM_PARAMS		  *p_item_params);
void CopySwitchInItemParams(
    SPLICER_SWITCH_DATA  *p_switch_data,
    ITEM_PARAMS		  *p_item_params);
void CopySwitchItemParams(
    SPLICER_SWITCH_DATA  *p_switch_data,
    MS_SPLICE_DATA       *p_params_splice_point);

void HandleInjectionCompleteEvent(_in_ XCONNECTION xcon);

void HandleFramePresentedEvent(_in_ XCONNECTION xcon);

void RemoveSwitchDefByXcon(_in_ XCONNECTION xcon);

void GetPlaybackPidsAndEncoding(ITEM			*p_item,  
				ITEM_PARAMS		*p_item_params);

static void SwitchStopDoneCB(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ MS_STATUS         result);

static void SwitchRunDoneCB(_in_ ITEM             *p_item,
		     _in_ ITEM_ACTION_LIST *p_action_list,
		     _in_ ITEM_PARAMS      *p_out_params,
		     _in_ MS_STATUS         result);

static void StartPlayWithsubstitutionSwitchRunDoneCB(_in_ ITEM             *p_item,
						     _in_ ITEM_ACTION_LIST *p_action_list,
						     _in_ ITEM_PARAMS      *p_out_params,
						     _in_ MS_STATUS         result);
static void StartLiveAfterSusbsitutionStopCB(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result);

static void GetPositionBeforeStopSubstitutionWhenLiveIsMainAssetCB(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result); 

static void GetPositionBeforeStopSubstitutionNotifyOnlyCB(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result); 

static void StopSubstitutionWhenLiveIsMainAssetCB(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ MS_STATUS         result);

static void ResetStopLiveCB(_in_ ITEM             *p_item,
			                _in_ ITEM_ACTION_LIST *p_action_list,
			                _in_ MS_STATUS         result); 
static void RestartLiveCB(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result);
							
static void ResetReturnToMainCB(_in_ ITEM             *p_item,
				                _in_ ITEM_ACTION_LIST *p_action_list,
				                _in_ ITEM_PARAMS      *p_out_params,
				                _in_ MS_STATUS         result);
								
static void ItemGetSpeedPositionActionListDoneSendCB(_in_ ITEM             *p_item,
                                                     _in_ ITEM_ACTION_LIST *p_action_list,
                                                     _in_ ITEM_PARAMS      *p_out_params,
                                                     _in_ MS_STATUS         result); 

static void ItemSetPositionAfterItemSwitchActionListDoneSendCB(_in_ ITEM             *p_item,
		 						                               _in_ ITEM_ACTION_LIST *p_action_list,
								                               _in_ ITEM_PARAMS      *p_out_params,
								                               _in_ MS_STATUS         result); 

static void ItemGetSpeedPositionInSwitchActionListDoneSendCB(_in_ ITEM             *p_item,
							       _in_ ITEM_ACTION_LIST *p_action_list,
							       _in_ ITEM_PARAMS      *p_out_params,
							       _in_ MS_STATUS         result); 

static void ItemSetSpeedPositionActionListDoneSendCB(_in_ ITEM             *p_item,
						     _in_ ITEM_ACTION_LIST *p_action_list,
						     _in_ ITEM_PARAMS      *p_out_params,
						     _in_ MS_STATUS         result); 
    
static void SplicerPositionRetrievedForIsTooLateCB(
     _in_ SPLICER	     *p_this,
     _in_ XCONNECTION        xcon,
     _in_ ITEM_ACTION_LIST   *p_action_list,
     _in_ ITEM_PARAMS	     *p_out_params,
     _in_ MS_STATUS	     result); 

static void ItemSetMainPBPosCB(_in_ ITEM             *p_item,
			   _in_ ITEM_ACTION_LIST *p_action_list,
			   _in_ ITEM_PARAMS      *p_out_params,
			   _in_ MS_STATUS         result); 



static void StartLiveAfterSubstitutionDone(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result); 

static void StartLiveBeforeSubstitutionDone(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result); 
    
static void StartLiveInSubstitutionDone(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result); 

void GetClockSyncCBHandler(_in_ const XI64* p_clock_sync_value); 

void GetDesiredDisplayPoint(_in_ const XI64  *p_main_transition_point_pts,
			    _in_ const XI64  *p_clock_synch_value, 
			    _in_ const XI64  *p_msec_offset_in_entry,
			    _in_ const XBOOL is_offset_valid,
			    _out_      XI64  *p_desired_display_point);

MS_STATUS StartLiveInSubstEpiloge(
	_in_ ITEM             *p_item,
	_in_ ITEM_ACTION_LIST *p_action_list,
	_in_ ITEM_PARAMS      *p_out_params,
	_in_ MS_STATUS         result); 

void StartLiveBeforeSubstitutionDoneHandler(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result); 

void StartLiveAfterSubstitutionDoneHandler(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result); 
    
void StartLiveInSubstitutionDoneHandler(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result); 

void SplicerPositionRetrievedForIsTooLateCBHandler(
     _in_ XCONNECTION        xcon,
     _in_ ITEM_ACTION_LIST   *p_action_list,
     _in_ ITEM_PARAMS	     *p_out_params,
     _in_ MS_STATUS	     result);
void ItemGetSpeedPositionActionListDoneSendCBHandler(_in_ ITEM             *p_item,
                                                     _in_ ITEM_ACTION_LIST *p_action_list,
                                                     _in_ ITEM_PARAMS      *p_out_params,
                                                     _in_ MS_STATUS         result); 
void ItemActionListDoneSendCBHandler(_in_ ITEM             *p_item,
                                     _in_ ITEM_ACTION_LIST *p_action_list,
                                     _in_ ITEM_PARAMS      *p_out_params,
                                     _in_ MS_STATUS         result);
void ItemSetSpeedNoFlushActionListDoneSendCBHandler(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result); 

void ItemSetPositionAfterItemSwitchActionListDoneSendCBHandler(_in_ ITEM             *p_item,
		 						                               _in_ ITEM_ACTION_LIST *p_action_list,
								                               _in_ ITEM_PARAMS      *p_out_params,
								                               _in_ MS_STATUS         result); 

void ResetStopLiveCBHandler(_in_ ITEM             *p_item,
			                _in_ ITEM_ACTION_LIST *p_action_list,
			                _in_ MS_STATUS         result); 
void RestartLiveCBHandler(_in_ ITEM             *p_item,
			                _in_ ITEM_ACTION_LIST *p_action_list,
			                _in_ MS_STATUS         result); 
							
void ResetReturnToMainCBHandler(_in_ ITEM             *p_item,
   	                            _in_ ITEM_ACTION_LIST *p_action_list,
				                _in_ ITEM_PARAMS      *p_out_params,
				                _in_ MS_STATUS         result);

/* general perform switch function  */
void PerformItemSwitch();

/* virtual bound functions */
void SetUpperBoundaryIfNeededAndCompleteSwitch(); 
void SetLowerBoundaryIfNeededAndCompleteSwitch(); 
void GetBofEofTimeFromMainAssetCBHandler(_in_ MS_STATUS ms_status, _in_ XI64 time_pos); 
void GetTimeAndPacketForAdCBHandler(_in_ XI64 time_pos,
				    _in_ XI64 packet_pos); 

static void GetEofTimeFromMainAssetCB(_in_ MS_STATUS ms_status, 
					 _in_ XI64 bof_time, 
					 _in_ XI64 eof_time, 
				      _in_ void * p_user_data);
static void GetBofTimeFromMainAssetCB(_in_ MS_STATUS ms_status, 
					 _in_ XI64 bof_time, 
					 _in_ XI64 eof_time, 
				      _in_ void * p_user_data);
static void GetTimeAndPacketForAdCB(_in_ XCONNECTION xcon,
				    _in_ XI64 time_pos,
				    _in_ XI64 packet_pos); 

static void HandlePollEOFOnMainAssetEvent(TIMER_EVENT event, void *p_timer_owner); 

void ExecuteStartLiveInSubstitution(_in_ SPLICER_REQUEST *p_user_request); 

/* Get/Set position related functions  */
void DefaultPrepareHandleActionList(
    _in_ SPLICER_REQUEST   *p_user_request,
    _in_ SPLICER_XCON_DATA *p_xcon_data,
    _out_ ITEM             **p_item_to_run,
    _out_ ITEM_ACTION_LIST *p_action_list,
    _out_ ITEM_PARAMS      **p_item_params,
    _out_ ITEM_ACTION_LIST_DONE_CB *p_callback); 

void PrepareHandleSetPositionActionList(
    _in_ SPLICER_REQUEST   *p_user_request,
    _in_ SPLICER_XCON_DATA *p_xcon_data,
    _out_ ITEM             **p_item_to_run,
    _out_ ITEM_ACTION_LIST *p_action_list,
    _out_ ITEM_PARAMS      **p_item_params,
    _out_ ITEM_ACTION_LIST_DONE_CB *p_callback,
    _out_ XBOOL            *p_should_perform_item_switch); 

void PrepareHandleStartPlayActionList(
    _in_ SPLICER_REQUEST   *p_user_request,
    _in_ SPLICER_XCON_DATA *p_xcon_data,
    _out_ ITEM             **p_item_to_run,
    _out_ ITEM_ACTION_LIST *p_action_list,
    _out_ ITEM_PARAMS      **p_item_params,
    _out_ ITEM_ACTION_LIST_DONE_CB *p_callback,
    _out_ XBOOL            *p_should_perform_item_switch); 

void PrepareHandleSetSpeedActionList(
    _in_ SPLICER_REQUEST   *p_user_request,
    _in_ SPLICER_XCON_DATA *p_xcon_data,
    _out_ ITEM             **p_item_to_run,
    _out_ ITEM_ACTION_LIST *p_action_list,
    _out_ ITEM_PARAMS      **p_item_params,
    _out_ ITEM_ACTION_LIST_DONE_CB *p_callback,
    _out_ XBOOL            *p_should_perform_item_switch); 
    
    void ItemGetSpeedPositionInSwitchActionListDoneSendCBHandler(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result);
    
    void ItemSetSpeedPositionActionListDoneSendCBHandler(_in_ ITEM             *p_item,
					      _in_ ITEM_ACTION_LIST *p_action_list,
					      _in_ ITEM_PARAMS      *p_out_params,
					      _in_ MS_STATUS         result);
    
void PrepareHandleGetSpeedPositionActionList(
    _in_ SPLICER_REQUEST   *p_user_request,
    _in_ SPLICER_XCON_DATA *p_xcon_data,
    _out_ ITEM             **p_item_to_run,
    _out_ ITEM_ACTION_LIST *p_action_list,
    _out_ ITEM_PARAMS      **p_item_params,
    _out_ ITEM_ACTION_LIST_DONE_CB *p_callback); 
	
/* relative to absolute time functions */
void GetRelativeTimeFromAbsoluteTime(_in_  XI64* p_absolute_time_in_milli,
					                 _out_ uint32_t* p_play_list_entry_id,
					                 _out_ XCONNECTION *p_xcon, 
					                 _out_ XI64* p_relative_time_in_milli); 

void GetAbsoluteTimeFromRelativeTime(_in_ const XI64* p_relative_time_in_milli,
					                 _in_  uint32_t play_list_entry_id,
					                 _out_ XI64* p_absolute_time_in_milli); 	
XBOOL IsFlushAllNeeded(int old_speed, int new_speed);

void ItemEventCallbackHandler(
    _in_ ITEM            *p_item,
    _in_ ITEM_EVENT      *p_event);

void SwitchRunDoneCBHandler(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result);

void StartPlayWithsubstitutionSwitchRunDoneCBHandler(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result); 

void SwitchStopDoneCBHandler(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ MS_STATUS         result);

void ItemActionListUndoneSendCBHandler(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ MS_STATUS         result);

void StartLiveAfterSusbsitutionStopCBHandler(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result);

void GetPositionBeforeStopSubstitutionWhenLiveIsMainAssetCBHandler(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result); 

void GetPositionBeforeStopSubstitutionNotifyOnlyCBHandler(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result); 

void StopSubstitutionWhenLiveIsMainAssetCBHandler(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ MS_STATUS         result);

void ItemSetOutPointDoneHandler(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result);

void ItemSetOutPointOnCurrentAdDoneHandler(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result);

void ItemGetParamsCBHandler(_in_ ITEM             *p_item,
			    _in_ ITEM_PARAMS      *p_params,
			    _in_ MS_STATUS         result);

void ItemSetMainPBPosCBHandler(_in_ ITEM             *p_item,
			   _in_ ITEM_PARAMS      *p_params,
			   _in_ MS_STATUS         result);

void HandleOutInPtsTimeoutEvent(
     _in_ XCONNECTION xcon, 
     _in_ MS_STATUS ms_status);

/* splice event notification senders */
void FillNotificationParamsBySwitchPoint(SPLICER_SWITCH_DATA *p_switch_data ,
					 SPLICER_EVENT_NOTIFICATION_PARAMETERS *p_notification_params); 
void FillGeneralNotificationParams(SPLICER_EVENT_NOTIFICATION_PARAMETERS *p_notification_params);
void NotifyTooLate(const SPLICER_SWITCH_DATA *p_switch_data); 
void NotifyMissed(SPLICER_SWITCH_DATA *p_switch_data); 
void NotifySplice(SPLICER_SWITCH_DATA *p_switch_data);
void NotifySetPosition(MS_STATUS    result, 
		       const XI64  *p_position_in_prev_entry, 
		       const XI64  *p_position_in_cur_entry, 
		       uint32_t     from_playlist_entry_id, 
		       uint32_t     to_playlist_entry_id, 
		       XCONNECTION  from_xcon, 
		       XCONNECTION  to_xcon); 
void NotifySetSpeed(void);
void NotifyStartDisplayingAsset(MS_STATUS result, 
				uint32_t cur_displayed_id, 
				XCONNECTION cur_displayed_xcon, 
				const XI64* p_cur_position); 
void NotifyStopDisplayingAsset(MS_STATUS    result,
			       uint32_t     stopped_playlist_entry_id,
			       XCONNECTION  xcon_of_get_position_item,
			       const XI64*        p_time_pos); 
void NotifyTooCloseToLive(uint32_t    cur_displayed_id, 
			  XCONNECTION cur_displayed_xcon); 


/* for validating set position */
void ValidateAndSetPosition(XI64 * p_destination, const XI64 * p_source, ITEM_ACTION_LIST *p_action_list, int halted_item_speed); 

/* Fake Point*/
void AddFakePointsIfNeeded(const SPLICER_SWITCH_POINT_DEFINITION *p_switch_point_def_to_check); 
void RoundAdDuration(_in_  const XI64* p_duration, 
		     _out_ XI64* p_rounded_duration);

void GetItemAndActionsForGetPosition(ITEM** p_p_item_for_get_position, ITEM_ACTION_LIST *p_get_position_action_list); 

SPLICER_XCON_DATA* GetDisplayedXconData(void); 
uint32_t GetDisplayedEntryId(void); 

/* splicer request handling*/
void HandleSplicerRequestCancelSwitchDef(_in_ const SPLICER_REQUEST *p_user_request); 
void HandleSplicerRequestAddSwitchDef(_in_ const SPLICER_REQUEST		*p_user_request);
void HandleSplicerRequestUpdateSwitchDef(_in_ const SPLICER_REQUEST		*p_user_request);
void HandleSplicerRequestSetStartLiveInSubstParams(_in_ const SPLICER_REQUEST *p_user_request); 

/* general helpers */
XBOOL IsAbsoluteFirstArgMinusSecondArgSmallerThanThirdArg(const XI64* p_first_arg, const XI64* p_second_arg, const XI64* p_third_arg); 

/* print swtich point definition*/
void PrintSwitchPointDefinition(SPLICER_SWITCH_POINT_DEFINITION* p_switch_point); 
void PrintTransitionPointDefinition(SPLICER_TRANSITION_POINT_DEFINITION* p_transition_point_definition, const char* const description); 

/* Printing functions (not compiled in non_debug version) */
#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
const char *SplicerRequestHandlerFsmEventToString(
    _in_ SPLICER_REQ_HANDLER_FSM_EVENT_TYPE event);

const char *SplicerRequestHandlerFsmStateToString(
    _in_ SPLICER_REQ_HANDLER_FSM_STATE state);
#endif /* (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE) */

};
};
#endif /* SPLICER_HPP */


