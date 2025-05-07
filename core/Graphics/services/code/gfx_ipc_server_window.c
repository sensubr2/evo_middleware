/* *****************************************************************************
*  Copyright (c) 2013  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd (Now part of CISCO), without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
********************************************************************************
*
*  File Name     :
*  Description   : Graphics window manager server side implementation. This
*                  module is just to encapsulate GFX plane into a container
*                  called window, so that we can associate event (key,
*                  mouse, etc) to that window.
*  Assumption  :
*  Author         :
*  Module/Component: Graphics
*  Date            :
********************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:     $$Author:     $$Date:    $
*
*******************************************************************************/
#include <ucos.h> /*ULONG*/

#include "hditype.h"
#include "hdievent.h"
#include "hdiscart.h"

#include "xtv1_037.h"
#include "x37_init.h"

#include "davinciapi.h"/*int32_t*/
#include "type.h"
#include "apitype.h"
#include "apievent.h"
#include "apiusrio.h"
#include "apisvm.h"

#include "davinciheap.h"
#include "cdi.h"
#include "davinciapi_type.h"
#include "plane.h"

#include "system_common.h"
#include "ipcutil_msg.h"
#include "ipcutil.h"

#include "gfx_clientapi.h"
#include "gfx_clientapi_plane_xegl_stream.h"
#include "gfx_clientapi_plane.h"
#include "gfx_ipc_msg_id.h"
#include "gfx_ipc_types.h"
#include "gfx_ipc_common_config.h"
#include "gfx_ipc_server_client_manager.h"
#include "gfx_ipc_server_gralloc.h"
#include "davinciapi_type.h"
#include "gfx_ipc_server_xegl_plane.h"
#include "gfx_ipc_server_window.h"
#include "keyhandling.h"
#include "apigfxkeyevent.h"
#if defined (FEATURE_CMAF_2_0) && defined (ADVANCE_KEY_EVENT)
#include "systemconfig_common.h"
#include "systemconfig.h"
#endif
/* SafeC includes */
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"

#if defined(ENABLE_CMAF_LOGS)
#include <syslog.h>
#endif /* ENABLE_CMAF_LOGS */

#define DV3_WINDOW_MAX_NO_CLIENT                 (20)
#if defined (FEATURE_CMAF_2_0) && defined (ADVANCE_KEY_EVENT)
#define ADVANCE_KEY_CONFIG_FILE "advancekey.cfg"
#define ADVANCE_KEY_CONFIG_SECTION "ADVANCE_KEY"
#define ADVANCE_KEY_LIST_SIZE "ADVANCE_KEY_LIST_SIZE"
#define ADVANCE_KEY_LIST_MAX_SIZE (80)
#define ADVANCE_KEY_STR_LEN (50)
#define MAX_HDI_EV_KEYS (103)

/* Hot keys details on Advance key config file */
#define ADVANCE_KEY_HOT_KEY_CONFIG_SECTION "HOT_KEY"
#define ADVANCE_KEY_HOT_KEY_LIST_SIZE "HOT_KEY_LIST_SIZE"
#define ADVANCE_KEY_HOT_KEY_LIST_MAX_SIZE (20)
#endif

typedef struct
{
    int32_t clientID;
    void *planeHandle;
    DV3_WINDOW_CLIENT_TYPE clientType;
    int32_t visibility;
}DV3_WINDOW_CLIENT_INFO;

typedef struct
{
    DV3_WINDOW_CLIENT_INFO clients[DV3_WINDOW_MAX_NO_CLIENT];
    int32_t initialized;
}DV3_WINDOW_MANAGER;

typedef struct _GFX_CACHED_KEY_INFO
{
    BOOLEAN cache_status;
    GfxKeyEventInfo keyEventInfo;
    PL_KEY_HCI hciKey;
}GFX_CACHED_KEY_INFO;

#if defined (FEATURE_CMAF_2_0) && defined (ADVANCE_KEY_EVENT)
typedef struct
{
    char keyName[ADVANCE_KEY_STR_LEN];
    uint32_t  keyId;
}AdvKeyMapping;

/******************ADVANCE EVENT KEY MAP***************/
AdvKeyMapping Adv_Key_Map[MAX_HDI_EV_KEYS] ={
    {"HDI_EV_KEY_STANDBY",HDI_EV_KEY_STANDBY},
    {"HDI_EV_KEY_TV",HDI_EV_KEY_TV},
    {"HDI_EV_KEY_MENU",HDI_EV_KEY_MENU},
    {"HDI_EV_KEY_INFO",HDI_EV_KEY_INFO},
    {"HDI_EV_KEY_INFO_B",HDI_EV_KEY_INFO_B},
    {"HDI_EV_KEY_CANCEL",HDI_EV_KEY_CANCEL},
    {"HDI_EV_KEY_MOSAIC",HDI_EV_KEY_MOSAIC},
    {"HDI_EV_KEY_GUIDE_B",HDI_EV_KEY_GUIDE_B},
    {"HDI_EV_KEY_GUIDE",HDI_EV_KEY_GUIDE},
    {"HDI_EV_KEY_HELP",HDI_EV_KEY_HELP},
    {"HDI_EV_KEY_MUTE",HDI_EV_KEY_MUTE},
    {"HDI_EV_KEY_VOLUME_UP",HDI_EV_KEY_VOLUME_UP},
    {"HDI_EV_KEY_VOLUME_DN",HDI_EV_KEY_VOLUME_DN},
    {"HDI_EV_KEY_ZERO",HDI_EV_KEY_ZERO},
    {"HDI_EV_KEY_ONE",HDI_EV_KEY_ONE},
    {"HDI_EV_KEY_TWO",HDI_EV_KEY_TWO},
    {"HDI_EV_KEY_THREE",HDI_EV_KEY_THREE},
    {"HDI_EV_KEY_FOUR",HDI_EV_KEY_FOUR},
    {"HDI_EV_KEY_FIVE",HDI_EV_KEY_FIVE},
    {"HDI_EV_KEY_SIX",HDI_EV_KEY_SIX},
    {"HDI_EV_KEY_SEVEN",HDI_EV_KEY_SEVEN},
    {"HDI_EV_KEY_EIGHT",HDI_EV_KEY_EIGHT},
    {"HDI_EV_KEY_NINE",HDI_EV_KEY_NINE},
    {"HDI_EV_KEY_UP",HDI_EV_KEY_UP},
    {"HDI_EV_KEY_DOWN",HDI_EV_KEY_DOWN},
    {"HDI_EV_KEY_LEFT",HDI_EV_KEY_LEFT},
    {"HDI_EV_KEY_RIGHT",HDI_EV_KEY_RIGHT},
    {"HDI_EV_KEY_SELECT",HDI_EV_KEY_SELECT},
    {"HDI_EV_KEY_PLAY",HDI_EV_KEY_PLAY},
    {"HDI_EV_KEY_RECORD",HDI_EV_KEY_RECORD},
    {"HDI_EV_KEY_STOP",HDI_EV_KEY_STOP},
    {"HDI_EV_KEY_PAUSE",HDI_EV_KEY_PAUSE},
    {"HDI_EV_KEY_REWIND",HDI_EV_KEY_REWIND},
    {"HDI_EV_KEY_FASTFORWARD",HDI_EV_KEY_FASTFORWARD},
    {"HDI_EV_KEY_SKIP_REWIND",HDI_EV_KEY_SKIP_REWIND},
    {"HDI_EV_KEY_FACE_HAPPY",HDI_EV_KEY_FACE_HAPPY},
    {"HDI_EV_KEY_FACE_SAD",HDI_EV_KEY_FACE_SAD},
    {"HDI_EV_KEY_PLAY_B",HDI_EV_KEY_PLAY_B},
    {"HDI_EV_KEY_RECORD_B",HDI_EV_KEY_RECORD_B},
    {"HDI_EV_KEY_PAUSE_B",HDI_EV_KEY_PAUSE_B},
    {"HDI_EV_KEY_REWIND_B",HDI_EV_KEY_REWIND_B},
    {"HDI_EV_KEY_FASTFORWARD_B",HDI_EV_KEY_FASTFORWARD_B},
    {"HDI_EV_KEY_SKIP_REWIND_B",HDI_EV_KEY_SKIP_REWIND_B},
    {"HDI_EV_KEY_SKIP_FORWARD_B",HDI_EV_KEY_SKIP_FORWARD_B},
    {"HDI_EV_KEY_RED",HDI_EV_KEY_RED},
    {"HDI_EV_KEY_RED_B",HDI_EV_KEY_RED_B},
    {"HDI_EV_KEY_GREEN",HDI_EV_KEY_GREEN},
    {"HDI_EV_KEY_GREEN_B",HDI_EV_KEY_GREEN_B},
    {"HDI_EV_KEY_YELLOW",HDI_EV_KEY_YELLOW},
    {"HDI_EV_KEY_YELLOW_B",HDI_EV_KEY_YELLOW_B},
    {"HDI_EV_KEY_BLUE",HDI_EV_KEY_BLUE},
    {"HDI_EV_KEY_BLUE_B",HDI_EV_KEY_BLUE_B},
    {"HDI_EV_KEY_CHAN_UP",HDI_EV_KEY_CHAN_UP},
    {"HDI_EV_KEY_CHAN_DN",HDI_EV_KEY_CHAN_DN},
    {"HDI_EV_KEY_BOX_OFFICE",HDI_EV_KEY_BOX_OFFICE},
    {"HDI_EV_KEY_CUST_SERV",HDI_EV_KEY_CUST_SERV},
    {"HDI_EV_KEY_INTERACTIVE",HDI_EV_KEY_INTERACTIVE},
    {"HDI_EV_KEY_PARENTAL",HDI_EV_KEY_PARENTAL},
    {"HDI_EV_KEY_LIST",HDI_EV_KEY_LIST},
    {"HDI_EV_KEY_ENTER",HDI_EV_KEY_ENTER},
    {"HDI_EV_KEY_DASH",HDI_EV_KEY_DASH},
    {"HDI_EV_KEY_LOW_BATTERY",HDI_EV_KEY_LOW_BATTERY},
    {"HDI_EV_KEY_PREV_CHAN",HDI_EV_KEY_PREV_CHAN},
    {"HDI_EV_KEY_TV_ON",HDI_EV_KEY_TV_ON},
    {"HDI_EV_KEY_TV_OFF",HDI_EV_KEY_TV_OFF},
    {"HDI_EV_KEY_LIST_B",HDI_EV_KEY_LIST_B},
    {"HDI_EV_KEY_DIMMING",HDI_EV_KEY_DIMMING},
    {"HDI_EV_TV_UNI_ONLY_KEY",HDI_EV_TV_UNI_ONLY_KEY},
    {"HDI_EV_AV1_UNI_ONLY_KEY",HDI_EV_AV1_UNI_ONLY_KEY},
    {"HDI_EV_AV2_UNI_ONLY_KEY",HDI_EV_AV2_UNI_ONLY_KEY},
    {"HDI_EV_TVAV_UNI_ONLY_KEY",HDI_EV_TVAV_UNI_ONLY_KEY},
    {"HDI_EV_SAT_TV_NOT_PROGRAMMED",HDI_EV_SAT_TV_NOT_PROGRAMMED},
    {"HDI_EV_TVAV_TV_NOT_PROGRAMMED",HDI_EV_TVAV_TV_NOT_PROGRAMMED},
    {"HDI_EV_TV_SAT_ONLY_KEY",HDI_EV_TV_SAT_ONLY_KEY},
    {"HDI_EV_AV1_SAT_ONLY_KEY",HDI_EV_AV1_SAT_ONLY_KEY},
    {"HDI_EV_AV2_SAT_ONLY_KEY",HDI_EV_AV2_SAT_ONLY_KEY},
    {"HDI_EV_KEY_FORMAT",HDI_EV_KEY_FORMAT},
    {"HDI_EV_KEY_FORMAT_B",HDI_EV_KEY_FORMAT_B},
    {"HDI_EV_KEY_MENU_B",HDI_EV_KEY_MENU_B},
    {"HDI_EV_KEY_ZERO_B",HDI_EV_KEY_ZERO_B},
    {"HDI_EV_KEY_ONE_B",HDI_EV_KEY_ONE_B},
    {"HDI_EV_KEY_TWO_B",HDI_EV_KEY_TWO_B},
    {"HDI_EV_KEY_THREE_B",HDI_EV_KEY_THREE_B},
    {"HDI_EV_KEY_FOUR_B",HDI_EV_KEY_FOUR_B},
    {"HDI_EV_KEY_FIVE_B",HDI_EV_KEY_FIVE_B},
    {"HDI_EV_KEY_SIX_B",HDI_EV_KEY_SIX_B},
    {"HDI_EV_KEY_SEVEN_B",HDI_EV_KEY_SEVEN_B},
    {"HDI_EV_KEY_EIGHT_B",HDI_EV_KEY_EIGHT_B},
    {"HDI_EV_KEY_NINE_B",HDI_EV_KEY_NINE_B},
    {"HDI_EV_KEY_INTERACTIVE_B",HDI_EV_KEY_INTERACTIVE_B},
    {"HDI_EV_KEY_ENTER_B",HDI_EV_KEY_ENTER_B},
    {"HDI_EV_KEY_DASH_B",HDI_EV_KEY_DASH_B},
    {"HDI_EV_FP_KEY_UP",HDI_EV_FP_KEY_UP},
    {"HDI_EV_FP_KEY_DOWN",HDI_EV_FP_KEY_DOWN},
    {"HDI_EV_FP_KEY_LEFT",HDI_EV_FP_KEY_LEFT},
    {"HDI_EV_FP_KEY_RIGHT",HDI_EV_FP_KEY_RIGHT},
    {"HDI_EV_FP_KEY_CHAN_UP",HDI_EV_FP_KEY_CHAN_UP},
    {"HDI_EV_FP_KEY_CHAN_DN",HDI_EV_FP_KEY_CHAN_DN},
    {"HDI_EV_FP_KEY_VOLUME_UP",HDI_EV_FP_KEY_VOLUME_UP},
    {"HDI_EV_FP_KEY_VOLUME_DN",HDI_EV_FP_KEY_VOLUME_DN},
    {"HDI_EV_FP_KEY_PRIVATE_100",HDI_EV_FP_KEY_PRIVATE_100},
    {"HDI_EV_IR_KEY_FASTFORWARD",HDI_EV_IR_KEY_FASTFORWARD},
    {"HDI_EV_IR_KEY_REWIND",HDI_EV_IR_KEY_REWIND}};
/****************ADVANCE EVENT KEY MAP END****************/

static BOOLEAN f_keyVerified = FALSE;
static BOOLEAN f_repeatValid = FALSE;
static uint32_t f_numAdvConfigKeys = 0;
static uint32_t *f_advKeyList = NULL;
static uint32_t f_advKeyNumHotKeys = 0;
static uint32_t *f_advKeyHotKeyList = NULL;
#endif

#if defined (FEATURE_CMAF_2_0)
static isRequiredToCacheKeyEvent f_checkKeyEventToBeCached = NULL;
static GFX_CACHED_KEY_INFO f_cached_key_info = {0};

static BOOLEAN checkKeyEventToBeCached(void);
static BOOLEAN isStandbyOutKey(uint32_t key_code);
#endif
static int32_t getVisibleClient();
static void setClientVisibility(int32_t clientID, WINDOW_VISIBILITY visibility);
static void removeClientInfoFromList(int32_t clientID);
static int32_t addClientInfoToList(int32_t clientID, DV3_WINDOW_CLIENT_TYPE type, void *planeHandle);
static DV3_WINDOW_CLIENT_INFO * getClientInfoFromList(int32_t clientID);
static void sendWindowEventToClient(int32_t clientId, GfxKeyEventInfo* event_info);
static int32_t isHotKey(int32_t key_code);
static int32_t GFXIPCServer_WindowInit(void);
#if defined (FEATURE_CMAF_2_0) && defined (ADVANCE_KEY_EVENT)
static void getAdvanceKeyID(char *key_str, uint32_t *key_id);
static BOOLEAN isRepeatableKey(uint32_t key_id);
#endif


static DV3_WINDOW_MANAGER f_window_manager = {{0}};

int32_t GFXIPCServer_createWindow(int32_t clientID, DV3_WINDOW_CLIENT_TYPE type, void *planeHandle)
{
    int32_t status = ERR_DAVINCI_OK;

    GFXIPCServer_WindowInit();

    status = addClientInfoToList(clientID, type, planeHandle);


    DBG((CVR_MJR, MOD_SRV,"addClientInfoToList for client [%d] with plane handle [[0x%08x (%d)]] has  %s", 
            clientID,planeHandle,planeHandle,(status==ERR_DAVINCI_OK?"SUCCEDED":"FAILED")));
    if(status != ERR_DAVINCI_OK)
    {
        DBG((CVR_ERR, MOD_SRV, "max num client exceeded"));
    }

    return status;
}

int32_t GFXIPCServer_DestroyWindow(int32_t clientID)
{
    removeClientInfoFromList(clientID);

    return ERR_DAVINCI_OK;
}
//The engine is expected to properly call Show and Hide visibility for different windows
int32_t GFXIPCServer_setWindowVisibility(int32_t clientID, WINDOW_VISIBILITY visibility)
{
    int32_t status = ERR_DAVINCI_OK;
    GFXIPCServerConnectionNode *connection = GFXIPCServer_getClientNode(clientID);
    DV3_WINDOW_CLIENT_INFO * client_node = NULL;
    GFX_IPC_FN_TYPE_SET_PLANE_VISIBILITY plane_visibility = {0};

    if(connection == NULL)
    {
        DBG((CVR_FTL, MOD_SRV, "Invalid  client id = %d", clientID));
        status =  ERR_DAVINCI_BADPARAM;
    }
    else
    {
        client_node = getClientInfoFromList(clientID);

        if(client_node)
        {
            DBG((CVR_MJR, MOD_SRV,"setting window visibility of client [%d] with plane handle [[0x%08x (%d)]] to %s", 
            clientID,client_node->planeHandle,client_node->planeHandle,(visibility==WINDOW_VISIBILITY_SHOW?"SHOW":"HIDE")));

            if(client_node->clientType == DV3_WINDOW_CLIENT_TYPE_LOCAL) {
                /*if this client is a LOCAL client, then set the focused client only*/
                DBG((CVR_MJR, MOD_SRV,"client is local client"));
            }
            else {
                plane_visibility.clientID = clientID;
                plane_visibility.planeHandle = client_node->planeHandle;
                plane_visibility.visibility = visibility;
                status = GFXIPCServer_setPlaneVisibility(plane_visibility);
            }
            setClientVisibility(clientID, visibility);
        }
        else
        {
            DBG((CVR_FTL, MOD_SRV, "Unable to retrieve client info"));
        }
    }

    return status;
}

static STATUS GFX_MapCoreToWindowEvent(ULONG event, void *payload, GFX_IPC_WINDOW_EVENT *window_event)
{
    int32_t status = ERR_DAVINCI_FAILED;
    PL_KEY_HCI *pl = (PL_KEY_HCI *)payload;

    if((event == EV_KEY_HCI) && (pl != NULL))
    {
        if((pl->input_source == IR_REMOTE) ||
                                   (pl->input_source == RF_REMOTE) ||
                                   (pl->input_source == IR_KEYBOARD))
        {
            window_event->type = GFX_IPC_EVENT_IR_KEY;
        }
        else if(pl->input_source == FRONT_PANEL)
        {
           window_event->type = GFX_IPC_EVENT_FP_KEY;
        }

        if(pl->key_state == KEY_DOWN)
        {
            window_event->e.key.type = GFX_IPC_KEY_EVENT_PRESS;
        }
        else if(pl->key_state == KEY_UP)
        {
            window_event->e.key.type = GFX_IPC_KEY_EVENT_RELEASE;
        }
        else if(pl->key_state == KEY_REPEAT)
        {
            window_event->e.key.type = GFX_IPC_KEY_EVENT_REPEAT;
        }

        window_event->e.key.key_code = pl->key_event;

        status = ERR_DAVINCI_OK;
    }
    else
    {
        DBG((CVR_FTL, MOD_SRV, "Unable to map, Unknown event"));
    }

    return status;
}

/* Advance Key Event feature generates repeat keys for all the keys pressed.
   But graphics need to forward the only those repeat keys given in advancekey.cfg
   GFXIPCServer_populateAdvanceKeyList reads the advancekey.cfg file and keeps the keys
   in an array which will used a white list of repeat keys*/
#if defined (FEATURE_CMAF_2_0) && defined (ADVANCE_KEY_EVENT)
void GFXIPCServer_populateAdvanceKeyList(void)
{
    SYSTEM_STATUS system_status = SYSTEM_STATUS_OK;
    SYSTEMCONFIG_HANDLE cfg_handle = SYSTEMCONFIG_HANDLE_INVALID;
    uint32_t string_length = ADVANCE_KEY_STR_LEN;
    char read_str[ADVANCE_KEY_STR_LEN] = {0};
    char key_str[ADVANCE_KEY_STR_LEN] = {0};
    uint32_t key_id = 0;
    uint32_t keyCount = 0;

    if (SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_OpenFile(ADVANCE_KEY_CONFIG_FILE, &cfg_handle))
    {
        system_status = SYSTEM_STATUS_NOT_OK;
        DBG((CVR_ERR, MOD_DAL, "%s could not be read",ADVANCE_KEY_CONFIG_FILE));
        goto exit;
    }
    else if (SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetIntegerValue(cfg_handle,
                          ADVANCE_KEY_CONFIG_SECTION,
                          ADVANCE_KEY_LIST_SIZE,
                          &f_numAdvConfigKeys))
    {
        system_status = SYSTEM_STATUS_NOT_OK;
        DBG((CVR_ERR, MOD_DAL, "%s not defined in advancekey.cfg",ADVANCE_KEY_LIST_SIZE));
        goto exit;
    }
    else if((!f_numAdvConfigKeys) || (f_numAdvConfigKeys > ADVANCE_KEY_LIST_MAX_SIZE))
    {
        system_status = SYSTEM_STATUS_NOT_OK;
        DBG((CVR_ERR, MOD_DAL, "Number of Keys %d in advancekey.cfg is not accepatble",f_numAdvConfigKeys));
        goto exit;
    }
    else if (SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetIntegerValue(cfg_handle,
                          ADVANCE_KEY_HOT_KEY_CONFIG_SECTION,
                          ADVANCE_KEY_HOT_KEY_LIST_SIZE,
                          &f_advKeyNumHotKeys))
    {
        /* Hot keys not defined */
        f_advKeyNumHotKeys = 0;
        DBG((CVR_WRN, MOD_DAL, "%s not defined in advancekey.cfg", ADVANCE_KEY_HOT_KEY_LIST_SIZE));
    }
    else if (f_advKeyNumHotKeys > ADVANCE_KEY_HOT_KEY_LIST_MAX_SIZE)
    {
        system_status = SYSTEM_STATUS_NOT_OK;
        DBG((CVR_ERR, MOD_DAL, "Number of Hot Keys %d in advancekey.cfg is not accepatble", f_advKeyNumHotKeys));
        goto exit;
    }

    f_advKeyList = (uint32_t *)daVinciHEAP_allocate(f_numAdvConfigKeys * sizeof(uint32_t), DAVINCI_HEAP_USER_ADVANCE_KEY);

    if(NULL == f_advKeyList)
    {
        system_status = SYSTEM_STATUS_NOT_OK;
        DBG((CVR_ERR, MOD_DAL, "Advance Key - Memmory Allocation Failed for %d Keys",f_numAdvConfigKeys));
        goto exit;
    }

    while(keyCount < f_numAdvConfigKeys)
    {
        snprintf(read_str, ADVANCE_KEY_STR_LEN, "ADVANCE_KEY_%d", keyCount);
        if(SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetStringValue(cfg_handle,
                          ADVANCE_KEY_CONFIG_SECTION,
                          read_str,
                          &string_length,
                          key_str))
        {
            DBG((CVR_ERR, MOD_DAL, "%s not defined in advancekey.cfg",read_str));
        }
        else
        {
            getAdvanceKeyID(key_str,&(f_advKeyList[keyCount]));
        }
        memset_s(read_str, ADVANCE_KEY_STR_LEN, 0, ADVANCE_KEY_STR_LEN);
        memset_s(key_str, ADVANCE_KEY_STR_LEN, 0, ADVANCE_KEY_STR_LEN);
        string_length = ADVANCE_KEY_STR_LEN;
        keyCount++;
    }

    if (f_advKeyNumHotKeys)
    {
        f_advKeyHotKeyList = (uint32_t *)daVinciHEAP_allocate(f_advKeyNumHotKeys * sizeof(uint32_t), DAVINCI_HEAP_USER_ADVANCE_KEY);
        if(NULL == f_advKeyHotKeyList)
        {
            system_status = SYSTEM_STATUS_NOT_OK;
            DBG((CVR_ERR, MOD_DAL, "Advance Key - Memmory Allocation Failed for %d Hot Keys",f_advKeyNumHotKeys));
            goto exit;
        }

        keyCount = 0;
        while(keyCount < f_advKeyNumHotKeys)
        {
            snprintf(read_str, ADVANCE_KEY_STR_LEN, "HOT_KEY_%d", keyCount);
            if (SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetIntegerValue(cfg_handle,
                    ADVANCE_KEY_HOT_KEY_CONFIG_SECTION, read_str, &(f_advKeyHotKeyList[keyCount])))
            {
                DBG((CVR_ERR, MOD_DAL, "%s not defined in advancekey.cfg", read_str));
            }
            memset_s(read_str, ADVANCE_KEY_STR_LEN, 0, ADVANCE_KEY_STR_LEN);
            keyCount++;
        }
    }

    exit:
    DBG((CVR_API, MOD_DAL, "GFXIPCServer_populateAdvanceKeyList  system_status : %d\n",system_status));
}

static void getAdvanceKeyID(char *key_str, uint32_t *key_id)
{
    uint32_t key_index = 0;
    char *sub_string = NULL;/*required for strstr_s*/
    errno_t safec_status = EOK;

    for(key_index=0;key_index<MAX_HDI_EV_KEYS;key_index++)
    {
        safec_status = strstr_s((char *)key_str,ADVANCE_KEY_STR_LEN,Adv_Key_Map[key_index].keyName,
                                                ADVANCE_KEY_STR_LEN,(char **)&sub_string);
        if ((EOK == safec_status) && NULL != sub_string)
        {
            *key_id = Adv_Key_Map[key_index].keyId;
            break;
        }
    }
}

static BOOLEAN isRepeatableKey(uint32_t key_id)
{
    uint32_t key_index = 0;
    BOOLEAN repeat_allowed = FALSE;

    if(NULL != f_advKeyList)
    {
        for(key_index=0;key_index<f_numAdvConfigKeys;key_index++)
        {
            if(key_id == f_advKeyList[key_index])
            {
                repeat_allowed = TRUE;
                break;
            }
        }
    }
    return repeat_allowed;
}
#endif

STATUS APIGFXKeyEvent_NofityEvent(GfxKeyEventInfo* event_info)
{
    int32_t visible_clientID = -1;
    int32_t inProcPassive_clientID = -1;
    int32_t index;
    PL_KEY_HCI *pl = (PL_KEY_HCI *)event_info->payload;
    uint32_t  event = (pl != NULL)? pl->key_event:(uint32_t)0;
#if defined (FEATURE_CMAF_2_0)
    KEY_STATE key_state = (pl != NULL)? pl->key_state:KEY_MAX;
#endif
    BOOLEAN iskeyCacheRequired = FALSE;

    DBG((CVR_API, MOD_SRV,"GFX_WINDOW: APIGFXKeyEvent_NofityEvent recieved"));
    DBG((CVR_MJR, MOD_APPS,"GFX Notify event Key event:0x%x key_state:%d ",event, key_state));

/* Advance Key Event feature generates repeat keys for all the keys pressed.
   But graphics need to forward the only those repeat keys given in advancekey.cfg */
#if defined (FEATURE_CMAF_2_0) && defined (ADVANCE_KEY_EVENT)
    if(KEY_REPEAT == key_state)
    {
        if(FALSE == f_keyVerified)
        {
            f_repeatValid = isRepeatableKey(event);
            f_keyVerified = TRUE;
        }
        if(FALSE == f_repeatValid)
        {
            goto exit;
        }
    }
    else
    {
        f_repeatValid = FALSE;
        f_keyVerified = FALSE;
    }
#endif

    /* Notify the window event to Passive IN-Process client, if it is registered. */	
    if((inProcPassive_clientID = GFXInprocClientService_GetPassiveClientID()) != 0)
    {
        GFXInprocClientService_NotifyWindowEvent(inProcPassive_clientID, event_info);
    }

#if defined (FEATURE_CMAF_2_0)
    if (f_cached_key_info.cache_status == TRUE)
    {
#if defined(ENABLE_CMAF_LOGS)
        syslog (LOG_ERR,"GFX ignore event:%x key_state:%d as already cached key event \n",event, key_state);
#endif
        goto exit;
    }

    if (isStandbyOutKey(event) == TRUE)
    {
        if (key_state == KEY_DOWN)
        {
            /* check key event needs to be cached */
            iskeyCacheRequired = checkKeyEventToBeCached();
            if (iskeyCacheRequired == TRUE)
            {
                /*cache the key details*/
                memcpy_s(&f_cached_key_info.hciKey, sizeof(PL_KEY_HCI), event_info->payload, sizeof(PL_KEY_HCI));
                memcpy_s(&f_cached_key_info.keyEventInfo, sizeof(GfxKeyEventInfo), event_info, sizeof(GfxKeyEventInfo));
                f_cached_key_info.keyEventInfo.payload = &f_cached_key_info.hciKey;
                f_cached_key_info.cache_status = TRUE;
#if defined(ENABLE_CMAF_LOGS)
                syslog (LOG_INFO,"GFX caching the key \n");
#endif
                goto exit;
            }
#if defined(ENABLE_CMAF_LOGS)
            syslog (LOG_INFO,"GFX iskeyCacheRequired not OK, continue processing event:%x\n",event);
#endif
        }
        else
        {
#if defined(ENABLE_CMAF_LOGS)
            syslog (LOG_ERR,"GFX ignore the key as key_state:%d\n", key_state);
#endif
            goto exit;
        }
    }
#endif /* FEATURE_CMAF_2_0 */

    /* If it is a  is a HOT key, broadcast to all clients*/
    if(isHotKey(event))
            {
                for(index = 0; index < DV3_WINDOW_MAX_NO_CLIENT; index++)
                {
                    if(DV3_WINDOW_CLIENT_TYPE_INVALID != f_window_manager.clients[index].clientType)
                    {
                         sendWindowEventToClient(f_window_manager.clients[index].clientID, event_info);
                    }
                }
            }
            else
            {
                /* Otherwise send the event to visible client */
                visible_clientID = getVisibleClient();
                if(visible_clientID != -1)
                {
                    sendWindowEventToClient(visible_clientID, event_info);
                }
                else
                {
                    DBG((CVR_ERR, MOD_SRV, "No Application is in focus to send key events"));
                }
            }
#if defined (FEATURE_CMAF_2_0)
    exit:
#endif
    return 0;
}


STATUS APIGFXKeyEvent_RegisterCacheKeyEventDecider(
                                   isRequiredToCacheKeyEvent call_back)
{
#if defined (FEATURE_CMAF_2_0)
    f_checkKeyEventToBeCached = call_back;
#if defined(ENABLE_CMAF_LOGS)
    syslog (LOG_INFO,"GFX f_checkKeyEventToBeCached set \n");
#endif
#endif /* FEATURE_CMAF_2_0 */
    return OK;
}

STATUS APIGFXKeyEvent_SendCachedKeyEvent(void)
{
#if defined (FEATURE_CMAF_2_0)
    int32_t visible_clientID = -1;

    if (f_cached_key_info.cache_status == TRUE )
    {
        visible_clientID = getVisibleClient();
        if(visible_clientID != -1)
        {
#if defined(ENABLE_CMAF_LOGS)
            syslog (LOG_INFO,"GFX releasing the cached key \n");
#endif
            sendWindowEventToClient(visible_clientID, &f_cached_key_info.keyEventInfo);
        }
        else
        {
#if defined(ENABLE_CMAF_LOGS)
            syslog (LOG_ERR,"No Application is in focus to send cached key event");
#endif
        }
        memset_s(&f_cached_key_info, sizeof(GFX_CACHED_KEY_INFO), 0 , sizeof(GFX_CACHED_KEY_INFO));
        f_cached_key_info.cache_status = FALSE;
    }
#endif /* FEATURE_CMAF_2_0 */
    return OK;
}

#if defined (FEATURE_CMAF_2_0)
/*Used to check whether key event needs to be cached or not*/
static BOOLEAN checkKeyEventToBeCached()
{
    BOOLEAN ret = FALSE;
    if( f_checkKeyEventToBeCached != NULL )
    {
        ret = f_checkKeyEventToBeCached();
#if defined(ENABLE_CMAF_LOGS)
        syslog (LOG_INFO,"GFX f_checkKeyEventToBeCached ret:%d \n",ret);
#endif

    }
    else
    {
#if defined(ENABLE_CMAF_LOGS)
        syslog (LOG_ERR,"GFX f_checkKeyEventToBeCached NULL \n");
#endif
    }
    return ret;
}
#endif /* FEATURE_CMAF_2_0 */

static int32_t GFXIPCServer_WindowInit(void)
{
    int32_t index;

    if(f_window_manager.initialized == FALSE)
    {
        memset(&f_window_manager, 0, sizeof(f_window_manager));

        for(index = 0; index < DV3_WINDOW_MAX_NO_CLIENT; index++)
        {
            f_window_manager.clients[index].clientType = DV3_WINDOW_CLIENT_TYPE_INVALID;
            f_window_manager.clients[index].visibility = WINDOW_VISIBILITY_HIDE;
        }
#if defined (FEATURE_CMAF_2_0)
        memset_s(&f_cached_key_info, sizeof(GFX_CACHED_KEY_INFO), 0 , sizeof(GFX_CACHED_KEY_INFO));
        f_cached_key_info.cache_status = FALSE;
#endif
        f_window_manager.initialized = TRUE;
    }

    return ERR_DAVINCI_OK;
}

static int32_t getVisibleClient()
{
    int32_t index;

    for (index=0;index<DV3_WINDOW_MAX_NO_CLIENT;index++){
        if ((DV3_WINDOW_CLIENT_TYPE_INVALID != f_window_manager.clients[index].clientType) && f_window_manager.clients[index].visibility) {
            return f_window_manager.clients[index].clientID;
        }
    }
    return -1;
}

static void setClientVisibility(int32_t clientID, WINDOW_VISIBILITY visibility)
{
    /*Visibility is set only for a valid client*/
    int32_t index;
    
    for (index=0;index<DV3_WINDOW_MAX_NO_CLIENT;index++){	
        if ((DV3_WINDOW_CLIENT_TYPE_INVALID != f_window_manager.clients[index].clientType) && f_window_manager.clients[index].clientID == clientID){
            f_window_manager.clients[index].visibility = visibility;
            #if defined(ENABLE_CMAF_LOGS)
            syslog(LOG_INFO, "GFX server setClientVisibility clientID 0x:%X visibility :%d ", clientID, visibility);
            #endif /* ENABLE_CMAF_LOGS */
            DBG((CVR_MJR, MOD_APPS,"GFX server setClientVisibility clientID 0x:%X visibility :%d index:%d ",clientID, visibility,index));

        }
    }
}

static int32_t addClientInfoToList(int32_t clientID, DV3_WINDOW_CLIENT_TYPE type, void *planeHandle)
{
    int32_t status = ERR_DAVINCI_FAILED;
    int32_t index;

    for(index = 0; index < DV3_WINDOW_MAX_NO_CLIENT; index++)
    {
        if(f_window_manager.clients[index].clientType == DV3_WINDOW_CLIENT_TYPE_INVALID)
        {
           f_window_manager.clients[index].clientType = type;
           f_window_manager.clients[index].clientID = clientID;
           f_window_manager.clients[index].planeHandle = planeHandle;
           f_window_manager.clients[index].visibility = WINDOW_VISIBILITY_HIDE;
           status = ERR_DAVINCI_OK;
           break;

        }
    }

    if(index >= DV3_WINDOW_MAX_NO_CLIENT)
    {
        DBG((CVR_ERR, MOD_SRV, "Exceeded the max client limit"));
        status = ERR_DAVINCI_FAILED;
    }

    return status;
}

static DV3_WINDOW_CLIENT_INFO * getClientInfoFromList(int32_t clientID)
{
    int32_t index;
    DV3_WINDOW_CLIENT_INFO *client = NULL;

    for(index = 0; index < DV3_WINDOW_MAX_NO_CLIENT; index++)
    {
        if((DV3_WINDOW_CLIENT_TYPE_INVALID != f_window_manager.clients[index].clientType) && 
            (f_window_manager.clients[index].clientID == clientID))
        {
            client = &f_window_manager.clients[index];
            break;
        }
    }

    return client;
}


static void removeClientInfoFromList(int32_t clientID)
{
    int32_t index;

    for(index = 0; index < DV3_WINDOW_MAX_NO_CLIENT; index++)
    {
        if(f_window_manager.clients[index].clientID == clientID)
        {
            f_window_manager.clients[index].visibility = WINDOW_VISIBILITY_HIDE;
            f_window_manager.clients[index].clientType = DV3_WINDOW_CLIENT_TYPE_INVALID;
            break;
        }
    }

    return;
}

#if defined (FEATURE_CMAF_2_0)
/* Used to find standby out scenario */
static BOOLEAN isStandbyOutKey(uint32_t key_code)
{
    BOOLEAN standby_out_key = FALSE;
    OPERATING_MODES stbMode = 0;
    if ( (key_code == HDI_EV_FP_KEY_STANDBY) || (key_code == HDI_EV_KEY_STANDBY) )
    {
        if ( APIGetSTBOperatingMode(&stbMode) == OK)
        {
            if (stbMode == STANDBY_MODE ) /*other modes - SHUTDOWN_MODE, PASSIVE_STANDBY_MODE?*/
            {
                standby_out_key = TRUE;
            }
        }
        else
        {
#if defined(ENABLE_CMAF_LOGS)
            syslog (LOG_ERR,"GFX APIGetSTBOperatingMode failed\n");
#endif
        }
    }
#if defined(ENABLE_CMAF_LOGS)
    syslog (LOG_ERR,"GFX STBOpertingMode: %d  standby_out_key:%d\n",stbMode, standby_out_key);
#endif

    return standby_out_key;
}
#endif /* FEATURE_CMAF_2_0 */

/* TODO: Hot key list should come from client configuration */
static int32_t isHotKey(int32_t key_code)
{
    int32_t hot_key = FALSE;
#if defined (FEATURE_CMAF_2_0) && defined (ADVANCE_KEY_EVENT)
    uint32_t key_index = 0;

    if (NULL != f_advKeyHotKeyList)
    {
        for (key_index = 0; key_index < f_advKeyNumHotKeys; key_index++)
        {
            if(key_code == f_advKeyHotKeyList[key_index])
            {
                hot_key = TRUE;
                break;
            }
        }
    }
    else
#endif
    {
        switch(key_code)
        {
            case HDI_EV_KEY_MENU:
            case HDI_EV_FP_KEY_MENU:
            case HDI_EV_KEY_STANDBY:
            case HDI_EV_FP_KEY_STANDBY:
            case HDI_EV_KEY_GUIDE:
            case HDI_EV_FP_KEY_GUIDE:
            case HDI_EV_KEY_INFO:
                hot_key = TRUE;
                break;

            default:
                hot_key = FALSE;
                break;
        }
    }
    return hot_key;
}

static void sendWindowEventToClient(int32_t clientId, GfxKeyEventInfo* event_info)
{
    IPCUtil_Message msg = {0};
    GFX_IPC_WINDOW_EVENT window_event = {0};
    GFXIPCServerConnectionNode *connection = NULL;
    SYSTEM_STATUS ipcStatus = IPCUTIL_STATUS_OK;
    DV3_WINDOW_CLIENT_INFO* client_info = NULL;
    

   if(clientId == 0)
   {
       DBG((CVR_ERR, MOD_SRV,"GFX_WINDOW: sendWindowEventToClient ERROR: Invalid client ipc handle"));
       return;
   }
   else {
        client_info = getClientInfoFromList(clientId);
        if(NULL == client_info) {
            DBG((CVR_ERR, MOD_SRV,"GFX_WINDOW: sendWindowEventToClient ERROR; client_info NULL; INVALID client %d",clientId));
            return;
        }
    }
    if(client_info->clientType == DV3_WINDOW_CLIENT_TYPE_LOCAL)
    {
        DBG((CVR_FRQ, MOD_SRV,"GFX_WINDOW: sendWindowEventToClient : client is INPROC cleint sending the key to inproc cleint handler"));
        GFXInprocClientService_NotifyWindowEvent(clientId, event_info);
    }
    else if(client_info->clientType == DV3_WINDOW_CLIENT_TYPE_IPC) 
    {
        DBG((CVR_FRQ, MOD_SRV,"GFX_WINDOW: sendWindowEventToClient : client is IPC client, sending the key to IPC handler"));
           
        if((ERR_DAVINCI_OK == GFX_MapCoreToWindowEvent(event_info->event, event_info->payload, &window_event)) && 
            ((window_event.type == GFX_IPC_EVENT_IR_KEY)         || \
             (window_event.type == GFX_IPC_EVENT_FP_KEY)))
        {
            IPCUtil_AllocateMessage(&msg, sizeof(GFX_IPC_WINDOW_EVENT), 0);
            *(msg.msg_id) = GFX_IPC_MSG_ID_SEND_WINDOW_EVENT;
            connection = GFXIPCServer_getClientNode(clientId);
            if(NULL == connection) {
                DBG((CVR_ERR, MOD_SRV,"GFXIPCServer_getClientNode returned NULL"));
                return;
            }

            ipcStatus = IPCUtil_SerializeData(&msg, (uint8_t *)(&window_event), sizeof(GFX_IPC_WINDOW_EVENT));
            if (ipcStatus != CLIENT_ERROR_OK)
            {
                DBG((CVR_ERR, MOD_SRV, "IPC SerializeData Failed"));
            }
            else
            {
                ipcStatus = IPCServer_SendMsg(connection->connected_client_ipc_handle, &msg);
            }

            IPCUtil_FreeMessage(&msg);
        }
    }
}
