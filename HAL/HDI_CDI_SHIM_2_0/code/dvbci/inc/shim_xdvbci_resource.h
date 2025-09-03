/*****************************************************************************
*  Copyright (c) 2007  : NDS Ltd
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  MOR
*  Task/Module Name    :  DVB-CI implementation
*  File Name           :  xdvbci_resource.h
*  Author              :  Babu Shanmugam
*  Originated          :  26, Nov, 2007
*
*  Description         :  Definitions macros used in the resource layer
*
******************************************************************************
*
*  Modification History  (Ref. CVS for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/

/* Tag name        value     resource_type    host <-> app */

#define Tprofile_enq             0x9F8010  /* resource mgr.      <--> */

#define Tprofile                 0x9F8011  /* resource mgr.      <--> */

#define Tprofile_change          0x9F8012  /* resource mgr.      <-->  */

#define Tapplication_info_enq    0x9F8020  /* application info.  ---> */

#define Tapplication_info        0x9F8021  /* application info.  <--- */

#define Tenter_menu              0x9F8022  /* application info.  ---> */

#define Tca_info_enq             0x9F8030  /* CA Support    ---> */

#define Tca_info                 0x9F8031  /* CA Support    <--- */

#define Tca_pmt                  0x9F8032  /* CA Support    ---> */

#define Tca_pmt_reply            0x9F8033  /* CA Support    <--- */

#define Ttune                    0x9F8400  /* Host Control   <--- */

#define Treplace                 0x9F8401  /* Host Control   <--- */

#define Tclear_replace           0x9F8402  /* Host Control   <--- */

#define Task_release             0x9F8403  /* Host Control   ---> */

#define Tdate_time_enq           0x9F8440  /* Date-time      <--- */

#define Tdate_time               0x9F8441  /* Date-time      ---> */

#define Tclose_mmi               0x9F8800  /* MMI     ---> */

#define Tdisplay_control         0x9F8801  /* MMI     <--- */

#define Tdisplay_reply           0x9F8802  /* MMI     ---> */

#define Ttext_last               0x9F8803  /* MMI     <--- */

#define Ttext_more               0x9F8804  /* MMI     <--- */

#define Tkeypad_control          0x9F8805  /* MMI     <--- */

#define Tkeypress                0x9F8806  /* MMI     ---> */

#define Tenq                     0x9F8807  /* MMI     <--- */

#define Tansw                    0x9F8808  /* MMI     ---> */

#define Tmenu_last               0x9F8809  /* MMI     <--- */

#define Tmenu_more               0x9F880A  /* MMI     <--- */

#define Tmenu_answ               0x9F880B  /* MMI     ---> */

#define Tlist_last               0x9F880C  /* MMI     <--- */

#define Tlist_more               0x9F880D  /* MMI     <--- */

#define Tsubtitle_segment_last   0x9F880E  /* MMI     <--- */

#define Tsubtitle_segment_more   0x9F880F  /* MMI     ---> */

#define Tdisplay_message         0x9F8810  /* MMI     <--- */

#define Tscene_end_mark          0x9F8811  /* MMI     <--- */

#define Tscene_done              0x9F8812  /* MMI     <--- */

#define Tscene_control           0x9F8813  /* MMI     ---> */

#define Tsubtitle_download_last  0x9F8814  /* MMI     <--- */

#define Tsubtitle_download_more  0x9F8815  /* MMI     ---> */

#define Tflush_download          0x9F8816  /* MMI     <--- */

#define Tdownload_reply          0x9F8817  /* MMI     <--- */

#define Tcomms_cmd               0x9F8C00  /* low-speed comms.  <--- */

#define Tconnection_descriptor   0x9F8C01  /* low-speed comms.  <--- */

#define Tcomms_reply             0x9F8C02  /* low-speed comms.  ---> */

#define Tcomms_send_last         0x9F8C03  /* low-speed comms.  <--- */

#define Tcomms_send_more         0x9F8C04  /* low-speed comms.  <--- */

#define Tcomms_rcv_last          0x9F8C05  /* low-speed comms.  ---> */

#define Tcomms_rcv_more          0x9F8C06  /* low-speed comms.  ---> */


#define NUMBER_RESOURCES_SUPPORTED 6 /* low speed communication
* will be supported in future
*/

/* application type coming with the application info tag*/
#define APP_TYPE_CA   0x01
#define APP_TYPE_EPG  0x02


/* CA PMT list management, part of the ca_pmt tag*/
#define CA_PMT_MORE   0x00
#define CA_PMT_FIRST  0x01
#define CA_PMT_LAST   0x02
#define CA_PMT_ONLY   0x03
#define CA_PMT_ADD    0x04
#define CA_PMT_UPDATE 0x05


/* ca_pmt_cmd_id. ca_pmt tag
 *  This parameter indicates what response is required
 *  from the application to a CA PMT object
 */
#define CA_CMD_ID_OK_DESCRAMBLE 0x01
#define CA_CMD_ID_OK_MMI        0x02
#define CA_CMD_ID_QUERY         0x03
#define CA_CMD_ID_NOT_SELECTED  0x04


/* CA_enable, ca_pmt_reply tag
 * The CA_enable field indicates whether the application
 * is able to perform the descrambling operation
 */
#define CA_DESCRAMBLE_POSSIBLE                  0x01
#define CA_DESCRAMBLE_POSSIBLE_IF_PURCHASE      0x02
#define CA_DESCRAMBLE_POSSIBLE_IF_TECHNICAL     0x03
#define CA_DESCRAMBLE_NOT_POSSIBLE_NO_ENTITLEMENT  0x71
#define CA_DESCRAMBLE_NOT_POSSIBLE_TECHNICAL    0x73


/* close_mmi_cmd_id, close_mmi tag*/
#define CLOSE_MMI_CMD_ID_IMMEDIATE  0x00
#define CLOSE_MMI_CMD_ID_DELAY      0x01


/* display_control_cmd, display_control object */
#define DISP_CTRL_CMD_SET_MMI_MODE          0x01
#define DISP_CTRL_CMD_GET_DISP_CHAR_LIST    0x02
#define DISP_CTRL_CMD_GET_INPUT_CHAR_LIST   0x03
#define DISP_CTRL_CMD_GET_OVERLAY_GFX       0x04
#define DISP_CTRL_CMD_GET_FULL_SCREEN_GFX   0x05


/* MMI_mode, display_control object */
#define MMI_MODE_HIGH_LEVEL                 0x01
#define MMI_MODE_LOW_LEVEL_OVERLAY_GFX      0x02
#define MMI_MODE_LOW_LEVEL_FULL_SCREEN_GFX  0x03


/* display_reply_id, display_reply object */
#define DISP_REPLY_ID_MMI_MODE_ACK              0x01
#define DISP_REPLY_ID_LIST_DISP_CHAR            0x02
#define DISP_REPLY_ID_LIST_INPUT_CHAR           0x03
#define DISP_REPLY_ID_LIST_OVERLAY_GFX          0x04
#define DISP_REPLY_ID_LIST_FULL_SCREEN_GFX      0x05
#define DISP_REPLY_ID_UNKNOWN_DISPLAY_CTRL_CMD  0xF0
#define DISP_REPLY_ID_UNKNOWN_MMI_MODE          0xF1
#define DISP_REPLY_ID_UNKNOWN_CHAR_TABLE        0xF2


/* graphics_relation_to_video, display_reply object
 *  3 bit data
 */
#define GFX_RELATION_VIDEO_NO_RELATION      0x0
#define GFX_RELATION_VIDEO_SAME_COORD_SPACE 0x7


/* keypad_control_cmd, keypad_control object */
#define KEYPAD_CTRL_CMD_INTERCEPT_ALL   0x01
#define KEYPAD_CTRL_CMD_IGNORE_ALL      0x02
#define KEYPAD_CTRL_CMD_INTERCEPT_SELECTED  0x03
#define KEYPAD_CTRL_CMD_IGNORE_SELECTED  0x04
#define KEYPAD_CTRL_CMD_REJECT_KEYPRESS  0x05


/* Keycode definition */
#define MMI_KEY_CODE_ZERO   0x0
#define MMI_KEY_CODE_ONE    0x1
#define MMI_KEY_CODE_TWO    0x2
#define MMI_KEY_CODE_THREE  0x3
#define MMI_KEY_CODE_FOUR   0x4
#define MMI_KEY_CODE_FIVE   0x5
#define MMI_KEY_CODE_SIX    0x6
#define MMI_KEY_CODE_SEVEN  0x7
#define MMI_KEY_CODE_EIGHT  0x8
#define MMI_KEY_CODE_NINE   0x9
#define MMI_KEY_CODE_MENU   0xA
#define MMI_KEY_CODE_CANCEL 0xB
#define MMI_KEY_CODE_RIGHT  0xC
#define MMI_KEY_CODE_LEFT   0xD
#define MMI_KEY_CODE_UP     0xE
#define MMI_KEY_CODE_DOWN   0xF
#define MMI_KEY_CODE_BS     0x10 /* Not known */
#define MMI_KEY_CODE_RC     0x11 /* Not known */


/* answ_id, answ onject */
#define ANSW_ID_CANCEL  0x00
#define ANSW_ID_ANSWER  0x01


/* Resource identifier values  */
#define RESOURCE_IDENTIFIER_RESOURCE_MANAGER    0x00010041
#define RESOURCE_IDENTIFIER_APP_INFO            0x00020041
#define RESOURCE_IDENTIFIER_CA_SUPPORT          0x00030041
#define RESOURCE_IDENTIFIER_HOST_CTRL           0x00200041
#define RESOURCE_IDENTIFIER_DATE_TIME           0x00240041
#define RESOURCE_IDENTIFIER_MMI                 0x00400041

typedef struct __xdvbci_session_data {
    struct __xdvbci_session_data  *prev;   /*Prev member in this list*/
    int32_t     session_handle; /*session_handle returned by drivers*/
    int32_t     slot_handle; /*slot handle returned by the drivers*/
    struct __xdvbci_session_data  *next;   /*next member in this list*/
} XDVBCI_SESSION_DATA;


typedef XDVBCI_SESSION_DATA * XDVBCI_SESSION_LIST;

typedef struct __xdvbci_mmi_session_data {
    struct __xdvbci_mmi_session_data  *prev;   /*Prev member in this list*/
    int32_t      session_handle; /*session_handle returned by drivers*/
    int32_t      slot_handle; /*slot handle returned by the drivers*/
    struct __xdvbci_mmi_session_data  *next;   /*next member in this list*/
    uint8_t      mmiId_handle;   /*The mmi session ID*/
} XDVBCI_MMI_SESSION_DATA;


/*Data structure for the host control resource*/
typedef struct __xdvbci_hostCtrl_data {
    /*This resource can support
     *only one session
     */
    int32_t  session_handle; /*The session handle returned by the drivers*/
    int32_t  slot_handle; /*The slot handle returned by the drivers*/
    uint8_t  slot_number; /*The slot number*/
    uint16_t tuneReference;  /*A non zero reference to the tuneRequest*/
    uint8_t  replaceRef;  /*A non zero reference given by the application*/
} XDVBCI_HOST_CTRL_DATA;


typedef struct __xdvbci_slot_data {
    int32_t  slot_handle; /*The slot handle returned by the drivers*/
    uint8_t  slot_number; /*The slot number*/
    uint8_t  *pmtData;  /*The pmt data sent by CORE*/
    uint16_t  pmt_length;  /*Length of the pmt data sent by CORE*/
    uint16_t *PIDS;   /*PIDs sent thru start descramble*/
    uint8_t  number_of_pids; /*number of pid in the array PID*/
    uint8_t  mmiIDCounter;   /*Counter for the MMI id*/
    uint8_t  responseInterval;/*Date and time interval*/
    uint16_t listCaSystemID[50]; /*This 4 is numbered randomly*/
    uint8_t  numCaSystemIDs;
    CI_MSG_INFO_APPLI_CHANGE  list_appli; /*MMI list given by the drivers*/
    XDVBCI_SESSION_LIST caSessionListHead;  /*CA resource list's session head*/
    XDVBCI_SESSION_LIST dtSessionListHead;  /*Date and Time resource list's session head*/
    XDVBCI_SESSION_LIST AppInfoSessionListHead; /*Application Info resource list's session head*/
    XDVBCI_SESSION_LIST RsrceManSessionListHead;/*Resource Manager resource list's session head*/
    XDVBCI_MMI_SESSION_DATA *mmiSessionListHead;/*MMI resource list's session head*/
} XDVBCI_SLOT_DATA;


/*This is a linked list containing the list of the slots*/
typedef struct __xdvbci_slot_data_list {
    struct __xdvbci_slot_data_list *prev;   /*prev member in this list*/
    XDVBCI_SLOT_DATA   slotData;  /*the slot DataHandle whih is formed
            *whenever a slot is opened
            */
    struct __xdvbci_slot_data_list *next;   /*next member in this list*/
} XDVBCI_SLOT_DATA_LIST;


typedef XDVBCI_SLOT_DATA_LIST * XDVBCI_SLOT_DATA_LIST_HANDLE;


/*This is the final resource list*/
typedef struct __xdvbci_resource_inst {
    OS_EVENT    *rsrceSem;  /*global semaphore to protect multiple access*/
    CI_OPERATING_MODE  opMode;   /*CI operating mode set by the drivers*/
    uint32_t     dvbciFeatures; /*The DVBCI features given by the controller device*/
    uint32_t     numberSlots; /*Number of slots returned by the controller device*/
    uint32_t     numSourceConnections; /*Number of src connections to the controller*/
    XDVBCI_SLOT_DATA_LIST  *slotListHead; /*Pointer to the slot data list head*/
    uint8_t     CASupported; /*This is a FLAG, 1 - if CA supported, else 0*/
    uint8_t     MMISupported; /*This is a FLAG, 1 - if MMI supported, else 0*/
    int         dvbciControllerFD; /*FD of the dvbcicontroller device*/
} XDVBCI_RESOURCE_INST;


