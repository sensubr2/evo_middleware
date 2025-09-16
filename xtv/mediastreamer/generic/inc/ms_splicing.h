/*
Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
*/

/**
 * @mainpage MS splicing - Media Streamer
 *
 * MS splicing Header File
 *
 * Splicing is a functionality to quickly switch between assets (add substitution)
 *
 * @author Elad Dinur
 *
 *
 */

/**
 * @brief Media Streamer (MS) splicing API
 *
 */

#ifndef MS_SPLICING_H
#define MS_SPLICING_H

/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */

/* project include files */
#include "xtvtypes.h"
#include "ms.h"
#include "system_common.h"
#include "systemtime.h"

/**
 * @defgroup MS_API_SPLICING_GROUP MS Splicing interface
 *
 * @{
 */

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#define MSM_SPLICER_IF_ID               (16)

/** @brief MSM_SPLICER_STATUS different values */
enum MSM_SPLICER_STAT_VAL
{
    MSM_SPLICER_STAT_VAL_OK = 0,
    MSM_SPLICER_STAT_VAL_OUT_PTS_TIMEOUT,
    MSM_SPLICER_STAT_VAL_IN_PTS_TIMEOUT,
    MSM_SPLICER_STAT_VAL_ERROR,
};

/* @brief SYSTEM_STATUS values for use by MS_SPLICING and for event_status in MS_SPLICING_EVENT_SPICE */
#define MSM_SPLICER_STATUS_OK   (SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_SPLICER_IF_ID, SEVERITY_NONE, MSM_SPLICER_STAT_VAL_OK))  /*!< @brief Success status */
#define MSM_SPLICER_STATUS_OUT_PTS_TIMEOUT (SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_SPLICER_IF_ID, SEVERITY_SEVERE, MSM_SPLICER_STAT_VAL_OUT_PTS_TIMEOUT))    /*!< @brief Out PTS timeout status */
#define MSM_SPLICER_STATUS_IN_PTS_TIMEOUT (SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_SPLICER_IF_ID, SEVERITY_SEVERE, MSM_SPLICER_STAT_VAL_IN_PTS_TIMEOUT))  /*!< @brief In PTS timeout status */
#define MSM_SPLICER_STATUS_ERROR    (SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_SPLICER_IF_ID, SEVERITY_SEVERE, MSM_SPLICER_STAT_VAL_ERROR)) /*!< @brief General failure status */


#define MS_SHREC_POSITION_MSEC              xint64_t
#define MS_SHREC_POSITION_PACKET_NUM        xint64_t
#define MS_PTS                              xint64_t

#define MSM_UNIT_INVALID                0x00000000U /*!< @brief invalid value (don't use it) */
#define MSM_UNIT_V_OFFSET               0x00000001U /*!< @brief Offset from v-file in milliseconds (according to reference point) */
#define MSM_UNIT_ABS_POSITION           0x00000002U /*!< @brief Absolute position in milliseconds */
#define MSM_UNIT_UTC                    0x00000004U /*!< @brief Absolute time in UTC */
#define MSM_UNIT_ABS_BYTES              0x00000008U /*!< @brief Absolute position in bytes */
#define MSM_UNIT_VFLIST_OFFSET          0x00000010U /*!< @brief Offset from v-file list in milliseconds (according to reference point) */
#define MSM_UNIT_VFLIST_ABS_POSITION    0x00000020U /*!< @brief v-file list absolute position in milliseconds */
#define MSM_UNIT_VFLIST_ABS_BYTES       0x00000040U /*!< @brief v-file list absolute position in bytes */
#define MSM_UNIT_UTC_MSEC               0x00000080U /*!< @brief Absolute time in UTC with millisecond accuracy (only supported for OTT_ABR_LIVE) */
#define MSM_UNIT_LAST                   0x000000FFU /*!< @brief Last value (don't use it)*/

/**
 * @brief Bit mask of one or more values of MSM_UNIT
 */
typedef uint32_t MSM_UNIT;
typedef MSM_UNIT MSM_UNITS;

/** @brief Reference point */
typedef enum MSM_REF_POINT_TAG
{
    MSM_REF_POINT_UNDEF = 0,    /*!< @brief uninitialized relative value */
    MSM_REF_POINT_VSTART,       /*!< @brief relative to the vstart */
    MSM_REF_POINT_VEND,         /*!< @brief relative to the vend */
    MSM_REF_POINT_VORIGIN,      /*!< @brief relative to the vorigin */
    MSM_REF_POINT_LIVE,         /*!< @brief relative to the live recording. This value can only be negative */
    MSM_REF_POINT_POSITION,     /*!< @brief absolute position */
    MSM_REF_POINT_CURRENT,      /*!< @brief current playback position */
    MSM_REF_POINT_VFLIST_START, /*!< @brief relative to the v-file list start */
    MSM_REF_POINT_VFLIST_END,   /*!< @brief relative to the v-file list end */
    MSM_REF_POINT_LAST          /*!< @brief Last value (don't use it)*/
} MSM_REF_POINT;

/*
  @brief MS_SPLICER_TRANSITION_POINT_DATA_TYPE bitmask identifying the data
  supplied in the transition point definition
 */
typedef enum MS_SPLICER_TRANSITION_POINT_DATA_TYPE_TAG
{
    MS_SPLICER_TRANSITION_POINT_DATA_TYPE_INVALID           = 0x00,
    MS_SPLICER_TRANSITION_POINT_DATA_TYPE_PTS               = 0x01,
    MS_SPLICER_TRANSITION_POINT_DATA_TYPE_PACKET_NUMBER     = 0x02,
    MS_SPLICER_TRANSITION_POINT_DATA_TYPE_VFILE_TIME_OFFSET = 0x04,
    MS_SPLICER_TRANSITION_POINT_DATA_TYPE_SHREC_TIME_OFFSET = 0x08,
    MS_SPLICER_TRANSITION_POINT_DATA_TYPE_IS_ESTIMATED_PACKET_TIME  = 0x10,
    MS_SPLICER_TRANSITION_POINT_DATA_TYPE_LAST                      = 0x20
} MS_SPLICER_TRANSITION_POINT_DATA_TYPE;

/**
 * @brief transition point definition for switch point
 */
typedef struct _MS_SPLICING_TRANSITION_POINT_DEFINITION
{
    MS_PTS                                pts; /*!< @brief The in or out PTS of the switch point */
    MS_SHREC_POSITION_MSEC                shrec_msec_position; /*!< @brief Absolute position in SHREC of the switch point */
    MS_SHREC_POSITION_PACKET_NUM          shrec_packet_number; /*!< @brief The packet number of the switch point*/
    MS_SPLICER_TRANSITION_POINT_DATA_TYPE data_type_bitmask; /*!< @brief Defines which of the above fields has a legal value */
    bool                                  is_estimated_packet_time; /*!< @brief states if the time was estimated */
} MS_SPLICING_TRANSITION_POINT_DEFINITION ;

typedef enum _MS_SPLICE_EVENT_TYPE
{
    MS_SPLICE_EVENT_TYPE_INVALID = 0,
    MS_SPLICE_EVENT_TYPE_START_DISPLAYING_ASSET,
    MS_SPLICE_EVENT_TYPE_STOP_DISPLAYING_ASSET,
    MS_SPLICE_EVENT_TYPE_SET_POSITION,
    MS_SPLICE_EVENT_TYPE_SPLICE,
    MS_SPLICE_EVENT_TYPE_SPEED_CHANGE,
    MS_SPLICE_EVENT_TYPE_LAST,
} MS_SPLICE_EVENT_TYPE;


/** @brief The switch data definition*/
typedef struct MS_SPLICING_SWITCH_DEFINITION_TAG
{
    uint32_t                    from_playlist_entry_id;/*!< @brief The outgoing entry id in playlist
                                   (for reverse MSM will use this as the incoing)*/
    uint32_t                    to_playlist_entry_id;  /*!< @brief The incoming entry id in playlist
                                     (for reverse MSM will use this as the outgoing)*/
    XCONNECTION                 from_xcon;           /*!< @brief The outgoing xcon
                                   (for reverse MSM will use this as the incoing)*/
    XCONNECTION                 to_xcon;           /*!< @brief The incoming xcon
                                     (for reverse MSM will use this as the outgoing)*/
    MS_SPLICING_TRANSITION_POINT_DEFINITION from_transition_point; /*!< @brief The out-point of the switch
                                     (for reverse MSM will use this as the in-point)*/
    MS_SPLICING_TRANSITION_POINT_DEFINITION to_transition_point;   /*!< @brief The in-point of the switch
                                    (for reverse MSM will use this as the out-point)*/
    MS_SPLICING_TRANSITION_POINT_DEFINITION main_transition_point; /*!< @brief The underlying out-point in the main asset
                                    (in case of main to ad transition it will have the
                                    same values as from_transition_point)*/
    MS_SPLICING_TRANSITION_POINT_DEFINITION to_asset_estimated_end_transition_point;   /*!< @brief  The estimated transition point to main from the "to" asset,
                                                                                            if the "to" asset is an ad. Only duration should be
                                                                                            given here. */
    MS_SPLICING_TRANSITION_POINT_DEFINITION from_asset_estimated_start_transition_point;    /*!< @brief The estimated transition point to main from the "from" asset,
                                                                                            if the "from" asset is an ad. Only duration should be
                                                                                            given here. */
} MS_SPLICING_SWITCH_DEFINITION;

/** @brief The switch notification */
typedef struct MS_SPLICING_SWITCH_NOTIFICATION_DATA_TAG
{
    uint32_t    from_playlist_entry_id; /*!< @brief The entry id in playlist that was switched out*/
    uint32_t    to_playlist_entry_id; /*!< @brief The entry id in playlist that was switched in*/
    XCONNECTION from_xcon; /*!< @brief The outgoing mcon */
    XCONNECTION to_xcon; /*!< @brief The incoming mcon */
    int32_t     speed; /*!< @brief The speed while doing the trasition */
} MS_SPLICING_SWITCH_NOTIFICATION_DATA;

typedef enum _MS_SPLICING_EVENT
{
    MS_SPLICING_EVENT_INVALID = 0,
    MS_SPLICING_EVENT_START_DISPLAYING_ASSET,  /*!< @brief This is relevant for all displayed assets except starting live with live - live start event is out of MS hands.
                                                       this event will be raised only if the start of displaying the asset was not because of splice or set position */
    MS_SPLICING_EVENT_STOP_DISPLAYING_ASSET,   /*!< @brief This is relevant for all displayed assets except stopping live in live - live stop event is out of MS hands.
                                                  this event will be raised only if the stop of displaying the asset was not because of splice or set position */
    MS_SPLICING_EVENT_SET_POSITION,            /*!< @brief raised in set position event.*/
    MS_SPLICING_EVENT_SPLICE,                  /*!< @brief raised in splice event.*/
    MS_SPLICING_EVENT_SPEED_CHANGE,            /*!< @brief raised in speed change event.*/
    MS_SPLICING_EVENT_MISSED,                  /*!< @brief raised when a switch that was defined by estimation was performed.*/
    MS_SPLICING_EVENT_TOO_LATE,                /*!< @brief raised when a switch definition arrived too late and can not be performed.*/
    MS_SPLICING_EVENT_TOO_CLOSE_TO_LIVE,       /*!< @brief raised when a switch definition of start live in substitution arrived too close to subst end, or even after the end, and thus
                                                       start live in substitution scenario can not be completed. */
    MS_SPLICING_EVENT_SUBSTITUTION_RESET_COMPLETE, /*!< @brief raised when substitution reset is completed. right now this event applies only for live MC.
                                                        TBD for playback MC later.*/
    MS_SPLICING_EVENT_LAST,
} MS_SPLICING_EVENT;

typedef struct _MSM_ASSET_INFORMATION
{
    uint32_t    displayed_playlist_entry_id; /*!< @brief   The displayed playlist entry id */
    XCONNECTION media_connection; /*!< @brief   The xcon of the playlist entry id*/
    xint64_t    position_in_entry; /*!< @brief   The position relative to the playlist entry id */
    xint64_t    abs_main_position_in_entry; /*!< @brief   The position relative to the main entry */
} MS_ASSET_INFORMATION;

typedef struct _MSM_SWITCH_POINT_DEF_ID
{
    uint32_t    to_playlist_entry_id;
    uint32_t    from_playlist_entry_id;
} MS_SWITCH_POINT_DEF_ID;

typedef struct _MS_SPLICING_EVENT_PARAMS_SINGLE_ASSET
{
    MS_ASSET_INFORMATION current_asset;
} MS_SPLICING_EVENT_PARAMS_SINGLE_ASSET;

typedef struct _MS_SPLICING_EVENT_PARAMS_MULTI_ASSET
{
    MS_ASSET_INFORMATION current_asset;
    MS_ASSET_INFORMATION previous_asset;
} MS_SPLICING_EVENT_PARAMS_MULTI_ASSET;

typedef struct _MS_SPLICING_EVENT_PARAMS_SPEED_CHANGE
{
    MS_ASSET_INFORMATION current_asset;
    int32_t              new_speed;
} MS_SPLICING_EVENT_PARAMS_SPEED_CHANGE;

typedef struct _MS_SPLICING_EVENT_PARAMS_TOO_LATE
{
    MS_SWITCH_POINT_DEF_ID too_late_switch_point_def_id;
} MS_SPLICING_EVENT_PARAMS_TOO_LATE;

typedef union _MS_SPLICING_EVENT_PARAMS_UNION
{
    MS_SPLICING_EVENT_PARAMS_SINGLE_ASSET  start_displaying_asset_params;
    MS_SPLICING_EVENT_PARAMS_SINGLE_ASSET  stop_displaying_asset_params;
    MS_SPLICING_EVENT_PARAMS_MULTI_ASSET   set_position_params;
    MS_SPLICING_EVENT_PARAMS_MULTI_ASSET   splice_params;
    MS_SPLICING_EVENT_PARAMS_MULTI_ASSET   missed_params;
    MS_SPLICING_EVENT_PARAMS_SPEED_CHANGE  speed_change_params;
    MS_SPLICING_EVENT_PARAMS_TOO_LATE      too_late_params;
} MS_SPLICING_EVENT_PARAMS_UNION;

typedef struct _MS_SPLICING_EVENT_MESSAGE
{
    /* the following will be sent at every notification */
    MS_SPLICING_EVENT     event_type;                                /*!< @brief    event type */
    XCONNECTION           main_asset_media_connection;               /*!< @brief    main asset media connection for the displayed asset*/
    int32_t               speed;                                     /*!< @brief    current speed of the displayed asset   */
    SYSTEM_STATUS         event_status;                              /*!< @brief    status - relevant only for SPLICE events*/
    uint32_t              milliseconds;                              /*!< @brief    millisec of time stamp of the event in SYSTEMTIME_GetTimeMillis*/
    SYSTEMTIME_TIMEDATE   systemtime;                                /*!< @brief    system time of time stamp of the event in SYSTEMTIME_GetTimeMillis */

    /* This union holds the parameters for each of the defined event types*/
    MS_SPLICING_EVENT_PARAMS_UNION u;

    /* requested values  */
    uint32_t              cur_displayed_playlist_entry_id;           /*!< @brief    deprecated the current displayed playlist entry id  as defined in the switch point definition */
    XCONNECTION           cur_media_connection;                      /*!< @brief    deprecated the current displayed media connection                                             */
    xint64_t              position_in_cur_entry;                     /*!< @brief    deprecated position is given in milliseconds relative to current asset. If live is the asset of relevant entry, position will be zero*/

    /* the following entries (previous displayed asset) are used in SET_POSITION and SPLICE */
    uint32_t              previous_displayed_play_list_entry_id;     /*!< @brief    deprecated the previous playlist entry id that was displayed   */
    XCONNECTION           previous_media_connection;                 /*!< @brief    deprecated the previous media connection that was displayed    */
    xint64_t              position_in_prev_entry;                    /*!< @brief    deprecated position in milli of the previously displayed asset. If live is the asset of relevant entry, position will be zero */

    /* The too late switch point id */
    uint32_t              to_playlist_entry_id_too_late;             /*!< @brief    deprecated to playlist entry id of the switch point that was too late */
    uint32_t              from_playlist_entry_id_too_late;           /*!< @brief    deprecated from playlist entry id of the switch point that was too late */

    /* These will be sent at each notification */
} MS_SPLICING_EVENT_MESSAGE;

/** @brief Vfile time units
*/
typedef struct MSM_VFILE_POSITION_TAG
{
    MSM_REF_POINT relative_to; /*!< The relative position to which Offset relates. */
    xint64_t      offset; /*!< The offset in  milli seconds within the VFile, relative to relative_to origin. */
} MSM_VFILE_POSITION;

/**
 * @brief The data of the position event
 */
typedef struct MSM_POSITION_TAG
{
    MSM_VFILE_POSITION  vfile_offset_msec; /*!< @brief offset in milli seconds in the vfile */
    xint64_t            abs_position_msec; /*!< @brief Absolute position */
    SYSTEMTIME_TIMEDATE utc;               /*!< @brief Absolute UTC time in seconds of position */
    xint64_t            abs_bytes;         /*!< @brief Absolute position in bytes */
    xint64_t            utc_msec;          /*!< @brief UTC time in milli seconds for units MSM_UNIT_UTC_MSEC */
} MSM_POSITION;

/**
 * @brief Notification function for splice events
 *
 * @param xcon Connection for which the notification is given.
 * @param status status of the notificaton
 * @param speed speed when event occured
 * @param event_type the event type
 * @param cur_displayed_playlist_entry_id  the currently displayed asset id
 * @param cur_media_connection             the currently displayed media connection
 * @param position_in_cur_entry            the position in current entry
 * @param prev_displayed_playlist_entry_id the previously displayed asset id
 * @param prev_media_connection            the previously displayed media connection
 * @param position_in_prev_entry           the position in the previous entry
 *
 */

typedef void (*MSNFY_SpliceEventsMessages)(MS_SPLICING_EVENT_MESSAGE message);

/**
 * @brief Callback definition, mediastreamer notifies when halt has ended
 * @pre MS_SPLICING_Halt was called.
 *
 * @temporal synchronous, immediate
 */
typedef void (*MS_SPLICING_HALT_CALLBACK)(XCONNECTION   main_asset_xcon,
                        MS_STATUS                       switch_status,
                        const void                      *p_private_data);


/**
 * @brief Callback definition, mediastreamer notifies result of IsSwitchPointDefTooLate
 * @pre MS_SPLICING_IsSwitchPointDefTooLate was called.
 *
 * @temporal synchronous, immediate
 */
typedef void (*MS_SPLICING_IS_TOO_LATE_CALLBACK)(XCONNECTION        main_asset_xcon,
                                                 MS_STATUS          status,
                                                 uint32_t           from_playlist_entry_id,
                                                 uint32_t           to_playlist_entry_id,
                                                 int32_t            speed,
                                                 bool               is_too_late);

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
MS_STATUS MS_SPLICING_Init (void);
MS_STATUS MS_SPLICING_Term (void);
MS_STATUS MS_SPLICING_SubstitutionStart(XCONNECTION main_asset_xcon,
                        MS_XCON_TYPE   xcon_type);

MS_STATUS MS_SPLICING_SubstitutionEnd(XCONNECTION main_asset_xcon);

/*===========================================================================*/
/** @brief Defines a switch point for switching between assets.

  @param[in] main_asset_xcon : the xconnection which is the main asset of the splicing
  @param[in] from_playlist_entry_id : playlist id of the content to switch from
  @param[in] to_playlist_entry_id : playlist id of the content to switch to
  @param[in] from_xcon : the xconnection of the asset to exit from
  @param[in] to_xcon : the xconnection of the asset to enter
  @param[in] from_transition_point : the from transition point description
  @param[in] to_transition_point : the to transition point description
  @param[in] main_transition_point : the transition point on the main asset (needed in ad to ad).
  @param[in] callback : callback function to call when switch occurs.
  @param[in] user_data : client data for the callback

  @return
  MS_STATUS_OK         -- The operation succeeded.
  MS_STATUS_ERROR     -- A general error occurred.

  Temporal Properties: Synchronous, short
*/

PUBFUNC MS_STATUS MS_SPLICING_SwitchPointDef(XCONNECTION main_asset_xcon,
                                        MS_SPLICING_SWITCH_DEFINITION *p_switch_point_def);

/*===========================================================================*/
/** @brief Reset a substitution

  @param[in] main_asset_xcon : the xconnection which is the main asset of the splicing

  @return
  MS_STATUS_OK         -- The operation succeeded.
  MS_STATUS_ERROR     -- A general error occurred.

  Temporal Properties: Synchronous, short
*/

PUBFUNC MS_STATUS MS_SPLICING_SubstitutionReset(XCONNECTION main_asset_xcon);

/**
 * @brief Registers a callback for the splice events
 *
 * @pre A function was not registered
 *
 * @param func function to register
 *
 * @return MS_STATUS_OK on success.
 *         MS_STATUS_ERROR on error.
 *
 * @temporal synchronous, immediate
 */
PUBFUNC MS_STATUS MS_RegisterSpliceEventsNfy(MSNFY_SpliceEventsMessages   func);

MS_STATUS MS_SPLICING_CancelSwitchPointDef( XCONNECTION main_asset_xcon,
                                            uint32_t    from_playlist_entry_id,
                                            uint32_t    to_playlist_entry_id);

MS_STATUS MS_SPLICING_Halt( XCONNECTION                 main_asset_xcon,
                            MS_SPLICING_HALT_CALLBACK   halt_ended_callback,
                            const void                  *p_private_data);

MS_STATUS MS_SPLICING_Resume(XCONNECTION    main_asset_mcon);

MS_STATUS MS_SPLICING_IsSwitchPointDefTooLate(XCONNECTION                       main_asset,
                                              uint32_t                          from_playlist_entry_id,
                                              uint32_t                          to_playlist_entry_id,
                                              MS_SHREC_POSITION_MSEC            shrec_msec_position,
                                              MS_SHREC_POSITION_PACKET_NUM      shrec_packet_number,
                                              MS_SPLICING_IS_TOO_LATE_CALLBACK  callback);

MS_STATUS MS_SPLICING_SetStartLiveInSubstitionParameters(XCONNECTION                main_asset,
                                                        uint32_t                    starting_subst_entry_id,
                                                        bool                        is_start_subst_offset_valid,
                                                        MS_SHREC_POSITION_MSEC     shrec_msec_position);
/** @}
    * End of group belonging
    */

#endif /* MS_SPLICING_H */
