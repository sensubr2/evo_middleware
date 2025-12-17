/*****************************************************************************
*  Copyright (c) 1996  : DMV - DigiMedia Vision
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :
*  Task/Module Name    : System
*  File Name           : corehdi.c
*  Author              : Megha Gupta
*  Originated          :
*
*  Description         : Provides all fucntionality releate to IR or front panel
*                        key input
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.38  $$Author:   dharmendrap  $$Date:   Jul 04 2007 14:57:26  $
*
******************************************************************************/
#include <string.h> /* for memset() */
#include <stdio.h>
#include <stdlib.h>

/* General includes */
#include "type.h"
#include "ucos.h"

/*HDI includes*/
#include "hditype.h"
#include "hdievent.h"
#include "hdicore.h"
#include "hdishim_common.h"

/*API includes*/
#include "apitype.h"
#include "apievent.h"
#include "apisvm.h"
#include "apixdbg.h"
#include "apiusrio.h"

#ifdef ENABLE_LONG_KEY_PRESS_BEHAVIOR
#include "apirtc.h"
#endif

#ifdef ENABLE_FAST_DEBUG_TRACES
#include "fdtlog.h"
#endif


#ifdef EITSC_FAST_LOAD
#include "dbconfig.h"
#include "eitscfl.h"
#endif
#include "coredbg.h"

/*Module includes*/
#ifdef ENABLE_LONG_KEY_PRESS_BEHAVIOR
#include "rtc.h"
#endif

#include "keyhandling.h"

#ifdef DEBUG_OVER_IP_USED
#include "keylog.h"
#endif /* DEBUG_OVER_IP_USED */


#include "coretask.h"
#include "corehdi.h"

#ifdef TEMPERATURE_CONTROL
#include "svmdiags.h"
#endif

#ifdef FEATURE_CMAF_2_0
#include "apigui.h"
#include "apigfx.h"

/*send the key event to graphics*/
#include "apigfxkeyevent.h"
#include <syslog.h>
#endif /* FEATURE_CMAF_2_0 */

#ifdef ENABLE_SAFEC_LIB_SUPPORT
/* safec library */
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"
#endif /* ENABLE_SAFEC_LIB_SUPPORT */

#ifdef GRAPHICS_CANVAS_DUMP
#include "canvasdump.h"
#endif

/* ULive01952830: Support For Swipe Key Functionality */
static STATUS HandleSwipeKeyEvent(HDI_SWIPE_KEY_HCI *payload);
static STATUS HdiSwipeKeySpeedToApiKeySpeed(SPEED_LEVEL hdi_speed, API_GESTURE_SPEED *api_speed);
static STATUS HdiSwipeKeyDirectionToApiKeyDirection(GESTURE_DIRECTION hdi_dir, API_GESTURE_DIRECTION *api_dir);
BOOLEAN IsIRKeyDisabled(ULONG event);

static BOOLEAN f_ir_key_status = FALSE;
static ExternalKeyPressHandler NotifyExternalKeyPressHandler = NULL;
#ifdef FEATURE_CMAF_2_0
static ULONG f_GFXClientHandle = 0;
#endif
#ifdef ENABLE_AUTOMATIC_KEY_POSTING
#define NUM_OF_MILLI_SECONDS_PER_TICK (10)

static BOOLEAN enable_auto_key_capture = FALSE;
static ULONG prev_time = 0;
static ULONG auto_key_post_count = 0;
ULONG num_of_test_iterations = -1;
extern BOOLEAN enable_auto_key_posting ;
#ifdef LONG_REPEAT_KEY_SUPPORT
extern int keyDown;
#endif /* LONG_REPEAT_KEY_SUPPORT */

#ifdef FEATURE_CMAF_2_0
static STATUS CMAF_JVM_HandleKey(ULONG event, void *payload, USHORT payload_size, KEY_ORIGIN key_origin);
#endif

static BOOLEAN GetAutoKeyCaptureState(void);
static void EnableAutoKeyCapture(BOOLEAN enable_key_capture);
static STATUS UpdateAutoKeyPostConfigNode(ULONG key,ULONG delay);
static ULONG GetDebugKeyID(char * keyName);
static void ClearAutoKeyPostConfig(void);
extern void EnableAutoKeyPosting (BOOLEAN enable_key_posting);
extern BOOLEAN GetAutoKeyPostingState(void);
#ifdef ENABLE_PCAP
extern ULONG PCAP_GetStartCaptureKey(void);
extern ULONG PCAP_GetStopCaptureKey(void);
extern void  PCAP_StartCapture(void);
extern void PCAP_StopCapture(void);
#endif /* ENABLE_PCAP */
#if defined(CDI) && defined (ENABLE_AUTOMATIC_KEY_POSTING_FILE_IMPLEMENTATION)
static void SaveAutoKeyPostConfig(void);
static void LoadAutoKeyPostConfig(void);
#endif
#endif /* ENABLE_AUTOMATIC_KEY_POSTING */

#ifdef ENABLE_RAM_ANALYSIS
extern void coreUtilCalculateFreeRAMMemory(void);
extern void coreUtilprintMemoryData(void);
#endif

#ifdef DEBUG_OVER_IP_USED
extern BOOLEAN blockIrKey;
extern BOOLEAN isIpKey;
#endif /* DEBUG_OVER_IP_USED */
#ifdef FEATURE_MTBF_SUPPORT
extern BOOLEAN g_command_led_indicator_status;
#endif
extern void printSectionAcquisitionDebug(void);


/* Maximum number of Front Panel Group Keys that can be handled at a time */
#define MAX_NUM_FP_GROUP_KEYS  (10)

ULONG corehdi_key_delay = 25;  /* measured in ticks (1 tick = 10mSecs) */
ULONG corehdi_last_key_time = 0; /* measured in ticks (1 tick = 10mSecs) */
ULONG corehdi_current_key_time = 0; /* measured in ticks (1 tick = 10mSecs) */

/* upnp_last_event_time variable is introduced to store the time in ticks
    of last upnp event. measured in ticks (1 tick = 10mSecs) */
ULONG upnp_last_event_time = 0;

#ifdef ADVANCE_KEY_EVENT

#define IS_HCI_EVENT(key_event) ((key_event == HDI_EV_KEY_HCI)? TRUE: FALSE)
#define IS_FP_GROUP_KEY_EVENT(key_event) ((key_event == HDI_EV_FP_KEY_GROUP)? TRUE: FALSE)

#define IS_DB_INDEX_IN_LIMIT(dbindx)  (dbindx <= MAX_KQ_ENTRIES)
#define IS_DB_INDEX_BELONGS_UNCOLLAPSED(dbindx)  (dbindx == MAX_KQ_ENTRIES)
#define IS_DB_INDEX_BELONGS_COLLAPSED(dbindx)  (dbindx < MAX_KQ_ENTRIES)

#define VALID_KEY_HANDLING_INTERNAL_STATE(state) ((state > KEY_HANDLING_INTERNAL_STATE_NONE)\
                                                && (state < KEY_HANDLING_INTERNAL_STATE_MAX))


#define IS_HANDLE_MATCHED(handle_x, handle_y) (handle_x == handle_y)


#define IS_KEY_IR_PRIVATE(key)  ((key >= HDI_EV_IR_KEY_PRIVATE_000) && (key <= HDI_EV_IR_KEY_PRIVATE_255))
#define IS_KEY_FP_PRIVATE(key)  ((key >= HDI_EV_FP_KEY_PRIVATE_000) && (key <= HDI_EV_FP_KEY_PRIVATE_255))


#define KH_INVALID_HANDLE               ((ULONG)(~0))
#define KH_INVALID_DBINDX               ((ULONG)(~0))
#define UNCOLLAPSED_MODE_DB_INDX            MAX_KQ_ENTRIES

#define KH_KEYMAPPER1_START_KEY  HDI_EV_FP_KEY_STANDBY
#define KH_KEYMAPPER1_LIMIT      32



/*HDI_EV_FP_KEY_BOX_OFFICE, HDI_EV_FP_KEY_CUST_SERV, HDI_EV_FP_KEY_INTERACTIVE, HDI_EV_FP_KEY_PARENTAL*/
static ULONG KH_KeyMappers_1[KH_KEYMAPPER1_LIMIT] =
{
    EV_FP_KEY_STANDBY,      /*HDI_EV_FP_KEY_STANDBY*/
    EV_FP_KEY_TV,            /*HDI_EV_FP_KEY_TV*/
    EV_FP_KEY_MENU,         /*HDI_EV_FP_KEY_MENU*/
    EV_FP_KEY_INFO,         /*HDI_EV_FP_KEY_INFO*/
    EV_FP_KEY_CANCEL,       /*HDI_EV_FP_KEY_CANCEL*/
    EV_FP_KEY_SELECT,       /*HDI_EV_FP_KEY_SELECT*/
    EV_FP_KEY_MOSAIC,       /*HDI_EV_FP_KEY_MOSAIC*/
    EV_FP_KEY_GUIDE,        /*HDI_EV_FP_KEY_GUIDE,*/
    EV_FP_KEY_HELP,         /*HDI_EV_FP_KEY_HELP,*/
    EV_FP_KEY_MUTE,         /*HDI_EV_FP_KEY_MUTE*/
    EV_FP_KEY_VOLUME_UP,    /*HDI_EV_FP_KEY_VOLUME_UP*/
    EV_FP_KEY_VOLUME_DN,    /*HDI_EV_FP_KEY_VOLUME_DN*/
    EV_FP_KEY_ZERO,         /*HDI_EV_FP_KEY_ZERO*/
    EV_FP_KEY_ONE,          /*HDI_EV_FP_KEY_ONE*/
    EV_FP_KEY_TWO,          /*HDI_EV_FP_KEY_TWO*/
    EV_FP_KEY_THREE,        /*HDI_EV_FP_KEY_THREE*/
    EV_FP_KEY_FOUR,         /*HDI_EV_FP_KEY_FOUR*/
    EV_FP_KEY_FIVE,         /*HDI_EV_FP_KEY_FIVE*/
    EV_FP_KEY_SIX,          /*HDI_EV_FP_KEY_SIX*/
    EV_FP_KEY_SEVEN,        /*HDI_EV_FP_KEY_SEVEN*/
    EV_FP_KEY_EIGHT,        /*HDI_EV_FP_KEY_EIGHT*/
    EV_FP_KEY_NINE,         /*HDI_EV_FP_KEY_NINE*/
    EV_FP_KEY_UP,           /*HDI_EV_FP_KEY_UP*/
    EV_FP_KEY_DOWN,         /*HDI_EV_FP_KEY_DOWN*/
    EV_FP_KEY_LEFT,         /*HDI_EV_FP_KEY_LEFT*/
    EV_FP_KEY_RIGHT,        /*HDI_EV_FP_KEY_RIGHT*/
    EV_FP_KEY_RED,          /*HDI_EV_FP_KEY_RED*/
    EV_FP_KEY_GREEN,        /*HDI_EV_FP_KEY_GREEN*/
    EV_FP_KEY_YELLOW,       /*HDI_EV_FP_KEY_YELLOW*/
    EV_FP_KEY_BLUE,         /*HDI_EV_FP_KEY_BLUE*/
    EV_FP_KEY_CHANNEL_UP,   /*{HDI_EV_FP_KEY_CHAN_UP*/
    EV_FP_KEY_CHANNEL_DN,      /*{HDI_EV_FP_KEY_CHAN_DN*/
};



#define KH_KEYMAPPER2_START_KEY  HDI_EV_FP_KEY_PLAY
#define KH_KEYMAPPER2_LIMIT      10

static ULONG KH_KeyMappers_2[KH_KEYMAPPER2_LIMIT] =
{
    EV_FP_KEY_PLAY,         /*{HDI_EV_FP_KEY_PLAY*/
    EV_FP_KEY_RECORD,       /*{HDI_EV_FP_KEY_RECORD*/
    EV_FP_KEY_STOP,         /*{HDI_EV_FP_KEY_STOP*/
    EV_FP_KEY_PAUSE,        /*HDI_EV_FP_KEY_PAUSE*/
    EV_FP_KEY_REWIND,       /*HDI_EV_FP_KEY_REWIND*/
    EV_FP_KEY_FASTFORWARD,  /*HDI_EV_FP_KEY_FASTFORWARD*/
    EV_FP_KEY_SKIP_REWIND,  /*HDI_EV_FP_KEY_SKIP_REWIND*/
    EV_FP_KEY_SKIP_FORWARD,/*HDI_EV_FP_KEY_SKIP_FORWARD*/
    EV_FP_KEY_FACE_HAPPY,   /*HDI_EV_FP_KEY_FACE_HAPPY*/
    EV_FP_KEY_FACE_SAD,    /*HDI_EV_FP_KEY_FACE_SAD*/
};


#define KH_KEYMAPPER3_START_KEY  HDI_EV_FP_KEY_PRIVATE_001
#define KH_KEYMAPPER3_LIMIT      5

static ULONG KH_KeyMappers_3[KH_KEYMAPPER3_LIMIT] =
{
    EV_FP_KEY_PRIVATE_001,         /*{HDI_EV_FP_KEY_PRIVATE_001*/
    EV_FP_KEY_INFO_INTERACTIVE,    /*{HDI_EV_FP_KEY_PRIVATE_002*/
    EV_FP_KEY_A_INTERACTIVE,       /*{HDI_EV_FP_KEY_PRIVATE_003*/
    EV_FP_KEY_B_INTERACTIVE,       /*{HDI_EV_FP_KEY_PRIVATE_004*/
    EV_FP_KEY_BMAIL               /*{HDI_EV_FP_KEY_PRIVATE_005*/
};


#define KH_KEYMAPPER4_START_KEY  HDI_EV_IR_KEY_ZERO
#define KH_KEYMAPPER4_LIMIT  14

static ULONG KH_KeyMappers_4[KH_KEYMAPPER4_LIMIT] =
{
    EV_IR_KEY_ZERO,     /*HDI_EV_IR_KEY_ZERO*/
    EV_IR_KEY_ONE,      /*HDI_EV_IR_KEY_ONE*/
    EV_IR_KEY_TWO,      /*HDI_EV_IR_KEY_TWO*/
    EV_IR_KEY_THREE,    /*HDI_EV_IR_KEY_THREE*/
    EV_IR_KEY_FOUR,     /*HDI_EV_IR_KEY_FOUR*/
    EV_IR_KEY_FIVE,     /*HDI_EV_IR_KEY_FIVE*/
    EV_IR_KEY_SIX,      /*HDI_EV_IR_KEY_SIX*/
    EV_IR_KEY_SEVEN,    /*HDI_EV_IR_KEY_SEVEN*/
    EV_IR_KEY_EIGHT,    /*HDI_EV_IR_KEY_EIGHT*/
    EV_IR_KEY_NINE,     /*HDI_EV_IR_KEY_NINE*/
};




#define KH_KEYMAPPER5_START_KEY  HDI_EV_IR_KEY_SELECT
#define KH_KEYMAPPER5_LIMIT  11

static ULONG KH_KeyMappers_5[KH_KEYMAPPER5_LIMIT] =
{
    EV_IR_KEY_SELECT,
    EV_IR_KEY_PLAY,
    EV_IR_KEY_RECORD,
    EV_IR_KEY_STOP,
    EV_IR_KEY_PAUSE,
    EV_IR_KEY_REWIND,
    EV_IR_KEY_FASTFORWARD,
    EV_IR_KEY_SKIP_REWIND,
    EV_IR_KEY_SKIP_FORWARD,
    EV_IR_KEY_FACE_HAPPY,
    EV_IR_KEY_FACE_SAD
};



extern OS_EVENT *advance_key_handling_sync_sem;


static KEY_HANDLING_MODE g_key_handling_mode = KEY_HANDLING_MODE_COLLAPSED;
static ULONG             g_current_handle = KH_INVALID_HANDLE;
static ULONG             g_collapsed_mode_last_db_indx = KH_INVALID_DBINDX;

static KEY_QUALIFIER_DB_ENTRY g_KeyQualifierDB [MAX_KQ_ENTRIES + 1];
#ifdef EITSC_FAST_LOAD_SECTION_DEBUG
void KH_PrintSectionAcquisitionDebugs(ULONG actual_key_event, KEY_STATUS key_status);
#endif
#ifdef EITSC_FAST_LOAD_DEBUG
void KH_PrintFastLoadDebugs(ULONG actual_key_event, KEY_STATUS key_status);
#endif
/*Function declaraitons*/
static STATUS KH_HandleFrontPanelGroupKeyEvent(ULONG event, void *payload, USHORT payload_size);

static STATUS KH_HandleKeysInTransitionToCollapsed(ULONG event, void *payload, USHORT payload_size);
static STATUS KH_HandleKeysInTransitionToUnCollapsed(ULONG event, void *payload, USHORT payload_size);
static STATUS KH_HandleKeysInUnCollapsedMode(ULONG event, void *payload, USHORT payload_size);
static STATUS KH_HandleKeysInCollapsedMode(ULONG event, void *payload, USHORT payload_size);

static STATUS KH_HandleHCIkeyReleaseEventCollapsed(ULONG event, void *payload, USHORT payload_size);
static STATUS KH_HandleHCIkeypressEventCollapsed(ULONG event, void *payload, USHORT payload_size);
static STATUS KH_HandleHCIkeyRepeatEventCollapsed(ULONG event, void *payload, USHORT payload_size);
static STATUS KH_HandleKeyUpDownEventCollapsed(ULONG event, void *payload, USHORT payload_size);

static STATUS KH_KeyUpDownEventInTransitionToUnCollapsed(ULONG event, void *payload, USHORT payload_size);
static STATUS KH_HCIKeyPressEventInTransitionToUnCollapsed(ULONG event, void *payload, USHORT payload_size);
static STATUS KH_HCIkeyRepeatEventInTransitionToUnCollapsed(ULONG event, void *payload, USHORT payload_size);
static STATUS KH_HCIkeyReleaseEventInTransitionToUnCollapsed(ULONG event, void *payload, USHORT payload_size);

static STATUS KH_HandleKeyUpDownEventUnCollapsed(ULONG event, void *payload, USHORT payload_size);
static STATUS KH_HandleHCIkeypressEventUncollapsed(ULONG event, void *payload, USHORT payload_size);
static STATUS KH_HandleHCIkeyRepeatEventUncollapsed(ULONG event, void *payload, USHORT payload_size);
static STATUS KH_HandleHCIkeyReleaseEventUncollapsed(ULONG event, void *payload, USHORT payload_size);

static STATUS KH_KeyUpDownEventInTransitionToCollapsed(ULONG event, void *payload, USHORT payload_size);
static STATUS KH_HCIKeyPressEventInTransitionToCollapsed(ULONG event, void *payload, USHORT payload_size);
static STATUS KH_HCIkeyRepeatEventInTransitionToCollapsed(ULONG event, void *payload, USHORT payload_size);
static STATUS KH_HCIkeyReleaseEventInTransitionToCollapsed(ULONG event, void *payload, USHORT payload_size);

static STATUS KH_PostUnCollapsedKeyInfoToAPPQueue(ULONG handle, ULONG actual_key_event, ULONG key_state);
static STATUS KH_PostCollapsedKeyInfoToAPPQueue(ULONG handle, ULONG actual_key_event);
static void KH_KQDB_CopyKeyQualifierEntry(KEY_QUALIFIER* pSrc, KEY_QUALIFIER* pDest);
static ULONG KH_KQDB_GetDBIndexFromHandle(ULONG kq_handle);
static ULONG KH_KQDB_GetUniqueNumFromHandle(ULONG kq_handle);
static ULONG KH_KQDB_GenerateHandle(ULONG uniquenum, ULONG db_indx);
static STATUS KH_KQDB_GetKeyQualifierDataFromHandle(ULONG kq_handle, KEY_QUALIFIER* pKey_qual);
static STATUS KH_KQDB_GetCurrentKeyQualifier(KEY_QUALIFIER* pKey_qual);
static STATUS KH_KQDB_GetKeyQualifierAtIndex(ULONG db_indx, KEY_QUALIFIER* pKey_qual);
static STATUS KH_KQDB_GetDBEntryFromHandle(ULONG kq_handle, KEY_QUALIFIER_DB_ENTRY** ppdb_entry);
static STATUS KH_KQDB_GetDBEntryFromIndex(ULONG db_indx, KEY_QUALIFIER_DB_ENTRY** ppdb_entry);
static void KH_UpdateKeyUpDownInformationAtOldSlotinDB(ULONG new_handle, ULONG event, void *payload);
static void KH_UpdateKeyUpDownInformationAtNewSlotinDB(ULONG new_handle, ULONG event, void *payload);
static void KH_UpdateKeyRepeatInformationinDB(ULONG cur_handle, ULONG event, void *payload);
static void KH_UpdateKeyPressInformationAtNewSlotinDB(ULONG new_handle, ULONG event, void *payload);
static void KH_UpdateKeyPressInformationAtOldSlotinDB(ULONG new_handle, ULONG event, void *payload);
static void KH_UpdateKeyReleaseInformationinDB(ULONG cur_handle, ULONG event, void *payload);
static STATUS KeyQualifierDB_Lock(void);
static STATUS KeyQualifierDB_UnLock(void);
static ULONG KH_KQDB_GetNextHandle(void);
static ULONG KH_ExtractKeyEvent(ULONG event, void *payload, USHORT payload_size);

#ifdef ENABLE_API_COVERAGE_PROFILER
void KH_APICoverageProfiler(ULONG actual_key_event, KEY_STATUS key_status);
#endif

#ifdef ENABLE_AUTOMATIC_KEY_POSTING
KEY_HANDLING_STATUS KH_AutoPostKeys(ULONG event, KEY_STATUS key_status);
KEY_HANDLING_STATUS KH_AutoConfigKeys(ULONG event, KEY_STATUS key_status);
#endif

#ifdef TEMPERATURE_CONTROL
KEY_HANDLING_STATUS KH_HandleTempcontrol(ULONG event, KEY_STATUS key_status);
#endif

#ifdef TEST_UPDATE_TASK
KEY_HANDLING_STATUS KH_TestKeys(ULONG event, KEY_STATUS key_status);
#endif

#ifdef ENABLE_LONG_KEY_PRESS_BEHAVIOR
static STATUS KH_ActionHandleReboot(void);
static STATUS KH_HandleLongKeyPress(void);
static void KH_HandleLongKeyPressBehavior(ULONG event, void *payload, USHORT payload_size);
static BOOLEAN KH_SearchKeyInConfigList(ULONG key, ULONG * index);

static LONG_KEY_PRESS_INFO f_long_key_press_info = {0,FALSE,0};
static LONG_KEY_CONFIG_INFO f_long_key_config = {0};
static LONG_KEY_HANDLER f_long_key_handler[]  = {
                                                    {KEY_ACTION_NONE,NULL},
                                                    {KEY_ACTION_REBOOT, KH_ActionHandleReboot}
                                                };
#endif

#if defined (PRINT_KEYS) || defined (CORE_IEX_DBG)

void KH_PrintKeys(ULONG actual_key_event, KEY_STATUS key_status);

static KEY_TO_PRINT_KEY_MAPPER KH_KeyPrints[] =
{

    {HDI_EV_IR_KEY_STANDBY,     "HDI_EV_IR_KEY_STANDBY"},
    {HDI_EV_IR_KEY_MUTE,        "HDI_EV_IR_KEY_MUTE"},
    {HDI_EV_IR_KEY_TV,          "HDI_EV_IR_KEY_TV"},
    {HDI_EV_IR_KEY_MENU,        "HDI_EV_IR_KEY_MENU"},
    {HDI_EV_IR_KEY_MOSAIC,      "HDI_EV_IR_KEY_MOSAIC"},
    {HDI_EV_IR_KEY_HELP,        "HDI_EV_IR_KEY_HELP"},
    {HDI_EV_IR_KEY_INFO,        "HDI_EV_IR_KEY_INFO"},
    {HDI_EV_IR_KEY_ZERO,        "HDI_EV_IR_KEY_ZERO"},
    {HDI_EV_IR_KEY_ONE,         "HDI_EV_IR_KEY_ONE"},
    {HDI_EV_IR_KEY_TWO,         "HDI_EV_IR_KEY_TWO"},
    {HDI_EV_IR_KEY_THREE,       "HDI_EV_IR_KEY_THREE"},
    {HDI_EV_IR_KEY_FOUR,        "HDI_EV_IR_KEY_FOUR"},
    {HDI_EV_IR_KEY_FIVE,        "HDI_EV_IR_KEY_FIVE"},
    {HDI_EV_IR_KEY_SIX,         "HDI_EV_IR_KEY_SIX"},
    {HDI_EV_IR_KEY_SEVEN,       "HDI_EV_IR_KEY_SEVEN"},
    {HDI_EV_IR_KEY_EIGHT,       "HDI_EV_IR_KEY_EIGHT"},
    {HDI_EV_IR_KEY_NINE,        "HDI_EV_IR_KEY_NINE"},
    {HDI_EV_IR_KEY_UP,          "HDI_EV_IR_KEY_UP"},
    {HDI_EV_IR_KEY_DOWN,        "HDI_EV_IR_KEY_DOWN"},
    {HDI_EV_IR_KEY_CHAN_UP,     "HDI_EV_IR_KEY_CHAN_UP"},
    {HDI_EV_IR_KEY_CHAN_DN,     "HDI_EV_IR_KEY_CHAN_DN"},
    {HDI_EV_IR_KEY_PLAY,        "HDI_EV_IR_KEY_PLAY"},
    {HDI_EV_IR_KEY_RECORD,      "HDI_EV_IR_KEY_RECORD"},
    {HDI_EV_IR_KEY_STOP,        "HDI_EV_IR_KEY_STOP"},
    {HDI_EV_IR_KEY_PAUSE,       "HDI_EV_IR_KEY_PAUSE"},
    {HDI_EV_IR_KEY_REWIND,      "HDI_EV_IR_KEY_REWIND"},
    {HDI_EV_IR_KEY_FASTFORWARD, "HDI_EV_IR_KEY_FASTFORWARD"},
    {HDI_EV_IR_KEY_SKIP_REWIND, "HDI_EV_IR_KEY_SKIP_REWIND"},
    {HDI_EV_IR_KEY_SKIP_FORWARD,"HDI_EV_IR_KEY_SKIP_FORWARD"},
    {HDI_EV_IR_KEY_FACE_HAPPY,  "HDI_EV_IR_KEY_FACE_HAPPY"},
    {HDI_EV_IR_KEY_FACE_SAD,    "HDI_EV_IR_KEY_FACE_SAD"},
    {HDI_EV_IR_KEY_LEFT,        "HDI_EV_IR_KEY_LEFT"},
    {HDI_EV_IR_KEY_RIGHT,       "HDI_EV_IR_KEY_RIGHT"},
    {HDI_EV_IR_KEY_VOLUME_UP,   "HDI_EV_IR_KEY_VOLUME_UP"},
    {HDI_EV_IR_KEY_VOLUME_DN,   "HDI_EV_IR_KEY_VOLUME_DN"},
    {HDI_EV_IR_KEY_SELECT,      "HDI_EV_IR_KEY_SELECT"},
    {HDI_EV_IR_KEY_GUIDE,       "HDI_EV_IR_KEY_GUIDE"},
    {HDI_EV_IR_KEY_RED,         "HDI_EV_IR_KEY_RED"},
    {HDI_EV_IR_KEY_GREEN,       "HDI_EV_IR_KEY_GREEN"},
    {HDI_EV_IR_KEY_YELLOW,      "HDI_EV_IR_KEY_YELLOW"},
    {HDI_EV_IR_KEY_BLUE,        "HDI_EV_IR_KEY_BLUE"},
    {HDI_EV_IR_KEY_CANCEL,      "HDI_EV_IR_KEY_CANCEL"},
    {HDI_EV_IR_KEY_INTERACTIVE, "HDI_EV_IR_KEY_INTERACTIVE"},
    {HDI_EV_IR_KEY_BOX_OFFICE,  "HDI_EV_IR_KEY_BOX_OFFICE"},
    {HDI_EV_IR_KEY_CUST_SERV,   "HDI_EV_IR_KEY_CUST_SERV"},
    {HDI_EV_FP_KEY_STANDBY,     "HDI_EV_FP_KEY_STANDBY"},
    {HDI_EV_FP_KEY_MUTE,        "HDI_EV_FP_KEY_MUTE"},
    {HDI_EV_FP_KEY_TV,          "HDI_EV_FP_KEY_TV"},
    {HDI_EV_FP_KEY_MENU,        "HDI_EV_FP_KEY_MENU"},
    {HDI_EV_FP_KEY_MOSAIC,      "HDI_EV_FP_KEY_MOSAIC"},
    {HDI_EV_FP_KEY_HELP,        "HDI_EV_FP_KEY_HELP"},
    {HDI_EV_FP_KEY_INFO,        "HDI_EV_FP_KEY_INFO"},
    {HDI_EV_FP_KEY_ZERO,        "HDI_EV_FP_KEY_ZERO"},
    {HDI_EV_FP_KEY_ONE,         "HDI_EV_FP_KEY_ONE"},
    {HDI_EV_FP_KEY_TWO,         "HDI_EV_FP_KEY_TWO"},
    {HDI_EV_FP_KEY_THREE,       "HDI_EV_FP_KEY_THREE"},
    {HDI_EV_FP_KEY_FOUR,        "HDI_EV_FP_KEY_FOUR"},
    {HDI_EV_FP_KEY_FIVE,        "HDI_EV_FP_KEY_FIVE"},
    {HDI_EV_FP_KEY_SIX,         "HDI_EV_FP_KEY_SIX"},
    {HDI_EV_FP_KEY_SEVEN,       "HDI_EV_FP_KEY_SEVEN"},
    {HDI_EV_FP_KEY_EIGHT,       "HDI_EV_FP_KEY_EIGHT"},
    {HDI_EV_FP_KEY_NINE,        "HDI_EV_FP_KEY_NINE"},
    {HDI_EV_FP_KEY_UP,          "HDI_EV_FP_KEY_UP"},
    {HDI_EV_FP_KEY_DOWN,        "HDI_EV_FP_KEY_DOWN"},
    {HDI_EV_FP_KEY_CHAN_UP,     "HDI_EV_FP_KEY_CHAN_UP"},
    {HDI_EV_FP_KEY_CHAN_DN,     "HDI_EV_FP_KEY_CHAN_DN"},
    {HDI_EV_FP_KEY_PLAY,        "HDI_EV_FP_KEY_PLAY"},
    {HDI_EV_FP_KEY_RECORD,      "HDI_EV_FP_KEY_RECORD"},
    {HDI_EV_FP_KEY_STOP,        "HDI_EV_FP_KEY_STOP"},
    {HDI_EV_FP_KEY_PAUSE,       "HDI_EV_FP_KEY_PAUSE"},
    {HDI_EV_FP_KEY_REWIND,      "HDI_EV_FP_KEY_REWIND"},
    {HDI_EV_FP_KEY_FASTFORWARD, "HDI_EV_FP_KEY_FASTFORWARD"},
    {HDI_EV_FP_KEY_SKIP_REWIND, "HDI_EV_FP_KEY_SKIP_REWIND"},
    {HDI_EV_FP_KEY_SKIP_FORWARD,"HDI_EV_FP_KEY_SKIP_FORWARD"},
    {HDI_EV_FP_KEY_FACE_HAPPY,  "HDI_EV_FP_KEY_FACE_HAPPY"},
    {HDI_EV_FP_KEY_FACE_SAD,    "HDI_EV_FP_KEY_FACE_SAD"},
    {HDI_EV_FP_KEY_LEFT,        "HDI_EV_FP_KEY_LEFT"},
    {HDI_EV_FP_KEY_RIGHT,       "HDI_EV_FP_KEY_RIGHT"},
    {HDI_EV_FP_KEY_VOLUME_UP,   "HDI_EV_FP_KEY_VOLUME_UP"},
    {HDI_EV_FP_KEY_VOLUME_DN,   "HDI_EV_FP_KEY_VOLUME_DN"},
    {HDI_EV_FP_KEY_SELECT,      "HDI_EV_FP_KEY_SELECT"},
    {HDI_EV_FP_KEY_GUIDE,       "HDI_EV_FP_KEY_GUIDE"},
    {HDI_EV_FP_KEY_RED,         "HDI_EV_FP_KEY_RED"},
    {HDI_EV_FP_KEY_GREEN,       "HDI_EV_FP_KEY_GREEN"},
    {HDI_EV_FP_KEY_YELLOW,      "HDI_EV_FP_KEY_YELLOW"},
    {HDI_EV_FP_KEY_BLUE,        "HDI_EV_FP_KEY_BLUE"},
    {HDI_EV_FP_KEY_CANCEL,      "HDI_EV_FP_KEY_CANCEL"},
    {HDI_EV_FP_KEY_PRIVATE_001, "HDI_EV_FP_KEY_PRIVATE_001"},
    {HDI_EV_FP_KEY_PRIVATE_002, "HDI_EV_FP_KEY_PRIVATE_002"},
    {HDI_EV_FP_KEY_PRIVATE_003, "HDI_EV_FP_KEY_PRIVATE_003"},
    {HDI_EV_FP_KEY_PRIVATE_004, "HDI_EV_FP_KEY_PRIVATE_004"},
    {HDI_EV_FP_KEY_PRIVATE_005, "HDI_EV_FP_KEY_PRIVATE_005"},
    {HDI_EV_IR_KEY_LOW_BATTERY, "HDI_EV_IR_KEY_LOW_BATTERY"},
    {HDI_EV_IR_KEY_PARENTAL,    "HDI_EV_IR_KEY_PARENTAL"}
};

#endif

static DebugKeyFP KH_HandleDebugs[] =
                                    {
                                    #ifdef DEBUG_OVER_IP_USED
                                    Key_Log_AddKeyToList,
                                    #endif /* DEBUG_OVER_IP_USED */

                                    #if defined (PRINT_KEYS) || defined (CORE_IEX_DBG)
                                    KH_PrintKeys,
                                    #endif

                                    #ifdef ENABLE_API_COVERAGE_PROFILER
                                    KH_APICoverageProfiler,
                                    #endif


                                    #ifdef EITSC_FAST_LOAD_DEBUG
                                    KH_PrintFastLoadDebugs,
                                    #endif


                                    #ifdef EITSC_FAST_LOAD_SECTION_DEBUG
                                    KH_PrintSectionAcquisitionDebugs,
                                    #endif

                                    NULL
                                    };


static KeyActorsFP KH_HandleFeatures[] =
                                    {

                                    #ifdef TEMPERATURE_CONTROL
                                    KH_HandleTempcontrol,
                                    #endif


                                    #ifdef TEST_UPDATE_TASK
                                    KH_TestKeys,
                                    #endif


                                    #ifdef ENABLE_AUTOMATIC_KEY_POSTING
                                    KH_AutoConfigKeys,
                                    KH_AutoPostKeys,
                                    #endif
                                    NULL
                                    };



/*Should be 1:1 mapping with key handling internal states*/
static KeyHandlerFP KH_HandleKeyInInternalState[] =
                                    {
                                        NULL,
                                        KH_HandleKeysInTransitionToCollapsed,
                                        KH_HandleKeysInTransitionToUnCollapsed,
                                        KH_HandleKeysInCollapsedMode,
                                        KH_HandleKeysInUnCollapsedMode,
                                        NULL
                                    };

static HCI_EVENT_HANDLER KH_HCIKeyCollapsedStateHandlers[] =
                                    {
                                        {HCI_KEY_UP,      KH_HandleHCIkeyReleaseEventCollapsed},
                                        {HCI_KEY_DOWN,    KH_HandleHCIkeypressEventCollapsed},
                                        {HCI_KEY_REPEAT,  KH_HandleHCIkeyRepeatEventCollapsed},
                                    };


static HCI_EVENT_HANDLER KH_HCIKeyTransitionToCollapsedStateHandlers[] =
                                    {
                                        {HCI_KEY_UP,      KH_HCIkeyReleaseEventInTransitionToCollapsed},
                                        {HCI_KEY_DOWN,    KH_HCIKeyPressEventInTransitionToCollapsed},
                                        {HCI_KEY_REPEAT,  KH_HCIkeyRepeatEventInTransitionToCollapsed},
                                    };

static HCI_EVENT_HANDLER KH_HCIKeyTransitionToUnCollapsedStateHandlers[] =
                                    {
                                        {HCI_KEY_UP,      KH_HCIkeyReleaseEventInTransitionToUnCollapsed},
                                        {HCI_KEY_DOWN,    KH_HCIKeyPressEventInTransitionToUnCollapsed},
                                        {HCI_KEY_REPEAT,  KH_HCIkeyRepeatEventInTransitionToUnCollapsed},
                                    };


static HCI_EVENT_HANDLER KH_HCIKeyUnCollapsedStateHandlers[] =
                                    {
                                        {HCI_KEY_UP,      KH_HandleHCIkeyReleaseEventUncollapsed},
                                        {HCI_KEY_DOWN,    KH_HandleHCIkeypressEventUncollapsed},
                                        {HCI_KEY_REPEAT,  KH_HandleHCIkeyRepeatEventUncollapsed},
                                    };



#if defined (PRINT_KEYS) || defined (CORE_IEX_DBG)
/*******************************************************************************
 *
 *  Function Name : KH_KQDB_GetDBIndexFromHandle
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
void KH_PrintKeys(ULONG actual_key_event, KEY_STATUS key_status)
{
    char key_buf[1024] = {'\0'};
    BOOLEAN key_print_found = FALSE;
    USHORT indx = 0;
    ULONG ticks_since_last_key, cur_time;
    static ULONG last_key_ticks = 0;
    ULONG num_of_entries = 0;
    UBYTE *key_state_string = (UBYTE*)"";

    key_status = key_status;

    cur_time = OSTimeGet();                    /* copy to tmp1 so it can't change */
    ticks_since_last_key = cur_time - last_key_ticks;        /* this even works when OSTime wraps around */
    last_key_ticks = cur_time;

    num_of_entries = sizeof(KH_KeyPrints) / sizeof(KH_KeyPrints[0]);

    for(indx = 0; indx < num_of_entries; indx++)
    {
        if(KH_KeyPrints[indx].api_key == actual_key_event)
        {
            sprintf(key_buf, "%s", KH_KeyPrints[indx].key_print);
            key_print_found = TRUE;
            break;
        }
    }

    if(key_print_found == FALSE)
    {
        if(IS_KEY_IR_PRIVATE(actual_key_event))
        {
            sprintf(key_buf, "HDI_EV_IR_KEY_PRIVATE_ANY");
            key_print_found = TRUE;
        }
        else if((actual_key_event >= HDI_EV_FP_KEY_PRIVATE_006) && (actual_key_event <= HDI_EV_FP_KEY_PRIVATE_255))
        {
            sprintf(key_buf, "HDI_EV_FP_KEY_PRIVATE_ANY");
            key_print_found = TRUE;
        }
    }

     if(key_status == KEY_STATUS_COMPLETE)
     {
            key_state_string = (UBYTE*)"KEY_UP";
     }
     else
     {
            key_state_string = (UBYTE*)"KEY_DOWN";
     }

     if(key_print_found)
     {
#ifdef   CORE_IEX_DBG
        IEX_DBG((
            CORE_SEVERITY_NONE,
            INS_FILE_LINE,
            "KH_PrintKeys",
            "%s %s %d (+%d) ", key_buf, key_state_string, cur_time, ticks_since_last_key));
#else
        CORE_DBG((
            CORE_SEVERITY_NONE,
            INS_FILE_LINE,
            "KH_PrintKeys",
            "Key Code (%d)   Key name[%s]  received Time(+%d), ticks since last key [%d]",
            actual_key_event,
            key_buf,
            cur_time,
            ticks_since_last_key));
#endif
    }
}

#endif

#ifdef TEMPERATURE_CONTROL
/*******************************************************************************
 *
 *  Function Name : KH_KQDB_GetDBIndexFromHandle
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
/*Return OK of the feature is handled successfully*/
KEY_HANDLING_STATUS KH_HandleTempcontrol(ULONG event, KEY_STATUS key_status)
{
    KEY_HANDLING_STATUS status = KEY_HANDLING_STATUS_NONE;
    BOOLEAN is_action_performed = FALSE;

    if((key_status == KEY_STATUS_COMPLETE)
        && ((event == HDI_EV_FP_KEY_STANDBY)
        || (event == HDI_EV_IR_KEY_STANDBY)
        || (event == HDI_EV_REMOTE_KEY_STANDBY)) )
    {
        is_action_performed = PerformActionOnStandbyKey();
    }

    if(is_action_performed)
    {
        status = KEY_HANDLING_STATUS_STOP;
    }
    else
    {
        status = KEY_HANDLING_STATUS_CONTINUE;
    }

    return status;
}
#endif

#ifdef TEST_UPDATE_TASK
/*******************************************************************************
 *
 *  Function Name : KH_KQDB_GetDBIndexFromHandle
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
KEY_HANDLING_STATUS KH_TestKeys(ULONG event, KEY_STATUS key_status)
{
    KEY_HANDLING_STATUS status  = KEY_HANDLING_STATUS_NONE;

    if(key_status == KEY_STATUS_COMPLETE)
    {
        switch(event)
        {
            case HDI_EV_IR_KEY_INTERACTIVE:
                CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                    "HdiKeyToApiKey", "Key HDI_EV_IR_KEY_INTERACTIVE "));
                IncrementRTCDate();
                break;

            case HDI_EV_IR_KEY_PRIVATE_003:
                CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                    "HdiKeyToApiKey", "Key HDI_EV_IR_KEY_PRIVATE_003 "));
                AllowTimeUpdate(TRUE);
                break;
        }
    }

    status = KEY_HANDLING_STATUS_CONTINUE;

    return status;
}

#endif

#ifdef EITSC_FAST_LOAD_SECTION_DEBUG
/*******************************************************************************
 *
 *  Function Name : KH_KQDB_GetDBIndexFromHandle
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
void KH_PrintSectionAcquisitionDebugs(ULONG actual_key_event, KEY_STATUS key_status)
{
    if ((actual_key_event == HDI_EV_IR_KEY_HELP)
        && (key_status == KEY_STATUS_COMPLETE))
    {
        printSectionAcquisitionDebug();
    }
}
#endif

#ifdef EITSC_FAST_LOAD_DEBUG
/*******************************************************************************
 *
 *  Function Name : KH_KQDB_GetDBIndexFromHandle
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
void KH_PrintFastLoadDebugs(ULONG actual_key_event, KEY_STATUS key_status)
{
    if((actual_key_event == HDI_EV_IR_KEY_STOP)
        && (key_status == KEY_STATUS_COMPLETE))
    {
        printSubTableCompleteDebug();
    }
}
#endif

#ifdef ENABLE_API_COVERAGE_PROFILER
/*******************************************************************************
 *
 *  Function Name : KH_KQDB_GetDBIndexFromHandle
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
void KH_APICoverageProfiler(ULONG actual_key_event, KEY_STATUS key_status)
{
    static USHORT prf_index;

    if((actual_key_event == HDI_EV_IR_KEY_BLUE)
        && (key_status == KEY_STATUS_COMPLETE))
    {
        /* This piece of code starts profiling for a BLUE key press and stops profiling
           if the same key is pressed again... and the same can be done repeatedly */
        if((prf_index % 2) == FALSE)
        {
            PRFA_Start();
            prf_index++;
        }
        else
        {
            PRFA_Stop();
            prf_index++;
        }
    }
}
#endif

#ifdef ENABLE_AUTOMATIC_KEY_POSTING
/*******************************************************************************
 *
 *  Function Name : KH_AutoPostKeys
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
KEY_HANDLING_STATUS KH_AutoPostKeys(ULONG event, KEY_STATUS key_status)
{
    KEY_HANDLING_STATUS status  = KEY_HANDLING_STATUS_CONTINUE;

    if((event == AUTOMATIC_KEY_POST_ENABLE_KEY) &&
        (key_status == KEY_STATUS_COMPLETE))
    {
        if(GetAutoKeyPostingState() == TRUE)
        {
            EnableAutoKeyPosting(FALSE);
            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey", "AUTO KEY POSTING DISABLED" ));
        }
        else
        {
            EnableAutoKeyPosting(TRUE);
            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey", "AUTO KEY POSTING ENABLED" ));
        }
        status = KEY_HANDLING_STATUS_STOP;
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : KH_AutoConfigKeys
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
KEY_HANDLING_STATUS KH_AutoConfigKeys(ULONG event, KEY_STATUS key_status)
{
    KEY_HANDLING_STATUS status = KEY_HANDLING_STATUS_CONTINUE;
    ULONG time_in_milli_seconds = 0;

    if((event == AUTOMATIC_KEY_CAPTURE_ENABLE_KEY) &&
        (key_status == KEY_STATUS_COMPLETE))
    {
        if(GetAutoKeyCaptureState() == TRUE)
        {
            EnableAutoKeyCapture(FALSE);
            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"KH_AutoConfigKeys", "AUTO KEY CAPTURING DISABLED" ));
        }
        else
        {
            EnableAutoKeyCapture(TRUE);
            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"KH_AutoConfigKeys", "AUTO KEY CAPTURING ENABLED" ));
        }
        status = KEY_HANDLING_STATUS_STOP;
    }

    if ((GetAutoKeyCaptureState() == TRUE) &&
        (key_status == KEY_STATUS_COMPLETE) &&
        (event != AUTOMATIC_KEY_CAPTURE_ENABLE_KEY))
    {
        if(prev_time == 0)
        {
            time_in_milli_seconds = 0;
            prev_time = OSTimeGet();
        }
        else
        {
            time_in_milli_seconds = ((OSTimeGet() - prev_time) * NUM_OF_MILLI_SECONDS_PER_TICK);
            prev_time = OSTimeGet();
        }
        if (UpdateAutoKeyPostConfigNode(event,time_in_milli_seconds) != OK)
        {
            /* If unable to create a node for key captured, abort loading keys and clear already captured data.*/
            ClearAutoKeyPostConfig();
        }
    }

    return status;
}

#endif

/*******************************************************************************
 *
 *  Function Name : KH_KQDB_GetDBIndexFromHandle
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static void KH_PrintKQEntry(KEY_QUALIFIER_DB_ENTRY* pdb_entry)
{
    KEYHANDLING_DBG((
        CORE_SEVERITY_NONE, INS_FILE_LINE,
        "KH_PrintKQEntry",\
        "KEY QUALIFIER DATA ADDRESS[%X], "\
        "Key qualifier handle (%x)  Slot read pending [%d],  is_slot_used [%d], "\
        "keycode [%x], keysource [%d], key repeat pending [%d], key total repeat[%d]"\
        "key pressed count [%d] first report Time(+%ld), last rrport time[%ld]"\
        "is key released [%d]",
        pdb_entry,
        pdb_entry->handle,
        pdb_entry->is_slot_read_pending,
        pdb_entry->is_slot_used,
        pdb_entry->key_qual.keycode,
        pdb_entry->key_qual.keySource,
        pdb_entry->key_qual.keyRepeatPending,
        pdb_entry->key_qual.keyTotalRepeat,
        pdb_entry->key_qual.keyPressedCount,
        pdb_entry->key_qual.keyReportTime,
        pdb_entry->key_qual.keyLastReportTime,
        pdb_entry->key_qual.isKeyReleased));
}


/*******************************************************************************
 *
 *  Function Name : KeyQualifierDB_Lock
 *  Description   : To pend the calling function
 *
 *  Parameters    : none
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS KeyQualifierDB_Lock(void)
{
    STATUS status = OK;
    UBYTE err;

    OSSemPend(advance_key_handling_sync_sem, 0, &err);

    if (err)
    {
       KEYHANDLING_DBG((
            CORE_SEVERITY_NONE,
            INS_FILE_LINE,
            "KeyQualifierDB_Lock",
            "FAILED: Returned %d",
            err));
    }

    status = (STATUS)err;
    return status;
}

/*******************************************************************************
 *
 *  Function Name : KeyQualifierDB_UnLock
 *  Description   : Release the pending
 *
 *  Parameters    : none
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS KeyQualifierDB_UnLock(void)
{
    STATUS status = OK;

    status = OSSemPost(advance_key_handling_sync_sem);

    if (status != OK)
    {
       KEYHANDLING_DBG((CORE_SEVERITY_NONE,
                        INS_FILE_LINE,
                        "KeyQualifierDB_UnLock",
                        "FAILED Returned %d",
                        status));
    }

    return status;
}


/*******************************************************************************
 *
 *  Function Name : KH_HdiKeyToApiKey
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static STATUS KH_HdiKeyToApiKey(ULONG hdi_key, ULONG *api_key)
{

    STATUS status = OK;

    if((hdi_key >= KH_KEYMAPPER1_START_KEY)
        && (hdi_key - KH_KEYMAPPER1_START_KEY < KH_KEYMAPPER1_LIMIT))
    {
        *api_key = KH_KeyMappers_1[hdi_key - KH_KEYMAPPER1_START_KEY];
    }
    else if((hdi_key >= KH_KEYMAPPER2_START_KEY)
        && (hdi_key - KH_KEYMAPPER2_START_KEY < KH_KEYMAPPER2_LIMIT))
    {
        *api_key = KH_KeyMappers_2[hdi_key - KH_KEYMAPPER2_START_KEY];
    }
    else if((hdi_key >= KH_KEYMAPPER3_START_KEY)
        && (hdi_key - KH_KEYMAPPER3_START_KEY < KH_KEYMAPPER3_LIMIT))
    {
        *api_key = KH_KeyMappers_3[hdi_key - KH_KEYMAPPER3_START_KEY];
    }
    else if((hdi_key >= KH_KEYMAPPER4_START_KEY)
        && (hdi_key - KH_KEYMAPPER4_START_KEY < KH_KEYMAPPER4_LIMIT))
    {
        *api_key = KH_KeyMappers_4[hdi_key - KH_KEYMAPPER4_START_KEY];
    }

    else if((hdi_key >= KH_KEYMAPPER5_START_KEY)
           && (hdi_key - KH_KEYMAPPER5_START_KEY < KH_KEYMAPPER5_LIMIT))
   {
           *api_key = KH_KeyMappers_5[hdi_key - KH_KEYMAPPER5_START_KEY];
   }
    else if(IS_KEY_IR_PRIVATE(hdi_key))
    {
        *api_key = (hdi_key - HDI_EV_IR_KEY_PRIVATE_000) + EV_IR_KEY_PRIVATE_000;
    }
    else if (IS_KEY_FP_PRIVATE(hdi_key))
    {
        if(hdi_key == HDI_EV_FP_KEY_PRIVATE_000)
        {
/* The following conditional compilation is a nasty kludge to overcome a problem with the */
/* Pace st20 drivers. It should always be EV_FP_KEY_APPLICATION but for some reason on 15/4/98 */
/* it was changed to EV_PRIVATE and a new event added to apievent.h. Both of these changes need */
/* undoing but until the pace st20 drivers are fixed, we'll have to suffer this bodge. The Zenith */
/* drivers are insensitive to this mod because its box doesn't have an application key. Perhaps the HDI */
/* documentation also needs updating to mention the existance of HDI_EV_FP_KEY_PRIVATE_000 and its */
/* effect on the application in more detail*/
#ifdef _ICC
            *api_key = EV_PRIVATE;
#else
            *api_key = EV_FP_APPLICATION_KEY;
#endif
        }
        else if(hdi_key == HDI_EV_FP_KEY_PRIVATE_001)
        {
            *api_key = EV_FP_KEY_PRIVATE_001;
        }
        else if(hdi_key == HDI_EV_FP_KEY_PRIVATE_002)
        {
            *api_key = EV_FP_KEY_INFO_INTERACTIVE;
        }
        else if(hdi_key == HDI_EV_FP_KEY_PRIVATE_003)
        {
            *api_key = EV_FP_KEY_A_INTERACTIVE;
        }
        else if(hdi_key == HDI_EV_FP_KEY_PRIVATE_004)
        {
            *api_key = EV_FP_KEY_B_INTERACTIVE;
        }
        else if(hdi_key == HDI_EV_FP_KEY_PRIVATE_005)
        {
            *api_key = EV_FP_KEY_BMAIL;
        }
        else
        {
            *api_key = (hdi_key - HDI_EV_FP_KEY_PRIVATE_000) + EV_FP_KEY_PRIVATE_000;
        }
    }
    else if ((hdi_key >= HDI_EV_IR_KEYBOARD_KEY_ESCAPE) && (hdi_key <= HDI_EV_IR_KEYBOARD_KEY_RIGHT))
    {
        *api_key = hdi_key - HDI_EV_IR_KEYBOARD_KEY_ESCAPE + EV_IR_KEYBOARD_FIXED_BASE;
    }
    else if ((hdi_key >= HDI_EV_IR_KEYBOARD_KEY_001) && (hdi_key <= HDI_EV_IR_KEYBOARD_KEY_193))
    {
        *api_key = hdi_key - HDI_EV_IR_KEYBOARD_KEY_001 + EV_IR_KEYBOARD_KEY_BASE;
    }
    else
    {
        switch(hdi_key)
        {
            case HDI_EV_IR_KEY_UP:
                *api_key = EV_IR_KEY_UP;
                break;
            case HDI_EV_IR_KEY_DOWN:
                *api_key = EV_IR_KEY_DOWN;
                break;
                case HDI_EV_IR_KEY_LEFT:
                *api_key =EV_IR_KEY_LEFT;
                break;
            case HDI_EV_IR_KEY_RIGHT:
                *api_key =EV_IR_KEY_RIGHT;
                break;
            case HDI_EV_IR_KEY_STANDBY:
                *api_key =EV_IR_KEY_STANDBY;
                break;
            case HDI_EV_IR_KEY_MUTE:
                    *api_key =EV_IR_KEY_MUTE;
                    break;
            case HDI_EV_IR_KEY_TV:
                    *api_key =EV_IR_KEY_TV;
                    break;
            case HDI_EV_IR_KEY_MENU:
                    *api_key =EV_IR_KEY_MENU;
                    break;
            case HDI_EV_IR_KEY_INFO:
                    *api_key =EV_IR_KEY_INFO;
                    break;
            case HDI_EV_IR_KEY_MOSAIC:
                    *api_key =EV_IR_KEY_MOSAIC;
                    break;
            case HDI_EV_IR_KEY_HELP:
                    *api_key =EV_IR_KEY_HELP;
                    break;
            case HDI_EV_IR_KEY_VOLUME_UP:
                    *api_key =EV_IR_KEY_VOLUME_UP;
                    break;
            case HDI_EV_IR_KEY_VOLUME_DN:
                    *api_key =EV_IR_KEY_VOLUME_DN;
                    break;
            case HDI_EV_IR_KEY_RED:
                    *api_key =EV_IR_KEY_RED;
                    break;
            case HDI_EV_IR_KEY_GREEN:
                    *api_key =EV_IR_KEY_GREEN;
                    break;
            case HDI_EV_IR_KEY_YELLOW:
                    *api_key =EV_IR_KEY_YELLOW;
                    break;
            case HDI_EV_IR_KEY_BLUE:
                    *api_key =EV_IR_KEY_BLUE;
#ifdef ENABLE_FAST_DEBUG_TRACES

                     ReadFDT_Config();
#endif
                    break;
            case HDI_EV_IR_KEY_CANCEL:
                    *api_key =EV_IR_KEY_CANCEL;
                    break;
            case HDI_EV_IR_KEY_CHAN_UP:
                    *api_key =EV_IR_KEY_CHANNEL_UP;
                    break;
            case HDI_EV_IR_KEY_CHAN_DN:
                    *api_key =EV_IR_KEY_CHANNEL_DN;
                    break;
            case HDI_EV_IR_KEY_BOX_OFFICE:
                    *api_key =EV_IR_KEY_BOX_OFFICE;
                    break;
            case HDI_EV_IR_KEY_CUST_SERV:
                    *api_key =EV_IR_KEY_CUST_SERV;
                    break;
            case HDI_EV_IR_KEY_INTERACTIVE:
                    *api_key =EV_IR_KEY_INTERACTIVE;
                break;
            case HDI_EV_IR_KEY_PARENTAL:
                    *api_key =EV_IR_KEY_PARENTAL;
                    break;
            case HDI_EV_IR_KEY_LOW_BATTERY:
                    *api_key =EV_IR_RCU_LOW_POWER;
                    break;
            case HDI_EV_IR_KEY_GUIDE:
                    *api_key = EV_IR_KEY_GUIDE;
                    break;
            default :
                 status = NOT_OK;
                 break;
        }
    }

    if(status == NOT_OK)
    {
        KEYHANDLING_DBG((CORE_SEVERITY_NONE,
                         INS_FILE_LINE,
                         "KH_HdiKeyToApiKey",
                         "CRITICAL: hdi_key 0x%x  NO MAPPING FOUND",
                         hdi_key));
    }

    return status;
}


/*********************************KEY QUALIFIER DB RELATED FUCNTIONS-------> START*********/
/*******************************************************************************
 *
 *  Function Name : KH_KQDB_GetNextHandle
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
ULONG KH_KQDB_GetNextHandle()
{
    ULONG kqdb_indx = 0;
    ULONG nextdb_indx = 0;
    ULONG uniquenum = 0;
    ULONG new_handle = KH_INVALID_HANDLE;

    if(g_current_handle == KH_INVALID_HANDLE)
    {
        /*0th DB entry with unique number 0*/
        new_handle = 0;
    }
    else
    {
    kqdb_indx = (g_current_handle & ~KH_KQDBINDX_MASK) >> KH_KQDBINDX_SHIFT;
        uniquenum = (g_current_handle & ~KH_KQUNIQUENUM_MASK) >> KH_KQUNIQUENUM_SHIFT;

        if(IS_DB_INDEX_IN_LIMIT(kqdb_indx))
        {
            if(kqdb_indx + 1 == MAX_KQ_ENTRIES)
            {
                nextdb_indx = 0;
            }
            else
            {
                nextdb_indx = kqdb_indx + 1;
            }
            uniquenum = uniquenum + 1;

            new_handle = ((uniquenum << KH_KQUNIQUENUM_SHIFT) & ~KH_KQUNIQUENUM_MASK)
                        | (nextdb_indx & ~KH_KQDBINDX_MASK);
        }
        else
        {
            KEYHANDLING_DBG((
                CORE_SEVERITY_NONE, INS_FILE_LINE,
                "KH_KQDB_GetNextHandle",
                "CRITICAL: DB INDEX PROVIDED [%d], IS NOT IN LIMITS  limit[%d]",
                kqdb_indx,
                MAX_KQ_ENTRIES));
        }
    }
    return new_handle;
}


/*******************************************************************************
 *
 *  Function Name : KH_KQDB_CopyKeyQualifierEntry
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
void KH_KQDB_CopyKeyQualifierEntry(KEY_QUALIFIER* pSrc, KEY_QUALIFIER* pDest)
{
    KeyQualifierDB_Lock();
    memcpy(pDest, pSrc, sizeof(KEY_QUALIFIER));
    KeyQualifierDB_UnLock();
}

/*******************************************************************************
 *
 *  Function Name : KH_KQDB_GetDBIndexFromHandle
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
ULONG KH_KQDB_GetDBIndexFromHandle(ULONG kq_handle)
{
    ULONG db_indx = KH_INVALID_DBINDX;

    db_indx = (kq_handle & ~KH_KQDBINDX_MASK) >> KH_KQDBINDX_SHIFT;

    return db_indx;
}


/*******************************************************************************
 *
 *  Function Name : KH_KQDB_GetUniqueNumFromHandle
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
ULONG KH_KQDB_GetUniqueNumFromHandle(ULONG kq_handle)
{
    ULONG unique_num;

    unique_num = (kq_handle & ~KH_KQUNIQUENUM_MASK) >> KH_KQUNIQUENUM_SHIFT;

    return unique_num;
}

/*******************************************************************************
 *
 *  Function Name : KH_KQDB_GenerateHandle
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
ULONG KH_KQDB_GenerateHandle(ULONG uniquenum, ULONG db_indx)
{
    ULONG handle = KH_INVALID_HANDLE;

    handle = ((uniquenum << KH_KQUNIQUENUM_SHIFT) & ~KH_KQUNIQUENUM_MASK)
                        | (db_indx & ~KH_KQDBINDX_MASK);

    return handle;
}


/*******************************************************************************
 *
 *  Function Name : KH_KQDB_GenerateHandle
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
/*This fucntion copies the KQW info into the output structure*/
STATUS KH_KQDB_GetKeyQualifierDataFromHandle(ULONG kq_handle, KEY_QUALIFIER* pKey_qual)
{
    ULONG db_indx = 0;
    STATUS status = NOT_OK;

    db_indx = (kq_handle & ~KH_KQDBINDX_MASK) >> KH_KQDBINDX_SHIFT;

    if(IS_DB_INDEX_IN_LIMIT(db_indx))
    {
        if(IS_HANDLE_MATCHED(kq_handle, g_KeyQualifierDB[db_indx].handle))
        {
            KH_KQDB_CopyKeyQualifierEntry(&g_KeyQualifierDB[db_indx].key_qual, pKey_qual);
            status = OK;
        }
        else
        {
            KEYHANDLING_DBG((
                CORE_SEVERITY_NONE, INS_FILE_LINE,
                "KH_KQDB_GetKeyQualifierDataFromHandle",
                "WARNING: KQ HANDLE PROVIDED [%x], IS NOT MATCHED",
                kq_handle));
        }
    }
    else
    {
        KEYHANDLING_DBG((
            CORE_SEVERITY_NONE, INS_FILE_LINE,
            "KH_KQDB_GetKeyQualifierDataFromHandle",
            "CRITICAL: DB INDEX PROVIDED [%d], IS NOT IN LIMITS  limit[%d]",
            db_indx,
            MAX_KQ_ENTRIES));
    }

    return status;

}

/*******************************************************************************
 *
 *  Function Name : KH_KQDB_GenerateHandle
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS KH_KQDB_GetCurrentKeyQualifier(KEY_QUALIFIER* pKey_qual)
{
    STATUS status = NOT_OK;

    status = KH_KQDB_GetKeyQualifierDataFromHandle(g_current_handle, pKey_qual);

    return status;
}

/*******************************************************************************
 *
 *  Function Name : KH_KQDB_GenerateHandle
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS KH_KQDB_GetKeyQualifierAtIndex(ULONG db_indx, KEY_QUALIFIER* pKey_qual)
{
    STATUS status = NOT_OK;

    if(IS_DB_INDEX_IN_LIMIT(db_indx))
    {
        KH_KQDB_CopyKeyQualifierEntry(&g_KeyQualifierDB[db_indx].key_qual, pKey_qual);
        status = OK;
    }
    else
    {
        KEYHANDLING_DBG((
            CORE_SEVERITY_NONE, INS_FILE_LINE,
            "KH_KQDB_GetKeyQualifierAtIndex",
            "CRITICAL: DB INDEX PROVIDED [%d], IS NOT IN LIMITS  limit[%d]",
            db_indx,
            MAX_KQ_ENTRIES));
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : KH_KQDB_GenerateHandle
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
/*This fucntion returns the actual pointer in the KQ DB. The caller function should be protected
using mutex lock/mutex unlock*/
STATUS KH_KQDB_GetDBEntryFromHandle(ULONG kq_handle, KEY_QUALIFIER_DB_ENTRY** ppdb_entry)
{
    ULONG db_indx = 0;
    STATUS status = NOT_OK;

    db_indx = (kq_handle & ~KH_KQDBINDX_MASK) >> KH_KQDBINDX_SHIFT;

    if(IS_DB_INDEX_IN_LIMIT(db_indx)
        && IS_HANDLE_MATCHED(kq_handle, g_KeyQualifierDB[db_indx].handle))
    {
        *ppdb_entry = &g_KeyQualifierDB[db_indx];
        status = OK;
    }
    else
    {
        KEYHANDLING_DBG((
            CORE_SEVERITY_NONE, INS_FILE_LINE,
            "KH_KQDB_GetDBEntryFromHandle",
            "CRITICAL: DB INDEX PROVIDED [%d], IS NOT IN LIMITS  limit[%d]",
            db_indx,
            MAX_KQ_ENTRIES));
    }
    return status;
}

/*******************************************************************************
 *
 *  Function Name : KH_KQDB_GenerateHandle
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
/*This fucntion returns the actual pointer in the KQ DB. The caller function should be protected
using mutex lock/mutex unlock*/
STATUS KH_KQDB_GetDBEntryFromIndex(ULONG db_indx, KEY_QUALIFIER_DB_ENTRY** ppdb_entry)
{
    STATUS status = NOT_OK;

    if(IS_DB_INDEX_IN_LIMIT(db_indx))
    {
        *ppdb_entry = &g_KeyQualifierDB[db_indx];
        status = OK;
    }
    else
    {
        KEYHANDLING_DBG((
            CORE_SEVERITY_NONE, INS_FILE_LINE,
            "KH_KQDB_GetDBEntryFromIndex",
            "CRITICAL: DB INDEX PROVIDED [%d], IS NOT IN LIMITS  limit[%d]",
            db_indx,
            MAX_KQ_ENTRIES));
    }
    return status;
}

/*********************************KEY QUALIFIER DB RELATED FUCNTIONS-------> END*********/





/*******************************************************************************
 *
 *  Function Name : KH_KQDB_GenerateHandle
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
void KH_UpdateKeyUpDownInformationAtOldSlotinDB(ULONG new_handle, ULONG event, void *payload)
{
    KEY_QUALIFIER_DB_ENTRY* pdb_entry = NULL;
    STATUS status = NOT_OK;
    ULONG db_indx = KH_INVALID_DBINDX;
    PL_KEY_HCI* pPayload_key_hci = NULL;

    KeyQualifierDB_Lock();

    db_indx = KH_KQDB_GetDBIndexFromHandle(new_handle);

    status = KH_KQDB_GetDBEntryFromIndex(db_indx, &pdb_entry);

    if(status == OK)
    {
        pdb_entry->key_qual.keyPressedCount++;
        pdb_entry->key_qual.keyLastReportTime = OSTimeGet();
        pdb_entry->key_qual.isKeyReleased = TRUE;
        if(NULL != payload)
        {
            pPayload_key_hci = (PL_KEY_HCI* )payload;
            pdb_entry->key_qual.keySource = pPayload_key_hci->input_source;
        }

        KH_PrintKQEntry(pdb_entry);
    }

    KeyQualifierDB_UnLock();
}



/*******************************************************************************
 *
 *  Function Name : KH_KQDB_GenerateHandle
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
void KH_UpdateKeyUpDownInformationAtNewSlotinDB(ULONG new_handle, ULONG event, void *payload)
{
    KEY_QUALIFIER_DB_ENTRY* pdb_entry = NULL;
    STATUS status = NOT_OK;
    ULONG db_indx = KH_INVALID_DBINDX;
    PL_KEY_HCI* pPayload_key_hci = NULL;

    KeyQualifierDB_Lock();

    db_indx = KH_KQDB_GetDBIndexFromHandle(new_handle);

    status = KH_KQDB_GetDBEntryFromIndex(db_indx, &pdb_entry);

    if(status == OK)
    {
        pdb_entry->is_slot_used = TRUE;
        pdb_entry->is_slot_read_pending = FALSE;
        pdb_entry->handle = new_handle;
        pdb_entry->key_qual.keycode = event;
        pdb_entry->key_qual.keySource = UNKNOWN_SRC;
        pdb_entry->key_qual.keyRepeatPending = 0;
        pdb_entry->key_qual.keyTotalRepeat = 0;
        pdb_entry->key_qual.keyPressedCount = 1;
        pdb_entry->key_qual.keyReportTime = OSTimeGet();
        pdb_entry->key_qual.keyLastReportTime = pdb_entry->key_qual.keyReportTime;
        pdb_entry->key_qual.isKeyReleased = TRUE;
        if(NULL != payload)
        {
            pPayload_key_hci = (PL_KEY_HCI* )payload;
            pdb_entry->key_qual.keySource = pPayload_key_hci->input_source;
        }

        KH_PrintKQEntry(pdb_entry);
    }

    KeyQualifierDB_UnLock();
}

/*******************************************************************************
 *
 *  Function Name : KH_KQDB_GenerateHandle
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
void KH_UpdateKeyRepeatInformationinDB(ULONG cur_handle, ULONG event, void *payload)
{
    KEY_QUALIFIER_DB_ENTRY* pdb_entry = NULL;
    STATUS status = NOT_OK;
    ULONG db_indx = KH_INVALID_DBINDX;
    PL_KEY_HCI* pPayload_key_hci = NULL;

    KeyQualifierDB_Lock();

    db_indx = KH_KQDB_GetDBIndexFromHandle(cur_handle);
    status = KH_KQDB_GetDBEntryFromIndex(db_indx, &pdb_entry);
    if(OK == status)
    {
        pdb_entry->key_qual.keyRepeatPending ++;
        pdb_entry->key_qual.keyTotalRepeat ++;
        pdb_entry->key_qual.keyLastReportTime = OSTimeGet();
        if(NULL != payload)
        {
            pPayload_key_hci = (PL_KEY_HCI* )payload;
            pdb_entry->key_qual.keySource = pPayload_key_hci->input_source;
        }

        KH_PrintKQEntry(pdb_entry);
    }

    KeyQualifierDB_UnLock();
}

/*******************************************************************************
 *
 *  Function Name : KH_KQDB_GenerateHandle
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
void KH_UpdateKeyPressInformationAtNewSlotinDB(ULONG new_handle, ULONG event, void *payload)
{
    KEY_QUALIFIER_DB_ENTRY* pdb_entry = NULL;
    STATUS status = NOT_OK;
    ULONG db_indx = KH_INVALID_DBINDX;
    PL_KEY_HCI* pPayload_key_hci = NULL;

    KeyQualifierDB_Lock();

    db_indx = KH_KQDB_GetDBIndexFromHandle(new_handle);
    status = KH_KQDB_GetDBEntryFromIndex(db_indx, &pdb_entry);

    if(OK == status)
    {
        pdb_entry->is_slot_used = TRUE;
        pdb_entry->is_slot_read_pending = FALSE;
        pdb_entry->handle = new_handle;
        pdb_entry->key_qual.keycode = event;
        pdb_entry->key_qual.keySource = UNKNOWN_SRC;
        pdb_entry->key_qual.keyRepeatPending = 0;
        pdb_entry->key_qual.keyTotalRepeat = 0;
        pdb_entry->key_qual.keyPressedCount = 1;
        pdb_entry->key_qual.keyReportTime = OSTimeGet();
        pdb_entry->key_qual.keyLastReportTime = pdb_entry->key_qual.keyReportTime;
        pdb_entry->key_qual.isKeyReleased = FALSE;
        if(NULL != payload)
        {
            pPayload_key_hci = (PL_KEY_HCI* )payload;
            pdb_entry->key_qual.keySource = pPayload_key_hci->input_source;
        }

        KH_PrintKQEntry(pdb_entry);
    }

    KeyQualifierDB_UnLock();
}

/*******************************************************************************
 *
 *  Function Name : KH_KQDB_GenerateHandle
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
void KH_UpdateKeyPressInformationAtOldSlotinDB(ULONG new_handle, ULONG event, void *payload)
{
    KEY_QUALIFIER_DB_ENTRY* pdb_entry = NULL;
    STATUS status = NOT_OK;
    ULONG db_indx = KH_INVALID_DBINDX;
    PL_KEY_HCI* pPayload_key_hci = NULL;

    KeyQualifierDB_Lock();

    db_indx = KH_KQDB_GetDBIndexFromHandle(new_handle);

    status = KH_KQDB_GetDBEntryFromIndex(db_indx, &pdb_entry);
    if(OK == status)
    {
        pdb_entry->key_qual.keyPressedCount++;
        pdb_entry->key_qual.keyLastReportTime = OSTimeGet();
        pdb_entry->key_qual.isKeyReleased = FALSE;
        if(NULL != payload)
        {
            pPayload_key_hci = (PL_KEY_HCI* )payload;
            pdb_entry->key_qual.keySource = pPayload_key_hci->input_source;
        }

        KH_PrintKQEntry(pdb_entry);
    }

    KeyQualifierDB_UnLock();
}

/*******************************************************************************
 *
 *  Function Name : KH_KQDB_GenerateHandle
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
void KH_UpdateKeyReleaseInformationinDB(ULONG cur_handle, ULONG event, void *payload)
{
    KEY_QUALIFIER_DB_ENTRY* pdb_entry = NULL;
    STATUS status = NOT_OK;
    ULONG db_indx = KH_INVALID_DBINDX;
    PL_KEY_HCI* pPayload_key_hci = NULL;

    KeyQualifierDB_Lock();

    db_indx = KH_KQDB_GetDBIndexFromHandle(cur_handle);

    status = KH_KQDB_GetDBEntryFromIndex(db_indx, &pdb_entry);

    if(OK == status)
    {
        pdb_entry->key_qual.isKeyReleased = TRUE;
        pdb_entry->key_qual.keyLastReportTime = OSTimeGet();
        if(NULL != payload)
        {
            pPayload_key_hci = (PL_KEY_HCI* )payload;
            pdb_entry->key_qual.keySource = pPayload_key_hci->input_source;
        }

        KH_PrintKQEntry(pdb_entry);
    }

    KeyQualifierDB_UnLock();
}

/*******************************************************************************
 *
 *  Function Name : KH_KQDB_GenerateHandle
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static STATUS KH_HandleHCIkeyReleaseEventCollapsed(ULONG event, void *payload, USHORT payload_size)
{
    STATUS status = NOT_OK;
    KEY_QUALIFIER key_qual = {0};

    KEYHANDLING_DBG((
        CORE_SEVERITY_NONE, INS_FILE_LINE,
        "KH_HandleHCIkeyReleaseEventCollapsed",
        "HDI keycode:[%d] ", event));

    status = KH_KQDB_GetCurrentKeyQualifier(&key_qual);

    if((OK == status) && (key_qual.keycode == event))
    {
        KH_UpdateKeyReleaseInformationinDB(g_current_handle, event, payload);
    }
    else
    {
        KEYHANDLING_DBG((
            CORE_SEVERITY_NONE, INS_FILE_LINE,
            "KH_HandleHCIkeyReleaseEventCollapsed",
            "CRITICAL: Something is wrong: Either Keycode doesnot match "
            "OR ciuld not loacte current key qualifier status[%d]"
            "keycode at current handle:[%d], new key code[%d]",
            status,
            key_qual.keycode,
            event));
    }

    return status;
}


/*******************************************************************************
 *
 *  Function Name : KH_KQDB_GenerateHandle
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static STATUS KH_HandleHCIkeypressEventCollapsed(ULONG event, void *payload, USHORT payload_size)
{
    STATUS status = NOT_OK;
    KEY_QUALIFIER key_qual = {0};
    ULONG new_handle = 0;

    status = KH_KQDB_GetCurrentKeyQualifier(&key_qual);

    if(OK == status)
    {
        if((key_qual.keycode == event) && (key_qual.keyTotalRepeat == 0))
        {
                KEYHANDLING_DBG((
                CORE_SEVERITY_NONE, INS_FILE_LINE,
                "KH_HandleHCIkeypressEventCollapsed",
                "Update the key PRESS information in current slot"));

            KH_UpdateKeyPressInformationAtOldSlotinDB(g_current_handle, event, payload);
        }
        else
        {
            new_handle = KH_KQDB_GetNextHandle();

            g_current_handle = new_handle;

            KEYHANDLING_DBG((
                CORE_SEVERITY_NONE, INS_FILE_LINE,
                "KH_HandleHCIkeypressEventCollapsed",
                "Update the key PRESS information at new slot"));

            KH_UpdateKeyPressInformationAtNewSlotinDB(new_handle, event, payload);
        }
    }

    return status;
}


/*******************************************************************************
 *
 *  Function Name : KH_KQDB_GenerateHandle
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static STATUS KH_HandleHCIkeyRepeatEventCollapsed(ULONG event, void *payload, USHORT payload_size)
{
    STATUS status = NOT_OK;
    KEY_QUALIFIER key_qual = {0};


    status = KH_KQDB_GetCurrentKeyQualifier(&key_qual);

    if((OK == status) && (key_qual.keycode == event))
    {
        KEYHANDLING_DBG((
            CORE_SEVERITY_NONE, INS_FILE_LINE,

            "KH_HandleHCIkeyRepeatEventCollapsed",
            "Update the key REPEAT information at current slot"));

        KH_UpdateKeyRepeatInformationinDB(g_current_handle, event, payload);
    }
    else
    {
        KEYHANDLING_DBG((
            CORE_SEVERITY_NONE, INS_FILE_LINE,
            "KH_HandleHCIkeyRepeatEventCollapsed",
            "CRITICAL: Something is wrong: Either Keycode doesnot match "
            "OR ciuld not loacte current key qualifier status[%d]"
            "keycode at current handle:[%d], new key code[%d]",
            status,
            key_qual.keycode,
            event));

    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : KH_KQDB_GenerateHandle
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static STATUS KH_HandleKeyUpDownEventCollapsed(ULONG event, void *payload, USHORT payload_size)
{
    STATUS status = NOT_OK;
    KEY_QUALIFIER key_qual = {0};
    ULONG new_handle = 0;

    status = KH_KQDB_GetCurrentKeyQualifier(&key_qual);

    if((OK == status) && (key_qual.keycode == event))
    {
        KH_UpdateKeyUpDownInformationAtOldSlotinDB(g_current_handle, event, payload);
    }
    else
    {
        new_handle = KH_KQDB_GetNextHandle();

        g_current_handle = new_handle;

        KH_UpdateKeyUpDownInformationAtNewSlotinDB(new_handle, event, payload);
    }

    return status;
}


/*******************************************************************************
 *
 *  Function Name : KH_KQDB_GenerateHandle
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS KH_HandleKeysInCollapsedMode(ULONG event, void *payload, USHORT payload_size)
{
    STATUS status = NOT_OK;

    PL_KEY_HCI* pPayload_key_hci = NULL;
    KEYHANDLING_DBG((
        CORE_SEVERITY_NONE, INS_FILE_LINE,
        "KH_HandleKeysInCollapsedMode",
        "Key EVENT 0x(%x)   received Time(+%d)",
        event,
        OSTimeGet()));

    if(IS_HCI_EVENT(event))
    {
        pPayload_key_hci = (PL_KEY_HCI*)payload;

        KEYHANDLING_DBG((
            CORE_SEVERITY_NONE, INS_FILE_LINE,
            "KH_HandleKeysInCollapsedMode",
            "hci key event received"));

        if((pPayload_key_hci->key_state < KEY_MAX)
            && (KH_HCIKeyCollapsedStateHandlers[pPayload_key_hci->key_state].key_state
                                        == pPayload_key_hci->key_state))
        {
            status = KH_HCIKeyCollapsedStateHandlers[pPayload_key_hci->key_state].handlerFunc(
                                        pPayload_key_hci->key_event, payload, payload_size);
            if(status == OK)
            {
                KH_PostCollapsedKeyInfoToAPPQueue(g_current_handle, pPayload_key_hci->key_event);
            }
        }
        else
        {
            KEYHANDLING_DBG((
                CORE_SEVERITY_NONE, INS_FILE_LINE,
                "KH_HandleKeysInCollapsedMode",
                "CRITICAL: keystate not valid:[%d]",
                pPayload_key_hci->key_state));
        }
    }
    else
    {
        status = KH_HandleKeyUpDownEventCollapsed(event, payload, payload_size);
        if(status == OK)
        {
            KH_PostCollapsedKeyInfoToAPPQueue(g_current_handle, event);
        }
    }
    return status;
}


/*******************************************************************************
 *
 *  Function Name : KH_KQDB_GenerateHandle
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static STATUS KH_KeyUpDownEventInTransitionToUnCollapsed(ULONG event, void *payload, USHORT payload_size)
{

    ULONG unique_num;

    KEYHANDLING_DBG((
        CORE_SEVERITY_NONE, INS_FILE_LINE,
        "KH_KeyUpDownEventInTransitionToUnCollapsed",
        "keycode:[%d]", event));

    g_collapsed_mode_last_db_indx = KH_KQDB_GetDBIndexFromHandle(g_current_handle);
    unique_num = KH_KQDB_GetUniqueNumFromHandle(g_current_handle);

    g_current_handle = KH_KQDB_GenerateHandle(unique_num++, UNCOLLAPSED_MODE_DB_INDX);

    KEYHANDLING_DBG((
            CORE_SEVERITY_NONE, INS_FILE_LINE,
            "KH_KeyUpDownEventInTransitionToUnCollapsed",
            "Update the key UP/DOWN information at new uncollapsed slot"));

    KH_UpdateKeyUpDownInformationAtNewSlotinDB(g_current_handle, event, NULL);

    KEYHANDLING_DBG((
        CORE_SEVERITY_NONE, INS_FILE_LINE,
        "KH_KeyUpDownEventInTransitionToUnCollapsed",
        "Transition complete: collapsed mode last db index saved to [%d],"
        "Current handle updated to point to Uncollapsed slot 0x[%x]",
        g_collapsed_mode_last_db_indx,
        g_current_handle));

    return OK;
}


/*******************************************************************************
 *
 *  Function Name : KH_KQDB_GenerateHandle
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static STATUS KH_HCIKeyPressEventInTransitionToUnCollapsed(ULONG event, void *payload, USHORT payload_size)
{

    ULONG unique_num;

    KEYHANDLING_DBG((
        CORE_SEVERITY_NONE, INS_FILE_LINE,
        "KH_HCIKeyPressEventInTransitionToUnCollapsed",
        "keycode:[%d]", event));

    g_collapsed_mode_last_db_indx = KH_KQDB_GetDBIndexFromHandle(g_current_handle);
    unique_num = KH_KQDB_GetUniqueNumFromHandle(g_current_handle);

    unique_num += 1;
    g_current_handle = KH_KQDB_GenerateHandle(
                                unique_num,
                                UNCOLLAPSED_MODE_DB_INDX);

    KEYHANDLING_DBG((
            CORE_SEVERITY_NONE, INS_FILE_LINE,
            "KH_HCIKeyPressEventInTransitionToUnCollapsed",
            "Update the key PRESS information at new uncollapsed slot"));

    KH_UpdateKeyPressInformationAtNewSlotinDB(g_current_handle, event, NULL);

    KEYHANDLING_DBG((
        CORE_SEVERITY_NONE, INS_FILE_LINE,
        "KH_HCIKeyPressEventInTransitionToUnCollapsed",
        "Transition complete: collapsed mode last DB index save to 0x[%x],"
        "Current handle updated to point to Uncollapsed slot 0x[%x]",
        g_collapsed_mode_last_db_indx,
        g_current_handle));

    return OK;
}


/*******************************************************************************
 *
 *  Function Name : KH_KQDB_GenerateHandle
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static STATUS KH_HCIkeyRepeatEventInTransitionToUnCollapsed(ULONG event, void *payload, USHORT payload_size)
{
    STATUS status = NOT_OK;


    KEYHANDLING_DBG((
        CORE_SEVERITY_NONE, INS_FILE_LINE,
        "KH_HCIkeyRepeatEventInTransitionToUnCollapsed",
        "CRITICAL: Key EVENT 0x(%x)   received Time(+%ld) IS NOT HANDLED"
        "during transition of key hasndling state",
        event,
        OSTimeGet()));

    return status;
}


/*******************************************************************************
 *
 *  Function Name : KH_KQDB_GenerateHandle
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static STATUS KH_HCIkeyReleaseEventInTransitionToUnCollapsed(ULONG event, void *payload, USHORT payload_size)
{
    STATUS status = NOT_OK;


   KEYHANDLING_DBG((
        CORE_SEVERITY_NONE, INS_FILE_LINE,
        "KH_HCIkeyReleaseEventInTransitionToUnCollapsed",
        "CRITICAL: Key EVENT 0x(%x)   received Time(+%d) IS NOT HANDLED "
        "during transition of key hasndling state",
        event,
        OSTimeGet()));

    return status;
}



/*******************************************************************************
 *
 *  Function Name : KH_KQDB_GenerateHandle
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS KH_HandleKeysInTransitionToUnCollapsed(ULONG event, void *payload, USHORT payload_size)
{
    STATUS status = NOT_OK;

    PL_KEY_HCI* pPayload_key_hci = NULL;


    KEYHANDLING_DBG((
        CORE_SEVERITY_NONE, INS_FILE_LINE,
        "KH_HandleKeysInTransitionToUnCollapsed",
        "Key EVENT 0x(%x)   received Time(+%ld)",
        event,
        OSTimeGet()));

    if(IS_HCI_EVENT(event))
    {
        pPayload_key_hci = (PL_KEY_HCI*)payload;

        KEYHANDLING_DBG((
            CORE_SEVERITY_NONE, INS_FILE_LINE,
            "KH_HandleKeysInTransitionToUnCollapsed",
            "hci key event received"));

        if(KH_HCIKeyTransitionToUnCollapsedStateHandlers[pPayload_key_hci->key_state].key_state
                                        == pPayload_key_hci->key_state)
        {
            status = KH_HCIKeyTransitionToUnCollapsedStateHandlers[pPayload_key_hci->key_state].handlerFunc(
                                        pPayload_key_hci->key_event, payload, payload_size);

            if(status == OK)
            {
                KH_PostUnCollapsedKeyInfoToAPPQueue(g_current_handle,
                                                pPayload_key_hci->key_event,
                                                pPayload_key_hci->key_state);
            }
        }
        else
        {
            KEYHANDLING_DBG((
                CORE_SEVERITY_NONE, INS_FILE_LINE,
                "KH_HandleKeysInCollapsedMode",
                "CRITICAL: keystate not valid:[%d]",
                pPayload_key_hci->key_state));
        }
    }
    else
    {
        status = KH_KeyUpDownEventInTransitionToUnCollapsed(event, payload, payload_size);
        if(status == OK)
        {
            /*Simulte 2 events for one event*/
            KH_PostUnCollapsedKeyInfoToAPPQueue(g_current_handle,
                                                event,
                                                KEY_DOWN);

            KH_PostUnCollapsedKeyInfoToAPPQueue(g_current_handle,
                                                event,
                                                KEY_UP);
        }
    }
    return status;
}

/*******************************************************************************
 *
 *  Function Name : KH_KQDB_GenerateHandle
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static STATUS KH_HandleKeyUpDownEventUnCollapsed(ULONG event, void *payload, USHORT payload_size)
{
    STATUS status = NOT_OK;
    KEY_QUALIFIER key_qual = {0};


    status = KH_KQDB_GetCurrentKeyQualifier(&key_qual);

    if(OK == status)
    {
        KH_UpdateKeyUpDownInformationAtNewSlotinDB(g_current_handle, event, NULL);
    }

    return status;
}


/*******************************************************************************
 *
 *  Function Name : KH_KQDB_GenerateHandle
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static STATUS KH_HandleHCIkeypressEventUncollapsed(ULONG event, void *payload, USHORT payload_size)
{
    STATUS status = NOT_OK;
    KEY_QUALIFIER key_qual = {0};

    /*Get previous key info at the uncollapsed DBINdex*/
    status = KH_KQDB_GetKeyQualifierAtIndex(UNCOLLAPSED_MODE_DB_INDX, &key_qual);

    if(OK == status)
    {
        KH_UpdateKeyPressInformationAtNewSlotinDB(g_current_handle, event, NULL);
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : KH_KQDB_GenerateHandle
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static STATUS KH_HandleHCIkeyRepeatEventUncollapsed(ULONG event, void *payload, USHORT payload_size)
{
    STATUS status = NOT_OK;
    KEY_QUALIFIER key_qual = {0};


    /*Get previous key info at the uncollapsed DBINdex*/
    status = KH_KQDB_GetKeyQualifierAtIndex(UNCOLLAPSED_MODE_DB_INDX, &key_qual);

    if((OK == status) && (key_qual.keycode == event))
    {
        KH_UpdateKeyRepeatInformationinDB(g_current_handle, event, NULL);
    }
    else
    {
        KEYHANDLING_DBG((
            CORE_SEVERITY_NONE, INS_FILE_LINE,
            "KH_HandleHCIkeyRepeatEventUncollapsed",
            "CRITICAL: Key RELEASE RECEIVED FOR HCI EVENT (%d) without the key press state",
            event));
    }
    return status;
}

/*******************************************************************************
 *
 *  Function Name : KH_KQDB_GenerateHandle
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static STATUS KH_HandleHCIkeyReleaseEventUncollapsed(ULONG event, void *payload, USHORT payload_size)
{
    STATUS status = NOT_OK;
    KEY_QUALIFIER key_qual = {0};


    /*Get previous key info at the uncollapsed DBINdex*/
    status = KH_KQDB_GetKeyQualifierAtIndex(UNCOLLAPSED_MODE_DB_INDX, &key_qual);

    if((OK == status) && (key_qual.keycode == event))
    {
        KH_UpdateKeyReleaseInformationinDB(g_current_handle, event, NULL);
    }
    else
    {
        KEYHANDLING_DBG((
            CORE_SEVERITY_NONE, INS_FILE_LINE,
            "KH_HandleHCIkeyReleaseEventUncollapsed",
            "CRITICAL: Key RELEASE RECEIVED FOR HCI EVENT (%d) without the key press state",
            event));
    }
    return status;
}

/*******************************************************************************
 *
 *  Function Name : KH_KQDB_GenerateHandle
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS KH_HandleKeysInUnCollapsedMode(ULONG event, void *payload, USHORT payload_size)
{
    STATUS status = NOT_OK;
    PL_KEY_HCI* pPayload_key_hci = NULL;

    if(IS_HCI_EVENT(event))
    {
        pPayload_key_hci = (PL_KEY_HCI*)payload;

        if(KH_HCIKeyUnCollapsedStateHandlers[pPayload_key_hci->key_state].key_state
                                        == pPayload_key_hci->key_state)
        {
            status = KH_HCIKeyUnCollapsedStateHandlers[pPayload_key_hci->key_state].handlerFunc(
                                        pPayload_key_hci->key_event, payload, payload_size);

            if(status == OK)
            {
                KH_PostUnCollapsedKeyInfoToAPPQueue(g_current_handle, pPayload_key_hci->key_event, pPayload_key_hci->key_state);
            }
        }
        else
        {
            KEYHANDLING_DBG((
                CORE_SEVERITY_NONE, INS_FILE_LINE,
                "KH_HandleKeysInUnCollapsedMode",
                "CRITICAL: Key STATE RECEIVED [%d] FOR HCI EVENT (%d) doesnot have the handler",
                pPayload_key_hci->key_event,
                pPayload_key_hci->key_state));
        }
    }
    else
    {
        status = KH_HandleKeyUpDownEventUnCollapsed(event, payload, payload_size);
        if(status == OK)
        {
            /*Simulte 2 events for one event*/
            KH_PostUnCollapsedKeyInfoToAPPQueue(g_current_handle,
                                                event,
                                                KEY_DOWN);

            KH_PostUnCollapsedKeyInfoToAPPQueue(g_current_handle,
                                                event,
                                                KEY_UP);
        }
    }
    return status;
}

/*************TRANSITION TO COLLAPSED EVENT HANDLERS --------------->*/
/*******************************************************************************
 *
 *  Function Name : KH_KQDB_GenerateHandle
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static STATUS KH_KeyUpDownEventInTransitionToCollapsed(ULONG event, void *payload, USHORT payload_size)
{
    STATUS status = NOT_OK;
    ULONG new_handle = 0;

    KEYHANDLING_DBG((
        CORE_SEVERITY_NONE, INS_FILE_LINE,
        "KH_KeyUpDownEventInTransitionToCollapsed",
        "keycode:[%d]", event));

    g_current_handle = KH_KQDB_GenerateHandle(
                                KH_KQDB_GetUniqueNumFromHandle(g_current_handle),
                                g_collapsed_mode_last_db_indx);

    new_handle = KH_KQDB_GetNextHandle();

    if(KH_INVALID_HANDLE != new_handle)
    {
        g_current_handle = new_handle;

        KEYHANDLING_DBG((
            CORE_SEVERITY_NONE, INS_FILE_LINE,
            "KH_KeyUpDownEventInTransitionToCollapsed",
            "Transition complete to collapsed mode from saved dbindex [%d] to new handle[%x]",
            g_collapsed_mode_last_db_indx,
            g_current_handle));

        KH_UpdateKeyUpDownInformationAtNewSlotinDB(new_handle, event, payload);

        status = OK;
    }
    else
    {
        KEYHANDLING_DBG((
            CORE_SEVERITY_NONE, INS_FILE_LINE,
            "KH_KeyUpDownEventInTransitionToCollapsed",
            "FATAL: NEW HANDLE GENERATED IS NOT VALID 0x[%x]", new_handle));
    }
    return status;
}

/*******************************************************************************
 *
 *  Function Name : KH_KQDB_GetDBIndexFromHandle
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static STATUS KH_HCIKeyPressEventInTransitionToCollapsed(ULONG event, void *payload, USHORT payload_size)
{
    STATUS status = NOT_OK;
    ULONG new_handle = 0;

    KEYHANDLING_DBG((
        CORE_SEVERITY_NONE, INS_FILE_LINE,
        "KH_HCIKeyPressEventInTransitionToCollapsed",
        "keycode:0x[%x]", event));

    g_current_handle = KH_KQDB_GenerateHandle(
                                KH_KQDB_GetUniqueNumFromHandle(g_current_handle),
                                g_collapsed_mode_last_db_indx);

    new_handle = KH_KQDB_GetNextHandle();

    if(KH_INVALID_HANDLE != new_handle)
    {
        g_current_handle = new_handle;

        KEYHANDLING_DBG((
            CORE_SEVERITY_NONE, INS_FILE_LINE,
            "KH_HCIKeyPressEventInTransitionToCollapsed",
            "Transition complete to collapsed mode from saved last DB index [%d] to new handle[%x]",
            g_collapsed_mode_last_db_indx,
            g_current_handle));

        KH_UpdateKeyPressInformationAtNewSlotinDB(new_handle, event, payload);

        status = OK;
    }
    else
    {
        KEYHANDLING_DBG((
            CORE_SEVERITY_NONE, INS_FILE_LINE,
            "KH_HCIKeyPressEventInTransitionToCollapsed",
            "CRITICAL: nEW HANDLE GENERATED IS NOT VALID 0x[%x]", new_handle));
    }

    return status;
}


/*******************************************************************************
 *
 *  Function Name : KH_KQDB_GetDBIndexFromHandle
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static STATUS KH_HCIkeyRepeatEventInTransitionToCollapsed(ULONG event, void *payload, USHORT payload_size)
{
    STATUS status = NOT_OK;

    KEYHANDLING_DBG((
        CORE_SEVERITY_NONE, INS_FILE_LINE,
        "KH_HCIkeyRepeatEventInTransitionToCollapsed",
        "CRITICAL: Key EVENT 0x(%x)   received Time(+%ld) IS NOT HANDLED"
        "during transition of key hasndling state",
        event,
        OSTimeGet()));

    return status;
}

/*******************************************************************************
 *
 *  Function Name : KH_KQDB_GetDBIndexFromHandle
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static STATUS KH_HCIkeyReleaseEventInTransitionToCollapsed(ULONG event, void *payload, USHORT payload_size)
{
    STATUS status = NOT_OK;

    KEYHANDLING_DBG((
        CORE_SEVERITY_NONE, INS_FILE_LINE,
        "KH_HCIkeyReleaseEventInTransitionToCollapsed",
        "CRITICAL: Key EVENT 0x(%x)  received Time(+%ld) IS NOT HANDLED "
        "during transition of key hasndling state",
        event,
        OSTimeGet()));

    return status;
}

/*******************************************************************************
 *
 *  Function Name : KH_KQDB_GetDBIndexFromHandle
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS KH_HandleKeysInTransitionToCollapsed(ULONG event, void *payload, USHORT payload_size)
{
    STATUS status = NOT_OK;

    PL_KEY_HCI* pPayload_key_hci = NULL;

    KEYHANDLING_DBG((
        CORE_SEVERITY_NONE, INS_FILE_LINE,
        "KH_HandleKeysInTransitionToCollapsed",
        "Key EVENT 0x(%x)  received Time(+%d)",
        event,
        OSTimeGet()));

    if(IS_HCI_EVENT(event))
    {
        pPayload_key_hci = (PL_KEY_HCI*)payload;

        KEYHANDLING_DBG((
            CORE_SEVERITY_NONE, INS_FILE_LINE,
            "KH_HandleKeysInTransitionToCollapsed",
            "hci key event received"));

        if(KH_HCIKeyTransitionToCollapsedStateHandlers[pPayload_key_hci->key_state].key_state
                                        == pPayload_key_hci->key_state)
        {
            status = KH_HCIKeyTransitionToCollapsedStateHandlers[pPayload_key_hci->key_state].handlerFunc(
                                        pPayload_key_hci->key_event, payload, payload_size);

            if(status == OK)
            {
                KH_PostCollapsedKeyInfoToAPPQueue(g_current_handle, pPayload_key_hci->key_event);
            }
        }
        else
        {
            KEYHANDLING_DBG((
                CORE_SEVERITY_NONE, INS_FILE_LINE,
                "KH_HandleKeysInTransitionToCollapsed",
                "hci key event state received [%d] doesnot have any ahndler",
                pPayload_key_hci->key_state));
        }
    }
    else
    {
        status = KH_KeyUpDownEventInTransitionToCollapsed(event, payload, payload_size);
        if(status == OK)
        {
            KH_PostCollapsedKeyInfoToAPPQueue(g_current_handle, event);
        }
    }
    return status;
}


/*******************************************************************************
 *
 *  Function Name : KH_KQDB_GetDBIndexFromHandle
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static STATUS KH_HandleFrontPanelGroupKeyEvent(ULONG event, void *payload, USHORT payload_size)
{
    STATUS status = NOT_OK;
    USHORT key_indx;
    HDI_PL_FP_KEY_GROUP *hdi_key_group = NULL;
    PL_KEY_ADVANCE key_pl = {0};

    hdi_key_group = (HDI_PL_FP_KEY_GROUP*)payload;

    for (key_indx = 0; key_indx < (hdi_key_group->num_keys) ; key_indx++)
    {
        if ((hdi_key_group->event_name[key_indx] != 0) && (key_indx < MAX_NUM_FP_GROUP_KEYS))
        {
            (void)KH_HdiKeyToApiKey(hdi_key_group->event_name[key_indx],
                           &key_pl.key_info.pl_key_fp_multi.key[key_indx]);

#if defined (PRINT_KEYS) || defined (CORE_IEX_DBG)
            KH_PrintKeys(hdi_key_group->event_name[key_indx], KEY_STATUS_COMPLETE);
#endif
        }
        else
        {
            break;
        }
    }

    key_pl.pl_type = KEY_PAYLOAD_TYPE_KEY_FP_GROUP;

    key_pl.key_info.pl_key_fp_multi.num_keys = key_indx;
    key_pl.key_info.pl_key_fp_multi.time     = OSTimeGet(); /* record time of key press */

    status = OSQEasyPost(&key_pl, sizeof(key_pl),
                             APP_EV_QUEUE, OSGetTaskID(), APP_TASK,
                             EV_FP_KEY_MULTI);
    KEYHANDLING_DBG((
        CORE_SEVERITY_NONE, INS_FILE_LINE,
        "KH_HandleFrontPanelGroupKeyEvent",
        "Event posted to APP: payload is Front panel group; num_keys [%x]", key_indx));

    return status;
}


/*******************************************************************************
 *
 *  Function Name : KH_KQDB_GetDBIndexFromHandle
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static STATUS KH_PostUnCollapsedKeyInfoToAPPQueue(ULONG handle, ULONG actual_key_event, ULONG key_state)
{
    KEY_QUALIFIER_DB_ENTRY* pdb_entry = NULL;
    STATUS status = NOT_OK;
    ULONG api_key;
    PL_KEY_ADVANCE key_pl = {0};
    ULONG db_indx = KH_INVALID_DBINDX;

    KeyQualifierDB_Lock();

    db_indx = KH_KQDB_GetDBIndexFromHandle(handle);

    status = KH_KQDB_GetDBEntryFromIndex(db_indx, &pdb_entry);
    if(OK == status)
    {
        pdb_entry->is_slot_read_pending = FALSE;

        status = KH_HdiKeyToApiKey(actual_key_event, &api_key);
        if(status == OK)
        {
            key_pl.pl_type = KEY_PAYLOAD_TYPE_KEY_UNCOLLAPSED;
            key_pl.key_info.pl_key_uncollapsed.input_source = pdb_entry->key_qual.keySource;
            key_pl.key_info.pl_key_uncollapsed.key_event = api_key;
            key_pl.key_info.pl_key_uncollapsed.key_state = key_state;
            key_pl.key_info.pl_key_uncollapsed.no_of_repeats = pdb_entry->key_qual.keyTotalRepeat;
            key_pl.key_info.pl_key_uncollapsed.time = pdb_entry->key_qual.keyLastReportTime;

            status = OSQEasyPost(&key_pl, sizeof(key_pl), APP_EV_QUEUE,
                             OSGetTaskID(), APP_TASK, api_key);

            KEYHANDLING_DBG((
                CORE_SEVERITY_NONE, INS_FILE_LINE,
                "KH_PostUnCollapsedKeyInfoToAPPQueue",
                "Event posted to APP: payload is UnCollapsed; key_event [%x]", api_key));
        }
    }

    KeyQualifierDB_UnLock();

    return status;
}


/*******************************************************************************
 *
 *  Function Name : KH_KQDB_GetDBIndexFromHandle
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static STATUS KH_PostCollapsedKeyInfoToAPPQueue(ULONG handle, ULONG actual_key_event)
{
    KEY_QUALIFIER_DB_ENTRY* pdb_entry = NULL;
    STATUS status = NOT_OK;
    ULONG api_key;
    PL_KEY_ADVANCE key_pl = {0};
    ULONG db_indx = KH_INVALID_DBINDX;

    KeyQualifierDB_Lock();

    db_indx = KH_KQDB_GetDBIndexFromHandle(handle);

    status = KH_KQDB_GetDBEntryFromIndex(db_indx, &pdb_entry);

    if(OK == status)
    {
        if(pdb_entry->is_slot_read_pending == FALSE)
        {
           status = KH_HdiKeyToApiKey(actual_key_event, &api_key);
           if(status == OK)
           {
               key_pl.pl_type = KEY_PAYLOAD_TYPE_KEY_COLLAPSED;
               key_pl.key_info.pl_key_collapsed.kq_handle = handle;

               status = OSQEasyPost(&key_pl, sizeof(key_pl), APP_EV_QUEUE,
                                 OSGetTaskID(), APP_TASK, api_key);
               if(OK == status)
               {
                    pdb_entry->is_slot_read_pending = TRUE;
               }
               else
               {
                   KEYHANDLING_DBG((
                       CORE_SEVERITY_NONE, INS_FILE_LINE,
                       "KH_PostCollapsedKeyInfoToAPPQueue",
                       "CRITICAL: OSQEasyPost() failed ; status [0x%X] ",
                       status));
               }
			   #ifdef FEATURE_MTBF_SUPPORT
					APISetFrontPanelIndicator(INDICATOR_COMMAND,g_command_led_indicator_status);
			   #endif
               KEYHANDLING_DBG((
                   CORE_SEVERITY_NONE, INS_FILE_LINE,
                   "KH_PostCollapsedKeyInfoToAPPQueue",
                   "Event posted to APP: payload is Colalpsed; status [%d], handle [%x]", status, handle));
           }
        }
    }

    KeyQualifierDB_UnLock();

    return status;

}



/*******************************************************************************
 *
 *  Function Name : KH_KQDB_GetDBIndexFromHandle
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS KH_ChangekeyHandlingMode(KEY_HANDLING_MODE new_mode)
{
    if(new_mode != g_key_handling_mode)
    {
        KeyQualifierDB_Lock();

        g_key_handling_mode = new_mode;

        KeyQualifierDB_UnLock();
    }
    else
    {
        KEYHANDLING_DBG((
                CORE_SEVERITY_NONE, INS_FILE_LINE,
                "KH_ChangekeyHandlingMode",
                "WARNING: NEW KEY HANDLING MODE [%d] is either invlaid or is same as old mode"
                "WOULD continbue to work in the existing mode [%d]",
                new_mode,
                g_key_handling_mode));
    }

    return OK;
}

/*******************************************************************************
 *
 *  Function Name : KH_KQDB_GetDBIndexFromHandle
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
KEY_HANDLING_MODE KH_GetCurrentKeyHandlingMode(void)
{
    return g_key_handling_mode;
}

/*******************************************************************************
 *
 *  Function Name : KH_KQDB_GetDBIndexFromHandle
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS KH_GetKeyInfoFromHandle (
                        ULONG key_handle,
                        KEY_QUALIFIER* pkey_info)
{
    KEY_QUALIFIER_DB_ENTRY* pDB_entry = NULL;
    STATUS status = NOT_OK;
    ULONG api_key;

    KeyQualifierDB_Lock();

    if(OK == KH_KQDB_GetDBEntryFromHandle(key_handle, &pDB_entry))
    {
        if(pDB_entry)
        {
            memcpy(pkey_info, &pDB_entry->key_qual, sizeof(KEY_QUALIFIER));

            status = KH_HdiKeyToApiKey(pkey_info->keycode, &api_key);

            if(status == OK)
            {
                pkey_info->keycode = api_key;

                KEYHANDLING_DBG((
                        CORE_SEVERITY_NONE, INS_FILE_LINE,
                        "KH_GetKeyInfoFromHandle",
                        "APP reading the key information at hadnle 0x[%x], keycode present 0x[%x]",
                        key_handle,
                        api_key));

                /*Updte the Db entry member now; Slot has eeen read*/
                pDB_entry->is_slot_read_pending = FALSE;
                pDB_entry->key_qual.keyRepeatPending = 0;
                pDB_entry->key_qual.keyPressedCount = 0;
            }
        }
    }

    KeyQualifierDB_UnLock();
    return status;
}

/*******************************************************************************
 *
 *  Function Name : KH_KQDB_GetDBIndexFromHandle
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static KEY_HANDLING_INTERNAL_STATE KH_GetKeyHandlingInternalState()
{
    ULONG db_indx = 0;
    KEY_HANDLING_INTERNAL_STATE int_state = KEY_HANDLING_INTERNAL_STATE_NONE;

    if(g_current_handle == KH_INVALID_HANDLE)
    {
        /*This needs protction because key handling mode can be changes anytime by APP task*/
        KeyQualifierDB_Lock();

        if(g_key_handling_mode == KEY_HANDLING_MODE_UNCOLLAPSED)
        {
            int_state = KEY_HANDLING_INTERNAL_STATE_TRANSITION_TO_UNCOLLAPSED;
        }
        else
        {
            int_state =  KEY_HANDLING_INTERNAL_STATE_TRANSITION_TO_COLLAPSED;
        }

        g_current_handle = 0;
        g_collapsed_mode_last_db_indx = 0;

        KeyQualifierDB_UnLock();
    }
    else
    {
        db_indx = KH_KQDB_GetDBIndexFromHandle(g_current_handle);

        /*This needs protction because key handling mode can be changes anytime by APP task*/
        KeyQualifierDB_Lock();

        if(IS_DB_INDEX_BELONGS_UNCOLLAPSED(db_indx))
        {
            if(g_key_handling_mode == KEY_HANDLING_MODE_UNCOLLAPSED)
            {
                int_state = KEY_HANDLING_INTERNAL_STATE_UNCOLLAPSED;
            }
            else
            {
                int_state =  KEY_HANDLING_INTERNAL_STATE_TRANSITION_TO_COLLAPSED;
            }
        }
        else if(IS_DB_INDEX_BELONGS_COLLAPSED(db_indx))
        {
            if(g_key_handling_mode == KEY_HANDLING_MODE_COLLAPSED)
            {
                int_state = KEY_HANDLING_INTERNAL_STATE_COLLAPSED;
            }
            else
            {
                int_state = KEY_HANDLING_INTERNAL_STATE_TRANSITION_TO_UNCOLLAPSED;
            }
        }
        else
        {
            KEYHANDLING_DBG((
                CORE_SEVERITY_NONE, INS_FILE_LINE,
                "KH_GetKeyHandlingInternalState",
                "CRITICAL: DBINDEX [%d]as got from current handle [%x] not valid",
                db_indx,
                g_current_handle));
        }
        KeyQualifierDB_UnLock();
    }

    return int_state;
}

/*******************************************************************************
 *
 *  Function Name : KH_KQDB_GetDBIndexFromHandle
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static ULONG KH_ExtractKeyEvent(ULONG event, void *payload, USHORT payload_size)
{
    PL_KEY_HCI*  pPaylaod_key_hci = NULL;
    ULONG actual_key_event;

    if(event == HDI_EV_KEY_HCI)
    {
        pPaylaod_key_hci = (PL_KEY_HCI*)payload;
        actual_key_event = pPaylaod_key_hci->key_event;
    }
    else
    {
        actual_key_event = event;
    }

    return actual_key_event;
}

#ifdef ENABLE_LONG_KEY_PRESS_BEHAVIOR
/*******************************************************************************
 *
 *  Function Name : KH_PopulateLongKeyPressConfig
 *  Description   : Reads the long key configuration from client config
 *                  and updates the global structure
 *
 *  Parameters    : NONE
 *  Changes       :
 *  Returns       : NONE
 *
 ******************************************************************************/
void KH_PopulateLongKeyPressConfig(void)
{
    STATUS status = NOT_OK;
    ULONG duration = 0;
    USHORT no_of_keys = 0;
    LONG_KEY_ACTION_INFO *key_action_info = NULL;

    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"KH_PopulateRepeatKeyConfig","Entry ..!!"));

    status = CLIENT_GetLongKeyPressConfig(&key_action_info, &no_of_keys);

    if (status != OK)
    {
        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"KH_PopulateLongKeyPressConfig","Client configuration for long key handlers not found"));
    }
    else
    {
        f_long_key_config.key_action_info = key_action_info;
        f_long_key_config.no_of_keys = no_of_keys;

        status = CLIENT_GetLongKeyPressDuration(&duration);

        if (status != OK)
        {
            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"KH_PopulateLongKeyPressConfig","Client configuration for long key duration not found"));
            f_long_key_config.duration = DEFAULT_LONG_KEY_DURATION * NUMBER_OF_OS_TICKS_PER_SECOND;
        }
        else
        {
            f_long_key_config.duration = duration * NUMBER_OF_OS_TICKS_PER_SECOND;
        }

    }

    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"KH_PopulateLongKeyPressConfig","Exit ..!!"));
}

/*******************************************************************************
 *
 *  Function Name : KH_ActionHandleReboot
 *  Description   : Reboots the STB
 *
 *  Parameters    : void
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS  KH_ActionHandleReboot(void)
{
    STATUS status = OK;
    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"KH_ActionHandleReboot","Entry ..!!"));

    HDIResetSTB();

    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"KH_ActionHandleReboot","Exit ..!!"));
    return status;
}

/*******************************************************************************
 *
 *  Function Name : KH_SearchKeyInConfigList
 *  Description   : Finds if the input key event is present in the configured
 *                  long key list and provides the corresponding action id
 *
 *  Parameters    : Input - key event , output - Pointer to the action index
 *  Changes       :
 *  Returns       : TRUE if match found , FALSE otherwise
 *
 ******************************************************************************/
static BOOLEAN KH_SearchKeyInConfigList(ULONG key, ULONG *index)
{
    int ind = 0;
    BOOLEAN match_found = FALSE;

    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"KH_SearchKeyInConfigList","Entry ..!!"));

    if ((index != NULL) && (f_long_key_config.key_action_info != NULL))
    {
        for(ind=0; ind < f_long_key_config.no_of_keys; ind++)
        {
            if (key == f_long_key_config.key_action_info[ind].key)
            {
                match_found = TRUE;
                *index = ind;
                break;
            }
        }
        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"KH_SearchKeyInConfigList","Action_idx = %d match result %d\n",*index, match_found));
    }

    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"KH_SearchKeyInConfigList","Exit ..!!"));
    return match_found;
}

/*******************************************************************************
 *
 *  Function Name : KH_PerformAction
 *  Description   : Invokes the corresponding action for the action id
 *
 *  Parameters    : NONE
 *  Changes       :
 *  Returns       : NONE
 *
 ******************************************************************************/
static STATUS KH_HandleLongKeyPress()
{
    LONG_KEY_ACTION_HANDLER action_handler = NULL;
    STATUS status = NOT_OK;
    USHORT index=0;

    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"KH_HandleLongKeyPress","Entry !! "));

    for(index=0; index < (sizeof(f_long_key_handler)/sizeof(LONG_KEY_HANDLER)); index++)
    {
        if(f_long_key_handler[index].action == f_long_key_press_info.action)
        {
            action_handler = f_long_key_handler[index].handler;

            if (action_handler != NULL)
            {
                CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"KH_HandleLongKeyPress","Invoking the Action handler for action id [%d]",f_long_key_press_info.action));
                status = action_handler();
            }
        }
    }

    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"KH_HandleLongKeyPress","Exit !! "));
    return status;
}
/*******************************************************************************
 *
 *  Function Name : KH_HandleLongKeyPressBehavior
 *  Description   : Identifies if one of the keys from configured list is
 *                  pressed and hold for long time and invokes corresponding action
 *
 *  Parameters    : key event , payload & payload size
 *  Changes       :
 *  Returns       : NONE
 *
 ******************************************************************************/
static void KH_HandleLongKeyPressBehavior(ULONG event, void *payload, USHORT payload_size)
{
    PL_KEY_HCI*  pPaylaod_key_hci=NULL;
    ULONG key=0, time_diff=0, action_index=0;
    STATUS status = NOT_OK;

    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"KH_HandleLongKeyPressBehavior","Entry !! "));

    if (payload == NULL)
    {
       /*Invalid Param */
       return;
    }

    if (event == HDI_EV_KEY_HCI)
    {
        pPaylaod_key_hci = (PL_KEY_HCI*)payload;
        key = pPaylaod_key_hci->key_event;

        switch (pPaylaod_key_hci->key_state)
        {
            case KEY_DOWN :
            {
                if (f_long_key_press_info.hdi_key != 0)
                {
                    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"KH_HandleLongKeyPressBehavior","Multiple keys pressed...  resetting f_long_key_press_info.. "));
                    memset((LONG_KEY_PRESS_INFO*)&f_long_key_press_info, 0, sizeof(f_long_key_press_info));
                }
                else
                {
                    if (((pPaylaod_key_hci->input_source == RF_REMOTE) ||
                          (pPaylaod_key_hci->input_source == IR_REMOTE) ||
                          (pPaylaod_key_hci->input_source == FRONT_PANEL)) &&
                          (KH_SearchKeyInConfigList(key, &action_index)))
                    {
                        /* Configured long key pressed...*/

                        f_long_key_press_info.hdi_key = key;
                        f_long_key_press_info.time = OSTimeGet();
                        f_long_key_press_info.action = f_long_key_config.key_action_info[action_index].action;
                    }
                    else
                    {
                        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"KH_HandleLongKeyPressBehavior","Wrong source or key not matcing with long key list !! "));
                    }
                }
            }
            break;

            case KEY_UP :
            {
                if (key == f_long_key_press_info.hdi_key)
                {
                    time_diff = OSTimeGet() - f_long_key_press_info.time;

                    if (time_diff >= f_long_key_config.duration)
                    {
                        /* KEY_UP case..Time elapsed.. Initiating the action */
                        status = KH_HandleLongKeyPress();
                    }
                    else
                    {
                        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"KH_HandleLongKeyPressBehavior"," KEY_UP recieved before time elapsed..Resetting f_long_key_press_info"));
                        memset((LONG_KEY_PRESS_INFO*)&f_long_key_press_info, 0, sizeof(f_long_key_press_info));
                    }
                }
            }
            break;

            case KEY_REPEAT :
            {
                if (key == f_long_key_press_info.hdi_key)
                {
                    time_diff = OSTimeGet() - f_long_key_press_info.time;

                    if (time_diff > f_long_key_config.duration)
                    {
                        /* KEY_REPEAT case..Time elapsed.. Initiating the action */
                        status = KH_HandleLongKeyPress();
                    }
                }
                else
                {
                    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"KH_HandleLongKeyPressBehavior","Repeat event recieved for non-configured key...resetting f_long_key_press_info"));
                    memset((LONG_KEY_PRESS_INFO*)&f_long_key_press_info, 0, sizeof(f_long_key_press_info));
                }
            }
            break;

            default:
            {
                CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"KH_HandleLongKeyPressBehavior","Wrong Key state !! "));
            }
            break;
        }
    }
    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"KH_HandleLongKeyPressBehavior","Exit !! "));
}
#endif

/*******************************************************************************
 *
 *  Function Name : KH_KQDB_GetDBIndexFromHandle
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
KEY_STATUS KH_GetKeyStatus(ULONG event, void *payload, USHORT payload_size)
{
    PL_KEY_HCI*  pPaylaod_key_hci = NULL;
    KEY_STATUS key_status;
    static ULONG prev_key;
    static BOOLEAN is_down_received = FALSE;

    if(event == HDI_EV_KEY_HCI)
    {
        pPaylaod_key_hci = (PL_KEY_HCI*)payload;

        if((prev_key == pPaylaod_key_hci->key_event)
            && (pPaylaod_key_hci->key_state == KEY_UP)
            && (is_down_received == TRUE))
        {
            key_status = KEY_STATUS_COMPLETE;
        }

        else if(pPaylaod_key_hci->key_state == KEY_DOWN)
        {
            prev_key = pPaylaod_key_hci->key_event;
            is_down_received = TRUE;
            key_status = KEY_STATUS_UP_PENDING;
        }
        else
        {
            key_status = KEY_STATUS_UP_PENDING;
        }
    }
    else
    {
        key_status = KEY_STATUS_COMPLETE;
    }

    return key_status;
}

#else
/*******************************************************************************
 *
 *  Function Name : KH_KQDB_GetDBIndexFromHandle
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static void TestKeys(ULONG hdi_key)
{
#ifdef TEST_UPDATE_TASK
    switch(hdi_key)
    {
        case HDI_EV_IR_KEY_INTERACTIVE:
            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","Key HDI_EV_IR_KEY_INTERACTIVE "));
            IncrementRTCDate();
            break;

        case HDI_EV_IR_KEY_PRIVATE_003:
            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","Key HDI_EV_IR_KEY_PRIVATE_003 "));
            AllowTimeUpdate(TRUE);
            break;
    }
#endif /* TEST_UPDATE_TASK */
}

/*******************************************************************************
 *
 *  Function Name : HdiKeyToApiKey
 *  Description   : Mapping of HDI Key to Application Key
 *
 *  Parameters    : ULONG hdi_key
 *  Changes       :
 *  Returns       : ULONG api_key
 *
 ******************************************************************************/
static OS_STATUS HdiKeyToApiKey(ULONG hdi_key, ULONG *api_key, const UBYTE* p_key_state_string)
{
    ULONG temp_msg_ev = EV_IR_KEY;
    OS_STATUS status = OK;
#ifdef ENABLE_AUTOMATIC_KEY_POSTING
    ULONG time_in_milli_seconds = 0;
#endif
#ifdef ENABLE_API_COVERAGE_PROFILER
    static USHORT prf_index;
#endif /* ENABLE_API_COVERAGE_PROFILER */
#if defined(PRINT_KEYS) || defined (CORE_IEX_DBG)
    ULONG new_ticks, tmp1;
    static ULONG last_key_ticks = 0;

    tmp1 = OSTimeGet();                    /* copy to tmp1 so it can't change */
    new_ticks = tmp1 - last_key_ticks;        /* this even works when OSTime wraps around */
    last_key_ticks = tmp1;
#endif

#ifdef ENABLE_AUTOMATIC_KEY_POSTING

    if(hdi_key == AUTOMATIC_KEY_POST_ENABLE_KEY)
    {

#ifdef LONG_REPEAT_KEY_SUPPORT
        if(keyDown)
#endif
        {
            if(GetAutoKeyPostingState() == TRUE)
            {
                EnableAutoKeyPosting(FALSE);
                CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey", "AUTO KEY POSTING DISABLED" ));
            }
            else
            {
                EnableAutoKeyPosting(TRUE);
                CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey", "AUTO KEY POSTING ENABLED" ));
            }
        }
        return NOT_OK;
    }

    if(hdi_key == AUTOMATIC_KEY_CAPTURE_ENABLE_KEY)
    {
#ifdef LONG_REPEAT_KEY_SUPPORT
        if(keyDown)
#endif
        {
            if(GetAutoKeyCaptureState() == TRUE)
            {
                EnableAutoKeyCapture(FALSE);
            }
            else
            {
                EnableAutoKeyCapture(TRUE);
            }
        }
        return NOT_OK;
    }
#endif /* ENABLE_AUTOMATIC_KEY_POSTING */

#ifdef DEBUG_OVER_IP_USED
    if(blockIrKey == TRUE)
    {
        if(!isIpKey)
        {
            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","Sorry! IR Keys are BLOCKED currently!!!"));
            return NOT_OK;
        }
    }
#endif /* DEBUG_OVER_IP_USED */


#ifdef EITSC_FAST_LOAD_DEBUG
    if (hdi_key == HDI_EV_IR_KEY_STOP)
    {
        printSubTableCompleteDebug();
    }
#endif
#ifdef EITSC_FAST_LOAD_SECTION_DEBUG
    if (hdi_key == HDI_EV_IR_KEY_HELP)
    {
        printSectionAcquisitionDebug();
    }
#endif
    TestKeys(hdi_key);

    switch (hdi_key)
    {
        case HDI_EV_IR_KEY_STANDBY:
#if defined (CORE_IEX_DBG)
            IEX_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","HDI_EV_IR_KEY_STANDBY %s %d (+%d) ", p_key_state_string, tmp1, new_ticks));
#endif
#if defined (PRINT_KEYS)
            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","Key HDI_EV_IR_KEY_STANDBY %s  (+%d)", p_key_state_string, new_ticks));
#endif
            temp_msg_ev = EV_IR_KEY_STANDBY;
            break;
        case HDI_EV_IR_KEY_MUTE:
#if defined (CORE_IEX_DBG)
            IEX_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","HDI_EV_IR_KEY_MUTE %s %d (+%d) ", p_key_state_string, tmp1, new_ticks));
#endif
#if defined (PRINT_KEYS)
            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","Key HDI_EV_IR_KEY_MUTE %s  (+%d)", p_key_state_string, new_ticks));
#endif
            temp_msg_ev = EV_IR_KEY_MUTE;
            break;
        case HDI_EV_IR_KEY_TV:
#if defined (CORE_IEX_DBG)
            IEX_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","HDI_EV_IR_KEY_TV %s %d (+%d) ", p_key_state_string, tmp1, new_ticks));
#endif
#if defined (PRINT_KEYS)
            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","Key HDI_EV_IR_KEY_TV %s  (+%d)", p_key_state_string, new_ticks));
#endif
            temp_msg_ev = EV_IR_KEY_TV;
            break;
        case HDI_EV_IR_KEY_MENU:
#if defined (CORE_IEX_DBG)
            IEX_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","HDI_EV_IR_KEY_MENU %s %d (+%d) ", p_key_state_string, tmp1, new_ticks));
#endif
#if defined (PRINT_KEYS)
            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","Key HDI_EV_IR_KEY_MENU %s  (+%d)", p_key_state_string, new_ticks));
#endif
            temp_msg_ev = EV_IR_KEY_MENU;
            break;
        case HDI_EV_IR_KEY_MOSAIC:
#if defined (CORE_IEX_DBG)
            IEX_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","HDI_EV_IR_KEY_MOSAIC %s %d (+%d) ", p_key_state_string, tmp1, new_ticks));
#endif
#if defined (PRINT_KEYS)
            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","Key HDI_EV_IR_KEY_MOSAIC %s  (+%d)", p_key_state_string, new_ticks));
#endif
            temp_msg_ev = EV_IR_KEY_MOSAIC;
            break;
        case HDI_EV_IR_KEY_HELP:
#if defined (CORE_IEX_DBG)
            IEX_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","HDI_EV_IR_KEY_HELP %s %d (+%d) ", p_key_state_string, tmp1, new_ticks));
#endif
#if defined (PRINT_KEYS)
            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","Key HDI_EV_IR_KEY_HELP %s  (+%d)", p_key_state_string, new_ticks));
#endif
            temp_msg_ev = EV_IR_KEY_HELP;
            break;
        case HDI_EV_IR_KEY_INFO:
#if defined (CORE_IEX_DBG)
            IEX_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","HDI_EV_IR_KEY_INFO %s %d (+%d) ", p_key_state_string, tmp1, new_ticks));
#endif
#if defined (PRINT_KEYS)
            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","Key HDI_EV_IR_KEY_INFO %s  (+%d)", p_key_state_string, new_ticks));
#endif
            temp_msg_ev = EV_IR_KEY_INFO;
            break;
        case HDI_EV_IR_KEY_ZERO:
#if defined (CORE_IEX_DBG)
            IEX_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","HDI_EV_IR_KEY_ZERO %s %d (+%d) ", p_key_state_string, tmp1, new_ticks));
#endif
#if defined (PRINT_KEYS)
            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","Key HDI_EV_IR_KEY_ZERO %s  (+%d)", p_key_state_string, new_ticks));
#endif
            temp_msg_ev = EV_IR_KEY_ZERO;
            break;
        case HDI_EV_IR_KEY_ONE:
#if defined (CORE_IEX_DBG)
            IEX_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","HDI_EV_IR_KEY_ONE %s %d (+%d) ", p_key_state_string, tmp1, new_ticks));
#endif
#if defined (PRINT_KEYS)
            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","Key HDI_EV_IR_KEY_ONE %s  (+%d)", p_key_state_string, new_ticks));
#endif
            temp_msg_ev = EV_IR_KEY_ONE;
            break;
        case HDI_EV_IR_KEY_TWO:
#if defined (CORE_IEX_DBG)
            IEX_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","HDI_EV_IR_KEY_TWO %s %d (+%d) ", p_key_state_string, tmp1, new_ticks));
#endif
#if defined (PRINT_KEYS)
            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","Key HDI_EV_IR_KEY_TWO %s  (+%d)", p_key_state_string, new_ticks));
#endif
            temp_msg_ev = EV_IR_KEY_TWO;
            break;
        case HDI_EV_IR_KEY_THREE:
#if defined (CORE_IEX_DBG)
            IEX_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","HDI_EV_IR_KEY_THREE %s %d (+%d) ", p_key_state_string, tmp1, new_ticks));
#endif
#if defined (PRINT_KEYS)
            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","Key HDI_EV_IR_KEY_THREE %s  (+%d)", p_key_state_string, new_ticks));
#endif
            temp_msg_ev = EV_IR_KEY_THREE;
            break;
        case HDI_EV_IR_KEY_FOUR:
#if defined (CORE_IEX_DBG)
            IEX_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","HDI_EV_IR_KEY_FOUR %s %d (+%d) ", p_key_state_string, tmp1, new_ticks));
#endif
#if defined (PRINT_KEYS)
         CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","Key HDI_EV_IR_KEY_FOUR %s  (+%d)", p_key_state_string, new_ticks));
#endif
            temp_msg_ev = EV_IR_KEY_FOUR;
            break;
        case HDI_EV_IR_KEY_FIVE:
#if defined (CORE_IEX_DBG)
         IEX_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","HDI_EV_IR_KEY_FIVE %s %d (+%d) ", p_key_state_string, tmp1, new_ticks));
#endif
#if defined (PRINT_KEYS)
         CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","Key HDI_EV_IR_KEY_FIVE %s  (+%d)", p_key_state_string, new_ticks));
#endif
            temp_msg_ev = EV_IR_KEY_FIVE;
            break;
        case HDI_EV_IR_KEY_SIX:
#if defined (CORE_IEX_DBG)
         IEX_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","HDI_EV_IR_KEY_SIX %s %d (+%d) ", p_key_state_string, tmp1, new_ticks));
#endif
#if defined (PRINT_KEYS)
         CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","Key HDI_EV_IR_KEY_SIX %s  (+%d)", p_key_state_string, new_ticks));
#endif
            temp_msg_ev = EV_IR_KEY_SIX;
            break;
        case HDI_EV_IR_KEY_SEVEN:
#if defined (CORE_IEX_DBG)
         IEX_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","HDI_EV_IR_KEY_SEVEN %s %d (+%d) ", p_key_state_string, tmp1, new_ticks));
#endif
#if defined (PRINT_KEYS)
         CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","Key HDI_EV_IR_KEY_SEVEN %s  (+%d)", p_key_state_string, new_ticks));
#endif
            temp_msg_ev = EV_IR_KEY_SEVEN;
            break;
        case HDI_EV_IR_KEY_EIGHT:
#if defined (CORE_IEX_DBG)
         IEX_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","HDI_EV_IR_KEY_EIGHT %s %d (+%d) ", p_key_state_string, tmp1, new_ticks));
#endif
#if defined (PRINT_KEYS)
         CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","Key HDI_EV_IR_KEY_EIGHT %s  (+%d)", p_key_state_string, new_ticks));
#endif
            temp_msg_ev = EV_IR_KEY_EIGHT;
            break;
        case HDI_EV_IR_KEY_NINE:
#if defined (CORE_IEX_DBG)
         IEX_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","HDI_EV_IR_KEY_NINE %s %d (+%d) ", p_key_state_string, tmp1, new_ticks));
#endif
#if defined (PRINT_KEYS)
         CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","Key HDI_EV_IR_KEY_NINE %s  (+%d)", p_key_state_string, new_ticks));
#endif
            temp_msg_ev = EV_IR_KEY_NINE;
            break;
        case HDI_EV_IR_KEY_UP:
#if defined (CORE_IEX_DBG)
         IEX_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","HDI_EV_IR_KEY_UP %s %d (+%d) ", p_key_state_string, tmp1, new_ticks));
#endif
#if defined (PRINT_KEYS)
         CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","Key HDI_EV_IR_KEY_UP %s  (+%d)", p_key_state_string, new_ticks));
#endif
            temp_msg_ev = EV_IR_KEY_UP;
            break;
        case HDI_EV_IR_KEY_DOWN:
#if defined (CORE_IEX_DBG)
         IEX_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","HDI_EV_IR_KEY_DOWN %s %d (+%d) ", p_key_state_string, tmp1, new_ticks));
#endif
#if defined (PRINT_KEYS)
         CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","Key HDI_EV_IR_KEY_DOWN %s  (+%d)", p_key_state_string, new_ticks));
#endif
            temp_msg_ev = EV_IR_KEY_DOWN;
            break;
        case HDI_EV_IR_KEY_CHAN_UP:
#if defined (CORE_IEX_DBG)
         IEX_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","HDI_EV_IR_KEY_CHAN_UP %s %d (+%d) ", p_key_state_string, tmp1, new_ticks));
#endif
#if defined (PRINT_KEYS)
         CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","Key HDI_EV_IR_KEY_CHAN_UP %s  (+%d)", p_key_state_string, new_ticks));
#endif
            temp_msg_ev = EV_IR_KEY_CHANNEL_UP;
            break;
        case HDI_EV_IR_KEY_CHAN_DN:
#if defined (CORE_IEX_DBG)
         IEX_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","HDI_EV_IR_KEY_CHAN_DN %s %d (+%d) ", p_key_state_string, tmp1, new_ticks));
#endif
#if defined (PRINT_KEYS)
         CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","Key HDI_EV_IR_KEY_CHAN_DN %s  (+%d)", p_key_state_string, new_ticks));
#endif
            temp_msg_ev = EV_IR_KEY_CHANNEL_DN;
            break;
        case HDI_EV_IR_KEY_PLAY:
#if defined (CORE_IEX_DBG)
         IEX_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","HDI_EV_IR_KEY_PLAY %s %d (+%d) ", p_key_state_string, tmp1, new_ticks));
#endif
#if defined (PRINT_KEYS)
         CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","Key HDI_EV_IR_KEY_PLAY %s  (+%d)", p_key_state_string, new_ticks));
#endif
            temp_msg_ev = EV_IR_KEY_PLAY;
            break;
        case HDI_EV_IR_KEY_RECORD:
#if defined (CORE_IEX_DBG)
         IEX_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","HDI_EV_IR_KEY_RECORD %s %d (+%d) ", p_key_state_string, tmp1, new_ticks));
#endif
#if defined (PRINT_KEYS)
         CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","Key HDI_EV_IR_KEY_RECORD %s  (+%d)", p_key_state_string, new_ticks));
#endif
            temp_msg_ev = EV_IR_KEY_RECORD;
            break;
        case HDI_EV_IR_KEY_STOP:
#if defined (CORE_IEX_DBG)
         IEX_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","HDI_EV_IR_KEY_STOP %s %d (+%d) ", p_key_state_string, tmp1, new_ticks));
#endif
#if defined (PRINT_KEYS)
         CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","Key HDI_EV_IR_KEY_STOP %s  (+%d)", p_key_state_string, new_ticks));
#endif
            temp_msg_ev = EV_IR_KEY_STOP;
            break;
        case HDI_EV_IR_KEY_PAUSE:
#if defined (CORE_IEX_DBG)
         IEX_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","HDI_EV_IR_KEY_PAUSE %s %d (+%d) ", p_key_state_string, tmp1, new_ticks));
#endif
#if defined (PRINT_KEYS)
         CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","Key HDI_EV_IR_KEY_PAUSE %s  (+%d)", p_key_state_string, new_ticks));
#endif
            temp_msg_ev = EV_IR_KEY_PAUSE;
            break;
        case HDI_EV_IR_KEY_REWIND:
#if defined (CORE_IEX_DBG)
         IEX_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","HDI_EV_IR_KEY_REWIND %s %d (+%d) ", p_key_state_string, tmp1, new_ticks));
#endif
#if defined (PRINT_KEYS)
         CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","Key HDI_EV_IR_KEY_REWIND %s  (+%d)", p_key_state_string, new_ticks));
#endif
            temp_msg_ev = EV_IR_KEY_REWIND;
            break;
        case HDI_EV_IR_KEY_FASTFORWARD:
#if defined (CORE_IEX_DBG)
         IEX_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","HDI_EV_IR_KEY_FASTFORWARD %s %d (+%d) ", p_key_state_string, tmp1, new_ticks));
#endif
#if defined (PRINT_KEYS)
         CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","Key HDI_EV_IR_KEY_FASTFORWARD %s  (+%d)", p_key_state_string, new_ticks));
#endif
            temp_msg_ev = EV_IR_KEY_FASTFORWARD;
            break;
        case HDI_EV_IR_KEY_SKIP_REWIND:
#if defined (CORE_IEX_DBG)
         IEX_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","HDI_EV_IR_KEY_SKIP_REWIND %s %d (+%d) ", p_key_state_string, tmp1, new_ticks));
#endif
#if defined (PRINT_KEYS)
         CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","Key HDI_EV_IR_KEY_SKIP_REWIND %s  (+%d)", p_key_state_string, new_ticks));
#endif
            temp_msg_ev = EV_IR_KEY_SKIP_REWIND;
            break;
        case HDI_EV_IR_KEY_SKIP_FORWARD:
#if defined (CORE_IEX_DBG)
         IEX_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","HDI_EV_IR_KEY_SKIP_FORWARD %s %d (+%d) ", p_key_state_string, tmp1, new_ticks));
#endif
#if defined (PRINT_KEYS)
         CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","Key HDI_EV_IR_KEY_SKIP_FORWARD %s  (+%d)", p_key_state_string, new_ticks));
#endif
            temp_msg_ev = EV_IR_KEY_SKIP_FORWARD;
            break;
        case HDI_EV_IR_KEY_FACE_HAPPY:
#if defined (CORE_IEX_DBG)
         IEX_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","HDI_EV_IR_KEY_FACE_HAPPY %s %d (+%d) ", p_key_state_string, tmp1, new_ticks));
#endif
#if defined (PRINT_KEYS)
         CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","Key HDI_EV_IR_KEY_FACE_HAPPY %s  (+%d)", p_key_state_string, new_ticks));
#endif
            temp_msg_ev = EV_IR_KEY_FACE_HAPPY;
            break;
        case HDI_EV_IR_KEY_FACE_SAD:
#if defined (CORE_IEX_DBG)
         IEX_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","HDI_EV_IR_KEY_FACE_SAD %s %d (+%d) ", p_key_state_string, tmp1, new_ticks));
#endif
#if defined (PRINT_KEYS)
         CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","Key HDI_EV_IR_KEY_FACE_SAD %s  (+%d)", p_key_state_string, new_ticks));
#endif
            temp_msg_ev = EV_IR_KEY_FACE_SAD;
            break;

        case HDI_EV_IR_KEY_LEFT:
#if defined (CORE_IEX_DBG)
         IEX_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","HDI_EV_IR_KEY_LEFT %s %d (+%d) ", p_key_state_string, tmp1, new_ticks));
#endif
#if defined (PRINT_KEYS)
         CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","Key HDI_EV_IR_KEY_LEFT %s  (+%d)", p_key_state_string, new_ticks));
#endif
            temp_msg_ev = EV_IR_KEY_LEFT;
            break;
        case HDI_EV_IR_KEY_RIGHT:
#if defined (CORE_IEX_DBG)
         IEX_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","HDI_EV_IR_KEY_RIGHT %s %d (+%d) ", p_key_state_string, tmp1, new_ticks));
#endif
#if defined (PRINT_KEYS)
         CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","Key HDI_EV_IR_KEY_RIGHT %s  (+%d)", p_key_state_string, new_ticks));
#endif
            temp_msg_ev = EV_IR_KEY_RIGHT;
            break;
        case HDI_EV_IR_KEY_VOLUME_UP:
#if defined (CORE_IEX_DBG)
         IEX_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","HDI_EV_IR_KEY_VOLUME_UP %s %d (+%d) ", p_key_state_string, tmp1, new_ticks));
#endif
#if defined (PRINT_KEYS)
         CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","Key HDI_EV_IR_KEY_VOLUME_UP %s  (+%d)", p_key_state_string, new_ticks));
#endif
#ifdef ENABLE_RAM_ANALYSIS
            if(strcmp(p_key_state_string,"KEY_UP") == 0)
            {
                coreUtilCalculateFreeRAMMemory();
            }
#endif
            temp_msg_ev = EV_IR_KEY_VOLUME_UP;
            break;
        case HDI_EV_IR_KEY_VOLUME_DN:
#if defined (CORE_IEX_DBG)
         IEX_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","HDI_EV_IR_KEY_VOLUME_DN %s %d (+%d) ", p_key_state_string, tmp1, new_ticks));
#endif
#if defined (PRINT_KEYS)
         CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","Key HDI_EV_IR_KEY_VOLUME_DN %s  (+%d)", p_key_state_string, new_ticks));
#endif
#ifdef ENABLE_RAM_ANALYSIS
            if(strcmp(p_key_state_string,"KEY_UP") == 0)
            {
                coreUtilprintMemoryData();
            }
#endif
            temp_msg_ev = EV_IR_KEY_VOLUME_DN;
            break;
        case HDI_EV_IR_KEY_SELECT:
#if defined (CORE_IEX_DBG)
         IEX_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","HDI_EV_IR_KEY_SELECT %s %d (+%d) ", p_key_state_string, tmp1, new_ticks));
#endif
#if defined (PRINT_KEYS)
         CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","Key HDI_EV_IR_KEY_SELECT %s  (+%d)", p_key_state_string, new_ticks));
#endif
            temp_msg_ev = EV_IR_KEY_SELECT;
            break;
        case HDI_EV_IR_KEY_GUIDE:
#if defined (CORE_IEX_DBG)
         IEX_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","HDI_EV_IR_KEY_GUIDE %s %d (+%d) ", p_key_state_string, tmp1, new_ticks));
#endif
#if defined (PRINT_KEYS)
         CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","Key HDI_EV_IR_KEY_GUIDE %s  (+%d)", p_key_state_string, new_ticks));
#endif
            temp_msg_ev = EV_IR_KEY_GUIDE;
            break;
        case HDI_EV_IR_KEY_RED:
#if defined (CORE_IEX_DBG)
         IEX_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","HDI_EV_IR_KEY_RED %s %d (+%d) ", p_key_state_string, tmp1, new_ticks));
#endif
#if defined (PRINT_KEYS)
         CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","Key HDI_EV_IR_KEY_RED %s  (+%d)", p_key_state_string, new_ticks));
#endif
            temp_msg_ev = EV_IR_KEY_RED;
            break;
        case HDI_EV_IR_KEY_GREEN:
#if defined (CORE_IEX_DBG)
         IEX_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","HDI_EV_IR_KEY_GREEN %s %d (+%d) ", p_key_state_string, tmp1, new_ticks));
#endif
#if defined (PRINT_KEYS)
         CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","Key HDI_EV_IR_KEY_GREEN %s  (+%d)", p_key_state_string, new_ticks));
#endif
            temp_msg_ev = EV_IR_KEY_GREEN;
            break;
        case HDI_EV_IR_KEY_YELLOW:
#if defined (CORE_IEX_DBG)
         IEX_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","HDI_EV_IR_KEY_YELLOW %s %d (+%d) ", p_key_state_string, tmp1, new_ticks));
#endif
#if defined (PRINT_KEYS)
         CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","Key HDI_EV_IR_KEY_YELLOW %s  (+%d)", p_key_state_string, new_ticks));
#endif
            temp_msg_ev = EV_IR_KEY_YELLOW;
            break;
        case HDI_EV_IR_KEY_BLUE:
#if defined (CORE_IEX_DBG)
         IEX_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","HDI_EV_IR_KEY_BLUE %s %d (+%d) ", p_key_state_string, tmp1, new_ticks));
#endif
#if defined (PRINT_KEYS)
         CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","Key HDI_EV_IR_KEY_BLUE %s  (+%d)", p_key_state_string, new_ticks));
#endif
#ifdef ENABLE_API_COVERAGE_PROFILER /* Test code added for profiler */
            /* This piece of code starts profiling for a BLUE key press and stops profiling
               if the same key is pressed again... and the same can be done repeatedly */
            if((prf_index % 2) == FALSE)
            {
                PRFA_Start();
                prf_index++;
            }
            else
            {
                PRFA_Stop();
                prf_index++;
            }
#endif /* ENABLE_API_COVERAGE_PROFILER */

            temp_msg_ev = EV_IR_KEY_BLUE;
#ifdef ENABLE_FAST_DEBUG_TRACES
            ReadFDT_Config();
#endif
            break;
        case HDI_EV_IR_KEY_CANCEL:
#if defined (CORE_IEX_DBG)
         IEX_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","HDI_EV_IR_KEY_CANCEL %s %d (+%d) ", p_key_state_string, tmp1, new_ticks));
#endif
#if defined (PRINT_KEYS)
         CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","Key HDI_EV_IR_KEY_CANCEL %s  (+%d)", p_key_state_string, new_ticks));
#endif
            temp_msg_ev = EV_IR_KEY_CANCEL;
            break;

        case HDI_EV_IR_KEY_INTERACTIVE:
#if defined (CORE_IEX_DBG)
         IEX_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","HDI_EV_IR_KEY_INTERACTIVE %s %d (+%d) ", p_key_state_string, tmp1, new_ticks));
#endif
#if defined (PRINT_KEYS)
         CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","Key HDI_EV_IR_KEY_INTERACTIVE %s  (+%d)", p_key_state_string, new_ticks));
#endif
            temp_msg_ev = EV_IR_KEY_INTERACTIVE;
            break;
        case HDI_EV_IR_KEY_BOX_OFFICE:
#if defined (CORE_IEX_DBG)
         IEX_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","HDI_EV_IR_KEY_BOX_OFFICE %s %d (+%d) ", p_key_state_string, tmp1, new_ticks));
#endif
#if defined (PRINT_KEYS)
         CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","Key HDI_EV_IR_KEY_BOX_OFFICE %s  (+%d)", p_key_state_string, new_ticks));
#endif
            temp_msg_ev = EV_IR_KEY_BOX_OFFICE;
            break;
        case HDI_EV_IR_KEY_CUST_SERV:
#if defined (CORE_IEX_DBG)
         IEX_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","HDI_EV_IR_KEY_CUST_SERV %s %d (+%d) ", p_key_state_string, tmp1, new_ticks));
#endif
#if defined (PRINT_KEYS)
         CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","Key HDI_EV_IR_KEY_CUST_SERV %s  (+%d)", p_key_state_string, new_ticks));
#endif
            temp_msg_ev = EV_IR_KEY_CUST_SERV;
            break;

        case HDI_EV_FP_KEY_STANDBY:
#if defined (CORE_IEX_DBG)
         IEX_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","HDI_EV_FP_KEY_STANDBY %s %d (+%d) ", p_key_state_string, tmp1, new_ticks));
#endif
#if defined (PRINT_KEYS)
         CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","Key HDI_EV_FP_KEY_STANDBY %s  (+%d)", p_key_state_string, new_ticks));
#endif
            temp_msg_ev = EV_FP_KEY_STANDBY;
            break;
        case HDI_EV_FP_KEY_MUTE:
#if defined (CORE_IEX_DBG)
         IEX_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","HDI_EV_FP_KEY_MUTE %s %d (+%d) ", p_key_state_string, tmp1, new_ticks));
#endif
#if defined (PRINT_KEYS)
         CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","Key HDI_EV_FP_KEY_MUTE %s  (+%d)", p_key_state_string, new_ticks));
#endif
            temp_msg_ev = EV_FP_KEY_MUTE;
            break;
        case HDI_EV_FP_KEY_TV:
#if defined (CORE_IEX_DBG)
         IEX_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","HDI_EV_FP_KEY_TV %s %d (+%d) ", p_key_state_string, tmp1, new_ticks));
#endif
#if defined (PRINT_KEYS)
         CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","Key HDI_EV_FP_KEY_TV %s  (+%d)", p_key_state_string, new_ticks));
#endif
            temp_msg_ev = EV_FP_KEY_TV;
            break;
        case HDI_EV_FP_KEY_MENU:
#if defined (CORE_IEX_DBG)
         IEX_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","HDI_EV_FP_KEY_MENU %s %d (+%d) ", p_key_state_string, tmp1, new_ticks));
#endif
#if defined (PRINT_KEYS)
         CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","Key HDI_EV_FP_KEY_MENU %s  (+%d)", p_key_state_string, new_ticks));
#endif
            temp_msg_ev = EV_FP_KEY_MENU;
            break;
        case HDI_EV_FP_KEY_MOSAIC:
#if defined (CORE_IEX_DBG)
         IEX_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","HDI_EV_FP_KEY_MOSAIC %s %d (+%d) ", p_key_state_string, tmp1, new_ticks));
#endif
#if defined (PRINT_KEYS)
         CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","Key HDI_EV_FP_KEY_MOSAIC %s  (+%d)", p_key_state_string, new_ticks));
#endif
            temp_msg_ev = EV_FP_KEY_MOSAIC;
            break;
        case HDI_EV_FP_KEY_HELP:
#if defined (CORE_IEX_DBG)
         IEX_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","HDI_EV_FP_KEY_HELP %s %d (+%d) ", p_key_state_string, tmp1, new_ticks));
#endif
#if defined (PRINT_KEYS)
         CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","Key HDI_EV_FP_KEY_HELP %s  (+%d)", p_key_state_string, new_ticks));
#endif
            temp_msg_ev = EV_FP_KEY_HELP;
            break;
        case HDI_EV_FP_KEY_INFO:
#if defined (CORE_IEX_DBG)
         IEX_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","HDI_EV_FP_KEY_INFO %s %d (+%d) ", p_key_state_string, tmp1, new_ticks));
#endif
#if defined (PRINT_KEYS)
         CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","Key HDI_EV_FP_KEY_INFO %s  (+%d)", p_key_state_string, new_ticks));
#endif
            temp_msg_ev = EV_FP_KEY_INFO;
            break;
        case HDI_EV_FP_KEY_ZERO:
#if defined (CORE_IEX_DBG)
         IEX_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","HDI_EV_FP_KEY_ZERO %s %d (+%d) ", p_key_state_string, tmp1, new_ticks));
#endif
#if defined (PRINT_KEYS)
         CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","Key HDI_EV_FP_KEY_ZERO %s  (+%d)", p_key_state_string, new_ticks));
#endif
            temp_msg_ev = EV_FP_KEY_ZERO;
            break;
        case HDI_EV_FP_KEY_ONE:
#if defined (CORE_IEX_DBG)
         IEX_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","HDI_EV_FP_KEY_ONE %s %d (+%d) ", p_key_state_string, tmp1, new_ticks));
#endif
#if defined (PRINT_KEYS)
         CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","Key HDI_EV_FP_KEY_ONE %s  (+%d)", p_key_state_string, new_ticks));
#endif
            temp_msg_ev = EV_FP_KEY_ONE;
            break;
        case HDI_EV_FP_KEY_TWO:
#if defined (CORE_IEX_DBG)
         IEX_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","HDI_EV_FP_KEY_TWO %s %d (+%d) ", p_key_state_string, tmp1, new_ticks));
#endif
#if defined (PRINT_KEYS)
         CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","Key HDI_EV_FP_KEY_TWO %s  (+%d)", p_key_state_string, new_ticks));
#endif
            temp_msg_ev = EV_FP_KEY_TWO;
            break;
        case HDI_EV_FP_KEY_THREE:
#if defined (CORE_IEX_DBG)
         IEX_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","HDI_EV_FP_KEY_THREE %s %d (+%d) ", p_key_state_string, tmp1, new_ticks));
#endif
#if defined (PRINT_KEYS)
         CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","Key HDI_EV_FP_KEY_THREE %s  (+%d)", p_key_state_string, new_ticks));
#endif
            temp_msg_ev = EV_FP_KEY_THREE;
            break;
        case HDI_EV_FP_KEY_FOUR:
#if defined (CORE_IEX_DBG)
         IEX_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","HDI_EV_FP_KEY_FOUR %s %d (+%d) ", p_key_state_string, tmp1, new_ticks));
#endif
#if defined (PRINT_KEYS)
         CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","Key HDI_EV_FP_KEY_FOUR %s  (+%d)", p_key_state_string, new_ticks));
#endif
            temp_msg_ev = EV_FP_KEY_FOUR;
            break;
        case HDI_EV_FP_KEY_FIVE:
#if defined (CORE_IEX_DBG)
         IEX_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","HDI_EV_FP_KEY_FIVE %s %d (+%d) ", p_key_state_string, tmp1, new_ticks));
#endif
#if defined (PRINT_KEYS)
         CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","Key HDI_EV_FP_KEY_FIVE %s  (+%d)", p_key_state_string, new_ticks));
#endif
            temp_msg_ev = EV_FP_KEY_FIVE;
            break;
        case HDI_EV_FP_KEY_SIX:
#if defined (CORE_IEX_DBG)
         IEX_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","HDI_EV_FP_KEY_SIX %s %d (+%d) ", p_key_state_string, tmp1, new_ticks));
#endif
#if defined (PRINT_KEYS)
         CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","Key HDI_EV_FP_KEY_SIX %s  (+%d)", p_key_state_string, new_ticks));
#endif
            temp_msg_ev = EV_FP_KEY_SIX;
            break;
        case HDI_EV_FP_KEY_SEVEN:
#if defined (CORE_IEX_DBG)
         IEX_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","HDI_EV_FP_KEY_SEVEN %s %d (+%d) ", p_key_state_string, tmp1, new_ticks));
#endif
#if defined (PRINT_KEYS)
         CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","Key HDI_EV_FP_KEY_SEVEN %s  (+%d)", p_key_state_string, new_ticks));
#endif
            temp_msg_ev = EV_FP_KEY_SEVEN;
            break;
        case HDI_EV_FP_KEY_EIGHT:
#if defined (CORE_IEX_DBG)
         IEX_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","HDI_EV_FP_KEY_EIGHT %s %d (+%d) ", p_key_state_string, tmp1, new_ticks));
#endif
#if defined (PRINT_KEYS)
         CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","Key HDI_EV_FP_KEY_EIGHT %s  (+%d)", p_key_state_string, new_ticks));
#endif
            temp_msg_ev = EV_FP_KEY_EIGHT;
            break;
        case HDI_EV_FP_KEY_NINE:
#if defined (CORE_IEX_DBG)
         IEX_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","HDI_EV_FP_KEY_NINE %s %d (+%d) ", p_key_state_string, tmp1, new_ticks));
#endif
#if defined (PRINT_KEYS)
         CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","Key HDI_EV_FP_KEY_NINE %s  (+%d)", p_key_state_string, new_ticks));
#endif
            temp_msg_ev = EV_FP_KEY_NINE;
            break;
        case HDI_EV_FP_KEY_UP:
#if defined (CORE_IEX_DBG)
         IEX_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","HDI_EV_FP_KEY_UP %s %d (+%d) ", p_key_state_string, tmp1, new_ticks));
#endif
#if defined (PRINT_KEYS)
         CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","Key HDI_EV_FP_KEY_UP %s  (+%d)", p_key_state_string, new_ticks));
#endif
            temp_msg_ev = EV_FP_KEY_UP;
            break;
        case HDI_EV_FP_KEY_DOWN:
#if defined (CORE_IEX_DBG)
         IEX_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","HDI_EV_FP_KEY_DOWN %s %d (+%d) ", p_key_state_string, tmp1, new_ticks));
#endif
#if defined (PRINT_KEYS)
         CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","Key HDI_EV_FP_KEY_DOWN %s  (+%d)", p_key_state_string, new_ticks));
#endif
            temp_msg_ev = EV_FP_KEY_DOWN;
            break;
        case HDI_EV_FP_KEY_CHAN_UP:
#if defined (CORE_IEX_DBG)
         IEX_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","HDI_EV_FP_KEY_CHAN_UP %s %d (+%d) ", p_key_state_string, tmp1, new_ticks));
#endif
#if defined (PRINT_KEYS)
         CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","Key HDI_EV_FP_KEY_CHAN_UP %s  (+%d)", p_key_state_string, new_ticks));
#endif
            temp_msg_ev = EV_FP_KEY_CHANNEL_UP;
            break;
        case HDI_EV_FP_KEY_CHAN_DN:
#if defined (CORE_IEX_DBG)
         IEX_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","HDI_EV_FP_KEY_CHAN_DN %s %d (+%d) ", p_key_state_string, tmp1, new_ticks));
#endif
#if defined (PRINT_KEYS)
         CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","Key HDI_EV_FP_KEY_CHAN_DN %s  (+%d)", p_key_state_string, new_ticks));
#endif
            temp_msg_ev = EV_FP_KEY_CHANNEL_DN;
            break;
        case HDI_EV_FP_KEY_PLAY:
#if defined (CORE_IEX_DBG)
         IEX_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","HDI_EV_FP_KEY_PLAY %s %d (+%d) ", p_key_state_string, tmp1, new_ticks));
#endif
#if defined (PRINT_KEYS)
         CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","Key HDI_EV_FP_KEY_PLAY %s  (+%d)", p_key_state_string, new_ticks));
#endif
            temp_msg_ev = EV_FP_KEY_PLAY;
            break;
        case HDI_EV_FP_KEY_RECORD:
#if defined (CORE_IEX_DBG)
         IEX_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","HDI_EV_FP_KEY_RECORD %s %d (+%d) ", p_key_state_string, tmp1, new_ticks));
#endif
#if defined (PRINT_KEYS)
         CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","Key HDI_EV_FP_KEY_RECORD %s  (+%d)", p_key_state_string, new_ticks));
#endif
            temp_msg_ev = EV_FP_KEY_RECORD;
            break;
        case HDI_EV_FP_KEY_STOP:
#if defined (CORE_IEX_DBG)
         IEX_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","HDI_EV_FP_KEY_STOP %s %d (+%d) ", p_key_state_string, tmp1, new_ticks));
#endif
#if defined (PRINT_KEYS)
         CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","Key HDI_EV_FP_KEY_STOP %s  (+%d)", p_key_state_string, new_ticks));
#endif
            temp_msg_ev = EV_FP_KEY_STOP;
            break;
        case HDI_EV_FP_KEY_PAUSE:
#if defined (CORE_IEX_DBG)
         IEX_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","HDI_EV_FP_KEY_PAUSE %s %d (+%d) ", p_key_state_string, tmp1, new_ticks));
#endif
#if defined (PRINT_KEYS)
         CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","Key HDI_EV_FP_KEY_PAUSE %s  (+%d)", p_key_state_string, new_ticks));
#endif
            temp_msg_ev = EV_FP_KEY_PAUSE;
            break;
        case HDI_EV_FP_KEY_REWIND:
#if defined (CORE_IEX_DBG)
         IEX_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","HDI_EV_FP_KEY_REWIND %s %d (+%d) ", p_key_state_string, tmp1, new_ticks));
#endif
#if defined (PRINT_KEYS)
         CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","Key HDI_EV_FP_KEY_REWIND %s  (+%d)", p_key_state_string, new_ticks));
#endif
            temp_msg_ev = EV_FP_KEY_REWIND;
            break;
        case HDI_EV_FP_KEY_FASTFORWARD:
#if defined (CORE_IEX_DBG)
         IEX_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","HDI_EV_FP_KEY_FASTFORWARD %s %d (+%d) ", p_key_state_string, tmp1, new_ticks));
#endif
#if defined (PRINT_KEYS)
         CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","Key HDI_EV_FP_KEY_FASTFORWARD %s  (+%d)", p_key_state_string, new_ticks));
#endif
            temp_msg_ev = EV_FP_KEY_FASTFORWARD;
            break;
        case HDI_EV_FP_KEY_SKIP_REWIND:
#if defined (CORE_IEX_DBG)
         IEX_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","HDI_EV_FP_KEY_SKIP_REWIND %s %d (+%d) ", p_key_state_string, tmp1, new_ticks));
#endif
#if defined (PRINT_KEYS)
         CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","Key HDI_EV_FP_KEY_SKIP_REWIND %s  (+%d)", p_key_state_string, new_ticks));
#endif
            temp_msg_ev = EV_FP_KEY_SKIP_REWIND;
            break;
        case HDI_EV_FP_KEY_SKIP_FORWARD:
#if defined (CORE_IEX_DBG)
         IEX_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","HDI_EV_FP_KEY_SKIP_FORWARD %s %d (+%d) ", p_key_state_string, tmp1, new_ticks));
#endif
#if defined (PRINT_KEYS)
         CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","Key HDI_EV_FP_KEY_SKIP_FORWARD %s  (+%d)", p_key_state_string, new_ticks));
#endif
            temp_msg_ev = EV_FP_KEY_SKIP_FORWARD;
            break;
        case HDI_EV_FP_KEY_FACE_HAPPY:
#if defined (CORE_IEX_DBG)
         IEX_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","HDI_EV_FP_KEY_FACE_HAPPY %s %d (+%d) ", p_key_state_string, tmp1, new_ticks));
#endif
#if defined (PRINT_KEYS)
         CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","Key HDI_EV_FP_KEY_FACE_HAPPY %s  (+%d)", p_key_state_string, new_ticks));
#endif
            temp_msg_ev = EV_FP_KEY_FACE_HAPPY;
            break;
        case HDI_EV_FP_KEY_FACE_SAD:
#if defined (CORE_IEX_DBG)
         IEX_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","HDI_EV_FP_KEY_FACE_SAD %s %d (+%d) ", p_key_state_string, tmp1, new_ticks));
#endif
#if defined (PRINT_KEYS)
         CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","Key HDI_EV_FP_KEY_FACE_SAD %s  (+%d)", p_key_state_string, new_ticks));
#endif
            temp_msg_ev = EV_FP_KEY_FACE_SAD;
            break;
        case HDI_EV_FP_KEY_LEFT:
#if defined (CORE_IEX_DBG)
         IEX_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","HDI_EV_FP_KEY_LEFT %s %d (+%d) ", p_key_state_string, tmp1, new_ticks));
#endif
#if defined (PRINT_KEYS)
         CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","Key HDI_EV_FP_KEY_LEFT %s  (+%d)", p_key_state_string, new_ticks));
#endif
            temp_msg_ev = EV_FP_KEY_LEFT;
            break;
        case HDI_EV_FP_KEY_RIGHT:
#if defined (CORE_IEX_DBG)
         IEX_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","HDI_EV_FP_KEY_RIGHT %s %d (+%d) ", p_key_state_string, tmp1, new_ticks));
#endif
#if defined (PRINT_KEYS)
         CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","Key HDI_EV_FP_KEY_RIGHT %s  (+%d)", p_key_state_string, new_ticks));
#endif
            temp_msg_ev = EV_FP_KEY_RIGHT;
            break;
        case HDI_EV_FP_KEY_VOLUME_UP:
#if defined (CORE_IEX_DBG)
         IEX_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","HDI_EV_FP_KEY_VOLUME_UP %s %d (+%d) ", p_key_state_string, tmp1, new_ticks));
#endif
#if defined (PRINT_KEYS)
         CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","Key HDI_EV_FP_KEY_VOLUME_UP %s  (+%d)", p_key_state_string, new_ticks));
#endif
            temp_msg_ev = EV_FP_KEY_VOLUME_UP;
            break;
        case HDI_EV_FP_KEY_VOLUME_DN:
#if defined (CORE_IEX_DBG)
         IEX_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","HDI_EV_FP_KEY_VOLUME_DN %s %d (+%d) ", p_key_state_string, tmp1, new_ticks));
#endif
#if defined (PRINT_KEYS)
         CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","Key HDI_EV_FP_KEY_VOLUME_DN %s  (+%d)", p_key_state_string, new_ticks));
#endif
            temp_msg_ev = EV_FP_KEY_VOLUME_DN;
            break;
        case HDI_EV_FP_KEY_SELECT:
#if defined (CORE_IEX_DBG)
         IEX_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","HDI_EV_FP_KEY_SELECT %s %d (+%d) ", p_key_state_string, tmp1, new_ticks));
#endif
#if defined (PRINT_KEYS)
         CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","Key HDI_EV_FP_KEY_SELECT %s  (+%d)", p_key_state_string, new_ticks));
#endif
            temp_msg_ev = EV_FP_KEY_SELECT;
            break;
        case HDI_EV_FP_KEY_GUIDE:
#if defined (CORE_IEX_DBG)
         IEX_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","HDI_EV_FP_KEY_GUIDE %s %d (+%d) ", p_key_state_string, tmp1, new_ticks));
#endif
#if defined (PRINT_KEYS)
         CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","Key HDI_EV_FP_KEY_GUIDE %s  (+%d)", p_key_state_string, new_ticks));
#endif
            temp_msg_ev = EV_FP_KEY_GUIDE;
            break;
        case HDI_EV_FP_KEY_RED:
#if defined (CORE_IEX_DBG)
         IEX_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","HDI_EV_FP_KEY_RED %s %d (+%d) ", p_key_state_string, tmp1, new_ticks));
#endif
#if defined (PRINT_KEYS)
         CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","Key HDI_EV_FP_KEY_RED %s  (+%d)", p_key_state_string, new_ticks));
#endif
            temp_msg_ev = EV_FP_KEY_RED;
            break;
        case HDI_EV_FP_KEY_GREEN:
#if defined (CORE_IEX_DBG)
         IEX_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","HDI_EV_FP_KEY_GREEN %s %d (+%d) ", p_key_state_string, tmp1, new_ticks));
#endif
#if defined (PRINT_KEYS)
         CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","Key HDI_EV_FP_KEY_GREEN %s  (+%d)", p_key_state_string, new_ticks));
#endif
            temp_msg_ev = EV_FP_KEY_GREEN;
            break;
        case HDI_EV_FP_KEY_YELLOW:
#if defined (CORE_IEX_DBG)
         IEX_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","HDI_EV_FP_KEY_YELLOW %s %d (+%d) ", p_key_state_string, tmp1, new_ticks));
#endif
#if defined (PRINT_KEYS)
         CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","Key HDI_EV_FP_KEY_YELLOW %s  (+%d)", p_key_state_string, new_ticks));
#endif
            temp_msg_ev = EV_FP_KEY_YELLOW;
            break;
        case HDI_EV_FP_KEY_BLUE:
#if defined (CORE_IEX_DBG)
         IEX_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","HDI_EV_FP_KEY_BLUE %s %d (+%d) ", p_key_state_string, tmp1, new_ticks));
#endif
#if defined (PRINT_KEYS)
         CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","Key HDI_EV_FP_KEY_BLUE %s  (+%d)", p_key_state_string, new_ticks));
#endif
            temp_msg_ev = EV_FP_KEY_BLUE;
            break;
        case HDI_EV_FP_KEY_CANCEL:
#if defined (CORE_IEX_DBG)
         IEX_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","HDI_EV_FP_KEY_CANCEL %s %d (+%d) ", p_key_state_string, tmp1, new_ticks));
#endif
#if defined (PRINT_KEYS)
         CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","Key HDI_EV_FP_KEY_CANCEL %s  (+%d)", p_key_state_string, new_ticks));
#endif
            temp_msg_ev = EV_FP_KEY_CANCEL;
            break;

        case HDI_EV_FP_KEY_PRIVATE_000:
/* The following conditional compilation is a nasty kludge to overcome a problem with the */
/* Pace st20 drivers. It should always be EV_FP_KEY_APPLICATION but for some reason on 15/4/98 */
/* it was changed to EV_PRIVATE and a new event added to apievent.h. Both of these changes need */
/* undoing but until the pace st20 drivers are fixed, we'll have to suffer this bodge. The Zenith */
/* drivers are insensitive to this mod because its box doesn't have an application key. Perhaps the HDI */
/* documentation also needs updating to mention the existance of HDI_EV_FP_KEY_PRIVATE_000 and its */
/* effect on the application in more detail*/
#ifdef _ICC
            temp_msg_ev = EV_PRIVATE;
#else
            temp_msg_ev = EV_FP_APPLICATION_KEY;
#endif
            break;

    case HDI_EV_FP_KEY_PRIVATE_001:
#if defined (CORE_IEX_DBG)
         IEX_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","HDI_EV_FP_KEY_PRIVATE_001 %s %d (+%d) ", p_key_state_string, tmp1, new_ticks));
#endif
#if defined (PRINT_KEYS)
       CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","Key HDI_EV_FP_KEY_PRIVATE_001 %s  (+%d)", p_key_state_string, new_ticks));
#endif
        temp_msg_ev = EV_FP_KEY_PRIVATE_001;
        break;

        case HDI_EV_FP_KEY_PRIVATE_002:
#if defined (CORE_IEX_DBG)
         IEX_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","HDI_EV_FP_KEY_PRIVATE_002 %s %d (+%d) ", p_key_state_string, tmp1, new_ticks));
#endif
#if defined (PRINT_KEYS)
         CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","Key HDI_EV_FP_KEY_PRIVATE_002 %s  (+%d)", p_key_state_string, new_ticks));
#endif
            temp_msg_ev = EV_FP_KEY_INFO_INTERACTIVE;
            break;
        case HDI_EV_FP_KEY_PRIVATE_003:
#if defined (CORE_IEX_DBG)
         IEX_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","HDI_EV_FP_KEY_PRIVATE_003 %s %d (+%d) ", p_key_state_string, tmp1, new_ticks));
#endif
#if defined (PRINT_KEYS)
         CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","Key HDI_EV_FP_KEY_PRIVATE_003 %s  (+%d)", p_key_state_string, new_ticks));
#endif
            temp_msg_ev = EV_FP_KEY_A_INTERACTIVE;
            break;
        case HDI_EV_FP_KEY_PRIVATE_004:
#if defined (CORE_IEX_DBG)
         IEX_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","HDI_EV_FP_KEY_PRIVATE_004 %s %d (+%d) ", p_key_state_string, tmp1, new_ticks));
#endif
#if defined (PRINT_KEYS)
         CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","Key HDI_EV_FP_KEY_PRIVATE_004 %s  (+%d)", p_key_state_string, new_ticks));
#endif
            temp_msg_ev = EV_FP_KEY_B_INTERACTIVE;
            break;
        case HDI_EV_FP_KEY_PRIVATE_005:
#if defined (CORE_IEX_DBG)
         IEX_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","HDI_EV_FP_KEY_PRIVATE_005 %s %d (+%d) ", p_key_state_string, tmp1, new_ticks));
#endif
#if defined (PRINT_KEYS)
         CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","Key HDI_EV_FP_KEY_PRIVATE_005 %s  (+%d)", p_key_state_string, new_ticks));
#endif
            temp_msg_ev = EV_FP_KEY_BMAIL;
            break;
        case HDI_EV_IR_KEY_LOW_BATTERY:
#if defined (CORE_IEX_DBG)
         IEX_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","HDI_EV_IR_KEY_LOW_BATTERY %s %d (+%d) ", p_key_state_string, tmp1, new_ticks));
#endif
#if defined (PRINT_KEYS)
         CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","HDI_EV_IR_KEY_LOW_BATTERY event %s  (+%d)", p_key_state_string, new_ticks));
#endif
            temp_msg_ev = EV_IR_RCU_LOW_POWER;
            break;
        case HDI_EV_IR_KEY_PARENTAL:
#if defined (CORE_IEX_DBG)
         IEX_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","HDI_EV_IR_KEY_PARENTAL %s %d (+%d) ", p_key_state_string, tmp1, new_ticks));
#endif
#if defined (PRINT_KEYS)
         CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","HDI_EV_IR_KEY_PARENTAL event %s  (+%d)", p_key_state_string, new_ticks));
#endif
            temp_msg_ev = EV_IR_KEY_PARENTAL;
            break;

        default:
            /* if a valid private key convert to the application equivelent */

            if ((hdi_key >= HDI_EV_IR_KEY_PRIVATE_000) && (hdi_key <= HDI_EV_IR_KEY_PRIVATE_255))
            {
#if defined (CORE_IEX_DBG)
                IEX_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","HDI_EV_IR_KEY_PRIVATE_ANY %s %d (+%d) ", p_key_state_string, tmp1, new_ticks));
#endif
#if defined (PRINT_KEYS)
                CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","Key HDI_EV_IR_KEY_PRIVATE_000 + Private Key No (%d) %s  (+%d)", (hdi_key - HDI_EV_IR_KEY_PRIVATE_000), p_key_state_string, new_ticks));
#endif
                temp_msg_ev = (hdi_key - HDI_EV_IR_KEY_PRIVATE_000) + EV_IR_KEY_PRIVATE_000;
            }
            /* HDI_EV_FP_KEY_PRIVATE_000 to HDI_EV_FP_KEY_PRIVATE_005 are already mapped. Once it is removed
               need to handle those keys here */
            else if ((hdi_key >= HDI_EV_FP_KEY_PRIVATE_006) && (hdi_key <= HDI_EV_FP_KEY_PRIVATE_255))
            {
#if defined (CORE_IEX_DBG)
                IEX_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","HDI_EV_FP_KEY_PRIVATE_ANY %s %d (+%d) ", p_key_state_string, tmp1, new_ticks));
#endif
#if defined (PRINT_KEYS)
                CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HdiKeyToApiKey","Key HDI_EV_FP_KEY_PRIVATE_000 + Private Key No (%d) %s  (+%d)",(hdi_key - HDI_EV_FP_KEY_PRIVATE_000), p_key_state_string, new_ticks));
#endif
                temp_msg_ev = (hdi_key - HDI_EV_FP_KEY_PRIVATE_000) + EV_FP_KEY_PRIVATE_000;
            }
            else
                status = OS_COULD_NOT_POST;
            break;
    }

#ifdef ENABLE_PCAP
    if(hdi_key == PCAP_GetStartCaptureKey())
    {
        PCAP_StartCapture();
    }
    else if(hdi_key == PCAP_GetStopCaptureKey())
    {
        PCAP_StopCapture();
    }
#endif

/* The following groups of key events are continuous an correspond to an equivalent continuous
    range of API events. Its more efficient therefore to handle these events in the following
    manner rather than by checking each event individually as above. */

    if((hdi_key >= HDI_EV_IR_KEYBOARD_KEY_ESCAPE) && (hdi_key <= HDI_EV_IR_KEYBOARD_KEY_RIGHT))
    {
        temp_msg_ev = hdi_key - HDI_EV_IR_KEYBOARD_KEY_ESCAPE + EV_IR_KEYBOARD_FIXED_BASE;
        status = OK;
    }

    if((hdi_key >= HDI_EV_IR_KEYBOARD_KEY_001) && (hdi_key <= HDI_EV_IR_KEYBOARD_KEY_193))
    {
        temp_msg_ev = hdi_key - HDI_EV_IR_KEYBOARD_KEY_001 + EV_IR_KEYBOARD_KEY_BASE;
        status = OK;
    }

#ifdef ENABLE_AUTOMATIC_KEY_POSTING
    if(GetAutoKeyCaptureState() == TRUE)
    {
#ifdef LONG_REPEAT_KEY_SUPPORT
        if(keyDown)
#endif
        {
            if(prev_time == 0)
            {
                time_in_milli_seconds = 0;
                prev_time = OSTimeGet();
            }
            else
            {
                time_in_milli_seconds = ((OSTimeGet() - prev_time) * NUM_OF_MILLI_SECONDS_PER_TICK);
                prev_time = OSTimeGet();
            }
#if defined (FEATURE_CMAF_2_0) && defined (ENABLE_AUTOMATIC_KEY_POSTING)
            if (UpdateAutoKeyPostConfigNode(hdi_key,time_in_milli_seconds) != OK)
#else
            if (UpdateAutoKeyPostConfigNode(temp_msg_ev,time_in_milli_seconds) != OK)
#endif
            {
                /* If unable to create a node for key captured, abort loading keys and clear already captured data.*/
                ClearAutoKeyPostConfig();
            }
        }

    }
#endif

    *api_key = temp_msg_ev;
    return (status);
}

/*******************************************************************************
 *
 *  Function Name : KeyPostToCore
 *  Description   : Posting the appropriate keys to Application
 *
 *  Parameters    : Payload
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static OS_STATUS KeyPostToCore(void *payload, USHORT payload_size, ULONG msg_ev)
{
    OS_STATUS status = OS_COULD_NOT_POST;
    ULONG temp_msg_ev;
    USHORT key;
    HDI_PL_FP_KEY_GROUP *hdi_key_group;
    PL_FP_KEY_MULTI api_key_multi;
    UBYTE *key_state_string = (UBYTE*)"";

#ifdef LONG_REPEAT_KEY_SUPPORT
    PL_KEY_HCI pl_key_hci;
#else
    PL_KEY key_payload;
#endif /* LONG_REPEAT_KEY_SUPPORT */
#if defined (FEATURE_CMAF_2_0) && defined (ENABLE_AUTOMATIC_KEY_POSTING)
    GfxKeyEventInfo keyInfo = {msg_ev, payload, payload_size, KEY_ORIGIN_SHIM};
#endif


    if (GetSelfTestStatus() == ST_ENABLED)
    {
      /* Re-direct to selftest task */
      status = OSQEasyPost(payload, (UBYTE)payload_size, STT_EV_QUEUE, OSGetTaskID(),
                           STT_TASK, msg_ev);
    }

#ifdef TEMPERATURE_CONTROL
    else if (TRUE == IsMiddlewareHeldByTemperature())
    {
        status = CheckExitTempHeldState(payload, payload_size, msg_ev);
    }
#endif


#ifdef LONG_REPEAT_KEY_SUPPORT
    else if(HDI_EV_FP_KEY_GROUP == msg_ev) /*Handling of Front Panel Group Key Event */
    {
        /* Only Key presses which are minimum 250ms apart are considered as valid key press
         * and the same is notified to application
         */
        corehdi_current_key_time = OSTimeGet();

        if ((corehdi_current_key_time >=
              (corehdi_last_key_time + corehdi_key_delay)) ||
            (corehdi_current_key_time < corehdi_last_key_time)) /* wrap case */
        {
            corehdi_last_key_time = corehdi_current_key_time;

            hdi_key_group = (HDI_PL_FP_KEY_GROUP*)payload;
            for (key = 0; ((key < (hdi_key_group->num_keys)) && (key < MAX_NUM_FP_GROUP_KEYS)); key++)
            {
                if ((hdi_key_group->event_name[key] != 0) && (key < MAX_NUM_FP_GROUP_KEYS))
                {
                    (void)HdiKeyToApiKey(hdi_key_group->event_name[key],
                                         &api_key_multi.key[key],
                                         (const UBYTE*)key_state_string);
                }
                else
                {
                    break;
                }
            }
            api_key_multi.num_keys = key;
            api_key_multi.time = OSTimeGet(); /* record time of key press */
            status = OSQEasyPost(&api_key_multi, sizeof(api_key_multi),
                                     APP_EV_QUEUE, OSGetTaskID(), APP_TASK,
                                     EV_FP_KEY_MULTI);
        }
#if defined (PRINT_KEYS)
        else
        {
            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"KeyPostToCore","Core not sending key to application: (%d)",
                                      corehdi_current_key_time - corehdi_last_key_time));
        }
#endif
    }
    else if(msg_ev == HDI_EV_KEY_HCI)
    {
        memcpy(&pl_key_hci,payload,sizeof(pl_key_hci));

        key_state_string = (UBYTE*)((pl_key_hci.key_state == KEY_UP) ? "KEY_UP" : "KEY_DOWN");
        status = HdiKeyToApiKey(pl_key_hci.key_event, &temp_msg_ev, (const UBYTE*)key_state_string);
        if (status == OK)
        {
            pl_key_hci.key_event = temp_msg_ev;
            pl_key_hci.time = OSTimeGet();  /* record time of key press */
#if defined (FEATURE_CMAF_2_0) && defined (ENABLE_AUTOMATIC_KEY_POSTING)
            status = APIGFXKeyEvent_NofityEvent(&keyInfo);
#else

            status = OSQEasyPost(&pl_key_hci, sizeof(pl_key_hci), APP_EV_QUEUE,
                                 OSGetTaskID(), APP_TASK, EV_KEY_HCI);
#endif
        }
        corehdi_last_key_time = OSTimeGet();/* CQ 1271690 */
    }
    else
    {
        /* If driver does not support this functionality, CORE will generate the
         * DOWN and UP key notification for the pressed KEY
         */
        memcpy(&pl_key_hci,payload,sizeof(pl_key_hci));

        status = HdiKeyToApiKey(pl_key_hci.key_event, &temp_msg_ev, (const UBYTE*)key_state_string);
        if (status == OK)
        {
            pl_key_hci.key_event = temp_msg_ev;

            /* Assign the appropriate input_source depending on the key event */
            if((pl_key_hci.key_event & EV_IR_KEY_MASK) == EV_IR_KEY)
            {
                pl_key_hci.input_source = IR_REMOTE;
            }
            else if((pl_key_hci.key_event & EV_FP_KEY_MASK) == EV_FP_KEY)
            {
                pl_key_hci.input_source = FRONT_PANEL;
            }

            pl_key_hci.key_state = KEY_DOWN;
            pl_key_hci.time = OSTimeGet();  /* record time of KEY_DOWN */

#if defined (FEATURE_CMAF_2_0) && defined (ENABLE_AUTOMATIC_KEY_POSTING)
            status = APIGFXKeyEvent_NofityEvent(&keyInfo);
#else
            status = OSQEasyPost(&pl_key_hci, sizeof(pl_key_hci), APP_EV_QUEUE,
                                 OSGetTaskID(), APP_TASK, EV_KEY_HCI);
#endif

            pl_key_hci.key_state = KEY_UP;
            pl_key_hci.time = OSTimeGet();  /* record time of KEY_UP */

#if defined (FEATURE_CMAF_2_0) && defined (ENABLE_AUTOMATIC_KEY_POSTING)
            status = APIGFXKeyEvent_NofityEvent(&keyInfo);
#else
            status = OSQEasyPost(&pl_key_hci, sizeof(pl_key_hci), APP_EV_QUEUE,
                                 OSGetTaskID(), APP_TASK, EV_KEY_HCI);
#endif
        }
        corehdi_last_key_time = OSTimeGet(); /* CQ 1271690 */
    }
#else
    else
    {
        /* Only allow a key event to be sent to the Application once a period of time */
        /*  termed corehdi_key_delay has elapsed */
        corehdi_current_key_time = OSTimeGet();
        /* Moving Front Panel Group Key event outside of 250 ms time delay
           to avoid missing the actual events with group key events posted
           by drivers some times */
        if (msg_ev == HDI_EV_FP_KEY_GROUP)
        {
            hdi_key_group = (HDI_PL_FP_KEY_GROUP*)payload;
            for (key = 0; key < (hdi_key_group->num_keys); key++)
            {
                if((key < MAX_NUM_FP_GROUP_KEYS) && (hdi_key_group->event_name[key] != 0))
                {
                    (void)HdiKeyToApiKey(hdi_key_group->event_name[key],
                                        &api_key_multi.key[key],
                                        (const UBYTE*)key_state_string);
                }
                else
                {
                    break;
                }
            }
            api_key_multi.num_keys = key;
            api_key_multi.time = OSTimeGet(); /* record time of key press */
            status = OSQEasyPost(&api_key_multi, sizeof(api_key_multi),
                                 APP_EV_QUEUE, OSGetTaskID(), APP_TASK,
                                 EV_FP_KEY_MULTI);

            corehdi_last_key_time = OSTimeGet(); /* CQ 1271690 */
        }
        else /* Other than front panel Group keys we need to check the time */
        {
            /* CQ457598 - on quick key press, Shim sends notification to core each 250 ms which was  */
            /* rejected by core. So check added to accept the notification sent at exact 250ms (25 ticks) */
            if ((corehdi_current_key_time >=
                  (corehdi_last_key_time + corehdi_key_delay)) ||
                (corehdi_current_key_time < corehdi_last_key_time)) /* wrap case */
            {
                corehdi_last_key_time = corehdi_current_key_time;
                status = HdiKeyToApiKey(msg_ev, &temp_msg_ev, (const UBYTE*)key_state_string);
                if (status == OK)
                {
                    key_payload.time = OSTimeGet();  /* record time of key press */
                    status = OSQEasyPost(&key_payload, sizeof(key_payload), APP_EV_QUEUE,
                                         OSGetTaskID(), APP_TASK, temp_msg_ev);
                }
            }
#if defined (PRINT_KEYS)
            else
            {
                CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"KeyPostToCore","Core not sending key to application: (%d) ",
                                          corehdi_current_key_time - corehdi_last_key_time));
            }
#endif
        }
    }
#endif /* LONG_REPEAT_KEY_SUPPORT */
    return (status);
}

#endif


#ifdef ENABLE_AUTOMATIC_KEY_POSTING

/*******************************************************************************
 *
 *  Function Name : GetAutoKeyCaptureState
 *  Description   : This function returns the Auto Key Capture State
 *
 *  Parameters    : None
 *  Changes       :
 *  Returns       : TRUE/FALSE
 *
 ******************************************************************************/
static BOOLEAN GetAutoKeyCaptureState(void)
{
    return enable_auto_key_capture;
}

/*******************************************************************************
 *
 *  Function Name : ClearAutoKeyPostConfig
 *  Description   : Clears the captured key Config stored in RAM
 *
 *  Parameters    : None
 *  Changes       :
 *  Returns       : None
 *
 ******************************************************************************/
static void ClearAutoKeyPostConfig(void)
{
    /* Before clearing the captured key Config stored in RAM,need to stop Auto Key Posting if it is enabled.*/
    if(GetAutoKeyPostingState() == TRUE)
    {
        EnableAutoKeyPosting(FALSE);
    }

    /* Clear the captured key Config stored in RAM*/

    if(auto_key_posting_head!=NULL)
    {
        AUTO_KEY_POSTING_NODE *temp = NULL;
        temp = auto_key_posting_head->next;
        while(temp != auto_key_posting_head)
        {
            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ClearAutoKeyPostConfig"," delay_in_milli_seconds: %lu", temp->delay_in_milli_seconds));
            auto_key_posting_head->next = temp->next;
            free(temp);
            temp = auto_key_posting_head->next;
        }
        free(auto_key_posting_head);
        auto_key_posting_head = NULL;
    }

    auto_key_post_count = 0;
    prev_time = 0;

    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ClearAutoKeyPostConfig","Cleared previous KeyPostConfig"));

}


/*******************************************************************************
 *
 *  Function Name : EnableAutoKeyCapture
 *  Description   :Function used to Enable/Disable Auto Key Capture
 *                      Takes care of:
 *                      1. In Case of Disable: Saving the Key Config to Text File(Only For CDI)
.*                      2. In Case of Enable: Clearing the previous Key Config Data
 *
 *  Parameters    : BOOLEAN enable_key_capture
 *  Changes       :
 *  Returns       : None
 *
 ******************************************************************************/
static void EnableAutoKeyCapture(BOOLEAN enable_key_capture)
{
    enable_auto_key_capture = enable_key_capture;

#if defined(CDI) && defined (ENABLE_AUTOMATIC_KEY_POSTING_FILE_IMPLEMENTATION)
    /*Save Key Post Config to File once all keys are captured*/
    if (!enable_auto_key_capture)
    {
        SaveAutoKeyPostConfig();
    }
    else
#endif
    {
        /*Previous Key Config data should be cleared if we want to start capturing keys again*/
        ClearAutoKeyPostConfig();
    }

    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"EnableAutoKeyCapture", "Auto Key Capture %s\n",enable_key_capture?"ENABLED":"DISABLED"));
}

/*******************************************************************************
 *
 *  Function Name : UpdateAutoKeyPostConfigNode
 *  Description   : This function is used to store the key config in RAM
 *
 *  Parameters    : ULONG key,int delay
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS UpdateAutoKeyPostConfigNode(ULONG key,ULONG delay)
{
    static AUTO_KEY_POSTING_NODE *auto_key_posting_last = NULL;
    AUTO_KEY_POSTING_NODE *auto_key_posting;

    auto_key_posting = (AUTO_KEY_POSTING_NODE*)malloc(sizeof(AUTO_KEY_POSTING_NODE));
    if(auto_key_posting == NULL)
    {
        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"UpdateAutoKeyPostConfigNode", "Failed to allocate node"));
        return NOT_OK;
    }
    if(auto_key_posting_head == NULL)/* First Node creation */
    {
        auto_key_posting->next = auto_key_posting;
        auto_key_posting_head = auto_key_posting->next;
    }
    else
    {
        auto_key_posting_last->next = auto_key_posting;
        auto_key_posting->next = auto_key_posting_head;
    }

    auto_key_posting_last = auto_key_posting;
    auto_key_posting_last->key_value= key;
    auto_key_posting_last->delay_in_milli_seconds = delay;
    auto_key_post_count ++;

    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"UpdateAutoKeyPostConfigNode"," Key:0x%x, delay (ms):%lu",auto_key_posting_last->key_value,auto_key_posting_last->delay_in_milli_seconds));
    return OK;
}


/*******************************************************************************
 *
 *  Function Name : GetDebugKeyID
 *  Description   : This function returns the Key ID from (KeyID,KeyName) mapping in debugKeyNamesArray,
 *                          for the given input - KeyName.
 *
 *  Parameters    : char * keyName
 *  Changes       :
 *  Returns       : ULONG api_key
 *
 ******************************************************************************/
static ULONG GetDebugKeyID(char * key_name)
{
    int index = 0;
    int array_size = sizeof(api_key_name_mapper_array) / sizeof(api_key_name_mapper_array[0]);

    for (index=0; index<array_size; index++)
    {
        if(!strcmp(api_key_name_mapper_array[index].key_name, key_name))
        {
            return api_key_name_mapper_array[index].api_key;
        }
    }

    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetDebugKeyID", "KeyID not found for key:%s",key_name));
    return 0;
}

/*******************************************************************************
 *
 *  Function Name : GetDebugKeyName
 *  Description   : This function returns the KeyName from (KeyID,KeyName) mapping in debugKeyNamesArray
 *                          for the given input - keyID.
 *
 *  Parameters    : ULONG key
 *  Changes       :
 *  Returns       : char * key_name
 *
 ******************************************************************************/
char *GetDebugKeyName(ULONG key)
{
    int index = 0;
    char *key_name = NULL;
    int array_size = sizeof(api_key_name_mapper_array) / sizeof(api_key_name_mapper_array[0]);

#ifdef ADVANCE_KEY_EVENT
    ULONG api_key;
    KH_HdiKeyToApiKey(key, &api_key);
#endif

    for (index=0; index<array_size; index++)
    {
#ifndef ADVANCE_KEY_EVENT
        if(api_key_name_mapper_array[index].api_key == key)
#else
        if(api_key_name_mapper_array[index].api_key == api_key)
#endif
        {
            key_name = api_key_name_mapper_array[index].key_name;
            break;
        }
    }

    if(key_name == NULL)
    {
        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetDebugKeyName", "Name not found for key:0x%x",key));
    }
    return key_name;
}

#if defined(CDI) && defined (ENABLE_AUTOMATIC_KEY_POSTING_FILE_IMPLEMENTATION)

/*******************************************************************************
 *
 *  Function Name : SaveAutoKeyPostConfig
 *  Description   : This function is used to save the captured Key Config to KeyConfig File.
 *
 *  Parameters    : None
 *  Changes       :
 *  Returns       : None
 *
 ******************************************************************************/
static void SaveAutoKeyPostConfig(void)
{
    UBYTE err;
    FILE *fp = NULL;
    AUTO_KEY_POSTING_NODE *auto_key_posting;

    OSSemPend(auto_key_capture_semaphore, OS_NO_TIMEOUT, &err);

    fp = fopen(AUTO_KEY_POST_CONFIG_FILE,"r");
    if(fp != NULL)
    {
        remove(AUTO_KEY_POST_CONFIG_FILE);
    }

    fp = fopen(AUTO_KEY_POST_CONFIG_FILE,"w+");
    if(fp != NULL)
    {
        fchmod(fileno(fp), 777);
        chown(fp, getuid(), getgid());
        /* Write Config File Header first - <FileReadToggleBit   EnableAutoCaptureToggleBit   EnableAutoKeyPostToggleBit>*/
        fprintf(fp,"%d %d %d\n",FALSE,FALSE,FALSE);
        /* Write Number of test iterations to be run(-1 specifies infinite count, User has to explicitly stop Key posting with Disable Key)*/
        fprintf(fp,"%lu\n",num_of_test_iterations);
        /* Write KeyCount in the header*/
        fprintf(fp,"%lu\n",auto_key_post_count);
        /* Header is followed by key Config - <KeyName   KeyID   Delay in Seconds>*/
        auto_key_posting = auto_key_posting_head;
        if(auto_key_posting != NULL)
        {
            do
            {
                fprintf(fp,"%s %lu %lu\n",GetDebugKeyName(auto_key_posting->key_value),auto_key_posting->key_value,auto_key_posting->delay_in_milli_seconds);
                auto_key_posting = auto_key_posting->next;
            }while(auto_key_posting != auto_key_posting_head);
        }
        fclose(fp);
    }
    OSSemPost(auto_key_capture_semaphore);
}


/*******************************************************************************
 *
 *  Function Name : ReadAutoKeyConfigHeader
 *  Description   :This function reads the Key Config File header and takes following actions based on the bits enabled:
 *                      1. If fileRead bit is toggled - the previous key Config in RAM is cleared and new config loaded from Config File.
 *                      2. If keyCapture Bit is toggled - Call EnableAutoKeyCapture(keyCapture Bit)
 *                      3. If keyPost Bit is toggled - Call EnableAutoKeyPosting(keyPost Bit)
 *
 *  Parameters    : None
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS ReadAutoKeyConfigHeader(void)
{
    STATUS status = NOT_OK;
    UBYTE err;
    FILE *fp=NULL;
    static int prev_file_bit =0,prev_capture_bit =0,prev_key_post_bit =0;
    int file_bit =0,capture_bit = 0,key_post_bit = 0;

    OSSemPend(auto_key_capture_semaphore, OS_NO_TIMEOUT, &err);

    if (NULL != (fp = fopen(DEFAULT_AUTO_KEY_POST_CONFIG_FILE,"r")))
    {
        /* By default try to read config file from default location */
        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ReadAutoKeyConfigHeader", "Loading %s",DEFAULT_AUTO_KEY_POST_CONFIG_FILE));
#if defined (FEATURE_CMAF_2_0)
        syslog(LOG_INFO, "Loading %s",DEFAULT_AUTO_KEY_POST_CONFIG_FILE);
#endif /* FEATURE_CMAF_2_0 */
    }
    else if (NULL != (fp = fopen(AUTO_KEY_POST_CONFIG_FILE,"r")))
    {
        /* Try to read config file from alternate location */
        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ReadAutoKeyConfigHeader", "Loading %s",AUTO_KEY_POST_CONFIG_FILE));
#if defined (FEATURE_CMAF_2_0)
        syslog(LOG_INFO, "Loading %s",AUTO_KEY_POST_CONFIG_FILE);
#endif /* FEATURE_CMAF_2_0 */

    }

    if(fp != NULL)
    {
        /* Read the Header bits from Config File */
        fscanf(fp,"%d %d %d",&file_bit,&capture_bit,&key_post_bit);
        fclose(fp);
        OSSemPost(auto_key_capture_semaphore);

        /* If fileRead bit is toggled - the previous key Config in RAM should be cleared and new config loaded from Config File. */
        if(file_bit != prev_file_bit)
        {
            ClearAutoKeyPostConfig();
            LoadAutoKeyPostConfig();
            prev_file_bit = file_bit;
        }

        /* If keyCapture Bit is toggled - Call EnableAutoKeyCapture */
        if(capture_bit != prev_capture_bit)
        {
            EnableAutoKeyCapture(capture_bit);
            prev_capture_bit = capture_bit;
        }

        /* If keyPost Bit is toggled - Call EnableAutoKeyPosting */
        else if(key_post_bit != prev_key_post_bit)
        {
            EnableAutoKeyPosting(key_post_bit);
            prev_key_post_bit = key_post_bit;
        }

        status = OK;
    }
    else
    {
        OSSemPost(auto_key_capture_semaphore);
    }
    return status;
}

/*******************************************************************************
 *
 *  Function Name : LoadAutoKeyPostConfig
 *  Description   : This function reads the config Keys from the file and loads it into RAM
 *
 *  Parameters    : None
 *  Changes       :
 *  Returns       : None
 *
 ******************************************************************************/
static void LoadAutoKeyPostConfig(void)
{
    UBYTE err;
    char key_str[100],time_str[100];
    ULONG key;
    int key_count;
    int num_of_keys_read = 0;
    ULONG delay;
    int file_bit = 0,capture_bit = 0,key_post_bit = 0;
    FILE *fp = NULL;

    auto_key_post_count = 0;
    OSSemPend(auto_key_capture_semaphore, OS_NO_TIMEOUT, &err);

    if (NULL != (fp = fopen(DEFAULT_AUTO_KEY_POST_CONFIG_FILE,"r")))
    {
        /* By default try to read config file from default location */
        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"LoadAutoKeyPostConfig", "Loading %s",DEFAULT_AUTO_KEY_POST_CONFIG_FILE));
#if defined (FEATURE_CMAF_2_0)
        syslog(LOG_INFO, "Loading %s",DEFAULT_AUTO_KEY_POST_CONFIG_FILE);
#endif /* FEATURE_CMAF_2_0 */

    }
    else if (NULL != (fp = fopen(AUTO_KEY_POST_CONFIG_FILE,"r")))
    {
        /* Try to read config file from alternate location */
        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"LoadAutoKeyPostConfig", "Loading %s",AUTO_KEY_POST_CONFIG_FILE));
#if defined (FEATURE_CMAF_2_0)
        syslog(LOG_INFO, "Loading %s",AUTO_KEY_POST_CONFIG_FILE);
#endif /* FEATURE_CMAF_2_0 */
    }

    if(fp!=NULL)
    {
        /* Read the header fields from the Config File*/
        fscanf(fp,"%d %d %d",&file_bit,&capture_bit,&key_post_bit);
        fscanf(fp,"%lu",&num_of_test_iterations);
        fscanf(fp,"%d",&key_count);
        while(num_of_keys_read != key_count)
        {
            fscanf(fp, "%s %lu %s",key_str,&key,time_str);
            /* If key value is unknown, look up the value from (Key Name ,Key Value) mapping*/
            if(key == 0)
            {
                key = GetDebugKeyID(key_str);
            }
            delay = strtoul(time_str,0,10);
            if(key != 0)
            {
                if (UpdateAutoKeyPostConfigNode(key,delay) != OK)
                {
                    /* If unable to create a node for key captured, abort loading keys and clear already captured data*/
                    ClearAutoKeyPostConfig();
                    break;
                }
                num_of_keys_read++;
            }
            else
            {
                /*If any Key value is not found, cannot load the data to RAM: Clear already captured data*/
                ClearAutoKeyPostConfig();
                break;
            }
        }
        fclose(fp);
    }
    OSSemPost(auto_key_capture_semaphore);
}

#endif

#endif /* ENABLE_AUTOMATIC_KEY_POSTING */


/*******************************************************************************
 *
 *  Function Name : KH_KQDB_GetDBIndexFromHandle
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
BOOLEAN IskeyEvent(ULONG event)
{
    BOOLEAN is_key_event = FALSE;

    if (((event & HDI_EV_KEY_PRESS) == HDI_EV_KEY_PRESS)
        || (event == HDI_EV_KEY_HCI)
        || (event == HDI_EV_SWIPE_KEY_HCI))
    {
        is_key_event = TRUE;
    }
    return is_key_event;
}

/*******************************************************************************
 *
 *  Function Name : IsIRKeyDisabled
 *  Description   : Get list of keys to be disabled and compare with the key press
 *                  Added function as part of infrastructure development.
 *  Parameters    : key event; list of Keys to be blocked
 *  Changes       :
 *  Returns       : Boolean, True or False
 *
 ******************************************************************************/
BOOLEAN IsIRKeyDisabled(ULONG event)
{
    BOOLEAN ir_key_status = FALSE;
    if (f_ir_key_status == TRUE)
    {
        ir_key_status = TRUE;
        /* Todo: compare key press & list of specific keys to be disabled*/
        /* added as part of infrastructure activity */
    }
    return ir_key_status;
}

/*******************************************************************************
 *
 *  Function Name : KH_KQDB_GetDBIndexFromHandle
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS KH_HandleKey(ULONG event, void *payload, USHORT payload_size, KEY_ORIGIN key_origin)
{
    STATUS status = OK;

#ifdef ADVANCE_KEY_EVENT
    KEY_HANDLING_STATUS key_handling_status  = KEY_HANDLING_STATUS_CONTINUE;
    USHORT indx = 0;
    ULONG key_event;
    KEY_STATUS key_status;
    KEY_HANDLING_INTERNAL_STATE int_state = KEY_HANDLING_INTERNAL_STATE_NONE;
#endif

    if (TRUE == IsIRKeyDisabled(event))
    {
        KEYHANDLING_DBG((
                CORE_SEVERITY_NONE, INS_FILE_LINE,
                "KH_HandleKey","Key EVENT (0x%x) IR Key blocked",event));
        /* Dont process the keys. Just block it */
        return status;
    }

#ifndef FEATURE_CMAF_2_0
    if (NotifyExternalKeyPressHandler != NULL)
    {
        NotifyExternalKeyPressHandler(event, payload, payload_size);
    }
#endif
    /* ULive01952830: Support For Swipe Key Functionality */
    if(HDI_EV_SWIPE_KEY_HCI == event)
    {
        status = HandleSwipeKeyEvent((HDI_SWIPE_KEY_HCI *)payload);
    }
    else
    {
#ifndef ADVANCE_KEY_EVENT
#ifdef DEBUG_OVER_IP_USED
        Key_Log_AddKeyToList( *((ULONG *)payload), KEY_STATUS_COMPLETE);
#endif /* DEBUG_OVER_IP_USED */
#ifdef ENABLE_AUTOMATIC_KEY_POSTING
        if ((GetAutoKeyPostingState() == TRUE) && (event == HDI_EV_KEY_HCI) &&
        (key_origin == KEY_ORIGIN_SHIM) && ((((PL_KEY_HCI* )payload)->key_event) != AUTOMATIC_KEY_POST_ENABLE_KEY))
        {
            /* Dont process the keys. Just block it. */
            return OK;
        }
#endif /* ENABLE_AUTOMATIC_KEY_POSTING */

        status = KeyPostToCore(payload, payload_size, event);
#else
        if (GetSelfTestStatus() == ST_ENABLED)
        {
            /* Re-direct to selftest task */
            status = OSQEasyPost(payload, (UBYTE)payload_size, STT_EV_QUEUE, OSGetTaskID(),
                                 STT_TASK, event);
        }
        else
        {
            key_event = KH_ExtractKeyEvent(event, payload, payload_size);
            key_status = KH_GetKeyStatus(event, payload, payload_size);

#ifdef ENABLE_LONG_KEY_PRESS_BEHAVIOR
            KH_HandleLongKeyPressBehavior(event, payload, payload_size);
#endif

#ifdef ENABLE_AUTOMATIC_KEY_POSTING
            if ((GetAutoKeyPostingState() == TRUE) &&
                (key_origin == KEY_ORIGIN_SHIM) && (key_event != AUTOMATIC_KEY_POST_ENABLE_KEY))
            {
                /* Dont process the keys. Just block it. */
                return OK;
            }
#endif /* ENABLE_AUTOMATIC_KEY_POSTING */

            KEYHANDLING_DBG((
                CORE_SEVERITY_NONE, INS_FILE_LINE,
                "KH_HandleKey",
                "Key EVENT (0x%x)   key status[%d]",
                key_event,
                key_status));

            #ifdef GRAPHICS_CANVAS_DUMP
            CANVAS_DBG(("key pressed 0x%x", key_event));
            if ( (ENABLE_KEY_PRESS_DUMP) && (key_event == CANVAS_DUMP_TRIGGER_KEY) && ((((PL_KEY_HCI* )payload)->key_state) == KEY_DOWN))
            {
                CANVAS_DBG(("CanvasDump_dumpAllCachedCanvas on Key:%X", key_event));
                CanvasDump_dumpAllCachedCanvas("KD");
            }
            #endif /* GRAPHICS_CANVAS_DUMP */

            while(KH_HandleDebugs[indx] != NULL)
            {
                KH_HandleDebugs[indx](key_event, key_status);
                indx++;
            }

            indx = 0;

            while((key_handling_status == KEY_HANDLING_STATUS_CONTINUE)
                && (KH_HandleFeatures[indx] != NULL))
            {
                key_handling_status = KH_HandleFeatures[indx](key_event, key_status);
                indx++;
            }

            if(key_handling_status == KEY_HANDLING_STATUS_CONTINUE)
            {
                if(IS_FP_GROUP_KEY_EVENT(event))
                {
                    status = KH_HandleFrontPanelGroupKeyEvent(event, payload, payload_size);
                }
                else
                {
                    int_state = KH_GetKeyHandlingInternalState();

                    if(VALID_KEY_HANDLING_INTERNAL_STATE(int_state))
                    {
                        status = KH_HandleKeyInInternalState[int_state](event, payload, payload_size);
                    }
                    else
                    {
                        KEYHANDLING_DBG((
                            CORE_SEVERITY_NONE, INS_FILE_LINE,
                            "KH_HandleKey",
                            "CRITICAL: Key Handling Internal STATE [%d] not valid",
                            int_state));
                    }
                }
                corehdi_last_key_time = OSTimeGet();    /* CQ1736345 */
            }
        }
#endif /* ADVANCE_KEY_EVENT */
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : HandleSwipeKeyEvent
 *  Description   : for handling swipe key event and post to Application
 *  Parameters    : HDI_SWIPE_KEY_HCI *payload
 *  Changes       :
 *  Returns       : OS_STATUS
 *
 ******************************************************************************/
static STATUS HandleSwipeKeyEvent(HDI_SWIPE_KEY_HCI *payload)
{
    STATUS status = NOT_OK;
    PL_KEY_SWIPE_HCI pl_key_swipe_hci = {0};

    if(NULL != payload)
    {
        status = HdiSwipeKeySpeedToApiKeySpeed(payload->speed_level, &(pl_key_swipe_hci.speed_level));

        if(OK == status)
        {
            status = HdiSwipeKeyDirectionToApiKeyDirection(payload->direction_side, &(pl_key_swipe_hci.direction_side));

            if(OK == status)
            {
                /* getting the current time in ticks */
                pl_key_swipe_hci.time = OSTimeGet();

                /* Posting to Application */
                status = OSQEasyPost(&pl_key_swipe_hci, sizeof(pl_key_swipe_hci), APP_EV_QUEUE,
                                     OSGetTaskID(), APP_TASK, EV_KEY_SWIPE_HCI);

                if(OS_NO_ERR != status)
                {
                    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HandleSwipeKeyEvent","Posting to App failed with status: %d",
                                              status));
                }
            }
            else
            {
                KEYHANDLING_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "HandleSwipeKeyEvent",
                    "HdiSwipeKeyDirectionToApiKeyDirection !!! FAILED !!!"));
            }
        }
        else
        {
            KEYHANDLING_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "HandleSwipeKeyEvent",
                "HdiSwipeKeySpeedToApiKeySpeed !!! FAILED !!!"));
        }
    }
    else
    {
        KEYHANDLING_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "HandleSwipeKeyEvent",
            "Payload from SHIM is NULL"));
    }
    return status;
}

/*******************************************************************************
 *
 *  Function Name : HdiSwipeKeySpeedToApiKeySpeed
 *  Description   : Mapping of HDI swipe key speed to Application swipe key speed
 *  Parameters    : [IN]SPEED_LEVEL hdi_speed
 *                  [OUT]API_GESTURE_SPEED *api_speed
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS HdiSwipeKeySpeedToApiKeySpeed(SPEED_LEVEL hdi_speed, API_GESTURE_SPEED *api_speed)
{
    STATUS status = OK;

    switch(hdi_speed)
    {
        case HCI_SPEED_LOW:
            *api_speed = GESTURE_SPEED_LOW;
            break;

        case HCI_SPEED_MEDIUM:
            *api_speed = GESTURE_SPEED_MEDIUM;
            break;

        case HCI_SPEED_HIGH:
            *api_speed = GESTURE_SPEED_HIGH;
            break;

        default:
            status = NOT_OK;
            break;
    }
    return status;
}

/*******************************************************************************
 *
 *  Function Name : HdiSwipeKeyDirectionToApiKeyDirection
 *  Description   : Mapping of HDI swipe key direction to Application swipe key direction
 *  Parameters    : [IN]GESTURE_DIRECTION hdi_dir
 *                  [OUT]API_GESTURE_DIRECTION *api_dir
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/

static STATUS HdiSwipeKeyDirectionToApiKeyDirection(GESTURE_DIRECTION hdi_dir, API_GESTURE_DIRECTION *api_dir)
{
    STATUS status = OK;

    switch(hdi_dir)
    {
        case HCI_DIR_LEFT:
            *api_dir = GESTURE_DIR_LEFT;
            break;

        case HCI_DIR_RIGHT:
            *api_dir = GESTURE_DIR_RIGHT;
            break;

        case HCI_DIR_UP:
            *api_dir = GESTURE_DIR_UP;
            break;

        case HCI_DIR_DOWN:
            *api_dir = GESTURE_DIR_DOWN;
            break;

        case HCI_DIAGNAL_RIGHT_UP:
            *api_dir = GESTURE_DIR_DIAGNAL_RIGHT_UP;
            break;

        case HCI_DIAGNAL_RIGHT_DOWN:
            *api_dir = GESTURE_DIR_DIAGNAL_RIGHT_DOWN;
            break;

        case HCI_DIAGNAL_LEFT_UP:
            *api_dir = GESTURE_DIR_DIAGNAL_LEFT_UP;
            break;

        case HCI_DIAGNAL_LEFT_DOWN:
            *api_dir = GESTURE_DIR_DIAGNAL_LEFT_DOWN;
            break;

        default:
            status = NOT_OK;
            break;
    }
    return status;
}

/*******************************************************************************
 *
 *  Function Name : GetTicksSinceLastKeyPress
 *  Description   : for getting the time in ticks since last key press.
 *  Parameters    : ULONG *ticks
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
void GetTicksSinceLastKeyPress(ULONG *num_ticks)
{
    ULONG current_ticks;

    /* getting the current time in ticks */
    current_ticks = OSTimeGet();

    /* diff between current time and either last key time OR last upnp event time
	   whichever is latest */
    *num_ticks = current_ticks - (corehdi_last_key_time > upnp_last_event_time ? corehdi_last_key_time : upnp_last_event_time);
}

/************************************************************************************
 *
 *  Function Name : SetTicksSinceLastUpnpEvent
 *  Description   : This function is used for setting the time in ticks since
 *                  last upnp event reached to STB TIME.
 *  Parameters    : void
 *  Changes       :
 *  Returns       : Nothing
 *
 ************************************************************************************/
void SetTicksSinceLastUpnpEvent(void)
{
    /* getting the current time in ticks and updating the last_key_time*/
    upnp_last_event_time = OSTimeGet();
}

/*******************************************************************************
 *
 *  Function Name : RegisterExternalKeyPressHandler
 *  Description      : Registers the callback to be invoked upon key press
 *  Parameters      : Handler function
 *  Returns            : void
 *
 ******************************************************************************/
void RegisterExternalKeyPressHandler(_in_ ExternalKeyPressHandler handler)
{
    NotifyExternalKeyPressHandler = handler;
}

/*******************************************************************************
 *
 *  Function Name : UnRegisterExternalKeyPressHandler
 *  Description      : UnRegisters the callback. When unregisters happens during a key
 *                          press, there is chance of crash in callback invocation. This function
 *                          needs to be invoked after fixing this synchonization issue with KH_HandleKey.
 *  Parameters      : void
 *  Returns           : void
 *
 ******************************************************************************/
void UnRegisterExternalKeyPressHandler(void)
{
    NotifyExternalKeyPressHandler = NULL;
}

#ifdef FEATURE_CMAF_2_0

#ifdef ENABLE_AUTOMATIC_KEY_POSTING
static STATUS CMAF_JVM_HandleKey(ULONG event, void *payload, USHORT payload_size, KEY_ORIGIN key_origin)
{
    OS_STATUS status = OS_COULD_NOT_POST;
    ULONG temp_msg_ev = 0U;
    UBYTE *key_state_string = (UBYTE*)"";
    PL_KEY_HCI pl_key_hci = {0};

    if(event == HDI_EV_KEY_HCI)
    {
        memcpy(&pl_key_hci,payload,sizeof(pl_key_hci));

        key_state_string = (UBYTE*)((pl_key_hci.key_state == KEY_UP) ? "KEY_UP" : "KEY_DOWN");
        status = HdiKeyToApiKey(pl_key_hci.key_event, &temp_msg_ev, (const UBYTE*)key_state_string);
#if defined(ENABLE_CMAF_LOGS)
        syslog (LOG_ERR,"core keyhandling CMAF_JVM_HandleKey HdiKeyToApiKey returns status 0x:%X  temp_msg_ev 0x:%X \n",status, temp_msg_ev);
#endif

        if (status == OK)
        {
            pl_key_hci.key_event = temp_msg_ev;
            pl_key_hci.time = OSTimeGet();  /* record time of key press */
            status = OSQEasyPost(&pl_key_hci, sizeof(pl_key_hci), APP_EV_QUEUE,
                                 OSGetTaskID(), APP_TASK, EV_KEY_HCI);
#if defined(ENABLE_CMAF_LOGS)
            syslog (LOG_ERR,"core keyhandling CMAF_JVM_HandleKey OSQEasyPost returns status 0x:%X  \n",status);
#endif

        }

    }
    return status;
}
#endif /* ENABLE_AUTOMATIC_KEY_POSTING */


static STATUS gfxKeyEventHandlerCB(GfxKeyEventInfo* event_info)
{
    OS_STATUS status = OK;
    errno_t err_status = EINVAL;
    PL_KEY_HCI pl_key_hci = {0};
#ifdef ENABLE_AUTOMATIC_KEY_POSTING
    status = CMAF_JVM_HandleKey(event_info->event,event_info->payload,event_info->payload_size,event_info->key_origin);
    if(status != OK)
    {
        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"gfxKeyEventHandlerCB","Status: %d(0x%x)", status, status));
    }
#else /* ENABLE_AUTOMATIC_KEY_POSTING */
    /* when relaunching itv app, for same key event which dismissed UI in EPG(key press event),
       the corresponding key release event gets handled by itv app & it exits immediately.
       since key release event is not used by itv apps navigation, skipped the KEY_UP event
       propagation.
     */
    if((event_info != NULL) && (event_info->event == HDI_EV_KEY_HCI))
    {
        err_status = memcpy_s(&pl_key_hci, sizeof(PL_KEY_HCI), event_info->payload, sizeof(PL_KEY_HCI));
        if (EOK == err_status)
        {
            if (pl_key_hci.key_state != KEY_UP)
            {
                KH_HandleKey(event_info->event,event_info->payload,event_info->payload_size,event_info->key_origin);
            }
        }
    }
#endif /* ENABLE_AUTOMATIC_KEY_POSTING */
    return status;
}

/*******************************************************************************
 *
 *  Function Name : APIRegisterForGFXKeyEvents
 *  Description   : Registers the callback to be invoked upon key press
                    registers the KH_HandleKey as the handler
 *  Parameters    : void
 *  Returns       : STATUS
 *
 ******************************************************************************/
unsigned int APIRegisterForGFXKeyEvents(void)
{
    STATUS retStat = OK;

    KEYHANDLING_DBG((
        CORE_SEVERITY_NONE, INS_FILE_LINE,
        "APIRegisterForGFXKeyEvents",
        "with Window Manager"));

#ifdef ENABLE_DV3_OPENGL_MULTI_PROC_MODE
    f_GFXClientHandle = APIGFXKeyEvent_RegisterKeyEvents(gfxKeyEventHandlerCB, GFX_INPROC_CLIENT_TYPE_ACTIVE);
#endif /* ENABLE_DV3_OPENGL_MULTI_PROC_MODE */

    if(f_GFXClientHandle == 0) {
        retStat = NOT_OK;
        KEYHANDLING_DBG((
            CORE_SEVERITY_NONE, INS_FILE_LINE,
            "APIRegisterForGFXKeyEvents",
            "Registration FAILED"));
    } else  {
        KEYHANDLING_DBG((
        CORE_SEVERITY_NONE, INS_FILE_LINE,
        "APIRegisterForGFXKeyEvents",
        "Registration Statue : %d",retStat));
    }
    return (unsigned int)retStat;
}

/*******************************************************************************
 *
 *  Function Name : APIUnRegisterGXFKeyEvents
 *  Description   : UnRegisters the callback. When unregisters happens during a key
 *                  press, there is chance of crash in callback invocation. This function
 *                  needs to be invoked after fixing this synchonization issue with KH_HandleKey.
 *  Parameters    : void
 *  Returns       : STATUS
 *
 ******************************************************************************/
unsigned int APIUnRegisterGXFKeyEvents(void)
{
    STATUS retStat = NOT_OK;

    KEYHANDLING_DBG((
        CORE_SEVERITY_NONE, INS_FILE_LINE,
        "APIUnRegisterGXFKeyEvents",
        "with Window Manager"));

    /*unregister with graphiocs */
#ifdef ENABLE_DV3_OPENGL_MULTI_PROC_MODE
    retStat = APIGFXKeyEvent_UnRegisterKeyEvents(f_GFXClientHandle);
#endif /* ENABLE_DV3_OPENGL_MULTI_PROC_MODE */

    return (unsigned int) retStat;
}
#endif    /*  FEATURE_CMAF_2_0   */
/*******************************************************************************
 *
 *  Function Name : APIUpdateIRKeyPostingStatus
 *  Description   : Update variable to disable/enable IR key posting based on REF request
 *  Parameters    : BOOLEAN
 *  Returns       : STATUS
 *
 ******************************************************************************/
void APIUpdateIRKeyPostingStatus (BOOLEAN ir_key_status)
{
    f_ir_key_status = ir_key_status;
}
