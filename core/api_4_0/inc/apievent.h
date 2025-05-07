/*****************************************************************************
*  Copyright (c) 1995  : DMV - DigiMedia Vision
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    Phase One API
*  Task/Module Name    :    GUI
*  File Name           :
*  Author              :    Peter Rogers
*  Originated          :
*
*  Description         :  Event Definitions
*                      :
*
******************************************************************************
*
*  Modification History
*  --------------------
*  Issue    Author   Date     Time     Comment
*
*  $Revision:   1.25  $$Author:   ramaraom  $$Date:   May 07 2007 12:51:42  $
*
******************************************************************************/

#ifndef APIEVENT_H
#define APIEVENT_H

/*! \file apievent.h
 *  \brief API for Event Definitions.
 */

/**************
 *  Defines   *
 **************/

/*! \ingroup apievents_defines
 * @{
 */
#define EVENT_MASK_NONE             0xFFFFFFFFUL
            /*!<  Event Mask does not exist */

#define EV_SYSTEM_MSK              0xFFFF0000UL
            /*!< System Event mask */
#define EV_SYSTEM                   0x00000000UL
            /*!<  SystemEvent */
#define EV_STARTUP                  0x00000010UL
            /*!<  Event start-up   */
#define EV_COMMENCE EV_STARTUP
            /*!<  Event Commence  */
#define EV_MARKER                   0x00000020UL
            /*!<  Event marker  */

#define EV_WIFI_DEVICE_SCAN_STATUS                         0x00001004UL
            /*!<  WiFi Scan event   */
#define EV_WIFI_AP_CONNECTION_STATUS                       0x00001005UL
            /*!<  WiFi Access Point Connection event  */
#define EV_WIFI_WPS_REGISTRATION_STATUS                    0x00001006UL
            /*!<  WiFi WPS registration event*/

            /*!<  WiFi AP station association status*/
#define EV_WIFI_AP_STA_ASSOCIATION_STATUS                    0x00001007UL

/*! @} */

/*! \ingroup apievents_structs
 * @{
 */
/*! \ brief   Structure for Payload marker */
typedef struct
{
    ULONG marker;
} PL_MARKER;

#define EV_DCSS_REPROGRAM_STATUS       0x00001008UL

/*! \brief   DCSS Reprogram status */
typedef enum
{
    DCSS_REPROGRAM_NONE,
    DCSS_REPROGRAM_STARTED,
    DCSS_REPROGRAM_DONE,
    DCSS_REPROGRAM_FAILED/*Will post in stop and failure case  scenario*/
}DCSS_REPROGRAM_STATUS;


/*! \brief   DCSS reprogramming status information */
typedef struct pl_dcss_reprogram_status_
{
    DCSS_REPROGRAM_STATUS dcss_reprogram_status;
    ULONG dcss_vendor_type;/*will map this to apitype.h vendor structure*/
} PL_DCSS_REPROGRAM_STATUS;
/*! @} */


/*! \ingroup apievents_defines
 * @{
 */
#define EV_PNP_DEVICE          0x00001000UL
            /*!<  PnPDeviceEvent */
#define EV_PNP_DEVICE_MASK     0xFFFFF000UL
            /*!< PnP Device Event mask */
#define EV_PNP_DEVICE_ATTACH    0x00001001UL
            /*!< PnP Device Attach */
#define EV_PNP_DEVICE_DETACH    0x00001002UL
            /*!< PnP Device Detach */
#define EV_MSTG_RESULT_AVAILABLE    0x00001003UL
            /*!< USB CAM Device attach */
#define EV_USB_CAM_DEVICE_EVENT_PLUGGED      0x00001004UL
            /*!< USB CAM Device Detach */
#define EV_USB_CAM_DEVICE_EVENT_UNPLUGGED    0x00001005UL

            /*!< Mass Storage result available */
/*! @} */

/*! \ingroup apievents_defines
 * @{
 */
#define EV_SERVICE_MONITOR          0x00010000UL
            /*!<   Service Monitor Event   */
#define EV_SERVICE_MONITOR_MASK     0xFFFF0000UL
            /*!<   Event for Service Monitor Mask   */
#define EV_SERVICE_STATUS               0x00010001UL
            /*!<   Event for Status of Service  */
#define EV_SIGNAL_QUALITY               0x00010002UL
            /*!<  Event for Quality of signal   */
#define EV_COMPONENT_STATUS             0x00010003UL
            /*!<   Status of the component   */
#define EV_ITINERANT_END                0x00010004UL
            /*!<   End of itinerant  */
#define EV_CURRENT_SUBTITLE_LANGUAGE    0x00010005UL
            /*!<   Present subtitle language    */
#define EV_CURRENT_AUDIO_LANGUAGE       0x00010006UL
            /*!<   Present audio language   */
#define EV_VIDEO_PARAMETERS             0x00010007UL
            /*!<   Event for video parameters   */
#define EV_AUDIO_PARAMETERS             0x00010008UL
            /*!<   Event for video parameters    */
#define EV_NETWORK_SEARCH_MODE_START    0x00010009UL
            /*!<   Network search is in Start mode */
#define EV_NETWORK_SEARCH_MODE_PROGRESS 0x0001000AUL
            /*!<   Network search is in progress mode  */
#define EV_NETWORK_SEARCH_MODE_TS_FOUND 0x0001000BUL
            /*!<   Transport stream(TS) found on network search    */
#define EV_NETWORK_SEARCH_MODE_STOP     0x0001000CUL
            /*!<   Network search is in progress mode  */
#define EV_XCONNECTION_NEW_STATUS       0x0001000DUL
            /*!<    New status of xconnection   */
#define EV_AUDIO_FILE_PLAY_STATUS       0x0001000EUL
            /*!<    Audio file play status   */
#define EV_NEW_CHANNEL_DEFINITION       0x0001000FUL
            /*!<    Definition for new channel   */
#define EV_SIGNAL_QUALITY_XT            0x00010010UL
            /*!<    Signal quality extended   */
#define EV_NETWORK_SEARCH_MODE_TS_FOUND_EX     0x00010011UL
            /*!<    TS found extended   */
#define EV_EITSC_SCAN_STATUS              0x00010013UL
            /*!<   Event to start/stop EIT SCAN  */
#define EV_HOME_TS_MONITORING_STATUS    (0x00010014UL)
            /*!< Event to notify if box is tuned to home network or not */
#define EV_NOTIFY_HOME_TS_FOUND         (0x00010015UL)
            /*!<   Event to notify Home TS found  */
#define EV_NIT_ACQUIRED_ON_HOME_TS      (0x00010016UL)
            /*!<   Event to notify NIT acquired on Home TS  */
#define EV_MFN_ALTERNATE_FREQUENCY_LOCKED (0x00010017UL)
            /*!< Event to Notify application about new MFN frequency locked by core*/
#define EV_NEW_CHANNEL_DEFINITION_EX      (0x00010018UL)
            /*!<    Definition for new channel extension   */
#define EV_MFN_ALTERNATE_FREQUENCY_LOCKED_EX (0x00010019UL)
            /*!< Event to Notify application about new MFN frequency locked by core*/
#define EV_NETWORK_SEARCH_MODE_BAT_FINISHED     (0x00010020UL)
            /*!< Event to Notify application if BAT timeout is reached or configured number of BAT's are acquired */

/*! \ingroup apievents_ftm
 * @{
 */

#define EV_FTM_TUNER_STATUS             0x00010021UL /*!< FTM Status Event */
#define EV_FTM_DETECTION_STATUS         0x00010022UL /*!< FTM Detection Event */

/*! @} */

/*!< Event to Notify TS info to application */
#define EV_NETWORK_SEARCH_MODE_TS_STATUS     (0x00010023UL)

#define EV_SCREEN_MANAGER           0x00020000UL
            /*!<    Screen Manager Events   */
#define EV_OSDAREA_DELETED          0x00020001UL
            /*!<    On Screen Display(OSD) area is deleted  */
#define EV_OSDAREA_ACK              0x00020002UL
            /*!<    On Screen Display(OSD) area is acknowleged  */
#define EV_GRAPHIC_OBJECT_DISPLAY   0x00020003UL
            /*!<    Event to display the graphic object   */
#define EV_GRAPHIC_OBJECT_REMOVE    0x00020004UL
            /*!<    Event to remove the graphic object  */
#define EV_SCREEN_MANAGER_MASK      0xFFFF0000UL
            /*!<     Event for masking screen manager   */
#define EV_DUMMY_MSG    0xFFFFFFFEUL
            /*!<  Dummy Event for App Queue */

/*! @} */

/*! \ingroup apievents_structs
 * @{
 */
/*! \brief    Screen Manager Payloads for On Screen Display(OSD) area is deletion */
typedef struct pl_osdarea_deleted
{
    TAG area_tag;
}PL_OSDAREA_DELETED;
/*! @} */

/*structure for DROID event*/
typedef struct
{
	ULONG testcase_id;
       USHORT status;
       ULONG reserved;
}DROID_EVENT;


/*! \ingroup apievents_defines
 * @{
 */
#define EV_GUI                      0x00030000UL
            /*!<  GUI(Graphical User Interface)  Events      */
#define EV_GUI_MSK                 0xFFFF0000UL
            /*!<   GUI(Graphical User Interface) mask events   */
#define EV_END_OF_LIST              0x00030001UL
            /*!<  Event stating end of list  */

/*! \brief   these pseudo-events are sent from the application to the List Manager */
#define EV_LM_NEXT_ITEM             0x00030101UL
            /*!<   Event for next item in the List Manager(LM)   */
#define EV_LM_PREV_ITEM             0x00030102UL
            /*!<   Event for previous item in the List Manager(LM)     */
#define EV_LM_NEXT_PAGE             0x00030103UL
            /*!<  Event for next page in the List Manager(LM)      */
#define EV_LM_PREV_PAGE             0x00030104UL
            /*!<  Event for previous page in the List Manager(LM)      */

#define EV_DB_MANAGER               0x00040000UL
            /*!<   Database Manager(DB) Manager Events    */
#define EV_DB_MANAGER_MSK              0xFFFF0000UL
            /*!<  Database Manager(DM) event mask  */
#define EV_NEW_EIT_PF_SUB_TABLE         0x00040001UL
            /*!<  New Event Information Table(EIT) -Present following(PF) sub-table  */
#define EV_NEW_EIT_SCH_SUB_TABLE        0x00040002UL
            /*!<  New Event Information Table(EIT) -Present following(PF) schedule sub-table       */
#define EV_NEW_BAT_SUB_TABLE            0x00040003UL
            /*!<   New Bouquet Association table(BAT) sub -table   */
#define EV_NEW_SDT_SUB_TABLE            0x00040004UL
            /*!<  New Service description table(SDT) sub -table       */
#define EV_NEW_PDT_SUB_TABLE            0x00040005UL
            /*!<  New Program description table(PDT) sub -table       */
#define EV_NEW_EIT_REF_SUB_TABLE        0x00040006UL
            /*!<  New Event Information Table(EIT) Reference sub-table        */
#define EV_NEW_NIT_SUB_TABLE            0x00040007UL
            /*!<  New Network Information Table(NIT) sub-table       */
#define EV_AZ_LIST_SEARCH_RESULT_READY  0x00040008UL
            /*!<  Event stating result is ready for searching through A to Z list       */
#define EV_NEW_TDT_SUB_TABLE            0x00040009UL
            /*!<  New Time Decription Table(TDT) sub -table  */
#define EV_SERVICE_LIST_ACQUISITION_STATUS 0x0004000AUL
            /*!<   Event for cmdc service list acquisition status   */
#define EV_ALL_SDT_COLLECTION_STATUS    0x0004000BUL
            /*!<  All Service description table(SDT) sub -tables collection status*/
#define EV_DELETE_OLD_BAT_SERVICE_INFO                  0x0004000DUL
           /*!<Delete Old BAT Service>*/
#define EV_NEW_TOT_SUB_TABLE            0x00040010UL
            /*!<  New Time Offset Table(TOT) sub -table      */
#define EV_EVENT_REQ_STATUS             0x00040011UL
            /*!<   Requirement status  */ /* PPV_MULTIOFFER_SUPPORT */
#define EV_NEW_OCT_ACQ_NOTIFY       0x00040012UL
            /*!<  New OCT(On Demand Configuration Table) Acquisition notification   */
#define EV_VOD_NODE_GROUP_ID_ACQ_STATUS     0x00040013UL
            /*!<  Video-on-demand(VOD) node group identifier(ID) acquisition status  */
#define EV_CDB_START_SEARCH                 0x00040014UL
            /*!<  Start search in Compact Database(CDB)  */
#define EV_CDB_CANCEL_SEARCH                0x00040015UL
            /*!<  Cancel search through Compact Database(CDB)  */
#define EV_CDB_SEARCH_COMPLETE              0x00040016UL
            /*!<  Search completed through Compact Database(CDB)  */
#define EV_NIT_SUB_TABLE_SIGN_FAILED        0x00040017UL
            /*!<  NIT(Network Information tabke) sub- table  signature failure */
#define EV_NEW_CONFIG_DOC_ACQUIRED          0x00040018UL
            /*!<  New Configuation Document acquired  */
#define EV_TSBUFFER_HIGH_THRESHOLD_REACHED  0x00040019UL
            /*!<  High Threshold reached for the TS Buffer in Front-end */
#define EV_TSBUFFER_LOW_THRESHOLD_REACHED  0x00040020UL
            /*!<  Low Threshold reached for the TS Buffer in Front-end */
#define EV_CDB_EITSC_FLASH_OPERATION_STATUS 0x0004002AUL
            /*!<  Eitsc flash store or load status */

#define EV_VOD_NODE_GROUP_ID_REF_ACQ_STATUS (0x0004002BUL)
            /*!<  VOD Group Id reference acquisition status */

#define EV_BAT_SUB_TABLE_SIGN_FAILED        0x0004002CUL
            /*!<  BAT(Bouquet Association table) sub- table  signature failure */

#define EV_OCT_SERVER_NAME_RESOLVED			(0x0004002DUL)
	    /*!<  Notification for resolution of OCT carried server name to IP */

#define EV_OOB_GRID_RESP                    0x0004000EUL
            /*!<  Response for the OOB GRID Window Request */
#define EV_CDB_SUB_TABLE_COMPLETE           0x0004000FUL
            /*!<  Notify CDB task about new EITSC sub-table */
#define EV_SUB_TABLE_TIMED_OUT              0x0004001AUL
            /*!<  Notify sub-table timed out */
#define EV_TIME_RETRIEVED               0x0004001BUL
            /*!<  New time details data received from CMDC server */
#define EV_NEW_PAT_SUB_TABLE            0x0004001CUL
            /*!<  New Program Association Table(PAT) sub-table */
#define EV_EIT_FAST_LOAD_COMPLETED        0x0004001DUL
            /*!<  Event Information Table(EIT) -Fast Load Completed       */
#define EV_IPC_TIME_SET                   0x0004001EUL
            /*!<   Event for notifying App task to start Auto-Stanby state machine when IPC time is set from GW, on IPC boot-up */


#define EV_GFX                         0x00054000UL
            /*!<   Graphics Effects(GFX) Task Events   */
#define EV_GFX_MSK                    0xFFFFF000UL
            /*!<   Mask for graphics effects  */
#define EV_CLEAR_STILL_PLANE_STATUS    0x00054001UL
            /*!<   Status notification for clearing still plane  */
#define EV_DRAW_STILL_PICT_STATUS      0x00054002UL
            /*!<   Staus notification for drawing still picture   */
#define EV_STILL_PLANE_TILING_STATUS   0x00054003UL
            /*!<   Staus notification for tiling still plane  */
#define EV_IMAGE_DECODED_STATUS        0x00054004UL
            /*!<   Staus notification for image decoding   */
#define EV_OSD_FADE_COMPLETE           0x00054005UL
            /*!<   Event for completion of On screen Display(OSD) fading   */
#define EV_VIDEO_FRAME_TICK            0x00054006UL
            /*!<    Event for ticks of video frame  */

/*! \brief  NDC CA Events */
#define EV_CONDITIONAL_ACCESS       0x00060000UL
            /*!<   Event for conditional access(CA)  */
#define EV_CONDITIONAL_ACCESS_MSK  0xFFFF0000UL
            /*!<   Mask for  conditional access(CA)  */
#define EV_DISPLAY_MSG              0x00060101UL
            /*!<   Event for displaying message  */
#define EV_CARD_STATUS              0x00060201UL
            /*!<   Status notification of card  */
#define EV_CA_EVENT_STATUS          0x00060202UL
            /*!<   Status of conditional access(CA) event  */
#define EV_EMAIL_NUM_CHANGE         0x00060301UL
            /*!<   Change of Email number  */
#define EV_NEW_EMAIL                0x00060302UL
            /*!<   Event for new Email   */
#define EV_NO_MORE_NEW_EMAIL        0x00060303UL
            /*!<   Event stating absence of new email   */

#define EV_OFFER_PPV                0x00060401UL
            /*!<   Event for Pay-per-view(PPV) offer   */
#define EV_ABORT_PPV                0x00060402UL
            /*!<   Event for abrotion of PPV   */
#define EV_UPDATE_CA_STATUS         0x00060403UL
            /*!<   Event for status notification of updation of conditional access(CA)   */
#define EV_PASSWORD_CLEARED         0x00060501UL
            /*!<   Event for clearing of password   */
#define EV_SMART_CARD_CONFIG        0x00060601UL
            /*!<   Smart card configuration   */
#define EV_COPY_STATUS              0x00060602UL
            /*!<   Status of copying  */
#define EV_CARD_CONFIG_PARAMETERS   0x00060603UL
            /*!<   Card configuration parameters  */
#define EV_APPL_PPV_PARAMETERS      0x00060604UL
            /*!<   Pay-per-view(PPV) parameters for application  */
#define EV_DVB_COUNTRY_CODE         0x00060605UL
            /*!<   Digital Video Broadcasting(DVB) country code  */
#define EV_NCP_MESSAGE              0x00060701UL
            /*!<  NCP (Network Control Protocol) message   */

#define EV_CA_MW_PARENTAL_RATING    0x00060801UL
            /*!<  MW ParenatlRating Events   */

#define EV_MISCELANEOUS             0x00070000UL
            /*!<   Miscellaneous Events */
#define EV_MISCELANEOUS_MASK        0xFFFF0000UL
            /*!<   Event for miscelaneous mask  */
#define EV_DROID_TEST_RESULT   0x00071001UL
            /*!<   DROID Events */
#define EV_TIME                     0x00070100UL
            /*!<   Event for time  */
#define EV_ALARM_CALL               0x00070100UL
            /*!<   Event for alarm call  */
#define EV_TICK_SECOND              0x00070111UL
            /*!<   Event for second ticks  */
#define EV_TICK_MINUTE              0x00070112UL
            /*!<   Event for minute ticks  */
#define EV_TEMPERATURE_WARNING      0x00070113UL
            /*!<   Event for temperature warning   */
#define EV_CALLER_ID_DETAILS        0x00070200UL
            /*!<   Event for caller identifier(ID) details  */
#define EV_MODEM_LINE_STATUS_CHANGE    0x00070201UL
            /*!<   Event for status change of modem line  */
#define EV_USER_CONFIRM_IMMEDIATE_DWLD 0x00070202UL
            /*!<   Confirmation of immediate download by user   */
#define EV_USER_CONFIRM_DOWNLOAD        0x00070203UL
            /*!<   Confirmation of forced/normal download by user   */
#define EV_TTXT_MAGAZINE_STOPPED		0x00070204UL
            /*!<   Event for Teletext Magazine Stopped   */
#define EV_SOUND_PITCH_INFO     0x00070205UL
            /*!<   Event for pitch info from sound device like usb mic   */
#define EV_RF_DEVICE_INITIATE_PAIRING   0x00070206UL
            /*!<   Event for notifying the intiate pairing request for RF Device   */
#define EV_RF_DEVICE_PAIRING_KEY_INFO   0x00070207UL
            /*!<   Event for notifying the pairing key information  */
#define EV_RF_DEVICE_PAIRING_STATUS     0x00070208UL
            /*!<   Event for notifying the pairing status  */
#define EV_RF_DEVICE_BATTERY_STATUS     0x00070209UL
            /*!<   Event for notifying the battery status  */
#define EV_LNB_OVERCURRENT_STATUS       0x00070210UL
			/*!<   Event for notifying the lnb overcurrent status  */
#define EV_RF_DEVICE_UNPAIRING_STATUS   0x00070211UL
            /*!<   Event for notifying the un-pairing status  */
#define EV_RF_DEVICE_RESET_STATUS   0x00070212UL
            /*!<   Event for notifying the reset status  */
#define EV_MGW_SW_DLD_CHECK_HDD_POWER_STATE   0x00070213UL
            /*!<   Event for notifying App task to check HDD power state  */
#define EV_MGW_SW_DLD_RESET_HDD_POWER_USAGE   0x00070214UL
            /*!<   Event for notifying App task to reset the HDD power usage  */
#define EV_MGW_GATEWAY_STATUS_EVENT   0x00070215UL
            /*!<   Event for notifying App task about gateway connection status  */

#define EV_TFTP_SERVICE_START   0x00070216UL
            /*!<   Event for notifying App task to start tftp service  */
#define EV_FORCED_SOFTWARE_DOWNLOAD 0x00070217UL
/*!<   Event for notifying App task of software download emm  */

/*! \ingroup apievents_structs
 * @{
 */
/*! \brief   Payload for parenatal rating for xconn*/
typedef struct pl_mw_parental_rating_info
{
    ULONG xconnection;
    UBYTE parental_rating;
} PL_MW_PARENTAL_RATING_INFO;
/*! @} */

typedef struct pl_lnb_overcurrent_status
{
	ULONG lnb_status;
}PL_LNB_OVERCURRENT_STATUS;

/*! \ingroup apievents_RF_RCU
 * @{
 */
/*! \brief   Max value of pairing keys */
#define MAX_RF_DEVICE_PAIRING_KEY_LEN   (4)

/*! \brief   RF RCU event type */
typedef enum
{
    RF_DEVICE_PAYLOAD_EVENT_TYPE_INITIATE_PAIRING   = 0,
    RF_DEVICE_PAYLOAD_EVENT_TYPE_PAIRING_REQUEST    = 1,
    RF_DEVICE_PAYLOAD_EVENT_TYPE_PAIRING_STATUS     = 2,
    RF_DEVICE_PAYLOAD_EVENT_TYPE_BATTERY_STATUS     = 3,
    RF_DEVICE_PAYLOAD_EVENT_TYPE_UNPAIRING_STATUS   = 4,
    RF_DEVICE_PAYLOAD_EVENT_TYPE_RESET_STATUS       = 5
}RF_DEVICE_PAYLOAD_EVENT_TYPE;

/*! \brief   RF RCU pairing status */
typedef enum
{
    RF_DEVICE_PAIRING_STATUS_SUCCESS,
    RF_DEVICE_PAIRING_STATUS_TIMEOUT,
    RF_DEVICE_PAIRING_STATUS_FAILURE,
    RF_DEVICE_PAIRING_STATUS_COLLISION,
    RF_DEVICE_PAIRING_STATUS_ABORT,
    RF_DEVICE_PAIRING_STATUS_FULL_ABORT,
    RF_DEVICE_PAIRING_STATUS_PENDING,
    RF_DEVICE_PAIRING_STATUS_DUPLICATE_DEVICE_FOUND,
    RF_DEVICE_PAIRING_STATUS_MULTIPLE_DEVICE_FOUND
}RF_DEVICE_PAIRING_STATUS;

/*! \brief   RF RCU un-pairing status */
typedef enum
{
    RF_DEVICE_UNPAIRING_STATUS_SUCCESS
}RF_DEVICE_UNPAIRING_STATUS;

/*! \brief   RF RCU pairing keys information */
typedef struct pl_rf_device_pairing_info_
{
    USHORT device_handle;
    UBYTE pairing_keys[MAX_RF_DEVICE_PAIRING_KEY_LEN];
} PL_RF_DEVICE_PAIRING_INFO;

/*! \brief   RF RCU pairing status information */
typedef struct pl_rf_device_pairing_status_
{
    RF_DEVICE_PAIRING_STATUS pairing_status;
    USHORT device_handle;
} PL_RF_DEVICE_PAIRING_STATUS;
/*! @} */

/*! \brief   RF RCU battery status information */
typedef struct pl_rf_device_battery_status_
{
    USHORT device_handle;
    USHORT battery_level;
} PL_RF_DEVICE_BATTERY_INFO;
/*! @} */

/*! \brief   RF RCU un-pairing status information */
typedef struct pl_rf_device_unpairing_status_
{
    RF_DEVICE_UNPAIRING_STATUS unpairing_status;
    USHORT device_handle;
} PL_RF_DEVICE_UNPAIRING_STATUS;
/*! @} */

/*! \brief   RF reset status */
typedef enum
{
    RF_RESET_SUCCESS,
    RF_RESET_FAILED
}RF_RESET_STATUS;
/*! @} */

/*! \brief   RF RCU un-pairing status information */
typedef struct pl_rf_reset_status_
{
    RF_RESET_STATUS reset_status;
} PL_RF_RESET_STATUS;
/*! @}  */


/*!\brief   Key Stroke Events */
#define EV_KEY                      0x00080000UL
            /*!<    Event for key strokes  */
#define EV_KEY_MASK                 0xFFFF0000UL
            /*!<    Event of key mask  */
/*! @} */

/*! \ingroup apievents_structs
 * @{
 */
/*! \brief   Payload for time duration of key stroke */
typedef struct
{
    ULONG time;
} PL_KEY;
/*! @} */

/*! \brief   Input Source */
typedef enum input_src
{
    RF_REMOTE,
    IR_REMOTE,
    FRONT_PANEL,
    IR_KEYBOARD,
    IR_REMOTE_EYE,
    UNKNOWN_SRC
} INPUT_SRC;
/*! @} */

/*! \brief   Key state */
typedef enum key_state
{
    KEY_UP = 0,
    KEY_DOWN = 1,
    KEY_REPEAT = 2,
    KEY_MAX = 3
} KEY_STATE;
/*! @} */

/*! \brief   Payload for key stroke */
typedef struct
{
    ULONG key_event;
    KEY_STATE key_state;
    INPUT_SRC input_source;
    ULONG time;
    ULONG reserved;
} PL_KEY_HCI;
/*! @} */

/*!<   Event for Infra-red(IR) key for HCI  */
#define EV_KEY_HCI                   0x8000003AUL

/* ULive01952830: Swipe key handling */
/*! \ingroup apievents_structs
 * @{
 */
/*! \brief   Speed levels of swipe key event */
typedef enum
{
    GESTURE_SPEED_LOW,
    GESTURE_SPEED_MEDIUM,
    GESTURE_SPEED_HIGH
}API_GESTURE_SPEED;
/*! @} */

/*! \brief   Directions of swipe key event */
typedef enum
{
    GESTURE_DIR_LEFT,
    GESTURE_DIR_RIGHT,
    GESTURE_DIR_UP,
    GESTURE_DIR_DOWN,
    GESTURE_DIR_DIAGNAL_RIGHT_UP,
    GESTURE_DIR_DIAGNAL_RIGHT_DOWN,
    GESTURE_DIR_DIAGNAL_LEFT_UP,
    GESTURE_DIR_DIAGNAL_LEFT_DOWN
}API_GESTURE_DIRECTION;
/*! @} */

/*! \brief   Payload for key swipe */
typedef struct
{
    API_GESTURE_SPEED speed_level;
    API_GESTURE_DIRECTION direction_side;
    ULONG time;
    ULONG reserved;
} PL_KEY_SWIPE_HCI;
/*! @} */

/*!<   Event for swipe key for HCI  */
#define EV_KEY_SWIPE_HCI            0x8000003BUL

/*! \ingroup apievents_defines
 * @{
 */
#define EV_IR_KEY                   0x00080100UL
            /*!<   Event for Infra-red(IR) key  */
#define EV_IR_KEY_MASK              0xFFFFFF00UL
            /*!<   Event for Infra-red(IR) key mask   */
#define EV_IR_KEY_STANDBY           0x00080110UL
            /*!<   Event for Infra-red(IR) key stand-by  */
#define EV_IR_KEY_TV                0x00080120UL
            /*!<   Event for Infra-red(IR) key for television  */
#define EV_IR_KEY_MENU              0x00080130UL
            /*!<   Event for Infra-red(IR) key menu   */
#define EV_IR_KEY_INFO              0x00080140UL
            /*!<   Event for Infra-red(IR) key information    */
#define EV_IR_KEY_CANCEL            0x00080150UL
            /*!<   Event for Infra-red(IR) key cancellation   */
#define EV_IR_KEY_SELECT            0x00080160UL
            /*!<   Event for Infra-red(IR) key selection   */
#define EV_IR_KEY_MOSAIC            0x00080170UL
            /*!<   Event for Infra-red(IR) key mosaic   */
#define EV_IR_KEY_GUIDE             0x00080180UL
            /*!<    Event for Infra-red(IR) key guide  */
#define EV_IR_KEY_HELP              0x00080190UL
            /*!<    Event for Infra-red(IR) key help    */
#define EV_IR_KEY_MUTE              0x000801A0UL
            /*!<    Event for Infra-red(IR) key mute   */
#define EV_IR_KEY_VOLUME_UP         0x000801A1UL
            /*!<    Event for Infra-red(IR) key to increase volume  */
#define EV_IR_KEY_VOLUME_DN         0x000801A2UL
            /*!<   Event for Infra-red(IR) key to decrease volume   */
#define EV_IR_KEY_NUMBER            0x000801B0UL
            /*!<   Event for Infra-red(IR) key for numbers   */
#define EV_IR_KEY_NUMBER_MASK       0xFFFFFFF0UL
            /*!<   Event for Infra-red(IR) key for masking numbers  */
#define EV_IR_KEY_ZERO              0x000801B0UL
            /*!<   Event for Infra-red(IR) key for number 0  */
#define EV_IR_KEY_ONE               0x000801B1UL
            /*!<    Event for Infra-red(IR) key for number 1    */
#define EV_IR_KEY_TWO               0x000801B2UL
            /*!<   Event for Infra-red(IR) key for number 2     */
#define EV_IR_KEY_THREE             0x000801B3UL
            /*!<   Event for Infra-red(IR) key for number 3     */
#define EV_IR_KEY_FOUR              0x000801B4UL
            /*!<   Event for Infra-red(IR) key for number 4     */
#define EV_IR_KEY_FIVE              0x000801B5UL
            /*!<   Event for Infra-red(IR) key for number 5     */
#define EV_IR_KEY_SIX               0x000801B6UL
            /*!<   Event for Infra-red(IR) key for number 6     */
#define EV_IR_KEY_SEVEN             0x000801B7UL
            /*!<   Event for Infra-red(IR) key for number 7     */
#define EV_IR_KEY_EIGHT             0x000801B8UL
            /*!<   Event for Infra-red(IR) key for number 8     */
#define EV_IR_KEY_NINE              0x000801B9UL
            /*!<   Event for Infra-red(IR) key for number 9     */
#define EV_IR_KEY_CURSOR            0x000801C0UL
            /*!<   Event for Infra-red(IR) key for cursor    */
#define EV_IR_KEY_CURSOR_MASK       0xFFFFFFF0UL
            /*!<   Event for Infra-red(IR) key for cursor mask     */
#define EV_IR_KEY_UP                0x000801C1UL
            /*!<   Event for Infra-red(IR) key to move cursor up   */
#define EV_IR_KEY_DOWN              0x000801C2UL
            /*!<   Event for Infra-red(IR) key to move cursor down  */
#define EV_IR_KEY_LEFT              0x000801C3UL
            /*!<   Event for Infra-red(IR) key to move cursor left   */
#define EV_IR_KEY_RIGHT             0x000801C4UL
            /*!<   Event for Infra-red(IR) key to move cursor right  */
#define EV_IR_KEY_COLOUR            0x000801D0UL
            /*!<   Event for Infra-red(IR) key for colour   */
#define EV_IR_KEY_RED               0x000801D1UL
            /*!<   Event for Infra-red(IR) key for colour :red     */
#define EV_IR_KEY_GREEN             0x000801D2UL
            /*!<   Event for Infra-red(IR) key for colour :green  */
#define EV_IR_KEY_YELLOW            0x000801D3UL
            /*!<   Event for Infra-red(IR) key for colour :yellow   */
#define EV_IR_KEY_BLUE              0x000801D4UL
            /*!<    Event for Infra-red(IR) key for colour: blue  */
#define EV_IR_KEY_CHANNEL_UP        0x000801E1UL
            /*!<   Event for Infra-red(IR) key for channel up  */
#define EV_IR_KEY_CHANNEL_DN        0x000801E2UL
            /*!<   Event for Infra-red(IR) key for channel down  */
#define EV_IR_KEY_PLAY              0x000801E3UL
            /*!<   Event for Infra-red(IR) key for playing key  */
#define EV_IR_KEY_RECORD            0x000801E4UL
            /*!<   Event for Infra-red(IR) key for recording   */
#define EV_IR_KEY_STOP              0x000801E5UL
            /*!<   Event for Infra-red(IR) key for stopping  */
#define EV_IR_KEY_PAUSE             0x000801E6UL
            /*!<   Event for Infra-red(IR) key for pause  */
#define EV_IR_KEY_REWIND            0x000801E7UL
            /*!<   Event for Infra-red(IR) key for rewind  */
#define EV_IR_KEY_FASTFORWARD       0x000801E8UL
            /*!<   Event for Infra-red(IR) key for fast forward action  */
#define EV_IR_KEY_SKIP_REWIND       0x000801E9UL
            /*!<   Event for Infra-red(IR) key for rewinding  */
#define EV_IR_KEY_SKIP_FORWARD      0x000801EAUL
            /*!<   Event for Infra-red(IR) key for skipping forward  */
#define EV_IR_KEY_FACE_HAPPY        0x000801EBUL
            /*!<   Event for Infra-red(IR) key for happy face  */
#define EV_IR_KEY_FACE_SAD          0x000801ECUL
            /*!<   Event for Infra-red(IR) key for sad face  */
#define EV_IR_KEY_INTERACTIVE       0x000801F1UL
            /*!<   Event for Infra-red(IR) key for interactive services  */
#define EV_IR_KEY_BMAIL             0x000801F2UL
            /*!<   Event for Infra-red(IR) key for Bmail  */
#define EV_IR_KEY_BOX_OFFICE        0x000801F5UL
            /*!<   Event for Infra-red(IR) key for box office  */
#define EV_IR_KEY_CUST_SERV         0x000801F6UL
            /*!<   Event for Infra-red(IR) key for customer service  */
#define EV_IR_KEY_PARENTAL	  	     0x000801F7UL
            /*!<   Event for Infra-red(IR) key for Parental key */
#define EV_IR_APPLICATION_KEY       0x00080200UL
            /*!<   Event for Infra-red(IR) key for application key   */
#define EV_IR_RCU_LOW_POWER         0x00080201UL
            /*!<   Event for Infra-red(IR) key for RCU low power keys  */
#define EV_IR_KEY_TTXT                 0x00080210UL
            /*!<   Event for Infra-red(IR) key for teletext navigation  */
#define EV_IR_KEY_TTXT_PREV_PAGE       0x00080211UL
            /*!<   Event for Infra-red(IR) key for navigating to previous page of teletext  */
#define EV_IR_KEY_TTXT_NEXT_PAGE       0x00080212UL
            /*!<   Event for Infra-red(IR) key for navigating to next page of teletext   */
#define EV_IR_KEY_TTXT_PREV_SUB_PAGE   0x00080213UL
            /*!<   Event for Infra-red(IR) key for navigating to previous sub-page of teletext   */
#define EV_IR_KEY_TTXT_NEXT_SUB_PAGE   0x00080214UL
            /*!<   Event for Infra-red(IR) key for navigating to next sub-page of teletext   */
#define EV_IR_KEY_TTXT_REVEAL          0x00080215UL
            /*!<   Event for Infra-red(IR) key for teletext reveal  */
#define EV_IR_KEY_TTXT_CONCEAL         0x00080216UL
            /*!<   Event for Infra-red(IR) key for teletext conceal   */
#define EV_FP_KEY                   0x00080300UL
            /*!<   Event for Front-Panel(FP) key   */
#define EV_FP_KEY_MASK              0xFFFFFF00UL
            /*!<   Event for Front-Panel(FP) key mask  */
#define EV_FP_KEY_STANDBY           0x00080310UL
            /*!<   Event for Front-Panel(FP) key stand by   */
#define EV_FP_KEY_TV                0x00080320UL
            /*!<   Event for Front-Panel(FP) key for television  */
#define EV_FP_KEY_MENU              0x00080330UL
            /*!<   Event for Front-Panel(FP) key menu  */
#define EV_FP_KEY_INFO              0x00080340UL
            /*!<   Event for Front-Panel(FP) key information  */
#define EV_FP_KEY_CANCEL            0x00080350UL
            /*!<   Event for Front-Panel(FP) key cancellation   */
#define EV_FP_KEY_SELECT            0x00080360UL
            /*!<   Event for Front-Panel(FP) key seelction  */
#define EV_FP_KEY_MOSAIC            0x00080370UL
            /*!<   Event for Front-Panel(FP) key mosaic   */
#define EV_FP_KEY_GUIDE             0x00080380UL
            /*!<   Event for Front-Panel(FP) key guide   */
#define EV_FP_KEY_HELP              0x00080390UL
            /*!<   Event for Front-Panel(FP) key help   */
#define EV_FP_KEY_MUTE              0x000803A0UL
            /*!<   Event for Front-Panel(FP) key mute   */
#define EV_FP_KEY_VOLUME_UP         0x000803A1UL
            /*!<   Event for Front-Panel(FP) key to increase volume   */
#define EV_FP_KEY_VOLUME_DN         0x000803A2UL
            /*!<   Event for Front-Panel(FP) key to decrease volume  */
#define EV_FP_KEY_NUMBER            0x000803B0UL
            /*!<   Event for Front-Panel(FP) key for nummbers   */
#define EV_FP_KEY_NUMBER_MASK       0xFFFFFFF0UL
            /*!<   Event for Front-Panel(FP) key for number mask   */
#define EV_FP_KEY_ZERO              0x000803B0UL
            /*!<   Event for Front-Panel(FP) key for number 0   */
#define EV_FP_KEY_ONE               0x000803B1UL
            /*!<   Event for Front-Panel(FP) key for number 1   */
#define EV_FP_KEY_TWO               0x000803B2UL
            /*!<   Event for Front-Panel(FP) key for number 2   */
#define EV_FP_KEY_THREE             0x000803B3UL
            /*!<   Event for Front-Panel(FP) key for number 3   */
#define EV_FP_KEY_FOUR              0x000803B4UL
            /*!<   Event for Front-Panel(FP) key for number  4  */
#define EV_FP_KEY_FIVE              0x000803B5UL
            /*!<   Event for Front-Panel(FP) key for number 5   */
#define EV_FP_KEY_SIX               0x000803B6UL
            /*!<   Event for Front-Panel(FP) key for number 6   */
#define EV_FP_KEY_SEVEN             0x000803B7UL
            /*!<   Event for Front-Panel(FP) key for number 7   */
#define EV_FP_KEY_EIGHT             0x000803B8UL
            /*!<   Event for Front-Panel(FP) key for number 8   */
#define EV_FP_KEY_NINE              0x000803B9UL
            /*!<   Event for Front-Panel(FP) key for number 9  */
#define EV_FP_KEY_CURSOR            0x000803C0UL
            /*!<   Event for Front-Panel(FP) key for cursor   */
#define EV_FP_KEY_CURSOR_MASK       0xFFFFFFF0UL
            /*!<   Event for Front-Panel(FP) key for cursor mask   */
#define EV_FP_KEY_UP                0x000803C1UL
            /*!<   Event for Front-Panel(FP) key for moving cursor up   */
#define EV_FP_KEY_DOWN              0x000803C2UL
            /*!<   Event for Front-Panel(FP) key for moving cursor down   */
#define EV_FP_KEY_LEFT              0x000803C3UL
            /*!<   Event for Front-Panel(FP) key for moving cursor left   */
#define EV_FP_KEY_RIGHT             0x000803C4UL
            /*!<   Event for Front-Panel(FP) key for moving cursor right   */
#define EV_FP_KEY_COLOUR            0x000803D0UL
            /*!<   Event for Front-Panel(FP) key for colours  */
#define EV_FP_KEY_RED               0x000803D1UL
            /*!<   Event for Front-Panel(FP) key for colour: red   */
#define EV_FP_KEY_GREEN             0x000803D2UL
            /*!<   Event for Front-Panel(FP) key for colour: green   */
#define EV_FP_KEY_YELLOW            0x000803D3UL
            /*!<   Event for Front-Panel(FP) key for colour: yellow   */
#define EV_FP_KEY_BLUE              0x000803D4UL
            /*!<   Event for Front-Panel(FP) key for colour: blue  */
#define EV_FP_KEY_INFO_INTERACTIVE  0x000803D5UL
            /*!<   Event for Front-Panel(FP) key for interactive information   */
#define EV_FP_KEY_A_INTERACTIVE     0x000803D6UL
            /*!<   Event for Front-Panel(FP) key A for interactive information     */
#define EV_FP_KEY_B_INTERACTIVE     0x000803D7UL
            /*!<   Event for Front-Panel(FP) key B for interactive information     */
#define EV_FP_KEY_BMAIL             0x000803D8UL
            /*!<   Event for Front-Panel(FP) key for Bmail  */
#define EV_FP_KEY_CHANNEL_UP        0x000803E1UL
            /*!<   Event for Front-Panel(FP) key for channel up   */
#define EV_FP_KEY_CHANNEL_DN        0x000803E2UL
            /*!<   Event for Front-Panel(FP) key for channel down   */
#define EV_FP_KEY_PLAY              0x000803E3UL
            /*!<   Event for Front-Panel(FP) key for paly action   */
#define EV_FP_KEY_RECORD            0x000803E4UL
            /*!<   Event for Front-Panel(FP) key for record   */
#define EV_FP_KEY_STOP              0x000803E5UL
            /*!<   Event for Front-Panel(FP) key for stop action  */
#define EV_FP_KEY_PAUSE             0x000803E6UL
            /*!<   Event for Front-Panel(FP) key for pause action  */
#define EV_FP_KEY_REWIND            0x000803E7UL
            /*!<   Event for Front-Panel(FP) key for rewind action   */
#define EV_FP_KEY_FASTFORWARD       0x000803E8UL
            /*!<   Event for Front-Panel(FP) key for fast forward action  */
#define EV_FP_KEY_SKIP_REWIND       0x000803E9UL
            /*!<   Event for Front-Panel(FP) key for rewind action  */
#define EV_FP_KEY_SKIP_FORWARD      0x000803EAUL
            /*!<   Event for Front-Panel(FP) key for skip forward action  */
#define EV_FP_KEY_FACE_HAPPY        0x000803EBUL
            /*!<   Event for Front-Panel(FP) key for happy face  */
#define EV_FP_KEY_FACE_SAD          0x000803ECUL
            /*!<   Event for Front-Panel(FP) key for sad face   */
#define EV_FP_KEY_MULTI             0x000803F0UL
            /*!<   Event for Front-Panel(FP) multi-key  */
#define MAX_MULTI_KEY 10
            /*!<   Maximum multi-key  */
/*! @} */

/*! \ingroup apievents_structs
 * @{
 */
/*! \brief  Payload for front-panel(FP) multi-key */
typedef struct
{
    ULONG time;
    USHORT num_keys;
    ULONG key[MAX_MULTI_KEY];  /* max. no of  keys */
} PL_FP_KEY_MULTI;
/*! @} */

/*! \ingroup apievents_defines
 * @{
 */
#define EV_FP_APPLICATION_KEY       0x00080400UL
            /*!<    Front-Panel(FP) application key  */

/* Changed the value of EV_PRIVATE to keep all FP private keys (0 to 255) within
the limit 0x00080500UL to 0x000805FFUL */
#define EV_PRIVATE                  0x000804FFUL
            /*!<    Event for private   */

#define EV_FP_KEY_PRIVATE_000       0x00080500UL
            /*!<    Front panel private key 0   */
#define EV_FP_KEY_PRIVATE_001       0x00080501UL
            /*!<    Front panel private key 1   */
#define EV_FP_KEY_PRIVATE_002       0x00080502UL
            /*!<    Front panel private key 2   */
#define EV_FP_KEY_PRIVATE_003       0x00080503UL
            /*!<    Front panel private key 3   */
#define EV_FP_KEY_PRIVATE_004       0x00080504UL
            /*!<    Front panel private key 4   */
#define EV_FP_KEY_PRIVATE_005       0x00080505UL
            /*!<    Front panel private key 5   */
#define EV_FP_KEY_PRIVATE_006       0x00080506UL
            /*!<    Front panel private key 6   */
#define EV_FP_KEY_PRIVATE_007       0x00080507UL
            /*!<    Front panel private key 7   */
#define EV_FP_KEY_PRIVATE_008       0x00080508UL
            /*!<    Front panel private key 8   */
#define EV_FP_KEY_PRIVATE_009       0x00080509UL
            /*!<    Front panel private key 9   */
#define EV_FP_KEY_PRIVATE_010       0x0008050AUL
            /*!<    Front panel private key 10   */
#define EV_FP_KEY_PRIVATE_011       0x0008050BUL
            /*!<    Front panel private key 11   */
#define EV_FP_KEY_PRIVATE_012       0x0008050CUL
            /*!<    Front panel private key 12   */
#define EV_FP_KEY_PRIVATE_013       0x0008050DUL
            /*!<    Front panel private key 13   */
#define EV_FP_KEY_PRIVATE_014       0x0008050EUL
            /*!<    Front panel private key 14   */
#define EV_FP_KEY_PRIVATE_015       0x0008050FUL
            /*!<    Front panel private key 15   */
#define EV_FP_KEY_PRIVATE_016       0x00080510UL
            /*!<    Front panel private key 16   */
#define EV_FP_KEY_PRIVATE_017       0x00080511UL
            /*!<    Front panel private key 17   */
#define EV_FP_KEY_PRIVATE_018       0x00080512UL
            /*!<    Front panel private key 18   */
#define EV_FP_KEY_PRIVATE_019       0x00080513UL
            /*!<    Front panel private key 19   */
#define EV_FP_KEY_PRIVATE_020       0x00080514UL
            /*!<    Front panel private key 20   */
#define EV_FP_KEY_PRIVATE_021       0x00080515UL
            /*!<    Front panel private key 21   */
#define EV_FP_KEY_PRIVATE_022       0x00080516UL
            /*!<    Front panel private key 22   */
#define EV_FP_KEY_PRIVATE_023       0x00080517UL
            /*!<    Front panel private key 23   */
#define EV_FP_KEY_PRIVATE_024       0x00080518UL
            /*!<    Front panel private key 24   */
#define EV_FP_KEY_PRIVATE_025       0x00080519UL
            /*!<    Front panel private key 25   */
#define EV_FP_KEY_PRIVATE_026       0x0008051AUL
            /*!<    Front panel private key 26   */
#define EV_FP_KEY_PRIVATE_027       0x0008051BUL
            /*!<    Front panel private key 27   */
#define EV_FP_KEY_PRIVATE_028       0x0008051CUL
            /*!<    Front panel private key 28   */
#define EV_FP_KEY_PRIVATE_029       0x0008051DUL
            /*!<    Front panel private key 29   */
#define EV_FP_KEY_PRIVATE_030       0x0008051EUL
            /*!<    Front panel private key 30   */
#define EV_FP_KEY_PRIVATE_031       0x0008051FUL
            /*!<    Front panel private key 31   */
#define EV_FP_KEY_PRIVATE_032       0x00080520UL
            /*!<    Front panel private key 32   */
#define EV_FP_KEY_PRIVATE_033       0x00080521UL
            /*!<    Front panel private key 33   */
#define EV_FP_KEY_PRIVATE_034       0x00080522UL
            /*!<    Front panel private key 34   */
#define EV_FP_KEY_PRIVATE_035       0x00080523UL
            /*!<    Front panel private key 35   */
#define EV_FP_KEY_PRIVATE_036       0x00080524UL
            /*!<    Front panel private key 36   */
#define EV_FP_KEY_PRIVATE_037       0x00080525UL
            /*!<    Front panel private key 37   */
#define EV_FP_KEY_PRIVATE_038       0x00080526UL
            /*!<    Front panel private key 38   */
#define EV_FP_KEY_PRIVATE_039       0x00080527UL
            /*!<    Front panel private key 39   */
#define EV_FP_KEY_PRIVATE_040       0x00080528UL
            /*!<    Front panel private key 40   */
#define EV_FP_KEY_PRIVATE_041       0x00080529UL
            /*!<    Front panel private key 41   */
#define EV_FP_KEY_PRIVATE_042       0x0008052AUL
            /*!<    Front panel private key 42   */
#define EV_FP_KEY_PRIVATE_043       0x0008052BUL
            /*!<    Front panel private key 43   */
#define EV_FP_KEY_PRIVATE_044       0x0008052CUL
            /*!<    Front panel private key 44   */
#define EV_FP_KEY_PRIVATE_045       0x0008052DUL
            /*!<    Front panel private key 45   */
#define EV_FP_KEY_PRIVATE_046       0x0008052EUL
            /*!<    Front panel private key 46   */
#define EV_FP_KEY_PRIVATE_047       0x0008052FUL
            /*!<    Front panel private key 47   */
#define EV_FP_KEY_PRIVATE_048       0x00080530UL
            /*!<    Front panel private key 48   */
#define EV_FP_KEY_PRIVATE_049       0x00080531UL
            /*!<    Front panel private key 49   */
#define EV_FP_KEY_PRIVATE_050       0x00080532UL
            /*!<    Front panel private key 50   */
#define EV_FP_KEY_PRIVATE_051       0x00080533UL
            /*!<    Front panel private key 51   */
#define EV_FP_KEY_PRIVATE_052       0x00080534UL
            /*!<    Front panel private key 52   */
#define EV_FP_KEY_PRIVATE_053       0x00080535UL
            /*!<    Front panel private key 53   */
#define EV_FP_KEY_PRIVATE_054       0x00080536UL
            /*!<    Front panel private key 54   */
#define EV_FP_KEY_PRIVATE_055       0x00080537UL
            /*!<    Front panel private key 55   */
#define EV_FP_KEY_PRIVATE_056       0x00080538UL
            /*!<    Front panel private key 56   */
#define EV_FP_KEY_PRIVATE_057       0x00080539UL
            /*!<    Front panel private key 57   */
#define EV_FP_KEY_PRIVATE_058       0x0008053AUL
            /*!<    Front panel private key 58   */
#define EV_FP_KEY_PRIVATE_059       0x0008053BUL
            /*!<    Front panel private key 59   */
#define EV_FP_KEY_PRIVATE_060       0x0008053CUL
            /*!<    Front panel private key 60   */
#define EV_FP_KEY_PRIVATE_061       0x0008053DUL
            /*!<    Front panel private key 61   */
#define EV_FP_KEY_PRIVATE_062       0x0008053EUL
            /*!<    Front panel private key 62   */
#define EV_FP_KEY_PRIVATE_063       0x0008053FUL
            /*!<    Front panel private key 63  */
#define EV_FP_KEY_PRIVATE_064       0x00080540UL
            /*!<    Front panel private key 64   */
#define EV_FP_KEY_PRIVATE_065       0x00080541UL
            /*!<    Front panel private key 65   */
#define EV_FP_KEY_PRIVATE_066       0x00080542UL
            /*!<    Front panel private key 66   */
#define EV_FP_KEY_PRIVATE_067       0x00080543UL
            /*!<    Front panel private key 67   */
#define EV_FP_KEY_PRIVATE_068       0x00080544UL
            /*!<    Front panel private key 68   */
#define EV_FP_KEY_PRIVATE_069       0x00080545UL
            /*!<    Front panel private key 69   */
#define EV_FP_KEY_PRIVATE_070       0x00080546UL
            /*!<    Front panel private key 70   */
#define EV_FP_KEY_PRIVATE_071       0x00080547UL
            /*!<    Front panel private key 71   */
#define EV_FP_KEY_PRIVATE_072       0x00080548UL
            /*!<    Front panel private key 72   */
#define EV_FP_KEY_PRIVATE_073       0x00080549UL
            /*!<    Front panel private key 73   */
#define EV_FP_KEY_PRIVATE_074       0x0008054AUL
            /*!<    Front panel private key 74   */
#define EV_FP_KEY_PRIVATE_075       0x0008054BUL
            /*!<    Front panel private key 75   */
#define EV_FP_KEY_PRIVATE_076       0x0008054CUL
            /*!<    Front panel private key 76   */
#define EV_FP_KEY_PRIVATE_077       0x0008054DUL
            /*!<    Front panel private key 77   */
#define EV_FP_KEY_PRIVATE_078       0x0008054EUL
            /*!<    Front panel private key 78   */
#define EV_FP_KEY_PRIVATE_079       0x0008054FUL
            /*!<    Front panel private key 79   */
#define EV_FP_KEY_PRIVATE_080       0x00080550UL
            /*!<    Front panel private key 80   */
#define EV_FP_KEY_PRIVATE_081       0x00080551UL
            /*!<    Front panel private key 81   */
#define EV_FP_KEY_PRIVATE_082       0x00080552UL
            /*!<    Front panel private key 82   */
#define EV_FP_KEY_PRIVATE_083       0x00080553UL
            /*!<    Front panel private key 83   */
#define EV_FP_KEY_PRIVATE_084       0x00080554UL
            /*!<    Front panel private key 84   */
#define EV_FP_KEY_PRIVATE_085       0x00080555UL
            /*!<    Front panel private key 85   */
#define EV_FP_KEY_PRIVATE_086       0x00080556UL
            /*!<    Front panel private key 86   */
#define EV_FP_KEY_PRIVATE_087       0x00080557UL
            /*!<    Front panel private key 87   */
#define EV_FP_KEY_PRIVATE_088       0x00080558UL
            /*!<    Front panel private key 88   */
#define EV_FP_KEY_PRIVATE_089       0x00080559UL
            /*!<    Front panel private key 89   */
#define EV_FP_KEY_PRIVATE_090       0x0008055AUL
            /*!<    Front panel private key 90   */
#define EV_FP_KEY_PRIVATE_091       0x0008055BUL
            /*!<    Front panel private key 91   */
#define EV_FP_KEY_PRIVATE_092       0x0008055CUL
            /*!<    Front panel private key 92   */
#define EV_FP_KEY_PRIVATE_093       0x0008055DUL
            /*!<    Front panel private key 93   */
#define EV_FP_KEY_PRIVATE_094      0x0008055EUL
            /*!<    Front panel private key 94   */
#define EV_FP_KEY_PRIVATE_095       0x0008055FUL
            /*!<    Front panel private key 95    */
#define EV_FP_KEY_PRIVATE_096       0x00080560UL
            /*!<    Front panel private key 96    */
#define EV_FP_KEY_PRIVATE_097       0x00080561UL
            /*!<    Front panel private key 97    */
#define EV_FP_KEY_PRIVATE_098       0x00080562UL
            /*!<    Front panel private key 98    */
#define EV_FP_KEY_PRIVATE_099       0x00080563UL
            /*!<    Front panel private key 99    */
#define EV_FP_KEY_PRIVATE_100       0x00080564UL
            /*!<    Front panel private key 100    */
#define EV_FP_KEY_PRIVATE_101       0x00080565UL
            /*!<    Front panel private key 101   */
#define EV_FP_KEY_PRIVATE_102       0x00080566UL
            /*!<    Front panel private key 102   */
#define EV_FP_KEY_PRIVATE_103       0x00080567UL
            /*!<    Front panel private key 103   */
#define EV_FP_KEY_PRIVATE_104       0x00080568UL
            /*!<    Front panel private key 104   */
#define EV_FP_KEY_PRIVATE_105       0x00080569UL
            /*!<    Front panel private key 105   */
#define EV_FP_KEY_PRIVATE_106       0x0008056AUL
            /*!<    Front panel private key 106   */
#define EV_FP_KEY_PRIVATE_107       0x0008056BUL
            /*!<    Front panel private key 107   */
#define EV_FP_KEY_PRIVATE_108       0x0008056CUL
            /*!<    Front panel private key 108   */
#define EV_FP_KEY_PRIVATE_109       0x0008056DUL
            /*!<    Front panel private key 109   */
#define EV_FP_KEY_PRIVATE_110       0x0008056EUL
            /*!<    Front panel private key 110   */
#define EV_FP_KEY_PRIVATE_111       0x0008056FUL
            /*!<    Front panel private key 111   */
#define EV_FP_KEY_PRIVATE_112       0x00080570UL
            /*!<    Front panel private key 112   */
#define EV_FP_KEY_PRIVATE_113       0x00080571UL
            /*!<    Front panel private key 113   */
#define EV_FP_KEY_PRIVATE_114       0x00080572UL
            /*!<    Front panel private key 114   */
#define EV_FP_KEY_PRIVATE_115       0x00080573UL
            /*!<    Front panel private key 115   */
#define EV_FP_KEY_PRIVATE_116       0x00080574UL
            /*!<    Front panel private key 116   */
#define EV_FP_KEY_PRIVATE_117       0x00080575UL
            /*!<    Front panel private key 117   */
#define EV_FP_KEY_PRIVATE_118       0x00080576UL
            /*!<    Front panel private key 118   */
#define EV_FP_KEY_PRIVATE_119       0x00080577UL
            /*!<    Front panel private key 119   */
#define EV_FP_KEY_PRIVATE_120       0x00080578UL
            /*!<    Front panel private key 120   */
#define EV_FP_KEY_PRIVATE_121       0x00080579UL
            /*!<    Front panel private key 121   */
#define EV_FP_KEY_PRIVATE_122       0x0008057AUL
            /*!<    Front panel private key 122   */
#define EV_FP_KEY_PRIVATE_123       0x0008057BUL
            /*!<    Front panel private key 123   */
#define EV_FP_KEY_PRIVATE_124       0x0008057CUL
            /*!<    Front panel private key 124   */
#define EV_FP_KEY_PRIVATE_125       0x0008057DUL
            /*!<    Front panel private key 125   */
#define EV_FP_KEY_PRIVATE_126       0x0008057EUL
            /*!<    Front panel private key 126   */
#define EV_FP_KEY_PRIVATE_127       0x0008057FUL
            /*!<    Front panel private key 127   */
#define EV_FP_KEY_PRIVATE_128       0x00080580UL
            /*!<    Front panel private key 128   */
#define EV_FP_KEY_PRIVATE_129       0x00080581UL
            /*!<    Front panel private key 129   */
#define EV_FP_KEY_PRIVATE_130       0x00080582UL
            /*!<    Front panel private key 130   */
#define EV_FP_KEY_PRIVATE_131       0x00080583UL
            /*!<    Front panel private key 131   */
#define EV_FP_KEY_PRIVATE_132       0x00080584UL
            /*!<    Front panel private key 132   */
#define EV_FP_KEY_PRIVATE_133       0x00080585UL
            /*!<    Front panel private key 133   */
#define EV_FP_KEY_PRIVATE_134       0x00080586UL
            /*!<    Front panel private key 134   */
#define EV_FP_KEY_PRIVATE_135       0x00080587UL
            /*!<    Front panel private key 135   */
#define EV_FP_KEY_PRIVATE_136       0x00080588UL
            /*!<    Front panel private key 136   */
#define EV_FP_KEY_PRIVATE_137       0x00080589UL
            /*!<    Front panel private key 137   */
#define EV_FP_KEY_PRIVATE_138       0x0008058AUL
            /*!<    Front panel private key 138   */
#define EV_FP_KEY_PRIVATE_139       0x0008058BUL
            /*!<    Front panel private key 139   */
#define EV_FP_KEY_PRIVATE_140       0x0008058CUL
            /*!<    Front panel private key 140   */
#define EV_FP_KEY_PRIVATE_141       0x0008058DUL
            /*!<    Front panel private key 141   */
#define EV_FP_KEY_PRIVATE_142       0x0008058EUL
            /*!<    Front panel private key 142   */
#define EV_FP_KEY_PRIVATE_143       0x0008058FUL
            /*!<    Front panel private key 143   */
#define EV_FP_KEY_PRIVATE_144       0x00080590UL
            /*!<    Front panel private key 144   */
#define EV_FP_KEY_PRIVATE_145       0x00080591UL
            /*!<    Front panel private key 145   */
#define EV_FP_KEY_PRIVATE_146       0x00080592UL
            /*!<    Front panel private key 146   */
#define EV_FP_KEY_PRIVATE_147       0x00080593UL
            /*!<    Front panel private key 147   */
#define EV_FP_KEY_PRIVATE_148       0x00080594UL
            /*!<    Front panel private key 148   */
#define EV_FP_KEY_PRIVATE_149       0x00080595UL
            /*!<    Front panel private key 149   */
#define EV_FP_KEY_PRIVATE_150       0x00080596UL
            /*!<    Front panel private key 150   */
#define EV_FP_KEY_PRIVATE_151       0x00080597UL
            /*!<    Front panel private key 151   */
#define EV_FP_KEY_PRIVATE_152       0x00080598UL
            /*!<    Front panel private key 152   */
#define EV_FP_KEY_PRIVATE_153       0x00080599UL
            /*!<    Front panel private key 153   */
#define EV_FP_KEY_PRIVATE_154       0x0008059AUL
            /*!<    Front panel private key 154   */
#define EV_FP_KEY_PRIVATE_155       0x0008059BUL
            /*!<    Front panel private key 155   */
#define EV_FP_KEY_PRIVATE_156       0x0008059CUL
            /*!<    Front panel private key 156   */
#define EV_FP_KEY_PRIVATE_157       0x0008059DUL
            /*!<    Front panel private key 157   */
#define EV_FP_KEY_PRIVATE_158       0x0008059EUL
            /*!<    Front panel private key 158   */
#define EV_FP_KEY_PRIVATE_159       0x0008059FUL
            /*!<    Front panel private key 159   */
#define EV_FP_KEY_PRIVATE_160       0x000805A0UL
            /*!<    Front panel private key 160   */
#define EV_FP_KEY_PRIVATE_161       0x000805A1UL
            /*!<    Front panel private key 161   */
#define EV_FP_KEY_PRIVATE_162       0x000805A2UL
            /*!<    Front panel private key 162   */
#define EV_FP_KEY_PRIVATE_163       0x000805A3UL
            /*!<    Front panel private key 163  */
#define EV_FP_KEY_PRIVATE_164       0x000805A4UL
            /*!<    Front panel private key 164   */
#define EV_FP_KEY_PRIVATE_165       0x000805A5UL
            /*!<    Front panel private key 165     */
#define EV_FP_KEY_PRIVATE_166       0x000805A6UL
            /*!<    Front panel private key 166     */
#define EV_FP_KEY_PRIVATE_167       0x000805A7UL
            /*!<    Front panel private key 167     */
#define EV_FP_KEY_PRIVATE_168       0x000805A8UL
            /*!<    Front panel private key 168     */
#define EV_FP_KEY_PRIVATE_169       0x000805A9UL
            /*!<    Front panel private key 169     */
#define EV_FP_KEY_PRIVATE_170       0x000805AAUL
            /*!<    Front panel private key 170   */
#define EV_FP_KEY_PRIVATE_171       0x000805ABUL
            /*!<    Front panel private key 171   */
#define EV_FP_KEY_PRIVATE_172       0x000805ACUL
            /*!<    Front panel private key 172   */
#define EV_FP_KEY_PRIVATE_173       0x000805ADUL
            /*!<    Front panel private key 173   */
#define EV_FP_KEY_PRIVATE_174       0x000805AEUL
            /*!<    Front panel private key 174   */
#define EV_FP_KEY_PRIVATE_175       0x000805AFUL
            /*!<    Front panel private key 175   */
#define EV_FP_KEY_PRIVATE_176       0x000805B0UL
            /*!<    Front panel private key 176   */
#define EV_FP_KEY_PRIVATE_177       0x000805B1UL
            /*!<    Front panel private key 177   */
#define EV_FP_KEY_PRIVATE_178       0x000805B2UL
            /*!<    Front panel private key 178   */
#define EV_FP_KEY_PRIVATE_179       0x000805B3UL
            /*!<    Front panel private key 179   */
#define EV_FP_KEY_PRIVATE_180       0x000805B4UL
            /*!<    Front panel private key 180   */
#define EV_FP_KEY_PRIVATE_181       0x000805B5UL
            /*!<    Front panel private key 181   */
#define EV_FP_KEY_PRIVATE_182       0x000805B6UL
            /*!<    Front panel private key 182   */
#define EV_FP_KEY_PRIVATE_183       0x000805B7UL
            /*!<    Front panel private key 183   */
#define EV_FP_KEY_PRIVATE_184       0x000805B8UL
            /*!<    Front panel private key 184   */
#define EV_FP_KEY_PRIVATE_185       0x000805B9UL
            /*!<    Front panel private key 185   */
#define EV_FP_KEY_PRIVATE_186       0x000805BAUL
            /*!<    Front panel private key 186   */
#define EV_FP_KEY_PRIVATE_187       0x000805BBUL
            /*!<    Front panel private key 187   */
#define EV_FP_KEY_PRIVATE_188       0x000805BCUL
            /*!<    Front panel private key 188   */
#define EV_FP_KEY_PRIVATE_189       0x000805BDUL
            /*!<    Front panel private key 189   */
#define EV_FP_KEY_PRIVATE_190       0x000805BEUL
            /*!<    Front panel private key 190   */
#define EV_FP_KEY_PRIVATE_191       0x000805BFUL
            /*!<    Front panel private key 191   */
#define EV_FP_KEY_PRIVATE_192       0x000805C0UL
            /*!<    Front panel private key 192   */
#define EV_FP_KEY_PRIVATE_193       0x000805C1UL
            /*!<    Front panel private key 193   */
#define EV_FP_KEY_PRIVATE_194       0x000805C2UL
            /*!<    Front panel private key 194   */
#define EV_FP_KEY_PRIVATE_195       0x000805C3UL
            /*!<    Front panel private key 195   */
#define EV_FP_KEY_PRIVATE_196       0x000805C4UL
            /*!<    Front panel private key 196   */
#define EV_FP_KEY_PRIVATE_197       0x000805C5UL
            /*!<    Front panel private key 197   */
#define EV_FP_KEY_PRIVATE_198       0x000805C6UL
            /*!<    Front panel private key 198   */
#define EV_FP_KEY_PRIVATE_199       0x000805C7UL
            /*!<    Front panel private key 199   */
#define EV_FP_KEY_PRIVATE_200       0x000805C8UL
            /*!<    Front panel private key 200   */
#define EV_FP_KEY_PRIVATE_201       0x000805C9UL
            /*!<    Front panel private key 201   */
#define EV_FP_KEY_PRIVATE_202       0x000805CAUL
            /*!<    Front panel private key 202   */
#define EV_FP_KEY_PRIVATE_203       0x000805CBUL
            /*!<    Front panel private key 203   */
#define EV_FP_KEY_PRIVATE_204       0x000805CCUL
            /*!<    Front panel private key 204   */
#define EV_FP_KEY_PRIVATE_205       0x000805CDUL
            /*!<    Front panel private key 205   */
#define EV_FP_KEY_PRIVATE_206       0x000805CEUL
            /*!<    Front panel private key 206   */
#define EV_FP_KEY_PRIVATE_207       0x000805CFUL
            /*!<    Front panel private key 207   */
#define EV_FP_KEY_PRIVATE_208       0x000805D0UL
            /*!<    Front panel private key 208   */
#define EV_FP_KEY_PRIVATE_209       0x000805D1UL
            /*!<    Front panel private key 209   */
#define EV_FP_KEY_PRIVATE_210       0x000805D2UL
            /*!<    Front panel private key 210   */
#define EV_FP_KEY_PRIVATE_211       0x000805D3UL
            /*!<    Front panel private key 211   */
#define EV_FP_KEY_PRIVATE_212       0x000805D4UL
            /*!<    Front panel private key 212   */
#define EV_FP_KEY_PRIVATE_213       0x000805D5UL
            /*!<    Front panel private key 213   */
#define EV_FP_KEY_PRIVATE_214       0x000805D6UL
            /*!<    Front panel private key 214   */
#define EV_FP_KEY_PRIVATE_215       0x000805D7UL
            /*!<    Front panel private key 215   */
#define EV_FP_KEY_PRIVATE_216       0x000805D8UL
            /*!<    Front panel private key 216   */
#define EV_FP_KEY_PRIVATE_217       0x000805D9UL
            /*!<    Front panel private key 217   */
#define EV_FP_KEY_PRIVATE_218       0x000805DAUL
            /*!<    Front panel private key 218   */
#define EV_FP_KEY_PRIVATE_219       0x000805DBUL
            /*!<    Front panel private key 219   */
#define EV_FP_KEY_PRIVATE_220       0x000805DCUL
            /*!<    Front panel private key 220   */
#define EV_FP_KEY_PRIVATE_221       0x000805DDUL
            /*!<    Front panel private key 221   */
#define EV_FP_KEY_PRIVATE_222       0x000805DEUL
            /*!<    Front panel private key 222   */
#define EV_FP_KEY_PRIVATE_223       0x000805DFUL
            /*!<    Front panel private key 223   */
#define EV_FP_KEY_PRIVATE_224       0x000805E0UL
            /*!<    Front panel private key 224   */
#define EV_FP_KEY_PRIVATE_225       0x000805E1UL
            /*!<    Front panel private key 225   */
#define EV_FP_KEY_PRIVATE_226       0x000805E2UL
            /*!<    Front panel private key 226   */
#define EV_FP_KEY_PRIVATE_227       0x000805E3UL
            /*!<    Front panel private key 227   */
#define EV_FP_KEY_PRIVATE_228       0x000805E4UL
            /*!<    Front panel private key 228   */
#define EV_FP_KEY_PRIVATE_229       0x000805E5UL
            /*!<    Front panel private key 229   */
#define EV_FP_KEY_PRIVATE_230       0x000805E6UL
            /*!<    Front panel private key 230   */
#define EV_FP_KEY_PRIVATE_231       0x000805E7UL
            /*!<    Front panel private key 231   */
#define EV_FP_KEY_PRIVATE_232       0x000805E8UL
            /*!<    Front panel private key 232   */
#define EV_FP_KEY_PRIVATE_233       0x000805E9UL
            /*!<    Front panel private key 233   */
#define EV_FP_KEY_PRIVATE_234       0x000805EAUL
            /*!<    Front panel private key 234   */
#define EV_FP_KEY_PRIVATE_235       0x000805EBUL
            /*!<    Front panel private key 235   */
#define EV_FP_KEY_PRIVATE_236       0x000805ECUL
            /*!<    Front panel private key 236   */
#define EV_FP_KEY_PRIVATE_237       0x000805EDUL
            /*!<    Front panel private key 237   */
#define EV_FP_KEY_PRIVATE_238       0x000805EEUL
            /*!<    Front panel private key 238   */
#define EV_FP_KEY_PRIVATE_239       0x000805EFUL
            /*!<    Front panel private key 239   */
#define EV_FP_KEY_PRIVATE_240       0x000805F0UL
            /*!<    Front panel private key 240   */
#define EV_FP_KEY_PRIVATE_241       0x000805F1UL
            /*!<    Front panel private key 241   */
#define EV_FP_KEY_PRIVATE_242       0x000805F2UL
            /*!<    Front panel private key 242   */
#define EV_FP_KEY_PRIVATE_243       0x000805F3UL
            /*!<    Front panel private key 243   */
#define EV_FP_KEY_PRIVATE_244       0x000805F4UL
            /*!<    Front panel private key 244   */
#define EV_FP_KEY_PRIVATE_245       0x000805F5UL
            /*!<    Front panel private key 245   */
#define EV_FP_KEY_PRIVATE_246       0x000805F6UL
            /*!<    Front panel private key 246   */
#define EV_FP_KEY_PRIVATE_247       0x000805F7UL
            /*!<    Front panel private key 247   */
#define EV_FP_KEY_PRIVATE_248       0x000805F8UL
            /*!<    Front panel private key 248   */
#define EV_FP_KEY_PRIVATE_249       0x000805F9UL
            /*!<    Front panel private key 249   */
#define EV_FP_KEY_PRIVATE_250       0x000805FAUL
            /*!<    Front panel private key 250   */
#define EV_FP_KEY_PRIVATE_251       0x000805FBUL
            /*!<    Front panel private key 251   */
#define EV_FP_KEY_PRIVATE_252       0x000805FCUL
            /*!<    Front panel private key 252   */
#define EV_FP_KEY_PRIVATE_253       0x000805FDUL
            /*!<    Front panel private key 253   */
#define EV_FP_KEY_PRIVATE_254       0x000805FEUL
            /*!<    Front panel private key 254   */
#define EV_FP_KEY_PRIVATE_255       0x000805FFUL
            /*!<    Front panel private key 255   */

/*! \brief   IR Keyboard Fixed Keys */
#define EV_IR_KEYBOARD_FIXED_BASE       0x00080600UL
            /*!<   Infra-red(IR) Keyboard Fixed Base  */
#define EV_IR_KEYBOARD_KEY_ESCAPE       0x00080600UL
            /*!<   Infra-red(IR) Keyboard, escape key     */
#define EV_IR_KEYBOARD_KEY_DELETE       0x00080601UL
            /*!<   Infra-red(IR) Keyboard, delete key  */
#define EV_IR_KEYBOARD_KEY_BACKSPACE    0x00080602UL
            /*!<   Infra-red(IR) Keyboard, backspace key     */
#define EV_IR_KEYBOARD_KEY_ENTER        0x00080603UL
            /*!<   Infra-red(IR) Keyboard, enter key     */
#define EV_IR_KEYBOARD_KEY_CAPS         0x00080604UL
            /*!<   Infra-red(IR) Keyboard, caps key  */
#define EV_IR_KEYBOARD_KEY_SPACE        0x00080605UL
            /*!<   Infra-red(IR) Keyboard, space key   */
#define EV_IR_KEYBOARD_KEY_UP           0x00080606UL
            /*!<   Infra-red(IR) Keyboard, key to move up  */
#define EV_IR_KEYBOARD_KEY_DOWN         0x00080607UL
            /*!<   Infra-red(IR) Keyboard, key to move down  */
#define EV_IR_KEYBOARD_KEY_LEFT         0x00080608UL
            /*!<   Infra-red(IR) Keyboard, key to move left   */
#define EV_IR_KEYBOARD_KEY_RIGHT        0x00080609UL
            /*!<   Infra-red(IR) Keyboard, key to move right   */
#define EV_IR_KEYBOARD_MASK             0xFFFFFF00UL
            /*!<   Infra-red(IR) Keyboard mask  */

/*! \brief  IR Keyboard Redefineable Keys */
#define EV_IR_KEYBOARD_KEY_BASE         0x00080700UL
            /*!<   Infra-red(IR) Keyboard, key base   */
#define EV_IR_KEYBOARD_KEY_001          0x00080701UL
            /*!<  Infra-red(IR) Keyboard, key 1  */
#define EV_IR_KEYBOARD_KEY_002          0x00080702UL
            /*!<   Infra-red(IR) Keyboard, key 2  */
#define EV_IR_KEYBOARD_KEY_003          0x00080703UL
            /*!<   Infra-red(IR) Keyboard, key 3  */
#define EV_IR_KEYBOARD_KEY_004          0x00080704UL
            /*!<   Infra-red(IR) Keyboard, key 4  */
#define EV_IR_KEYBOARD_KEY_005          0x00080705UL
            /*!<   Infra-red(IR) Keyboard, key 5  */
#define EV_IR_KEYBOARD_KEY_006          0x00080706UL
            /*!<   Infra-red(IR) Keyboard, key 6   */
#define EV_IR_KEYBOARD_KEY_007          0x00080707UL
            /*!<   Infra-red(IR) Keyboard, key 7   */
#define EV_IR_KEYBOARD_KEY_008          0x00080708UL
            /*!<   Infra-red(IR) Keyboard, key 8   */
#define EV_IR_KEYBOARD_KEY_009          0x00080709UL
            /*!<   Infra-red(IR) Keyboard, key 9   */
#define EV_IR_KEYBOARD_KEY_010          0x0008070AUL
            /*!<   Infra-red(IR) Keyboard, key 10   */
#define EV_IR_KEYBOARD_KEY_011          0x0008070bUL
            /*!<   Infra-red(IR) Keyboard, key 11   */
#define EV_IR_KEYBOARD_KEY_012          0x0008070cUL
            /*!<   Infra-red(IR) Keyboard, key 12   */
#define EV_IR_KEYBOARD_KEY_013          0x0008070dUL
            /*!<   Infra-red(IR) Keyboard, key 13   */
#define EV_IR_KEYBOARD_KEY_014          0x0008070eUL
            /*!<   Infra-red(IR) Keyboard, key 14   */
#define EV_IR_KEYBOARD_KEY_015          0x0008070fUL
            /*!<   Infra-red(IR) Keyboard, key 15   */
#define EV_IR_KEYBOARD_KEY_016          0x00080710UL
            /*!<   Infra-red(IR) Keyboard, key 16   */
#define EV_IR_KEYBOARD_KEY_017          0x00080711UL
            /*!<   Infra-red(IR) Keyboard, key 17   */
#define EV_IR_KEYBOARD_KEY_018          0x00080712UL
            /*!<   Infra-red(IR) Keyboard, key 18   */
#define EV_IR_KEYBOARD_KEY_019          0x00080713UL
            /*!<   Infra-red(IR) Keyboard, key 19   */
#define EV_IR_KEYBOARD_KEY_020          0x00080714UL
            /*!<   Infra-red(IR) Keyboard, key 20   */
#define EV_IR_KEYBOARD_KEY_021          0x00080715UL
            /*!<    Infra-red(IR) Keyboard, key 21   */
#define EV_IR_KEYBOARD_KEY_022          0x00080716UL
            /*!<    Infra-red(IR) Keyboard, key 22    */
#define EV_IR_KEYBOARD_KEY_023          0x00080717UL
            /*!<    Infra-red(IR) Keyboard, key 23    */
#define EV_IR_KEYBOARD_KEY_024          0x00080718UL
            /*!<    Infra-red(IR) Keyboard, key 24    */
#define EV_IR_KEYBOARD_KEY_025          0x00080719UL
            /*!<    Infra-red(IR) Keyboard, key 25    */
#define EV_IR_KEYBOARD_KEY_026          0x0008071aUL
            /*!<    Infra-red(IR) Keyboard, key 26    */
#define EV_IR_KEYBOARD_KEY_027          0x0008071bUL
            /*!<    Infra-red(IR) Keyboard, key 27    */
#define EV_IR_KEYBOARD_KEY_028          0x0008071cUL
            /*!<    Infra-red(IR) Keyboard, key 28     */
#define EV_IR_KEYBOARD_KEY_029          0x0008071dUL
            /*!<    Infra-red(IR) Keyboard, key 29    */
#define EV_IR_KEYBOARD_KEY_030          0x0008071eUL
            /*!<    Infra-red(IR) Keyboard, key 30    */
#define EV_IR_KEYBOARD_KEY_031          0x0008071fUL
            /*!<    Infra-red(IR) Keyboard, key 31    */
#define EV_IR_KEYBOARD_KEY_032          0x00080720UL
            /*!<    Infra-red(IR) Keyboard, key 32   */
#define EV_IR_KEYBOARD_KEY_033          0x00080721UL
            /*!<    Infra-red(IR) Keyboard, key 33    */
#define EV_IR_KEYBOARD_KEY_034          0x00080722UL
            /*!<    Infra-red(IR) Keyboard, key 34   */
#define EV_IR_KEYBOARD_KEY_035          0x00080723UL
            /*!<    Infra-red(IR) Keyboard, key 35   */
#define EV_IR_KEYBOARD_KEY_036          0x00080724UL
            /*!<    Infra-red(IR) Keyboard, key 36   */
#define EV_IR_KEYBOARD_KEY_037          0x00080725UL
            /*!<    Infra-red(IR) Keyboard, key 37   */
#define EV_IR_KEYBOARD_KEY_038          0x00080726UL
            /*!<    Infra-red(IR) Keyboard, key 38   */
#define EV_IR_KEYBOARD_KEY_039          0x00080727UL
            /*!<    Infra-red(IR) Keyboard, key 39   */
#define EV_IR_KEYBOARD_KEY_040          0x00080728UL
            /*!<    Infra-red(IR) Keyboard, key 40   */
#define EV_IR_KEYBOARD_KEY_041          0x00080729UL
            /*!<    Infra-red(IR) Keyboard, key 41   */
#define EV_IR_KEYBOARD_KEY_042          0x0008072aUL
            /*!<    Infra-red(IR) Keyboard, key 42   */
#define EV_IR_KEYBOARD_KEY_043          0x0008072bUL
            /*!<    Infra-red(IR) Keyboard, key 43   */
#define EV_IR_KEYBOARD_KEY_044          0x0008072cUL
            /*!<    Infra-red(IR) Keyboard, key 44   */
#define EV_IR_KEYBOARD_KEY_045          0x0008072dUL
            /*!<    Infra-red(IR) Keyboard, key 45   */
#define EV_IR_KEYBOARD_KEY_046          0x0008072eUL
            /*!<    Infra-red(IR) Keyboard, key 46   */
#define EV_IR_KEYBOARD_KEY_047          0x0008072fUL
            /*!<    Infra-red(IR) Keyboard, key 47   */
#define EV_IR_KEYBOARD_KEY_048          0x00080730UL
            /*!<    Infra-red(IR) Keyboard, key 48   */
#define EV_IR_KEYBOARD_KEY_049          0x00080731UL
            /*!<    Infra-red(IR) Keyboard, key 49    */
#define EV_IR_KEYBOARD_KEY_050          0x00080732UL
            /*!<    Infra-red(IR) Keyboard, key 50    */
#define EV_IR_KEYBOARD_KEY_051          0x00080733UL
            /*!<    Infra-red(IR) Keyboard, key 51   */
#define EV_IR_KEYBOARD_KEY_052          0x00080734UL
            /*!<    Infra-red(IR) Keyboard, key 52   */
#define EV_IR_KEYBOARD_KEY_053          0x00080735UL
            /*!<    Infra-red(IR) Keyboard, key 53   */
#define EV_IR_KEYBOARD_KEY_054          0x00080736UL
            /*!<    Infra-red(IR) Keyboard, key 54   */
#define EV_IR_KEYBOARD_KEY_055          0x00080737UL
            /*!<     Infra-red(IR) Keyboard, key 55   */
#define EV_IR_KEYBOARD_KEY_056          0x00080738UL
            /*!<    Infra-red(IR) Keyboard, key 56   */
#define EV_IR_KEYBOARD_KEY_057          0x00080739UL
            /*!<    Infra-red(IR) Keyboard, key 57   */
#define EV_IR_KEYBOARD_KEY_058          0x0008073AUL
            /*!<    Infra-red(IR) Keyboard, key 58   */
#define EV_IR_KEYBOARD_KEY_059          0x0008073BUL
            /*!<    Infra-red(IR) Keyboard, key 59   */
#define EV_IR_KEYBOARD_KEY_060          0x0008073CUL
            /*!<    Infra-red(IR) Keyboard, key 60   */
#define EV_IR_KEYBOARD_KEY_061          0x0008073DUL
            /*!<    Infra-red(IR) Keyboard, key 61   */
#define EV_IR_KEYBOARD_KEY_062          0x0008073eUL
            /*!<    Infra-red(IR) Keyboard, key 62   */
#define EV_IR_KEYBOARD_KEY_063          0x0008073FUL
            /*!<    Infra-red(IR) Keyboard, key 63   */
#define EV_IR_KEYBOARD_KEY_064          0x00080740UL
            /*!<   Infra-red(IR) Keyboard, key 64   */
#define EV_IR_KEYBOARD_KEY_065          0x00080741UL
            /*!<   Infra-red(IR) Keyboard, key 65   */
#define EV_IR_KEYBOARD_KEY_066          0x00080742UL
            /*!<   Infra-red(IR) Keyboard, key 66   */
#define EV_IR_KEYBOARD_KEY_067          0x00080743UL
            /*!<   Infra-red(IR) Keyboard, key 67   */
#define EV_IR_KEYBOARD_KEY_068          0x00080744UL
            /*!<  Infra-red(IR) Keyboard, key 68    */
#define EV_IR_KEYBOARD_KEY_069          0x00080745UL
            /*!<   Infra-red(IR) Keyboard, key 69   */
#define EV_IR_KEYBOARD_KEY_070          0x00080746UL
            /*!<   Infra-red(IR) Keyboard, key 70   */
#define EV_IR_KEYBOARD_KEY_071          0x00080747UL
            /*!<   Infra-red(IR) Keyboard, key 71   */
#define EV_IR_KEYBOARD_KEY_072          0x00080748UL
            /*!<   Infra-red(IR) Keyboard, key 72   */
#define EV_IR_KEYBOARD_KEY_073          0x00080749UL
            /*!<   Infra-red(IR) Keyboard, key 73   */
#define EV_IR_KEYBOARD_KEY_074          0x0008074AUL
            /*!<   Infra-red(IR) Keyboard, key 74   */
#define EV_IR_KEYBOARD_KEY_075          0x0008074BUL
            /*!<   Infra-red(IR) Keyboard, key 75   */
#define EV_IR_KEYBOARD_KEY_076          0x0008074CUL
            /*!<   Infra-red(IR) Keyboard, key 76   */
#define EV_IR_KEYBOARD_KEY_077          0x0008074DUL
            /*!<   Infra-red(IR) Keyboard, key 77   */
#define EV_IR_KEYBOARD_KEY_078          0x0008074EUL
            /*!<   Infra-red(IR) Keyboard, key 78   */
#define EV_IR_KEYBOARD_KEY_079          0x0008074FUL
            /*!<   Infra-red(IR) Keyboard, key 79   */
#define EV_IR_KEYBOARD_KEY_080          0x00080750UL
            /*!<   Infra-red(IR) Keyboard, key 80    */
#define EV_IR_KEYBOARD_KEY_081          0x00080751UL
            /*!<   Infra-red(IR) Keyboard, key 81    */
#define EV_IR_KEYBOARD_KEY_082          0x00080752UL
            /*!<   Infra-red(IR) Keyboard, key 82   */
#define EV_IR_KEYBOARD_KEY_083          0x00080753UL
            /*!<   Infra-red(IR) Keyboard, key 83   */
#define EV_IR_KEYBOARD_KEY_084          0x00080754UL
            /*!<   Infra-red(IR) Keyboard, key 84   */
#define EV_IR_KEYBOARD_KEY_085          0x00080755UL
            /*!<   Infra-red(IR) Keyboard, key 85   */
#define EV_IR_KEYBOARD_KEY_086          0x00080756UL
            /*!<   Infra-red(IR) Keyboard, key 86   */
#define EV_IR_KEYBOARD_KEY_087          0x00080757UL
            /*!<   Infra-red(IR) Keyboard, key 87   */
#define EV_IR_KEYBOARD_KEY_088          0x00080758UL
            /*!<   Infra-red(IR) Keyboard, key 88   */
#define EV_IR_KEYBOARD_KEY_089          0x00080759UL
            /*!<   Infra-red(IR) Keyboard, key 89   */
#define EV_IR_KEYBOARD_KEY_090          0x0008075AUL
            /*!<   Infra-red(IR) Keyboard, key 90   */
#define EV_IR_KEYBOARD_KEY_091          0x0008075BUL
            /*!<   Infra-red(IR) Keyboard, key 91   */
#define EV_IR_KEYBOARD_KEY_092          0x0008075CUL
            /*!<   Infra-red(IR) Keyboard, key 92   */
#define EV_IR_KEYBOARD_KEY_093          0x0008075DUL
            /*!<   Infra-red(IR) Keyboard, key 93   */
#define EV_IR_KEYBOARD_KEY_094          0x0008075EUL
            /*!<   Infra-red(IR) Keyboard, key 94   */
#define EV_IR_KEYBOARD_KEY_095          0x0008075FUL
            /*!<   Infra-red(IR) Keyboard, key 95   */
#define EV_IR_KEYBOARD_KEY_096          0x00080760UL
            /*!<   Infra-red(IR) Keyboard, key 96   */
#define EV_IR_KEYBOARD_KEY_097          0x00080761UL
            /*!<   Infra-red(IR) Keyboard, key 97   */
#define EV_IR_KEYBOARD_KEY_098          0x00080762UL
            /*!<   Infra-red(IR) Keyboard, key 98   */
#define EV_IR_KEYBOARD_KEY_099          0x00080763UL
            /*!<   Infra-red(IR) Keyboard, key 99   */
#define EV_IR_KEYBOARD_KEY_100          0x00080764UL
            /*!<   Infra-red(IR) Keyboard, key 100  */
#define EV_IR_KEYBOARD_KEY_101          0x00080765UL
            /*!<   Infra-red(IR) Keyboard, key 101  */
#define EV_IR_KEYBOARD_KEY_102          0x00080766UL
            /*!<   Infra-red(IR) Keyboard, key 102  */
#define EV_IR_KEYBOARD_KEY_103          0x00080767UL
            /*!<   Infra-red(IR) Keyboard, key 103  */
#define EV_IR_KEYBOARD_KEY_104          0x00080768UL
            /*!<   Infra-red(IR) Keyboard, key 104  */
#define EV_IR_KEYBOARD_KEY_105          0x00080769UL
            /*!<   Infra-red(IR) Keyboard, key 105  */
#define EV_IR_KEYBOARD_KEY_106          0x0008076AUL
            /*!<   Infra-red(IR) Keyboard, key 106  */
#define EV_IR_KEYBOARD_KEY_107          0x0008076BUL
            /*!<   Infra-red(IR) Keyboard, key 107  */
#define EV_IR_KEYBOARD_KEY_108          0x0008076CUL
            /*!<   Infra-red(IR) Keyboard, key 108   */
#define EV_IR_KEYBOARD_KEY_109          0x0008076DUL
            /*!<   Infra-red(IR) Keyboard, key 109  */
#define EV_IR_KEYBOARD_KEY_110          0x0008076EUL
            /*!<   Infra-red(IR) Keyboard, key 110  */
#define EV_IR_KEYBOARD_KEY_111          0x0008076FUL
            /*!<   Infra-red(IR) Keyboard, key 111  */
#define EV_IR_KEYBOARD_KEY_112          0x00080770UL
            /*!<   Infra-red(IR) Keyboard, key 112   */
#define EV_IR_KEYBOARD_KEY_113          0x00080771UL
            /*!<   Infra-red(IR) Keyboard, key 113   */
#define EV_IR_KEYBOARD_KEY_114          0x00080772UL
            /*!<   Infra-red(IR) Keyboard, key 114   */
#define EV_IR_KEYBOARD_KEY_115          0x00080773UL
            /*!<   Infra-red(IR) Keyboard, key 115   */
#define EV_IR_KEYBOARD_KEY_116          0x00080774UL
            /*!<   Infra-red(IR) Keyboard, key 116   */
#define EV_IR_KEYBOARD_KEY_117          0x00080775UL
            /*!<   Infra-red(IR) Keyboard, key 117   */
#define EV_IR_KEYBOARD_KEY_118          0x00080776UL
            /*!<   Infra-red(IR) Keyboard, key 118   */
#define EV_IR_KEYBOARD_KEY_119          0x00080777UL
            /*!<   Infra-red(IR) Keyboard, key 119   */
#define EV_IR_KEYBOARD_KEY_120          0x00080778UL
            /*!<   Infra-red(IR) Keyboard, key 120   */
#define EV_IR_KEYBOARD_KEY_121          0x00080779UL
            /*!<   Infra-red(IR) Keyboard, key 121   */
#define EV_IR_KEYBOARD_KEY_122          0x0008077AUL
            /*!<   Infra-red(IR) Keyboard, key 122   */
#define EV_IR_KEYBOARD_KEY_123          0x0008077BUL
            /*!<   Infra-red(IR) Keyboard, key 123     */
#define EV_IR_KEYBOARD_KEY_124          0x0008077CUL
            /*!<   Infra-red(IR) Keyboard, key 124     */
#define EV_IR_KEYBOARD_KEY_125          0x0008077DUL
            /*!<   Infra-red(IR) Keyboard, key 125     */
#define EV_IR_KEYBOARD_KEY_126          0x0008077EUL
            /*!<  Infra-red(IR) Keyboard, key 126      */
#define EV_IR_KEYBOARD_KEY_127          0x0008077FUL
            /*!<   Infra-red(IR) Keyboard, key 127     */
#define EV_IR_KEYBOARD_KEY_128          0x00080780UL
            /*!<    Infra-red(IR) Keyboard, key 128    */
#define EV_IR_KEYBOARD_KEY_129          0x00080781UL
            /*!<    Infra-red(IR) Keyboard, key 129    */
#define EV_IR_KEYBOARD_KEY_130          0x00080782UL
            /*!<    Infra-red(IR) Keyboard, key 130    */
#define EV_IR_KEYBOARD_KEY_131          0x00080783UL
            /*!<    Infra-red(IR) Keyboard, key 131    */
#define EV_IR_KEYBOARD_KEY_132          0x00080784UL
            /*!<    Infra-red(IR) Keyboard, key 132    */
#define EV_IR_KEYBOARD_KEY_133          0x00080785UL
            /*!<   Infra-red(IR) Keyboard, key 133     */
#define EV_IR_KEYBOARD_KEY_134          0x00080786UL
            /*!<    Infra-red(IR) Keyboard, key 134    */
#define EV_IR_KEYBOARD_KEY_135          0x00080787UL
            /*!<   Infra-red(IR) Keyboard, key 135     */
#define EV_IR_KEYBOARD_KEY_136          0x00080788UL
            /*!<   Infra-red(IR) Keyboard, key 136     */
#define EV_IR_KEYBOARD_KEY_137          0x00080789UL
            /*!<   Infra-red(IR) Keyboard, key 137     */
#define EV_IR_KEYBOARD_KEY_138          0x0008078AUL
            /*!<    Infra-red(IR) Keyboard, key 138    */
#define EV_IR_KEYBOARD_KEY_139          0x0008078BUL
            /*!<    Infra-red(IR) Keyboard, key 139    */
#define EV_IR_KEYBOARD_KEY_140          0x0008078CUL
            /*!<   Infra-red(IR) Keyboard, key 140     */
#define EV_IR_KEYBOARD_KEY_141          0x0008078DUL
            /*!<   Infra-red(IR) Keyboard, key 141     */
#define EV_IR_KEYBOARD_KEY_142          0x0008078EUL
            /*!<   Infra-red(IR) Keyboard, key 142     */
#define EV_IR_KEYBOARD_KEY_143          0x0008078FUL
            /*!<   Infra-red(IR) Keyboard, key 143    */
#define EV_IR_KEYBOARD_KEY_144          0x00080790UL
            /*!<   Infra-red(IR) Keyboard, key 144     */
#define EV_IR_KEYBOARD_KEY_145          0x00080791UL
            /*!<   Infra-red(IR) Keyboard, key 145     */
#define EV_IR_KEYBOARD_KEY_146          0x00080792UL
            /*!<    Infra-red(IR) Keyboard, key 146    */
#define EV_IR_KEYBOARD_KEY_147          0x00080793UL
            /*!<   Infra-red(IR) Keyboard, key 147     */
#define EV_IR_KEYBOARD_KEY_148          0x00080794UL
            /*!<    Infra-red(IR) Keyboard, key 148    */
#define EV_IR_KEYBOARD_KEY_149          0x00080795UL
            /*!<    Infra-red(IR) Keyboard, key 149    */
#define EV_IR_KEYBOARD_KEY_150          0x00080796UL
            /*!<    Infra-red(IR) Keyboard, key 150    */
#define EV_IR_KEYBOARD_KEY_151          0x00080797UL
            /*!<   Infra-red(IR) Keyboard, key 151     */
#define EV_IR_KEYBOARD_KEY_152          0x00080798UL
            /*!<   Infra-red(IR) Keyboard, key 152     */
#define EV_IR_KEYBOARD_KEY_153          0x00080799UL
            /*!<   Infra-red(IR) Keyboard, key 153     */
#define EV_IR_KEYBOARD_KEY_154          0x0008079AUL
            /*!<   Infra-red(IR) Keyboard, key 154     */
#define EV_IR_KEYBOARD_KEY_155          0x0008079BUL
            /*!<    Infra-red(IR) Keyboard, key 155     */
#define EV_IR_KEYBOARD_KEY_156          0x0008079CUL
            /*!<    Infra-red(IR) Keyboard, key 156    */
#define EV_IR_KEYBOARD_KEY_157          0x0008079DUL
            /*!<    Infra-red(IR) Keyboard, key 157   */
#define EV_IR_KEYBOARD_KEY_158          0x0008079EUL
            /*!<    Infra-red(IR) Keyboard, key 158    */
#define EV_IR_KEYBOARD_KEY_159          0x0008079FUL
            /*!<    Infra-red(IR) Keyboard, key 159    */
#define EV_IR_KEYBOARD_KEY_160          0x000807A0UL
            /*!<   Infra-red(IR) Keyboard, key 160     */
#define EV_IR_KEYBOARD_KEY_161          0x000807A1UL
            /*!<   Infra-red(IR) Keyboard, key 161     */
#define EV_IR_KEYBOARD_KEY_162          0x000807A2UL
            /*!<   Infra-red(IR) Keyboard, key 162     */
#define EV_IR_KEYBOARD_KEY_163          0x000807A3UL
            /*!<   Infra-red(IR) Keyboard, key 163     */
#define EV_IR_KEYBOARD_KEY_164          0x000807a4UL
            /*!<   Infra-red(IR) Keyboard, key 164     */
#define EV_IR_KEYBOARD_KEY_165          0x000807A5UL
            /*!<   Infra-red(IR) Keyboard, key 165     */
#define EV_IR_KEYBOARD_KEY_166          0x000807A6UL
            /*!<   Infra-red(IR) Keyboard, key 166     */
#define EV_IR_KEYBOARD_KEY_167          0x000807A7UL
            /*!<   Infra-red(IR) Keyboard, key 167     */
#define EV_IR_KEYBOARD_KEY_168          0x000807A8UL
            /*!<   Infra-red(IR) Keyboard, key 168     */
#define EV_IR_KEYBOARD_KEY_169          0x000807A9UL
            /*!<   Infra-red(IR) Keyboard, key 169     */
#define EV_IR_KEYBOARD_KEY_170          0x000807AAUL
            /*!<   Infra-red(IR) Keyboard, key 170     */
#define EV_IR_KEYBOARD_KEY_171          0x000807ABUL
            /*!<   Infra-red(IR) Keyboard, key 171     */
#define EV_IR_KEYBOARD_KEY_172          0x000807ACUL
            /*!<    Infra-red(IR) Keyboard, key 172    */
#define EV_IR_KEYBOARD_KEY_173          0x000807ADUL
            /*!<    Infra-red(IR) Keyboard, key 173    */
#define EV_IR_KEYBOARD_KEY_174          0x000807AEUL
            /*!<   Infra-red(IR) Keyboard, key 174     */
#define EV_IR_KEYBOARD_KEY_175          0x000807AFUL
            /*!<   Infra-red(IR) Keyboard, key 175     */
#define EV_IR_KEYBOARD_KEY_176          0x000807B0UL
            /*!<   Infra-red(IR) Keyboard, key 176     */
#define EV_IR_KEYBOARD_KEY_177          0x000807B1UL
            /*!<   Infra-red(IR) Keyboard, key 177     */
#define EV_IR_KEYBOARD_KEY_178          0x000807B2UL
            /*!<   Infra-red(IR) Keyboard, key 178     */
#define EV_IR_KEYBOARD_KEY_179          0x000807B3UL
            /*!<   Infra-red(IR) Keyboard, key 179     */
#define EV_IR_KEYBOARD_KEY_180          0x000807B4UL
            /*!<    Infra-red(IR) Keyboard, key 180    */
#define EV_IR_KEYBOARD_KEY_181          0x000807B5UL
            /*!<   Infra-red(IR) Keyboard, key 181     */
#define EV_IR_KEYBOARD_KEY_182          0x000807B6UL
            /*!<   Infra-red(IR) Keyboard, key 182     */
#define EV_IR_KEYBOARD_KEY_183          0x000807B7UL
            /*!<   Infra-red(IR) Keyboard, key 183     */
#define EV_IR_KEYBOARD_KEY_184          0x000807B8UL
            /*!<   Infra-red(IR) Keyboard, key 185     */
#define EV_IR_KEYBOARD_KEY_185          0x000807B9UL
            /*!<   Infra-red(IR) Keyboard, key 186     */
#define EV_IR_KEYBOARD_KEY_186          0x000807BAUL
            /*!<   Infra-red(IR) Keyboard, key 186     */
#define EV_IR_KEYBOARD_KEY_187          0x000807BBUL
            /*!<   Infra-red(IR) Keyboard, key 187     */
#define EV_IR_KEYBOARD_KEY_188          0x000807BCUL
            /*!<    Infra-red(IR) Keyboard, key 188    */
#define EV_IR_KEYBOARD_KEY_189          0x000807BDUL
            /*!<   Infra-red(IR) Keyboard, key 189     */
#define EV_IR_KEYBOARD_KEY_190          0x000807BEUL
            /*!<   Infra-red(IR) Keyboard, key 190     */
#define EV_IR_KEYBOARD_KEY_191          0x000807BFUL
            /*!<   Infra-red(IR) Keyboard, key 191     */
#define EV_IR_KEYBOARD_KEY_192          0x000807C0UL
            /*!<   Infra-red(IR) Keyboard, key 192     */
#define EV_IR_KEYBOARD_KEY_193          0x000807C1UL
            /*!<   Infra-red(IR) Keyboard, key 193     */

/*! \brief   user defined infra-red key press events */
#define EV_IR_KEY_PRIVATE               0x00080900UL
            /*!<   Infra-Red(IR) key private     */
#define EV_IR_KEY_PRIVATE_MASK          0xFFFFFF00UL
            /*!<   Infra-Red(IR) key private mask     */
#define EV_IR_KEY_PRIVATE_000           0x00080900UL
            /*!<    Infra-Red(IR) private key 0    */
#define EV_IR_KEY_PRIVATE_001           0x00080901UL
            /*!<   Infra-Red(IR) private key 1     */
#define EV_IR_KEY_PRIVATE_002           0x00080902UL
            /*!<   Infra-Red(IR) private key 2     */
#define EV_IR_KEY_PRIVATE_003           0x00080903UL
            /*!<   Infra-Red(IR) private key 3    */
#define EV_IR_KEY_PRIVATE_004           0x00080904UL
            /*!<   Infra-Red(IR) private key 4     */
#define EV_IR_KEY_PRIVATE_005           0x00080905UL
            /*!<   Infra-Red(IR) private key 5     */
#define EV_IR_KEY_PRIVATE_006           0x00080906UL
            /*!<   Infra-Red(IR) private key 6     */
#define EV_IR_KEY_PRIVATE_007           0x00080907UL
            /*!<   Infra-Red(IR) private key 7     */
#define EV_IR_KEY_PRIVATE_008           0x00080908UL
            /*!<   Infra-Red(IR) private key 8     */
#define EV_IR_KEY_PRIVATE_009           0x00080909UL
            /*!<   Infra-Red(IR) private key 9     */
#define EV_IR_KEY_PRIVATE_010           0x0008090AUL
            /*!<   Infra-Red(IR) private key 10     */
#define EV_IR_KEY_PRIVATE_011           0x0008090BUL
            /*!<   Infra-Red(IR) private key 11     */
#define EV_IR_KEY_PRIVATE_012           0x0008090CUL
            /*!<   Infra-Red(IR) private key 12     */
#define EV_IR_KEY_PRIVATE_013           0x0008090DUL
            /*!<   Infra-Red(IR) private key 13     */
#define EV_IR_KEY_PRIVATE_014           0x0008090EUL
            /*!<   Infra-Red(IR) private key 14     */
#define EV_IR_KEY_PRIVATE_015           0x0008090FUL
            /*!<   Infra-Red(IR) private key 15     */
#define EV_IR_KEY_PRIVATE_016           0x00080910UL
            /*!<   Infra-Red(IR) private key 16     */
#define EV_IR_KEY_PRIVATE_017           0x00080911UL
            /*!<   Infra-Red(IR) private key 17     */
#define EV_IR_KEY_PRIVATE_018           0x00080912UL
            /*!<   Infra-Red(IR) private key 18     */
#define EV_IR_KEY_PRIVATE_019           0x00080913UL
            /*!<   Infra-Red(IR) private key 19     */
#define EV_IR_KEY_PRIVATE_020           0x00080914UL
            /*!<   Infra-Red(IR) private key 20     */
#define EV_IR_KEY_PRIVATE_021           0x00080915UL
            /*!<   Infra-Red(IR) private key 21     */
#define EV_IR_KEY_PRIVATE_022           0x00080916UL
            /*!<   Infra-Red(IR) private key 22     */
#define EV_IR_KEY_PRIVATE_023           0x00080917UL
            /*!<   Infra-Red(IR) private key 23     */
#define EV_IR_KEY_PRIVATE_024           0x00080918UL
            /*!<   Infra-Red(IR) private key 24     */
#define EV_IR_KEY_PRIVATE_025           0x00080919UL
            /*!<   Infra-Red(IR) private key 25     */
#define EV_IR_KEY_PRIVATE_026           0x0008091AUL
            /*!<   Infra-Red(IR) private key 26     */
#define EV_IR_KEY_PRIVATE_027           0x0008091BUL
            /*!<   Infra-Red(IR) private key 27     */
#define EV_IR_KEY_PRIVATE_028           0x0008091CUL
            /*!<   Infra-Red(IR) private key 28     */
#define EV_IR_KEY_PRIVATE_029           0x0008091DUL
            /*!<   Infra-Red(IR) private key 29     */
#define EV_IR_KEY_PRIVATE_030           0x0008091EUL
            /*!<   Infra-Red(IR) private key 30     */
#define EV_IR_KEY_PRIVATE_031           0x0008091FUL
            /*!<   Infra-Red(IR) private key 31     */
#define EV_IR_KEY_PRIVATE_032           0x00080920UL
            /*!<   Infra-Red(IR) private key 32     */
#define EV_IR_KEY_PRIVATE_033           0x00080921UL
            /*!<   Infra-Red(IR) private key 33     */
#define EV_IR_KEY_PRIVATE_034           0x00080922UL
            /*!<   Infra-Red(IR) private key 34     */
#define EV_IR_KEY_PRIVATE_035           0x00080923UL
            /*!<   Infra-Red(IR) private key 35     */
#define EV_IR_KEY_PRIVATE_036           0x00080924UL
            /*!<   Infra-Red(IR) private key 36     */
#define EV_IR_KEY_PRIVATE_037           0x00080925UL
            /*!<   Infra-Red(IR) private key 37     */
#define EV_IR_KEY_PRIVATE_038           0x00080926UL
            /*!<   Infra-Red(IR) private key 38     */
#define EV_IR_KEY_PRIVATE_039           0x00080927UL
            /*!<   Infra-Red(IR) private key 39     */
#define EV_IR_KEY_PRIVATE_040           0x00080928UL
            /*!<   Infra-Red(IR) private key 40     */
#define EV_IR_KEY_PRIVATE_041           0x00080929UL
            /*!<   Infra-Red(IR) private key 41     */
#define EV_IR_KEY_PRIVATE_042           0x0008092AUL
            /*!<   Infra-Red(IR) private key 42     */
#define EV_IR_KEY_PRIVATE_043           0x0008092BUL
            /*!<   Infra-Red(IR) private key 43     */
#define EV_IR_KEY_PRIVATE_044           0x0008092CUL
            /*!<   Infra-Red(IR) private key 44     */
#define EV_IR_KEY_PRIVATE_045           0x0008092DUL
            /*!<   Infra-Red(IR) private key 45     */
#define EV_IR_KEY_PRIVATE_046           0x0008092EUL
            /*!<   Infra-Red(IR) private key 46     */
#define EV_IR_KEY_PRIVATE_047           0x0008092FUL
            /*!<   Infra-Red(IR) private key 47     */
#define EV_IR_KEY_PRIVATE_048           0x00080930UL
            /*!<   Infra-Red(IR) private key 48     */
#define EV_IR_KEY_PRIVATE_049           0x00080931UL
            /*!<   Infra-Red(IR) private key 49     */
#define EV_IR_KEY_PRIVATE_050           0x00080932UL
            /*!<   Infra-Red(IR) private key 50     */
#define EV_IR_KEY_PRIVATE_051           0x00080933UL
            /*!<   Infra-Red(IR) private key 51     */
#define EV_IR_KEY_PRIVATE_052           0x00080934UL
            /*!<   Infra-Red(IR) private key 52     */
#define EV_IR_KEY_PRIVATE_053           0x00080935UL
            /*!<   Infra-Red(IR) private key 53     */
#define EV_IR_KEY_PRIVATE_054           0x00080936UL
            /*!<    Infra-Red(IR) private key 54    */
#define EV_IR_KEY_PRIVATE_055           0x00080937UL
            /*!<    Infra-Red(IR) private key 55    */
#define EV_IR_KEY_PRIVATE_056           0x00080938UL
            /*!<    Infra-Red(IR) private key 56    */
#define EV_IR_KEY_PRIVATE_057           0x00080939UL
            /*!<    Infra-Red(IR) private key 57    */
#define EV_IR_KEY_PRIVATE_058           0x0008093AUL
            /*!<    Infra-Red(IR) private key 58    */
#define EV_IR_KEY_PRIVATE_059           0x0008093BUL
            /*!<    Infra-Red(IR) private key 59    */
#define EV_IR_KEY_PRIVATE_060           0x0008093CUL
            /*!<    Infra-Red(IR) private key 60    */
#define EV_IR_KEY_PRIVATE_061           0x0008093DUL
            /*!<    Infra-Red(IR) private key 61    */
#define EV_IR_KEY_PRIVATE_062           0x0008093EUL
            /*!<    Infra-Red(IR) private key 62    */
#define EV_IR_KEY_PRIVATE_063           0x0008093FUL
            /*!<    Infra-Red(IR) private key 63    */
#define EV_IR_KEY_PRIVATE_064           0x00080940UL
            /*!<    Infra-Red(IR) private key 64    */
#define EV_IR_KEY_PRIVATE_065           0x00080941UL
            /*!<    Infra-Red(IR) private key 65    */
#define EV_IR_KEY_PRIVATE_066           0x00080942UL
            /*!<    Infra-Red(IR) private key 66    */
#define EV_IR_KEY_PRIVATE_067           0x00080943UL
            /*!<    Infra-Red(IR) private key 67    */
#define EV_IR_KEY_PRIVATE_068           0x00080944UL
            /*!<    Infra-Red(IR) private key 68    */
#define EV_IR_KEY_PRIVATE_069           0x00080945UL
            /*!<    Infra-Red(IR) private key 69    */
#define EV_IR_KEY_PRIVATE_070           0x00080946UL
            /*!<   Infra-Red(IR) private key 70     */
#define EV_IR_KEY_PRIVATE_071           0x00080947UL
            /*!<   Infra-Red(IR) private key 71     */
#define EV_IR_KEY_PRIVATE_072           0x00080948UL
            /*!<   Infra-Red(IR) private key 72     */
#define EV_IR_KEY_PRIVATE_073           0x00080949UL
            /*!<   Infra-Red(IR) private key 73     */
#define EV_IR_KEY_PRIVATE_074           0x0008094AUL
            /*!<   Infra-Red(IR) private key 74     */
#define EV_IR_KEY_PRIVATE_075           0x0008094BUL
            /*!<   Infra-Red(IR) private key 75     */
#define EV_IR_KEY_PRIVATE_076           0x0008094CUL
            /*!<   Infra-Red(IR) private key 76     */
#define EV_IR_KEY_PRIVATE_077           0x0008094DUL
            /*!<   Infra-Red(IR) private key 77     */
#define EV_IR_KEY_PRIVATE_078           0x0008094EUL
            /*!<   Infra-Red(IR) private key 78     */
#define EV_IR_KEY_PRIVATE_079           0x0008094FUL
            /*!<   Infra-Red(IR) private key 79     */
#define EV_IR_KEY_PRIVATE_080           0x00080950UL
            /*!<   Infra-Red(IR) private key 80    */
#define EV_IR_KEY_PRIVATE_081           0x00080951UL
            /*!<   Infra-Red(IR) private key 81     */
#define EV_IR_KEY_PRIVATE_082           0x00080952UL
            /*!<   Infra-Red(IR) private key 82     */
#define EV_IR_KEY_PRIVATE_083           0x00080953UL
            /*!<   Infra-Red(IR) private key 83     */
#define EV_IR_KEY_PRIVATE_084           0x00080954UL
            /*!<   Infra-Red(IR) private key 84     */
#define EV_IR_KEY_PRIVATE_085           0x00080955UL
            /*!<   Infra-Red(IR) private key 85     */
#define EV_IR_KEY_PRIVATE_086           0x00080956UL
            /*!<   Infra-Red(IR) private key 86     */
#define EV_IR_KEY_PRIVATE_087           0x00080957UL
            /*!<   Infra-Red(IR) private key 87     */
#define EV_IR_KEY_PRIVATE_088           0x00080958UL
            /*!<   Infra-Red(IR) private key 88     */
#define EV_IR_KEY_PRIVATE_089           0x00080959UL
            /*!<   Infra-Red(IR) private key 89     */
#define EV_IR_KEY_PRIVATE_090           0x0008095AUL
            /*!<   Infra-Red(IR) private key 90     */
#define EV_IR_KEY_PRIVATE_091           0x0008095BUL
            /*!<   Infra-Red(IR) private key 91     */
#define EV_IR_KEY_PRIVATE_092           0x0008095CUL
            /*!<   Infra-Red(IR) private key 92     */
#define EV_IR_KEY_PRIVATE_093           0x0008095DUL
            /*!<    Infra-Red(IR) private key 93    */
#define EV_IR_KEY_PRIVATE_094           0x0008095EUL
            /*!<   Infra-Red(IR) private key 94     */
#define EV_IR_KEY_PRIVATE_095           0x0008095FUL
            /*!<   Infra-Red(IR) private key 95     */
#define EV_IR_KEY_PRIVATE_096           0x00080960UL
            /*!<   Infra-Red(IR) private key 96     */
#define EV_IR_KEY_PRIVATE_097           0x00080961UL
            /*!<   Infra-Red(IR) private key 97     */
#define EV_IR_KEY_PRIVATE_098           0x00080962UL
            /*!<   Infra-Red(IR) private key 98     */
#define EV_IR_KEY_PRIVATE_099           0x00080963UL
            /*!<   Infra-Red(IR) private key 99     */
#define EV_IR_KEY_PRIVATE_100           0x00080964UL
            /*!<   Infra-Red(IR) private key 100     */
#define EV_IR_KEY_PRIVATE_101           0x00080965UL
            /*!<   Infra-Red(IR) private key 101     */
#define EV_IR_KEY_PRIVATE_102           0x00080966UL
            /*!<   Infra-Red(IR) private key 102     */
#define EV_IR_KEY_PRIVATE_103           0x00080967UL
            /*!<   Infra-Red(IR) private key 103     */
#define EV_IR_KEY_PRIVATE_104           0x00080968UL
            /*!<   Infra-Red(IR) private key 104     */
#define EV_IR_KEY_PRIVATE_105           0x00080969UL
            /*!<   Infra-Red(IR) private key 105     */
#define EV_IR_KEY_PRIVATE_106           0x0008096AUL
            /*!<   Infra-Red(IR) private key 106     */
#define EV_IR_KEY_PRIVATE_107           0x0008096BUL
            /*!<    Infra-Red(IR) private key 107    */
#define EV_IR_KEY_PRIVATE_108           0x0008096CUL
            /*!<   Infra-Red(IR) private key 108     */
#define EV_IR_KEY_PRIVATE_109           0x0008096DUL
            /*!<   Infra-Red(IR) private key 109     */
#define EV_IR_KEY_PRIVATE_110           0x0008096EUL
            /*!<   Infra-Red(IR) private key 110     */
#define EV_IR_KEY_PRIVATE_111           0x0008096FUL
            /*!<   Infra-Red(IR) private key 111     */
#define EV_IR_KEY_PRIVATE_112           0x00080970UL
            /*!<   Infra-Red(IR) private key 112     */
#define EV_IR_KEY_PRIVATE_113           0x00080971UL
            /*!<   Infra-Red(IR) private key 113     */
#define EV_IR_KEY_PRIVATE_114           0x00080972UL
            /*!<   Infra-Red(IR) private key 114     */
#define EV_IR_KEY_PRIVATE_115           0x00080973UL
            /*!<   Infra-Red(IR) private key 115     */
#define EV_IR_KEY_PRIVATE_116           0x00080974UL
            /*!<   Infra-Red(IR) private key 116     */
#define EV_IR_KEY_PRIVATE_117           0x00080975UL
            /*!<   Infra-Red(IR) private key 117     */
#define EV_IR_KEY_PRIVATE_118           0x00080976UL
            /*!<   Infra-Red(IR) private key 118     */
#define EV_IR_KEY_PRIVATE_119           0x00080977UL
            /*!<   Infra-Red(IR) private key 119     */
#define EV_IR_KEY_PRIVATE_120           0x00080978UL
            /*!<   Infra-Red(IR) private key 120     */
#define EV_IR_KEY_PRIVATE_121           0x00080979UL
            /*!<   Infra-Red(IR) private key 121     */
#define EV_IR_KEY_PRIVATE_122           0x0008097AUL
            /*!<   Infra-Red(IR) private key 122     */
#define EV_IR_KEY_PRIVATE_123           0x0008097BUL
            /*!<   Infra-Red(IR) private key 123     */
#define EV_IR_KEY_PRIVATE_124           0x0008097CUL
            /*!<   Infra-Red(IR) private key 124     */
#define EV_IR_KEY_PRIVATE_125           0x0008097DUL
            /*!<   Infra-Red(IR) private key 125     */
#define EV_IR_KEY_PRIVATE_126           0x0008097EUL
            /*!<    Infra-Red(IR) private key 126    */
#define EV_IR_KEY_PRIVATE_127           0x0008097FUL
            /*!<   Infra-Red(IR) private key 127    */
#define EV_IR_KEY_PRIVATE_128           0x00080980UL
            /*!<   Infra-Red(IR) private key 128    */
#define EV_IR_KEY_PRIVATE_129           0x00080981UL
            /*!<   Infra-Red(IR) private key 129    */
#define EV_IR_KEY_PRIVATE_130           0x00080982UL
            /*!<   Infra-Red(IR) private key 130    */
#define EV_IR_KEY_PRIVATE_131           0x00080983UL
            /*!<   Infra-Red(IR) private key 131     */
#define EV_IR_KEY_PRIVATE_132           0x00080984UL
            /*!<   Infra-Red(IR) private key 132     */
#define EV_IR_KEY_PRIVATE_133           0x00080985UL
            /*!<   Infra-Red(IR) private key 133     */
#define EV_IR_KEY_PRIVATE_134           0x00080986UL
            /*!<   Infra-Red(IR) private key 134     */
#define EV_IR_KEY_PRIVATE_135           0x00080987UL
            /*!<   Infra-Red(IR) private key 135     */
#define EV_IR_KEY_PRIVATE_136           0x00080988UL
            /*!<   Infra-Red(IR) private key 136     */
#define EV_IR_KEY_PRIVATE_137           0x00080989UL
            /*!<   Infra-Red(IR) private key 137     */
#define EV_IR_KEY_PRIVATE_138           0x0008098AUL
            /*!<   Infra-Red(IR) private key 138     */
#define EV_IR_KEY_PRIVATE_139           0x0008098BUL
            /*!<   Infra-Red(IR) private key 139     */
#define EV_IR_KEY_PRIVATE_140           0x0008098CUL
            /*!<   Infra-Red(IR) private key 140     */
#define EV_IR_KEY_PRIVATE_141           0x0008098DUL
            /*!<   Infra-Red(IR) private key 141     */
#define EV_IR_KEY_PRIVATE_142           0x0008098EUL
            /*!<   Infra-Red(IR) private key 142     */
#define EV_IR_KEY_PRIVATE_143           0x0008098FUL
            /*!<   Infra-Red(IR) private key 143     */
#define EV_IR_KEY_PRIVATE_144           0x00080990UL
            /*!<   Infra-Red(IR) private key 144     */
#define EV_IR_KEY_PRIVATE_145           0x00080991UL
            /*!<   Infra-Red(IR) private key 145     */
#define EV_IR_KEY_PRIVATE_146           0x00080992UL
            /*!<   Infra-Red(IR) private key 146     */
#define EV_IR_KEY_PRIVATE_147           0x00080993UL
            /*!<   Infra-Red(IR) private key 147     */
#define EV_IR_KEY_PRIVATE_148           0x00080994UL
            /*!<   Infra-Red(IR) private key 148     */
#define EV_IR_KEY_PRIVATE_149           0x00080995UL
            /*!<   Infra-Red(IR) private key 149     */
#define EV_IR_KEY_PRIVATE_150           0x00080996UL
            /*!<   Infra-Red(IR) private key 150     */
#define EV_IR_KEY_PRIVATE_151           0x00080997UL
            /*!<   Infra-Red(IR) private key 151     */
#define EV_IR_KEY_PRIVATE_152           0x00080998UL
            /*!<   Infra-Red(IR) private key 152     */
#define EV_IR_KEY_PRIVATE_153           0x00080999UL
            /*!<   Infra-Red(IR) private key 153     */
#define EV_IR_KEY_PRIVATE_154           0x0008099AUL
            /*!<   Infra-Red(IR) private key 154     */
#define EV_IR_KEY_PRIVATE_155           0x0008099BUL
            /*!<   Infra-Red(IR) private key 155     */
#define EV_IR_KEY_PRIVATE_156           0x0008099CUL
            /*!<   Infra-Red(IR) private key 156     */
#define EV_IR_KEY_PRIVATE_157           0x0008099DUL
            /*!<   Infra-Red(IR) private key 157     */
#define EV_IR_KEY_PRIVATE_158           0x0008099EUL
            /*!<   Infra-Red(IR) private key 158     */
#define EV_IR_KEY_PRIVATE_159           0x0008099FUL
            /*!<   Infra-Red(IR) private key 159     */
#define EV_IR_KEY_PRIVATE_160           0x000809A0UL
            /*!<   Infra-Red(IR) private key 160     */
#define EV_IR_KEY_PRIVATE_161           0x000809A1UL
            /*!<   Infra-Red(IR) private key 161     */
#define EV_IR_KEY_PRIVATE_162           0x000809A2UL
            /*!<   Infra-Red(IR) private key 162     */
#define EV_IR_KEY_PRIVATE_163           0x000809A3UL
            /*!<   Infra-Red(IR) private key 163     */
#define EV_IR_KEY_PRIVATE_164           0x000809A4UL
            /*!<   Infra-Red(IR) private key 164     */
#define EV_IR_KEY_PRIVATE_165           0x000809A5UL
            /*!<   Infra-Red(IR) private key 165     */
#define EV_IR_KEY_PRIVATE_166           0x000809A6UL
            /*!<   Infra-Red(IR) private key 166     */
#define EV_IR_KEY_PRIVATE_167           0x000809A7UL
            /*!<   Infra-Red(IR) private key 167     */
#define EV_IR_KEY_PRIVATE_168           0x000809A8UL
            /*!<   Infra-Red(IR) private key 168     */
#define EV_IR_KEY_PRIVATE_169           0x000809A9UL
            /*!<   Infra-Red(IR) private key 169     */
#define EV_IR_KEY_PRIVATE_170           0x000809AAUL
            /*!<   Infra-Red(IR) private key 170     */
#define EV_IR_KEY_PRIVATE_171           0x000809ABUL
            /*!<   Infra-Red(IR) private key 171     */
#define EV_IR_KEY_PRIVATE_172           0x000809ACUL
            /*!<   Infra-Red(IR) private key 172     */
#define EV_IR_KEY_PRIVATE_173           0x000809ADUL
            /*!<   Infra-Red(IR) private key 173     */
#define EV_IR_KEY_PRIVATE_174           0x000809AEUL
            /*!<   Infra-Red(IR) private key 174     */
#define EV_IR_KEY_PRIVATE_175           0x000809AFUL
            /*!<   Infra-Red(IR) private key 175     */
#define EV_IR_KEY_PRIVATE_176           0x000809B0UL
            /*!<   Infra-Red(IR) private key 176     */
#define EV_IR_KEY_PRIVATE_177           0x000809B1UL
            /*!<   Infra-Red(IR) private key 177     */
#define EV_IR_KEY_PRIVATE_178           0x000809B2UL
            /*!<   Infra-Red(IR) private key 178     */
#define EV_IR_KEY_PRIVATE_179           0x000809B3UL
            /*!<   Infra-Red(IR) private key 179     */
#define EV_IR_KEY_PRIVATE_180           0x000809B4UL
            /*!<   Infra-Red(IR) private key 180     */
#define EV_IR_KEY_PRIVATE_181           0x000809B5UL
            /*!<   Infra-Red(IR) private key 181     */
#define EV_IR_KEY_PRIVATE_182           0x000809B6UL
            /*!<   Infra-Red(IR) private key 182     */
#define EV_IR_KEY_PRIVATE_183           0x000809B7UL
            /*!<   Infra-Red(IR) private key 183     */
#define EV_IR_KEY_PRIVATE_184           0x000809B8UL
            /*!<   Infra-Red(IR) private key 184     */
#define EV_IR_KEY_PRIVATE_185           0x000809B9UL
            /*!<   Infra-Red(IR) private key 185     */
#define EV_IR_KEY_PRIVATE_186           0x000809BAUL
            /*!<   Infra-Red(IR) private key 186     */
#define EV_IR_KEY_PRIVATE_187           0x000809BBUL
            /*!<   Infra-Red(IR) private key 187     */
#define EV_IR_KEY_PRIVATE_188           0x000809BCUL
            /*!<    Infra-Red(IR) private key 188    */
#define EV_IR_KEY_PRIVATE_189           0x000809BDUL
            /*!<   Infra-Red(IR) private key 189     */
#define EV_IR_KEY_PRIVATE_190           0x000809BEUL
            /*!<   Infra-Red(IR) private key 190     */
#define EV_IR_KEY_PRIVATE_191           0x000809BFUL
            /*!<   Infra-Red(IR) private key 191     */
#define EV_IR_KEY_PRIVATE_192           0x000809C0UL
            /*!<   Infra-Red(IR) private key 192     */
#define EV_IR_KEY_PRIVATE_193           0x000809C1UL
            /*!<   Infra-Red(IR) private key 193     */
#define EV_IR_KEY_PRIVATE_194           0x000809C2UL
            /*!<   Infra-Red(IR) private key 194     */
#define EV_IR_KEY_PRIVATE_195           0x000809C3UL
            /*!<   Infra-Red(IR) private key 195     */
#define EV_IR_KEY_PRIVATE_196           0x000809C4UL
            /*!<   Infra-Red(IR) private key 196     */
#define EV_IR_KEY_PRIVATE_197           0x000809C5UL
            /*!<   Infra-Red(IR) private key 197     */
#define EV_IR_KEY_PRIVATE_198           0x000809C6UL
            /*!<   Infra-Red(IR) private key 198     */
#define EV_IR_KEY_PRIVATE_199           0x000809C7UL
            /*!<   Infra-Red(IR) private key 199     */
#define EV_IR_KEY_PRIVATE_200           0x000809C8UL
            /*!<   Infra-Red(IR) private key 200     */
#define EV_IR_KEY_PRIVATE_201           0x000809C9UL
            /*!<   Infra-Red(IR) private key 201     */
#define EV_IR_KEY_PRIVATE_202           0x000809CAUL
            /*!<   Infra-Red(IR) private key 202     */
#define EV_IR_KEY_PRIVATE_203           0x000809CBUL
            /*!<   Infra-Red(IR) private key 203     */
#define EV_IR_KEY_PRIVATE_204           0x000809CCUL
            /*!<   Infra-Red(IR) private key 204     */
#define EV_IR_KEY_PRIVATE_205           0x000809CDUL
            /*!<   Infra-Red(IR) private key 205     */
#define EV_IR_KEY_PRIVATE_206           0x000809CEUL
            /*!<   Infra-Red(IR) private key 206     */
#define EV_IR_KEY_PRIVATE_207           0x000809CFUL
            /*!<   Infra-Red(IR) private key 207     */
#define EV_IR_KEY_PRIVATE_208           0x000809D0UL
            /*!<   Infra-Red(IR) private key 208     */
#define EV_IR_KEY_PRIVATE_209           0x000809D1UL
            /*!<   Infra-Red(IR) private key 209     */
#define EV_IR_KEY_PRIVATE_210           0x000809D2UL
            /*!<   Infra-Red(IR) private key 210     */
#define EV_IR_KEY_PRIVATE_211           0x000809D3UL
            /*!<   Infra-Red(IR) private key 211     */
#define EV_IR_KEY_PRIVATE_212           0x000809D4UL
            /*!<   Infra-Red(IR) private key 212     */
#define EV_IR_KEY_PRIVATE_213           0x000809D5UL
            /*!<   Infra-Red(IR) private key 213     */
#define EV_IR_KEY_PRIVATE_214           0x000809D6UL
            /*!<   Infra-Red(IR) private key 214     */
#define EV_IR_KEY_PRIVATE_215           0x000809D7UL
            /*!<   Infra-Red(IR) private key 215     */
#define EV_IR_KEY_PRIVATE_216           0x000809D8UL
            /*!<   Infra-Red(IR) private key 216     */
#define EV_IR_KEY_PRIVATE_217           0x000809D9UL
            /*!<   Infra-Red(IR) private key 217     */
#define EV_IR_KEY_PRIVATE_218           0x000809DAUL
            /*!<   Infra-Red(IR) private key 218     */
#define EV_IR_KEY_PRIVATE_219           0x000809DBUL
            /*!<   Infra-Red(IR) private key 219     */
#define EV_IR_KEY_PRIVATE_220           0x000809DCUL
            /*!<   Infra-Red(IR) private key 220    */
#define EV_IR_KEY_PRIVATE_221           0x000809DDUL
            /*!<   Infra-Red(IR) private key 221     */
#define EV_IR_KEY_PRIVATE_222           0x000809DEUL
            /*!<   Infra-Red(IR) private key 222     */
#define EV_IR_KEY_PRIVATE_223           0x000809DFUL
            /*!<   Infra-Red(IR) private key 223     */
#define EV_IR_KEY_PRIVATE_224           0x000809E0UL
            /*!<   Infra-Red(IR) private key 224     */
#define EV_IR_KEY_PRIVATE_225           0x000809E1UL
            /*!<   Infra-Red(IR) private key 225     */
#define EV_IR_KEY_PRIVATE_226           0x000809E2UL
            /*!<   Infra-Red(IR) private key 226     */
#define EV_IR_KEY_PRIVATE_227           0x000809E3UL
            /*!<    Infra-Red(IR) private key 227    */
#define EV_IR_KEY_PRIVATE_228           0x000809E4UL
            /*!<   Infra-Red(IR) private key 228     */
#define EV_IR_KEY_PRIVATE_229           0x000809E5UL
            /*!<   Infra-Red(IR) private key 229     */
#define EV_IR_KEY_PRIVATE_230           0x000809E6UL
            /*!<   Infra-Red(IR) private key 230     */
#define EV_IR_KEY_PRIVATE_231           0x000809E7UL
            /*!<   Infra-Red(IR) private key 231     */
#define EV_IR_KEY_PRIVATE_232           0x000809E8UL
            /*!<   Infra-Red(IR) private key 232     */
#define EV_IR_KEY_PRIVATE_233           0x000809E9UL
            /*!<   Infra-Red(IR) private key 233     */
#define EV_IR_KEY_PRIVATE_234           0x000809EAUL
            /*!<   Infra-Red(IR) private key 234     */
#define EV_IR_KEY_PRIVATE_235           0x000809EBUL
            /*!<   Infra-Red(IR) private key 235     */
#define EV_IR_KEY_PRIVATE_236           0x000809ECUL
            /*!<   Infra-Red(IR) private key 236     */
#define EV_IR_KEY_PRIVATE_237           0x000809EDUL
            /*!<   Infra-Red(IR) private key 237     */
#define EV_IR_KEY_PRIVATE_238           0x000809EEUL
            /*!<   Infra-Red(IR) private key 238     */
#define EV_IR_KEY_PRIVATE_239           0x000809EFUL
            /*!<   Infra-Red(IR) private key 239     */
#define EV_IR_KEY_PRIVATE_240           0x000809F0UL
            /*!<   Infra-Red(IR) private key 240     */
#define EV_IR_KEY_PRIVATE_241           0x000809F1UL
            /*!<   Infra-Red(IR) private key 241     */
#define EV_IR_KEY_PRIVATE_242           0x000809F2UL
            /*!<   Infra-Red(IR) private key 242     */
#define EV_IR_KEY_PRIVATE_243           0x000809F3UL
            /*!<   Infra-Red(IR) private key 243     */
#define EV_IR_KEY_PRIVATE_244           0x000809F4UL
            /*!<   Infra-Red(IR) private key 244     */
#define EV_IR_KEY_PRIVATE_245           0x000809F5UL
            /*!<   Infra-Red(IR) private key 245     */
#define EV_IR_KEY_PRIVATE_246           0x000809F6UL
            /*!<   Infra-Red(IR) private key 246     */
#define EV_IR_KEY_PRIVATE_247           0x000809F7UL
            /*!<   Infra-Red(IR) private key 247     */
#define EV_IR_KEY_PRIVATE_248           0x000809F8UL
            /*!<   Infra-Red(IR) private key 248     */
#define EV_IR_KEY_PRIVATE_249           0x000809F9UL
            /*!<   Infra-Red(IR) private key 249     */
#define EV_IR_KEY_PRIVATE_250           0x000809FAUL
            /*!<   Infra-Red(IR) private key 250     */
#define EV_IR_KEY_PRIVATE_251           0x000809FBUL
            /*!<   Infra-Red(IR) private key 251     */
#define EV_IR_KEY_PRIVATE_252           0x000809FCUL
            /*!<   Infra-Red(IR) private key 252     */
#define EV_IR_KEY_PRIVATE_253           0x000809FDUL
            /*!<   Infra-Red(IR) private key 253     */
#define EV_IR_KEY_PRIVATE_254           0x000809FEUL
            /*!<   Infra-Red(IR) private key 254     */
#define EV_IR_KEY_PRIVATE_255           0x000809FFUL
            /*!<   Infra-Red(IR) private key 255     */

#define EV_IR_KEY_PRIVATE_00            EV_IR_KEY_PRIVATE_000
            /*!<    Infra-Red(IR) private key 0    */
#define EV_IR_KEY_PRIVATE_01            EV_IR_KEY_PRIVATE_001
            /*!<    Infra-Red(IR) private key 1    */
#define EV_IR_KEY_PRIVATE_02            EV_IR_KEY_PRIVATE_002
            /*!<   Infra-Red(IR) private key 2     */
#define EV_IR_KEY_PRIVATE_03            EV_IR_KEY_PRIVATE_003
            /*!<   Infra-Red(IR) private key 3     */
#define EV_IR_KEY_PRIVATE_04            EV_IR_KEY_PRIVATE_004
            /*!<   Infra-Red(IR) private key 4     */
#define EV_IR_KEY_PRIVATE_05            EV_IR_KEY_PRIVATE_005
            /*!<   Infra-Red(IR) private key 5     */
#define EV_IR_KEY_PRIVATE_06            EV_IR_KEY_PRIVATE_006
            /*!<   Infra-Red(IR) private key 6     */
#define EV_IR_KEY_PRIVATE_07            EV_IR_KEY_PRIVATE_007
            /*!<    Infra-Red(IR) private key 7    */
#define EV_IR_KEY_PRIVATE_08            EV_IR_KEY_PRIVATE_008
            /*!<   Infra-Red(IR) private key 8     */
#define EV_IR_KEY_PRIVATE_09            EV_IR_KEY_PRIVATE_009
            /*!<   Infra-Red(IR) private key 9     */
#define EV_IR_KEY_PRIVATE_10            EV_IR_KEY_PRIVATE_010
            /*!<   Infra-Red(IR) private key 10     */
#define EV_NONE                         0xFFFFFFFFUL
            /*!<   Event none  */

/*! \brief  Application Generated Events
                All the events begining 0x0009xxxx are private to the application
                They can get to the application via a call to APISendSelfEvent() */

#define EV_APPLICATION                  0x00090000UL
            /*!<   Application Generated Event     */
#define EV_APPLICATION_MASK             0xFFFF0000UL
            /*!<   Event for application mask    */

/*! \brief  Object Filing System (OFS) Events*/
#define EV_OFS_OBJECT_ACQUIRED          0x000A0000UL
            /*!<   Object Filing System (OFS) object acquired    */
#define EV_OFS_OBJECT_NOT_ACQUIRED      0x000A0001UL
            /*!<   Object Filing System (OFS) object not acquired    */

/* CQ 1000971 - HTTP error status response handling in core HTTP client */
#define EV_OFS_ERROR_RESPONSE_ACQUIRED  0x000A0002UL
            /*!<   Object Filing System (OFS) object acquired  for error status  */
#define EV_OFS_OBJECT_DOWNLOAD_SUSPEND      0x000A0003UL
#define EV_OFS_COMM_LINK_STATUS         0x000A0004UL
            /*!<   Status of Object Filing System (OFS) communication link  */
#define EV_OFS_RTNPATH_CONFIG_STATUS    0x000A0005UL
            /*!<   Status of Object Filing System (OFS) return path configuration   */
#define EV_OFS_SERVER_CONFIG_STATUS     0x000A0006UL
            /*!<   Status of Object Filing System (OFS) server configuration   */
#define EV_OFS_REQUEST_ACK_NO_REPLY     0x000A0007UL
            /*!<   No reply for Object Filing System (OFS) request acquisition   */
#define EV_OFS_OBJ_HEADER_ACQUIRED      0x000A0008UL
            /*!<   Object Filing System (OFS) object header acquired   */
#define EV_OFS_OBJ_RESPONSE_RECEIVED    0x000A0009UL
            /*!<   Object Filing System (OFS) object response received   */
#define EV_OFS_CHUNK_ACQUIRED           0x000A000AUL
            /*!<   Object Filing System (OFS) chunk acquired   */
#define EV_OFS_OBJECT_READ             0x000A000BUL
            /*!<   Object Filing System (OFS) read operation  */
#define EV_OFS_OBJECT_WRITE            0x000A000CUL
            /*!<   Object Filing System (OFS) write operation  */

#define EV_OFS_SRG_ACQUIRED            0x000A000DUL
            /*!<   Secure Gateway acquisition event for Object Filing System (OFS) */

#define EV_OFS_ACQUISITION_STOPPED     0x000A000EUL
            /*!<   Object Filing System (OFS) acquisition stopped   */
            /* This event will be posted only when last_error_Response_required
               is set by the client */

#define EV_OFS_OBJECT_CLOSE_SUCCESS      0x000A000FUL
             /*!<   Object Filing System (OFS) object acquisition aborted  */

/*! \brief   define trigger events */
#define EV_OFS_START_URL_TRIGGER        0x000A0100UL
            /*!<   Start Url trigger for Object Filing System (OFS)   */
#define EV_OFS_ATVEF_TRIGGER            0x000A0101UL
            /*!<   Atvef trigger for Object Filing System (OFS)   */

/*! \brief    define monitored object events */
#define EV_OFS_MONITORED_OBJECT_UPDATED     0x000A0201UL
            /*!<    Monitored object updated for Object Filing System (OFS)  */
/*! \brief    asynchronous validated response */
#define EV_OFS_OBJECT_VALIDATION_RESPONSE (0x000A0301UL)
            /*!<    Response event for APIOfsValidateObject() */

#define EV_OFS_MASK                         0xFFFF0000UL
            /*!<    Object Filing System (OFS) mask   */

/*! \brief    asynchronous sockets support */
#define EV_SOCKET_NOTIFY                0x000A0300UL
            /*!<    asynchronous socket notification  */

/*! \brief    0x000B0000UL event range is reserved for iEngine events */
#define EV_VOD_BASE                 0x000E0000UL
            /*!<     Event for Video-On-Demand(VOD) base  */
#define EV_VOD_MASK                 0xFFFF0000UL
            /*!<     Event for Video-On-Demand(VOD) mask  */
/* !\brief  for PUSH support*/
#define EV_NEW_PUSH_CRID             0x00040101UL
            /*!<    Event for new Push Crid   */

/*! \brief    IP Player events */
#define EV_PLAYER_BASE                      0x000F0000UL
            /*!<    Event for IP player base  */
#define EV_PLAYER_MASK                      0xFFFF0000UL
            /*!<    Event for IP player mask  */

#define EV_PLAYER_SESSION_CREATE_SUCCESS    (EV_PLAYER_BASE + 0x01)
            /*!<   Success of IP Player session  */
#define EV_PLAYER_SESSION_CREATE_FAILURE    (EV_PLAYER_BASE + 0x02)
            /*!<   Failure of IP Player session  */
#define EV_PLAYER_SESSION_DESTROY_SUCCESS   (EV_PLAYER_BASE + 0x03)
            /*!<   Success of destroying of IP Player session     */
#define EV_PLAYER_SESSION_DESTROY_FAILURE   (EV_PLAYER_BASE + 0x04)
            /*!<   Failure of destroying of IP Player session  */
#define EV_PLAYER_PLAY_SUCCESS              (EV_PLAYER_BASE + 0x05)
            /*!<   Success of IP Player play */
#define EV_PLAYER_PLAY_FAILURE              (EV_PLAYER_BASE + 0x06)
            /*!<   Failure of IP Player play  */
#define EV_PLAYER_STOP_SUCCESS              (EV_PLAYER_BASE + 0x07)
            /*!<   Stop of IP Player success  */
#define EV_PLAYER_STOP_FAILURE              (EV_PLAYER_BASE + 0x08)
            /*!<   Stop of IP Player failure  */
#define EV_PLAYER_SET_POSITION_SUCCESS      (EV_PLAYER_BASE + 0x09)
            /*!<   Set position of IP Player success  */
#define EV_PLAYER_SET_POSITION_FAILURE      (EV_PLAYER_BASE + 0x0A)
            /*!<    Set position on IP Player Failure  */
#define EV_PLAYER_SET_SPEED_SUCCESS         (EV_PLAYER_BASE + 0x0B)
            /*!<    Set speed of IP Player success  */
#define EV_PLAYER_SET_SPEED_FAILURE         (EV_PLAYER_BASE + 0x0C)
            /*!<    Set speed for IP Player Failure  */
#define EV_PLAYER_STREAM_STATUS_CHANGE      (EV_PLAYER_BASE + 0x0D)
            /*!<    Status change of IP Player stream  */
#define EV_PLAYER_HEARTBEAT_STATUS          (EV_PLAYER_BASE + 0x0E)
           /*!<    Status change of HeartBeat Request  */
#define EV_PLAYER_BUFFER_STATUS             (EV_PLAYER_BASE + 0x0F)
           /*!< Status of demux/decoder buffer on Network player i.e. UNDERFLOW or UNDERFLOW_RECOVERED */

#define EV_PLAYER_GET_POSITION_SUCCESS      (EV_PLAYER_BASE + 0x10)
            /*!<   Set position of IP Player success  */
#define EV_PLAYER_GET_POSITION_FAILURE      (EV_PLAYER_BASE + 0x11)
            /*!<    Set position on IP Player Failure  */

#define EV_PLAYER_PLAY_INITIATED            (EV_PLAYER_BASE + 0x12)
            /*!<    Event to notify Play Initiation  */

#define EV_PLAYER_LICENSE_REQUESTED            (EV_PLAYER_BASE + 0x13)

#define EV_PLAYER_PROVISIONING_REQUESTED       (EV_PLAYER_BASE + 0x14)
#define EV_PLAYER_COMPONENT_STATUS_CHANGED             (EV_PLAYER_BASE + 0x15)
            /*!<    Event to notify Video frame present status  */
#define EV_PLAYER_NETWORK_ERROR_STATUS         (EV_PLAYER_BASE + 0x16)
            /*!<    Event to notify ABR network error status  */
#define EV_PLAYER_DISK_ERROR_STATUS         (EV_PLAYER_BASE + 0x17)
            /*!<    Event to notify ABR disk error status  */
#define EV_PLAYER_SERVICE_CERTIFICATE_REQUEST (EV_PLAYER_BASE + 0x18)
#define EV_PLAYER_EVENTSTREAM_INFO   (EV_PLAYER_BASE + 0x19)
            /*!<    Event to notify ABR eventstream status  */
#define EV_PLAYER_ABR_ASSET_INFO   (EV_PLAYER_BASE + 0x1A)
            /*!<    Event to notify ABR asset info */
#define EV_PLAYER_ALLOC_MEM   (EV_PLAYER_BASE + 0x1B)
            /*!<    Event to allocate memory */
#define EV_PLAYER_FREE_MEM   (EV_PLAYER_BASE + 0x1C)
            /*!<    Event to free memory */
#define EV_PLAYER_VIDEO_PROFILE_CHANGED   (EV_PLAYER_BASE + 0x1D)
            /*!<    Event to notify the dash video profile change to app */
#define EV_PLAYER_INDEX_RETRIEVAL_ERROR_STATUS  (EV_PLAYER_BASE + 0x1E)
            /*!<    Event to notify ABR index reterival error status  */
#define EV_PLAYER_DOWNLOAD_KEY   (EV_PLAYER_BASE + 0x1F)
            /*!<    Event to Download Clearkey Key*/
#define EV_PLAYER_PLAYBACK_OBSERVED_BANDWIDTH_CHANGED   (EV_PLAYER_BASE + 0x20)
            /*!<    Event to notify the current playback bandwidth change to app */
#define EV_PLAYER_BUFFER_PROGRESS_METADATA   (EV_PLAYER_BASE + 0x21)
            /*!<    Event to notify the buffer progress metadata to app */

#define EV_OIGC_BASE                        (0x00EF0000UL)
            /*!<   On Demand Information Generator Client (OIGC) Base     */
#define EV_OIGC_MASK                        (0xFFFF0000UL)
            /*!<   On Demand Information Generator Client (OIGC) Events Mask */
#define EV_OIG_SERVER_REQUEST_STATUS        (EV_OIGC_BASE + 1)
            /*!<   Status of On Demand Information Generator(OIG) Server request   */

#define EV_PROV_BASE                        (0x00AF0000UL)
            /*!<   Provision Manager Events base */
#define EV_PROV_MASK                        (0xFFFF0000UL)
            /*!<   Provision Manager Events Mask */
#define EV_PROV_SERVER_STATUS               (EV_PROV_BASE + 1)
            /*!<   Server status */


/*! @}  */

/*! \ingroup apievents_closedcaptions
 * @{
 */
#define EV_CC_MASK                              0xFFFF0000UL
#define EV_CC                                         0x00400000UL
#define EV_CC_LANGUAGE_CHANGE       (EV_CC + 0x0001UL)  /*!<  */
/*! @} */

/*! \ingroup apievents_UPNP
 * @{
 */
/*!< UPNP action base */
#define EV_UPNP_BASE                        (0x00C00000UL)
#define EV_UMS_CDS_ACTION_REQUEST           (EV_UPNP_BASE + 1)
         /*!< UMS CDS action request */
#define EV_UMR_AVT_COMMAND                  (EV_UPNP_BASE + 2)
        /*!< AVT command event  */
#define EV_UMR_RCS_COMMAND                  (EV_UPNP_BASE + 3)
        /*!< RCS command event */
#define EV_UPNP_SERVICES_INITIALIZED        (EV_UPNP_BASE + 4)
        /*!< Event to notify that UPNP services were initialised  */
#define EV_UMS_SRS_ACTION_REQUEST           (EV_UPNP_BASE + 5)
        /*!< UMS SRS action request */
#define EV_UPNP_MASK                        (0xFFFF0000UL)
        /*!< UPNP action mask */
#define EV_UMS_ACTION_MASK                  (0xFFFF0000UL)
        /*!< UMS action mask */
#define EV_RCS_MASK                          EV_UPNP_MASK
        /*!< UPNP action mask */
#define EV_AVT_MASK                          EV_UPNP_MASK
/*! @} */

/*! \ingroup apievents_CONTENT_STREAMING
 * @{
 */
/*!< CONTENT STREAMING Events base */

#define EV_CONTENT_STREAMING_BASE            (0x00D00000UL)
         /*!< CONTENT STREAMING Events MASK */
#define EV_CONTENT_STREAMING_MASK            (0xFFFF0000UL)
         /*!< CONTENT STREAMING Start Streaming Request */
#define EV_REQUEST_START_CONTENT_STREAMING	((EV_CONTENT_STREAMING_BASE) + 1)
        /*!< CONTENT Transfer Start Transfer Request */
#define EV_REQUEST_START_CONTENT_TRANSFER    ((EV_CONTENT_STREAMING_BASE) + 2)

#define EV_SYSTEM_UPDATE_BASE					(0x00070000UL)

#define EV_SIDELOADING_FEATURE_STATUS_UPDATE    ((EV_SYSTEM_UPDATE_BASE)+0x206UL)
		/*!< Sideloading feature status updated */

typedef struct pl_sideloading_feature_status_
{
	UBYTE status;

}PL_SIDELOADING_FEATURE_STATUS;

#define EV_WAKE_UP_FROM_SUSPEND              (0x00E00000UL)

#define EV_VWSS_BASE                                      (0x00E10000UL)
#define EV_VWSS_CCS_PLAYOUT_MAIN                          (EV_VWSS_BASE + 1)
#define EV_VWSS_CCS_PLAYOUT_MAIN_SPEED                    (EV_VWSS_BASE + 2)
#define EV_VWSS_CCS_PLAYOUT_MAIN_POSITION                 (EV_VWSS_BASE + 3)
#define EV_VWSS_CCS_PLAYOUT_MAIN_VOLUME                   (EV_VWSS_BASE + 4)
#define EV_VWSS_CCS_UI_DIALOG                             (EV_VWSS_BASE + 5)
#define EV_VWSS_PDL_BOOKING                               (EV_VWSS_BASE + 6)
#define EV_VWSS_DEVICE_ACTIVATION_HTTP_REQUEST            (EV_VWSS_BASE + 7)
#define EV_VWS_CSDS_MVS_REQUEST                           (EV_VWSS_BASE + 8)

#define EV_VWSS_MASK                            (0xFFFF0000UL)
#define EV_VWSS_CCS_MASK                        EV_VWSS_MASK

/*! \ingroup apievents_SRSBookingServer
 * @{
 */

/*!< UPNP action base */
#define EV_SRS_BOOKING_SERVER_BASE          (0x00E20000UL)

#define EV_SRS_BOOKING_SERVER_MASK          (0xFFFF0000UL)

#define EV_SRS_BOOKING_SERVER_ADDED         (EV_SRS_BOOKING_SERVER_BASE + 1)
         /*!< UMS CDS action request */
#define EV_SRS_BOOKING_SERVER_REMOVED       (EV_SRS_BOOKING_SERVER_BASE + 2)
        /*!< AVT command event  */
#define EV_SRS_BOOKING_SERVER_UPDATED       (EV_SRS_BOOKING_SERVER_BASE + 3)
        /*!< RCS command event */

#define EV_BT_BASE                          (0x00E30000UL)
#define EV_BT_MASK                          (0xFFFF0000UL)
#define EV_BT_ADAPTER_PROPERTY_CHANGED              (EV_BT_BASE + 1)
#define EV_BT_REMOTE_DEVICE_DISCOVERY_STATUS        (EV_BT_BASE + 2)
#define EV_BT_REMOTE_DEVICE_FOUND                   (EV_BT_BASE + 3)
#define EV_BT_REMOTE_DEVICE_DISAPPEARED             (EV_BT_BASE + 4)

#define EV_BT_PAIRING_STATUS                        (EV_BT_BASE + 5)
#define EV_BT_PAIRING_CONFIRMATION_REQUEST          (EV_BT_BASE + 6)
#define EV_BT_SCANNING_STATUS                       (EV_BT_BASE + 7)
#define EV_BT_PAIR_REQUEST                          (EV_BT_BASE + 8)
#define EV_BT_CONNECT_STATUS                        (EV_BT_BASE + 9)
#define EV_BT_REMOVED_ALL                           (EV_BT_BASE + 10)
#define EV_BT_MEDIA_TRANSPORT_STATUS                (EV_BT_BASE + 11)
#define EV_BT_BATTERY_STATUS                        (EV_BT_BASE + 12)
#define EV_BT_SERVICE_RESOLVE_STATUS                (EV_BT_BASE + 13)
#define EV_BT_GATT_STATUS                           (EV_BT_BASE + 14)
#define EV_BT_RCU_OTA_DOWNLOAD_STATUS               (EV_BT_BASE + 15)
/*!< client will ensure allocation and deallocation of memory */
typedef struct _pl_srs_booking_server_status_
{
    UBYTE *udn;
    UBYTE *friendly_name;
}PL_SRS_BOOKING_SERVER_DETAILS;

/*! \ingroup apievents_DIALEvents
 * @{
 */

/*!< DIAL event base */
#define EV_DIAL_SERVER_MASK                 (0xFFFF0000UL)
#define EV_DIAL_SERVER_BASE                 (0x00E40000UL)
#define EV_DIAL_SERVER_LAUNCH_APP           (EV_DIAL_SERVER_BASE + 1)
#define EV_DIAL_SERVER_EXIT_APP             (EV_DIAL_SERVER_BASE + 2)

#define EV_WM_EVENT_BASE                    (0x00E50000UL)
#define EV_WM_EVENT_ERROR_STATUS            (EV_WM_EVENT_BASE + 0x01 )
#define EV_WM_EVENT_MASK                    (0xFFFF0000UL)


/* BEGIN_IRIS_LIVE */
/* PURPOSE: To notify AD substitution transitions to AppEngine */
/* NOTE: DAI related defines, enums, structs are grouped together for easier
 *       portability to old project/platform branches */
#define EV_DAI_ADS_EVENT_BASE               (0x00E60000UL)
#define EV_DAI_ADS_EVENT_MASK               (0xFFFF0000UL)

#define EV_DAI_ADS_SUBST_TRANSITION_STATUS  (EV_DAI_ADS_EVENT_BASE + 1)

/*
 * \brief This enum defines ad substitution transition status from dai-sdk
 */
typedef enum _DAI_ADS_SUBST_STATUS
{
    DAI_ADS_SUBST_STATUS_NONE                  = 0,         /*!< @brief Dummy illegal value */
    DAI_ADS_LIVE_TO_SUBST_TRANSITION           = 1,         /*!< @brief Live to substitution transition */
    DAI_ADS_SUBST_TO_LIVE_TRANSITION           = 2,         /*!< @brief substitution to Live transition */
} DAI_ADS_SUBST_STATUS;

/*!< client will ensure allocation and deallocation of memory */
typedef struct _pl_dai_ads_subst_status_
{
    DAI_ADS_SUBST_STATUS subst_status;
    ULONG                xconn;
} PL_DAI_ADS_SUBST_STATUS;

/* END_IRIS_LIVE */


#define EV_QR_CODE_BASE                     (0x00E70000UL)
#define EV_QR_CODE_BITMAP_STATUS            (EV_QR_CODE_BASE + 1)
#define EV_QR_CODE_MASK                     (0xFFFF0000UL)


/*! @} */
#endif

