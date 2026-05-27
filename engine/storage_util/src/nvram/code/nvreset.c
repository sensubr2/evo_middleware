/*******************************************************************************
*           Copyright (c) 2012       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
******************************************************************************/
/*! \file nvreset.c
*  \brief This nvram module sets the default item value in the Nvram for all
*   Nvram items
*
*  \author Kunal Kishor
*
*******************************************************************************/
/* System includes */
#include <string.h>
#include <stdlib.h>

/* Core includes */
#include "type.h"
#include "hditype.h"
#include "hdinvram.h"
#include "hdiusrio.h"
#include "device.h"
#include "xtv1_037.h"
#include "apitype.h"
#include "api_ffs.h"
#include "apinvram.h"
#include "apisvm.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apimodem.h"
#include "apihdtv.h"
#include "locator.h"
#include "apigui.h"
#include "apiofs.h"
#include "apiinit.h"
#include "apiprov.h"

/*Nvram Includes*/
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "storage_debug.h"
#include "nvram.h"
#include "storage_config.h"
#include "nvutil.h"
#include "nvreset.h"
#include "nvrecover.h"
#include "nvrammapper.h"
#include "nvmap.h"
#include "client_cfg.h"
#ifdef ENABLE_SAFEC_LIB_SUPPORT
/* safec library */
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"
#endif /* ENABLE_SAFEC_LIB_SUPPORT */

#define EMM_INVALID -1
/* To avoid the frequent hardware call of DD */
extern  BOOLEAN f_isDolbyDecoderPresent ;
extern DIGITAL_AUDIO_OUTPUT_FORMAT f_iec958Support ;
extern DIGITAL_AUDIO_OUTPUT_FORMAT f_hdmiSupport ;
extern OPMODE_SUPPORT f_opModeSwitching ;

static APPLICATION_NV_RESET_LIST f_app_nv_reset_list;
static STATUS GetActiveNumOfLNBConfig(_out_ USHORT *num_of_lnb_config);
static STATUS SetPreferenceLanguageInCore(_in_ LANG_TYPE langType,
    _in_ LANG_PREF pref, _in_ ISO639* lang);
static BOOLEAN  isEditableEntryPoint(UBYTE *client_editable_list,
    UBYTE client_editable_list_count, USHORT nv_slot_index);
#ifdef FEATURE_PSTN_CALLBACK
static void Reset_ModemSettings(void);
#endif

void NvReset_AudioOutputDevType(STORAGE_DIGITAL_AUDIO_DEVICE);
void NvReset_AudioOutputSettings(ULONG);

#ifdef FEATURE_HDMI_CEC_SUPPORT
void NvReset_CECSettings(void);
#endif /* FEATURE_HDMI_CEC_SUPPORT */
/*******************************************************************************
*                          Public Function Definitions                        *
*******************************************************************************/

void NvReset_InitGlobal(void)
{
    memset(&f_app_nv_reset_list,0xFF,(size_t)sizeof(APPLICATION_NV_RESET_LIST));
    f_app_nv_reset_list.max_reset_items = 0;
}

/* API to construct all items reset array */
STATUS NvReset_ConstructResetItems(_in_ UBYTE reset_type, _out_ NVRAM_RESET_SETTINGS *reset_item_list)
{
    UBYTE item_loop = 0;
    STATUS status = ERROR;
#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
    USHORT max_items = E_NV_MAX_ITEM;
    USHORT all_items = E_NV_ALL_ITEM;
    NVRAM_RESET_SETTINGS reset_items[E_NV_MAX_ITEM] = {{0}};
#else
    USHORT max_items = NV_MAX_ITEM;
    USHORT all_items = NV_ALL_ITEM;
    NVRAM_RESET_SETTINGS reset_items[NV_MAX_ITEM] = {{0}};
#endif

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NvReset_ConstructResetItems","Entry"));

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"NvReset_ConstructResetItems reset_type[%d]", reset_type));
    if (E_NV_ALL_USER_SETTINGS == reset_type)
    {
        /* Get the user nvram item list from client */
        CLIENT_GetUserNvramResetItemList((void*)reset_items);

        for (item_loop = 0; item_loop < max_items; item_loop++)
        {
            reset_item_list[item_loop].reset_item_id = reset_items[item_loop].reset_item_id;
            reset_item_list[item_loop].field_reset_mask = reset_items[item_loop].field_reset_mask;
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"NvReset_ConstructResetItems E_NV_ALL_USER_SETTINGS reset_item_id[%d]",
                reset_items[item_loop].reset_item_id));
        }
        status = OK;
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"NvReset_ConstructResetItems E_NV_ALL_USER_SETTINGS status[%d]", status));
    }
    else if (all_items == reset_type)
    {
        for (item_loop = 0; item_loop < max_items; item_loop++)
        {
            reset_item_list[item_loop].reset_item_id  = item_loop;
            reset_item_list[item_loop].field_reset_mask = E_NV_ALL_FIELD_MASK;
        }
        status = OK;
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"NvReset_ConstructResetItems E_NV_ALL_ITEM status[%d]", status));
    }

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE," NvReset_ConstructResetItems","Exit"));
    return status;
}

/* API to check whether E_NV_ALL_ITEM is present the reset array */
UBYTE NvReset_FindNvramResetType(_in_ NVRAM_RESET_SETTINGS *reset_item_list)
{
    UBYTE item_loop = 0;
    UBYTE reset_type = 0;
#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
    USHORT max_items = E_NV_MAX_ITEM;
    USHORT all_items = E_NV_ALL_ITEM;
#else
    USHORT max_items = NV_MAX_ITEM;
    USHORT all_items = NV_ALL_ITEM;
#endif

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NvReset_FindNvramResetType","Entry"));

    for (item_loop = 0; item_loop < max_items; item_loop++)
    {
        if (reset_item_list[item_loop].reset_item_id == all_items)
        {
            reset_type = all_items;
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN," NvReset_FindNvramResetType E_NV_ALL_ITEM"));
            break;
        }
        else if (reset_item_list[item_loop].reset_item_id == E_NV_ALL_USER_SETTINGS)
        {
            reset_type= E_NV_ALL_USER_SETTINGS;
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN," NvReset_FindNvramResetType E_NV_ALL_USER_SETTINGS"));
            break;
        }
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN," NvReset_FindNvramResetType reset_type[%d]", reset_type));

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE," NvReset_FindNvramResetType","Exit"));
    return reset_type;
}

#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT

void NvReset_ResetSettings(NVRAM_RESET_SETTINGS *reset_item_list)
{
    USHORT idx = 0;
    UBYTE item_loop = 0;
    UBYTE reset_type = 0;
    UBYTE reset_ver = 0;
    BOOLEAN lnb_network_reset_status = FALSE;
    BOOLEAN core_settings_reset_status = FALSE;
    BOOLEAN fav_user_name_reset_status = FALSE;
    STATUS status = ERROR;
    ULONG field_reset_mask = 0;
    USHORT max_doly_dgtl_setting = EPGE_NV_MAX_DOLBY_DIGITAL_SETTINGS;
    USHORT network_path_connection = EPGE_NV_MAX_NETWORK_CONNECTION_PATH;
    USHORT max_audio_ports = EPGE_NV_MAX_AUDIO_PORTS;
    NVRAM_HEADER_INFO nv_hdr= {0};
    STORAGE_COMPONENT_INFO *software_diagnostics = NULL;
    NVRAM_RESET_SETTINGS reset_items[E_NV_MAX_ITEM] = {{0}};
#ifdef NV_RESET_ITEMS
    NVRAM_RESET_SETTINGS reset_settings_array[] = NV_RESET_ITEMS;
#else
    NVRAM_RESET_SETTINGS *reset_settings_array = NULL;
#endif

    reset_type = NvReset_FindNvramResetType(reset_item_list);
#ifdef ENABLE_VERIFIER_STATIC_NVRAM_AREA_SUPPORT
    if(reset_type == E_NV_ALL_ITEM)
    {
        HDIActivateFrontPanelLED(MAIL_LED,FALSE);
        OSTimeDly(1);
        HDIActivateFrontPanelLED(MAIL_LED,TRUE);
        OSTimeDly(1);
    }
#endif
    if ((reset_type == E_NV_ALL_USER_SETTINGS) || (reset_type == E_NV_ALL_ITEM))
    {
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN," NvReset_ResetSeeetings reset_type[%d]", reset_type));
        NvReset_ConstructResetItems(reset_type, reset_items);
        reset_item_list = reset_items;

        /* Setting wrong INUSE bit for version and then start resetting.
        After completion of reset write proper version and INUSE bit to make
        sure NVRAM write did not get interrupted */
        NVRAM_SetWrongInuseInHeaderInfo();
    }

    for (item_loop = 0; item_loop < E_NV_MAX_ITEM; item_loop++)
    {
#ifdef ENABLE_VERIFIER_STATIC_NVRAM_AREA_SUPPORT
    if(reset_type == E_NV_ALL_ITEM)
    {
        HDIActivateFrontPanelLED(MAIL_LED,FALSE);
        OSTimeDly(1);
        HDIActivateFrontPanelLED(MAIL_LED,TRUE);
        OSTimeDly(1);
    }
#endif
        field_reset_mask = reset_item_list[item_loop].field_reset_mask;

        if ((!NVRAM_IsItemAvailable(reset_item_list[item_loop].reset_item_id))
            && ((reset_item_list[item_loop].reset_item_id < E_NV_CORE_GENERAL_SETTINGS)
            && (reset_item_list[item_loop].reset_item_id >= E_NV_CORE_MAX_ITEM)))
        {
            continue;
        }
        switch (reset_item_list[item_loop].reset_item_id)
        {
        case E_NV_GENERAL_SETTINGS:
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN," E_NV_GENERAL_SETTINGS fieldmask[0x%x]", field_reset_mask));
            NvReset_GeneralSettings(field_reset_mask);

            if (field_reset_mask & E_NV_GS_CORE_GS_FIELD_MASK)
            {
                core_settings_reset_status = TRUE;
            }
            break;

        case E_NV_ACTIVE_USER:
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN," NV_ACTIVE_USER fieldmask[0x%x]", field_reset_mask));
            NvReset_ResetActiveUser();
            break;

        case E_NV_XTV_GENERAL_SETTINGS:
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN," E_NV_XTV_GENERAL_SETTINGS fieldmask[0x%x]", field_reset_mask));
            NvReset_XtvSettings(field_reset_mask);
            break;

        case E_NV_DOLBY_DIGITAL_SETTINGS:
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN," E_NV_DOLBY_DIGITAL_SETTINGS fieldmask[0x%x]", field_reset_mask));

            if (reset_item_list[item_loop].reset_flag == RESET_LIST_PARTIAL)
            {
                NvRecover_DolbyDigitalSettings();
            }
            else
            {
                NvReset_AudioOutputSettings(field_reset_mask);
            }
            break;

        case E_NV_LAST_TUNED_CHANNEL:
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN," E_NV_LAST_TUNED_CHANNEL fieldmask[0x%x]", field_reset_mask));
            NvReset_LastTunedChannel();
            break;

        case E_NV_ENTRY_POINT:
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN," E_NV_ENTRY_POINT fieldmask[0x%x]", field_reset_mask));

            if (reset_item_list[item_loop].reset_flag == RESET_LIST_PARTIAL)
            {
                NvRecover_EntryPoints();
            }
            else
            {
                NvReset_TuningParamsToDefault(&reset_item_list[item_loop]);
            }
            break;

        case E_NV_BLOCKED_CHANNEL:
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN," E_NV_BLOCKED_CHANNEL fieldmask[0x%x]", field_reset_mask));

            if (reset_item_list[item_loop].reset_flag == RESET_LIST_PARTIAL)
            {
                NvRecover_BlockedChannels();
            }
            else
            {
                NvReset_ResetBlockedToDefault();
            }
            break;

        case E_NV_FAVORITE_CHANNEL:
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN," E_NV_FAVORITE_CHANNEL fieldmask[0x%x]", field_reset_mask));
            NvReset_ResetFavouritesToDefault(field_reset_mask);

            if (fav_user_name_reset_status == FALSE)
            {
                NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN," E_NV_USER Reset"));
                NvReset_NVUser();
                fav_user_name_reset_status = TRUE;
            }
            break;

            /*User data is deleted as part of favourite*/
        case E_NV_USER:
            if (fav_user_name_reset_status == FALSE)
            {
                NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN," E_NV_USER "));
                NvReset_NVUser();
                fav_user_name_reset_status = TRUE;
            }
            break;

        case E_NV_BOOKED_PROGRAM:
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN," E_NV_BOOKED_PROGRAM fieldmask[0x%x]", field_reset_mask));

            if (reset_item_list[item_loop].reset_flag == RESET_LIST_PARTIAL)
            {
                NvRecover_BookedProgram();
            }
            else
            {
                NvReset_AddItem(E_NV_BOOKED_PROGRAM, field_reset_mask);
            }
            break;

        case E_NV_CURRENCY_FORMAT:
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN," E_NV_CURRENCY_FORMAT fieldmask[0x%x]", field_reset_mask));

            if (reset_item_list[item_loop].reset_flag == RESET_LIST_PARTIAL)
            {
                NvRecover_CurrencyFormat();
            }
            else
            {
                NvReset_AllCurrencyFormat();
            }
            break;

        case E_NV_BOOKED_PROGRAM_HISTORY:
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN," E_NV_BOOKED_PROGRAM_HISTORY fieldmask[0x%x]", field_reset_mask));

            if (reset_item_list[item_loop].reset_flag == RESET_LIST_PARTIAL)
            {
                NvRecover_BookedProgramHistory();
            }
            else
            {
                NvReset_AddItem(E_NV_BOOKED_PROGRAM_HISTORY, field_reset_mask);
            }
            break;

        case E_NV_EPG_BUFFER:
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN," E_NV_EPG_BUFFER fieldmask[0x%x]", field_reset_mask));

            if (reset_item_list[item_loop].reset_flag == RESET_LIST_PARTIAL)
            {
                NvRecover_EPGBufferSettings();
            }
            else
            {
                NvReset_EPGBufferSetings();
            }
            break;

        case E_NV_LNB_CONFIG:
        case E_NV_NETWORK_CONFIG:
        case E_NV_NETWORK_INFO:
            if (lnb_network_reset_status == FALSE)
            {
                NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN," E_NV_LNB_CONFIG/E_NV_NETWORK_CONFIG/E_NV_NETWORK_INFO "
                    " nvid[%d] fieldmask[0x%x]", reset_item_list[item_loop].reset_item_id,
                    field_reset_mask));

                if (reset_item_list[item_loop].reset_flag == RESET_LIST_PARTIAL)
                {
                    NvRecover_LNBConfigNetworkInfoNetworkConfig();
                }
                else
                {
                    NvReset_LNBConfigParamsToDefault();
                }
                lnb_network_reset_status = TRUE;
            }
            break;

        case E_NV_OTHER_NETWORK_SERVICE_INFO:
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN," E_NV_OTHER_NETWORK_SERVICE_INFO fieldmask[0x%x]", field_reset_mask));
            NvReset_AddItem(E_NV_OTHER_NETWORK_SERVICE_INFO, field_reset_mask);
            break;

        case E_NV_SCART_SETTINGS:
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN," E_NV_SCART_SETTINGS fieldmask[0x%x]", field_reset_mask));
            NvReset_ScartSettings();
            break;

        case E_NV_HD_SETTINGS:
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN," E_NV_HD_SETTINGS fieldmask[0x%x]", field_reset_mask));
#ifdef FEATURE_HDSUPPORT
            NvReset_HDSettings(field_reset_mask);
            NvReset_AddItem(E_NV_HD_SETTINGS, field_reset_mask);
#endif
            break;

        case E_NV_SATCR_CONFIG:
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN," E_NV_SATCR_CONFIG fieldmask[0x%x]", field_reset_mask));
#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
            for(idx = 0 ; idx < EPGE_NV_SATCR_CONFIG; idx++)
#endif
            {
                NvReset_SATCRSettings(idx);
            }
            break;

        case E_NV_AUDIO_CONTROL:
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN," E_NV_AUDIO_CONTROL fieldmask[0x%x]", field_reset_mask));
            if (reset_item_list[item_loop].reset_flag == RESET_LIST_PARTIAL)
            {
                NvRecover_AudioControl();
            }
            else
            {
                NvReset_AudioControl(STORAGE_DIGITAL_AUDIO_DEVICE_IEC958);
                if (max_audio_ports > 1)
                {
                    NvReset_AudioControl(STORAGE_DIGITAL_AUDIO_DEVICE_HDMI);
                }
            }
            break;

        case E_NV_IPCONFIG_CONTROL:
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN," E_NV_IPCONFIG_CONTROL fieldmask[0x%x]", field_reset_mask));
            status = NvReset_IPConfigControl();
            if (status == OK)
            {
                NvReset_AddItem(E_NV_IPCONFIG_CONTROL, field_reset_mask);
            }
            break;

        case E_NV_AUTO_STANDBY_SETTINGS:
#ifdef FEATURE_AUTO_STANDBY
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN," E_NV_AUTO_STANDBY_SETTINGS fieldmask[0x%x]", field_reset_mask));
            NvReset_AutoStandbySettings(field_reset_mask);
#endif
            break;

        case E_NV_REMOTE_BOOKING:
#ifdef FEATURE_REMOTE_BOOKING
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN," E_NV_REMOTE_BOOKING fieldmask[0x%x]", field_reset_mask));
            NvReset_RemoteBookResetCmdIdToDefault();
#endif
            break;

        case E_NV_PPCCONFIG_PARAMS:
#ifdef FEATURE_IP_PDL
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN," E_NV_PPCCONFIG_PARAMS fieldmask[0x%x]", field_reset_mask));
            NvReset_PPCConfigControl();
#endif
            break;

            /* case E_NV_BOOKED_PROGRAM_HISTORY: No reset provision provided as of now */

        case E_NV_BISS_CONFIG:
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN," E_NV_BISS_CONFIG fieldmask[0x%x]", field_reset_mask));
            NvReset_BissConfig();
            break;

        case E_NV_DU_CFG:
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN," E_NV_DU_CFG fieldmask[0x%x]", field_reset_mask));
#if ((defined FEATURE_GIRGIT_1_0) && (defined FEATURE_DU_TARGETING))
            NvReset_DUSettings();
#endif
            break;

        case E_NV_CALLER_ID:
#ifdef FEATURE_CALLER_ID_SUPPORT
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN," E_NV_CALLER_ID fieldmask[0x%x]", field_reset_mask));
            NvReset_CallerIDSettingsToDefault();
#endif
            break;

        case E_NV_CORE_MODEM_SETTINGS:
#ifdef FEATURE_PSTN_CALLBACK
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN," E_NV_CORE_MODEM_SETTINGS fieldmask[0x%x]", field_reset_mask));
            Reset_ModemSettings();
#endif
            break;

#if ((defined FEATURE_GIRGIT_1_0) && (defined FEATURE_DU_TARGETING))
        case E_NV_DU_DIAGNOSTICS:
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN," E_NV_DU_DIAGNOSTICS fieldmask[0x%x]", field_reset_mask));
            NvReset_DUDiagnostics();
            break;
#endif

        case E_NV_USER_MONITORING:
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN," E_NV_USER_MONITORING fieldmask[0x%x]", field_reset_mask));
            NvReset_UserMonitoring();
            break;

        case E_NV_CARD_SLOT_PPVDATA:
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN," E_NV_CARD_SLOT_PPVDATA fieldmask[0x%x]", field_reset_mask));
            if (reset_item_list[item_loop].reset_flag == RESET_LIST_PARTIAL)
            {
                NvRecover_NvramCardSlotPPVData();
            }
            else
            {
                NvReset_NVRAMCardSlotPPVData();
            }
            break;

        case E_NV_HOME_TS_REF:
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN," E_NV_HOME_TS_REF fieldmask[0x%x]", field_reset_mask));

            if (reset_item_list[item_loop].reset_flag == RESET_LIST_PARTIAL)
            {
                NvRecover_HomeTSRef();
            }
            else
            {
                NvReset_HomeTSRef();
            }
            break;

        case E_NV_PIN_CONTROL:
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN," E_NV_PIN_CONTROL fieldmask[0x%x]", field_reset_mask));
            if (reset_item_list[item_loop].reset_flag == RESET_LIST_PARTIAL)
            {
                NvRecover_PinControl();
            }
            else
            {
                NvReset_PinControl();
            }
            break;

        case E_NV_STORAGE_DEVICE_INFO:
#ifdef FEATURE_PLUGGABLE_DEVICE
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN," E_NV_STORAGE_DEVICE_INFO fieldmask[0x%x]", field_reset_mask));
            NvReset_StorageDeviceInfo();
#endif
            break;

        case E_NV_SECONDARY_PIN_CONTROL:
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN," E_NV_SECONDARY_PIN_CONTROL fieldmask[0x%x]", field_reset_mask));
            if (reset_item_list[item_loop].reset_flag == RESET_LIST_PARTIAL)
            {
                NvRecover_SecondaryPinControl();
            }
            else
            {
                NvReset_SecondaryPinControl();
            }
            break;

#ifdef FEATURE_IP_SUPPORT
        case E_NV_OCT_SERVER_INFO:
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN," E_NV_OCT_SERVER_INFO fieldmask[0x%x]", field_reset_mask));
            NvReset_OCTServerInfo();
            break;
#endif

        case E_NV_THEME_INFO:
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN," E_NV_THEME_INFO fieldmask[0x%x]", field_reset_mask));
            NvReset_ThemeInfo();
            break;


        case E_NV_SCREENSAVER_SETTINGS:
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN," E_NV_SCREENSAVER_SETTINGS fieldmask[0x%x]", field_reset_mask));
            NvReset_ScreenSaverSettings();
            break;

        case E_NV_CORE_GENERAL_SETTINGS:
            if (FALSE == core_settings_reset_status)
            {
                NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN," E_NV_CORE_GENERAL_SETTINGS fieldmask[0x%x]", field_reset_mask));
                NvReset_GeneralSettingsInCore(field_reset_mask);
            }
            break;

        case E_NV_STORAGE_DEVICE_CONTROL:
#ifdef FEATURE_PLUGGABLE_DEVICE
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN," E_NV_STORAGE_DEVICE_CONTROL fieldmask[0x%x]",
                reset_item_list[item_loop].field_reset_mask));
            NvReset_StorageDeviceControl();
#endif
            break;
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN," E_NV_STORAGE_DEVICE_CONTROL fieldmask[0x%x]", field_reset_mask));

        case E_NV_FRONT_END_TYPE:
            if (EPGE_NV_ENABLE_FRONT_END_TYPE != 0)
            {
                NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN," E_NV_FRONT_END_TYPE fieldmask[0x%x]", field_reset_mask));
                NvReset_FrontEndType();
            }
            break;

        case E_NV_FRONTEND_CONFIGURATION:
            if ( EPGE_NV_FRONTEND_CONFIG_TYPE != 0)
            {
                NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"E_NV_FRONTEND_CONFIGURATION fieldmask[0x%x]", field_reset_mask));
                NvReset_FrontEndConfiguration();
            }
            break;
		case E_NV_NETWORK_CONNECTION_PATH:
			if ( network_path_connection != 0)
			{
			    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"E_NV_FRONTEND_CONFIGURATION fieldmask[0x%x]", field_reset_mask));
			    NvReset_NetworkConnectionPath();
			}
			break;
        case E_NV_PSB_SETTINGS:
#ifdef FEATURE_PASSIVE_STANDBY
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN," E_NV_PSB_SETTINGS fieldmask[0x%x]", field_reset_mask));
            NvReset_PassiveStandbySettings(field_reset_mask);
#endif
            break;

        case E_NV_NIT_PASSPHRASE:
            if (EPGE_NV_NUM_NIT_PASSPHRASE > 0)
            {
                NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN," E_NV_NIT_PASSPHRASE fieldmask[0x%x]", field_reset_mask));
                NvReset_NITPassphrase();
            }
            break;

        case E_NV_BAT_PASSPHRASE:
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN," E_NV_BAT_PASSPHRASE fieldmask[0x%x]", reset_item_list[item_loop].field_reset_mask));
            if (reset_item_list[item_loop].reset_flag == RESET_LIST_PARTIAL)
            {
                NvRecover_BATPassphrase();
            }
            else
            {
                NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN," E_NV_BAT_PASSPHRASE fieldmask[0x%x]", field_reset_mask));
                NvReset_BATPassphrase();
            }
            break;

#ifdef FEATURE_AUTO_FAVOURITES
        case E_NV_AUTOFAV_SUPPRESSED_SVCS:
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN," E_NV_AUTOFAV_SUPPRESSED_SVCS fieldmask[0x%x]", reset_item_list[item_loop].field_reset_mask));
            NvReset_AutoFavSuppressedServices();
            break;
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN," E_NV_AUTOFAV_SUPPRESSED_SVCS fieldmask[0x%x]", field_reset_mask));

        case E_NV_AUTOFAV_SUPPRESSED_GENRES:
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN," E_NV_AUTOFAV_SUPPRESSED_GENRES fieldmask[0x%x]", reset_item_list[item_loop].field_reset_mask));
            NvReset_AutoFavSuppressedGenres();
            break;
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN," E_NV_AUTOFAV_SUPPRESSED_GENRES fieldmask[0x%x]", field_reset_mask));
#endif

        case E_NV_RETURNPATH_CONFIG:
#if defined(FEATURE_SELECT_NETWORK_INTERFACE)  || defined(FEATURE_NW_USER_PREF_WITHOUT_REBOOT)
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"E_NV_RETURNPATH_CONFIG fieldmask[0x%x]", field_reset_mask));
            NvReset_ReturnPathConfiguration();
#endif
            break;

        case E_NV_REGION_INFO:
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"E_NV_REGION_INFO fieldmask[0x%x]", field_reset_mask));
            NvReset_RegionInfo();
            break;

        case E_NV_USER_PROFILE:
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"E_NV_USER_PROFILE fieldmask[0x%x]", field_reset_mask));
            NvReset_UserProfileList(field_reset_mask);
            break;

        case E_NV_STARTUP_SERVICE:
            NvReset_StartupService();
            break;

        case E_NV_STARTUP_SERVICE_EX:
            NvReset_StartupServiceEx();
            break;

        case E_NV_MEDIA_CONTROL:
            NvReset_MediaControl();
            break;

        case E_NV_EPG_SRV_LIST_INFO :
            NvReset_EPGServiceListInfo();
            break;

        case E_NV_GLOBAL_SEARCH_HISTORY:
#ifdef FEATURE_GLOBAL_SEARCH
            if (CLIENT_IsSearchHistoryStoredInNVRAM() == TRUE)
            {
                NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"E_NV_GLOBAL_SEARCH_HISTORY fieldmask[0x%x]", field_reset_mask));
                NvReset_GlobalSearchHistory();
            }
#endif
            break;

        case E_NV_SUBSCRIPTION_EXPIRATION_INFO:
            NvReset_SubscriptionExpirationInfo();
            break;

        case E_NV_GIRGIT_EMM_CFG:
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"E_NV_GIRGIT_EMM_CFG fieldmask[0x%x]", field_reset_mask));
            NvReset_GirgitEMMSettings();
            break;

        case E_NV_PROFILE_SERVICE_LIST:
#ifdef FEATURE_OPTIMIZED_SERVICE_LIST
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN," E_NV_PROFILE_SERVICE_LIST fieldmask[0x%x]", field_reset_mask));

            NvReset_AddItem(E_NV_PROFILE_SERVICE_LIST ,field_reset_mask);
#endif /* FEATURE_OPTIMIZED_SERVICE_LIST */
            break;

#ifdef FEATURE_AUTO_FAVOURITES
        case E_NV_AUTOFAV_CONFIG:
            NvReset_AutoFavConfiguration();
            break;
#endif

        case E_NV_WIFI_INFORMATION:
            NvReset_WifiInformation();
            break;

        case E_NV_WIFI_AP_SETTINGS:
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN," E_NV_WIFI_AP_SETTINGS fieldmask[0x%x]", field_reset_mask));
            NvReset_WifiAccessPointParams(field_reset_mask);
            break;

        case E_NV_PREPAID_SERVICE_EXPIRATION_INFO:
            NvReset_PrepaidServiceExpirationInfo();
            break;

        case E_NV_UPNP_DEVICE_SETTINGS:
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN," E_NV_UPNP_DEVICE_SETTINGS fieldmask[0x%x]", field_reset_mask));
            NvReset_UpnpDeviceSettings(field_reset_mask);
            break;

        case E_NV_BT_ADAPTER_DEVICE_SETTINGS:
            NvReset_BTAdapterDeviceSettings(field_reset_mask);
            break;

        case E_NV_RECOMMENDATION_SETTINGS:
            NvReset_RecommendationSettings(field_reset_mask);
            break;

        case E_NV_EULA_SETTINGS:
            NvReset_EULASettings();
            break;

        case E_NV_MOCA_SETTINGS:
            NvReset_MOCASettings(field_reset_mask);
            NvReset_AddItem(E_NV_MOCA_SETTINGS, field_reset_mask);
            break;

        case E_NV_NUANCE_SETTINGS:
            NvReset_NUANCESettings(field_reset_mask);
            break;
        case E_NV_DATA_CORRUPTION:
#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
            NvReset_NVRAMCorruptionInfo();
#endif
            break;

        case E_NV_GENERAL_SETTINGS_EX:
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN," E_NV_GENERAL_SETTINGS_EX fieldmask[0x%x]", field_reset_mask));
            NvReset_GeneralSettingsEx(field_reset_mask);
            break;

        case E_NV_CUG_EPG_INFO:
            NvReset_CUGEpgInfo();
            break;

        case E_NV_WISH_LIST:
            NvReset_WishListItems();
            break;

        case E_NV_SERVER_URL_INFO:
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"E_NV_SERVER_URL_INFO fieldmask[0x%x]", field_reset_mask));
            NvReset_ServerURLInformation();
            break;

        case E_NV_CUSTOM_OSD_SETTINGS:
            NvReset_CustomOSDSettings();
        break;

        case E_NV_APP_MENU_BLOCK_CONFIG:
            NvReset_AppMenuBlockConfig();
            break;

        case E_NV_ACTIVE_VIDEO_OUTPUT_PORT:
            if (EPGE_NV_ENABLE_ACTIVE_AV_OUTPUT_PORT)
            {
#ifdef FEATURE_HDSUPPORT
                NvReset_ActiveVideoOutputPorts();
                NvReset_AddItem(E_NV_ACTIVE_VIDEO_OUTPUT_PORT,field_reset_mask);
#endif /* FEATURE_HDSUPPORT */
            }
        break;
        case E_NV_PLAYBACK_CONTROL:
            NvReset_CustomPlaybackControlSettings(field_reset_mask);
            break;

        case E_NV_SYSTEM_SETTINGS:
            NvReset_SystemSettings(field_reset_mask);
            break;

        case E_NV_LNB_CONNECTION_CONFIG:
            NvReset_LNBConnectionConfig();
            break;

#ifdef FEATURE_EPG_ADS
        case E_NV_EPG_ADS_CONFIG:
            NvReset_EpgAdsConfig();
            break;
	  case E_NV_BOOTUP_AD_CONFIG:
            NvReset_BootupAdConfig();
            break;
#endif

        case E_NV_UNIFIED_CONTENT_IDENTIFIER:
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN," E_NV_UNIFIED_CONTENT_IDENTIFIER fieldmask[0x%x]", field_reset_mask));
#if defined (FEATURE_ENABLE_GROUP_HISTORY) || defined (FEATURE_ENABLE_SUBSCRIPTION_HISTORY)
            NvReset_UnifiedContentIdentifier();
#endif
            break;

#ifdef FEATURE_ACCOUNT_BALANCE
#if EPGE_NV_ENABLE_ACCOUNT_BALANCE_EX
        case E_NV_ACCOUNT_BALANCE_INFO_EX:
            NvReset_AccountBalanceInfoEx();
            break;
#endif  /*EPGE_NV_ENABLE_ACCOUNT_BALANCE_EX*/
        case E_NV_ACCOUNT_BALANCE_INFO:
            NvReset_AccountBalanceInfo();
            break;
#endif /* FEATURE_ACCOUNT_BALANCE */

        case E_NV_CUSTOM_SERVICE:
            NvReset_CustomServices();
            break;

        case E_NV_BOX_PURCHASE_MODE:
            NvReset_BoxPurchaseMode();
            break;

        case E_NV_SD_OSD_SAFE_AREA:
            NvReset_SDOSDSafeArea();
            break;

#ifdef ENABLE_ADV_REMIND_SUPPORT
        case E_NV_REMINDER_ATTRIBUTES:
            NvReset_ReminderAttributes();
            break;
#endif /* ENABLE_ADV_REMIND_SUPPORT */

#ifdef FEATURE_TIME_BASED_BLOCK
        case E_NV_TIME_BASED_BLOCK_CONFIG:
            NvReset_TimeBasedBlockConfig();
            break;
#endif

        case E_NV_PPV_CONFIGURATION:
            NvReset_PPVConfig();
            break;

#ifdef FEATURE_SKIPPED_SERVICE
         case E_NV_SKIPPED_CHANNEL:
            NvReset_SkippedChannels();
            break;
#endif /* FEATURE_SKIPPED_SERVICE */
        case E_NV_DYNAMIC_FONT_DOWNLOAD_CONFIG:
            NvReset_DynamicFontDownloadCfg();
            break;
#ifdef ERROR_PERSIST_MEDIUM_NVRAM
        case E_NV_CRITICAL_ERROR:
            NvReset_CriticalError();
            break;
#endif

#if defined (FEATURE_MEDIA_GATEWAY_CLIENT) || defined (FEATURE_MRDVR_SRS_CLIENT)
        case E_NV_MEDIASERVER_SETTINGS:
            NvReset_MediaServerSettings();
            break;
#endif

        case E_NV_WISH_LIST_EX:
            NvReset_WishListExItems();
            break;

        case E_NV_EPG_PREF_LANG_SETTINGS:
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN," E_NV_EPG_PREF_LANG_SETTINGS fieldmask[0x%x]", field_reset_mask));
            NvReset_EpgPrefLangSettings();
            break;

        case E_NV_STARTUP_SERVICE_REF:
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN," E_NV_STARTUP_SERVICE_REF fieldmask[0x%x]", field_reset_mask));
            NvReset_StartUpServiceRef();
            break;

        case E_NV_STARTUP_SERVICE_ENABLE_STATUS:
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN," E_NV_STARTUP_SERVICE_ENABLE_STATUS fieldmask[0x%x]", field_reset_mask));
            NvReset_StartUpServiceRefEnableStatus();
            break;

#ifdef FEATURE_HDSUPPORT
        case E_NV_PBIT_DC_VIDEO_MODE:
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN," E_NV_PBIT_DC_VIDEO_MODE fieldmask[0x%x]", field_reset_mask));
            NvReset_PbitDCVideoMode();
            break;
#endif

        case E_NV_PRIMETIME_SETTINGS:
             NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN," E_NV_PRIMETIME_SETTINGS fieldmask[0x%x]", field_reset_mask));
             NvReset_PrimeTimeSettings();
             break;
        case E_NV_EDID_CONFIG:
            NvReset_EDIDConfig();
            break;

        case E_NV_PIP_SETTINGS:
             NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN," E_NV_PIP_SETTINGS fieldmask[0x%x]", field_reset_mask));
             NvReset_PIPSettings();
             break;

        case E_NV_PARENTAL_SETTINGS:
             NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN," E_NV_PARENTAL_SETTINGS fieldmask[0x%x]", field_reset_mask));
             NvReset_ParentalSettings();
             break;

        case E_NV_SATCR_EXTENDED_SETTINGS:
             NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN," E_NV_SATCR_EXTENDED_SETTINGS fieldmask[0x%x]", field_reset_mask));
             NvReset_SatCRExtendedSettings();
             break;

        case E_NV_INSTALLATION_MODE:
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN," E_NV_INSTALLATION_MODE fieldmask[0x%x]", field_reset_mask));
            NvReset_InstallationMode();
            break;

        case E_NV_LOW_BALANCE_INFO:
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN," E_NV_LOW_BALANCE_INFO fieldmask[0x%x]", field_reset_mask));
            NvReset_LowBalanceInfo();
            break;

       case E_NV_ADULT_FILTERING_SETTINGS:
           NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN," E_NV_ADULT_FILTERING_SETTINGS fieldmask[0x%x]", field_reset_mask));
           NvReset_AdultFilterSetting();
           break;

       case E_NV_HOUSEHOLD_INFO:
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN," E_NV_HOUSEHOLD_INFO fieldmask[0x%x]", field_reset_mask));
            NvReset_HouseholdInfo();
            break;

       case E_NV_BLOCKED_SERVICE_CATEGORY:
           NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN," E_NV_BLOCKED_SERVICE_CATEGORY fieldmask[0x%x]", field_reset_mask));
           NvReset_ResetBlockedServiceCategoryToDefault();
           break;

       case E_NV_IPC_SW_IMAGE_INFO:
           NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN," E_NV_IPC_SW_IMAGE_INFO fieldmask[0x%x]", field_reset_mask));
           NvReset_IpcSwImageInfoToDefault();
           break;

       case E_NV_LOCAL_PVR_INFO:
           NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN," E_NV_LOCAL_PVR_INFO fieldmask[0x%x]", field_reset_mask));
           NvReset_LocalPVREnabledStatus();
           break;

       case E_NV_DAI_INFO:
           NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN," E_NV_DAI_INFO fieldmask[0x%x]", field_reset_mask));
           NvReset_DAIInfo();
           break;

       case E_NV_OAUTH_INFO:
           NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN," E_NV_OAUTH_INFO fieldmask[0x%x]", field_reset_mask));
           NvReset_OAuthInfo();
           break;

       case E_NV_ODU_REPROGRAM_INFO:
            NvReset_ODUReprogramInfo(field_reset_mask);
            break;

        case E_NV_RTN_INFO:
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN," E_NV_RTN_INFO fieldmask[0x%x]", field_reset_mask));
            NvReset_RTNInfo();
            break;

        case E_NV_DCSS_LNB_INFO:
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN," E_NV_DCSS_LNB_INFO fieldmask[0x%x]", field_reset_mask));
            NvReset_DCSSLNBInfo();
            break;

        case E_NV_ON_SCREEN_LANGUAGE:
            NvReset_OnScreenLangEnable();
            break;

       case E_NV_NOSIGNAL_DESC_DATA:
           NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN," E_NV_NOSIGNAL_DESC_DATA fieldmask[0x%x]", field_reset_mask));
           NvReset_NoSignalDescData();
           break;

        case E_NV_PERIODIC_REBOOT_INFO:
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN," E_NV_PERIODIC_REBOOT_INFO fieldmask[0x%x]", field_reset_mask));
            NvReset_PeriodicRebootInfo();
            break;

       case E_NV_CHANNEL_SEG_INFO:
           NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN," E_NV_CHANNEL_SEG_INFO fieldmask[0x%x]", field_reset_mask));
           NvReset_ChannelSegmentationInfo();
           break;

       case E_NV_PAIT_TRANSPONDER_LIST_UPDATE_VERSION_INFO:
           NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,
               " E_NV_PAIT_TRANSPONDER_LIST_UPDATE_VERSION_INFO fieldmask[0x%x]", field_reset_mask));
           NvReset_PAITTransponderListVersionInfo();
           break;

#ifdef FEATURE_HDMI_CEC_SUPPORT
       case E_NV_HDMI_CEC_SETTINGS:
           NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,
               " E_NV_HDMI_CEC_SETTINGS fieldmask[0x%x]",
               field_reset_mask));
           NvReset_CECSettings();
           break;
#endif /* FEATURE_HDMI_CEC_SUPPORT */

       default:
            break;
        }
#ifdef ENABLE_VERIFIER_STATIC_NVRAM_AREA_SUPPORT
        if(reset_type == E_NV_ALL_ITEM)
        {
            HDIActivateFrontPanelLED(MAIL_LED,TRUE);
            OSTimeDly(1);
            HDIActivateFrontPanelLED(MAIL_LED,FALSE);
            OSTimeDly(1);
        }
#endif
    }

    if ((reset_type == E_NV_ALL_USER_SETTINGS) || (reset_type == E_NV_ALL_ITEM))
    {
        if (reset_settings_array != NULL)
            reset_ver = NELEMENTS(reset_settings_array);

        /* fill in the version info with default/new values */
        nv_hdr.tlv_version = EPGE_TLV_VERSION;
        nv_hdr.format_version = EPGE_NVRAM_VERSION;
        nv_hdr.update_version = EPGE_NVRAM_UPDATE_VERSION;
        nv_hdr.reset_version = reset_ver;
        software_diagnostics = STORAGECONFIG_GetSoftwareVersionInfo();

        if (0 != strncmp((const char *)nv_hdr.sw_version,(const char *) software_diagnostics->component_version_id,
            sizeof(nv_hdr.sw_version)))
        {
            strncpy((char *)nv_hdr.sw_version, (const char *)software_diagnostics->component_version_id,
                sizeof(nv_hdr.sw_version));
        }


        if(CLIENT_IsFirstTimeInstallationNeeded() == FALSE)
        {
            nv_hdr.setup_done = TRUE;
        }
        else
        {
            nv_hdr.setup_done = FALSE;
        }
        NVRAM_PutNvHeaderInfo(&nv_hdr);
    }
#ifdef ENABLE_VERIFIER_STATIC_NVRAM_AREA_SUPPORT
        if(reset_type == E_NV_ALL_ITEM)
        {
            HDIActivateFrontPanelLED(MAIL_LED,TRUE);
            OSTimeDly(1);
            HDIActivateFrontPanelLED(MAIL_LED,FALSE);
            OSTimeDly(1);
        }
#endif

}

#else

void NvReset_ResetSettings(_in_ NVRAM_RESET_SETTINGS *reset_item_list)
{
    USHORT idx = 0;
    STATUS          status              = ERROR;
    NVRAM_VERSION   version             = {0};
    UBYTE           item_loop           = 0;
    UBYTE           reset_type          = 0;
    ULONG           field_reset_mask    = 0;
    BOOLEAN         lnb_network_reset_status = FALSE;
    BOOLEAN         core_settings_reset_status = FALSE;
    BOOLEAN         fav_user_name_reset_status = FALSE;
    NVRAM_RESET_SETTINGS reset_Items[NV_MAX_ITEM] = {{0}};
#ifdef FEATURE_AUTO_FAVOURITES
    USHORT max_autofav_supp_services = 0;
    USHORT max_autofav_supp_genres = 0;
#endif

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NvReset_ResetSettings","Entry"));

    if (!reset_item_list)
    {
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"NvReset_ResetSettings: NULL Parameter"));
        goto Exit;
    }
    reset_type = NvReset_FindNvramResetType(reset_item_list);
    if ((reset_type == E_NV_ALL_USER_SETTINGS) || (reset_type == NV_ALL_ITEM))
    {
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN," NvReset_ResetSettings reset_type[%d]", reset_type));
        NvReset_ConstructResetItems(reset_type, reset_Items);
        reset_item_list = reset_Items;

        /* Setting wrong INUSE bit for version and then start resetting.
        After completion of reset write proper version and INUSE bit to make
        sure NVRAM write did not get interrupted */
        NVRAM_SetWrongInuseInVersion();
    }
    for (item_loop = 0; item_loop < NV_MAX_ITEM; item_loop++)
    {
        field_reset_mask = reset_item_list[item_loop].field_reset_mask;

        switch (reset_item_list[item_loop].reset_item_id)
        {
        case NV_GENERAL_SETTINGS:
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN," NV_GENERAL_SETTINGS fieldmask[0x%x]", field_reset_mask));
            NvReset_GeneralSettings(field_reset_mask);

            if (field_reset_mask & E_NV_GS_CORE_GS_FIELD_MASK)
            {
                core_settings_reset_status = TRUE;
            }
            break;

        case NV_ACTIVE_USER:
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN," NV_ACTIVE_USER fieldmask[0x%x]", field_reset_mask));
            NvReset_ResetActiveUser();
            break;

        case NV_XTV_GENERAL_SETTINGS:
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN," NV_XTV_GENERAL_SETTINGS fieldmask[0x%x]", field_reset_mask));
            NvReset_XtvSettings(field_reset_mask);
            break;

        case NV_DOLBY_DIGITAL_SETTINGS:
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN," NV_DOLBY_DIGITAL_SETTINGS fieldmask[0x%x]", field_reset_mask));
            NvReset_DolbySettings(STORAGE_DIGITAL_AUDIO_DEVICE_IEC958);
            if(CLIENT_Multi_Digital_Audio_Ports_Supported() == TRUE)
            {
                NvReset_DolbySettings(STORAGE_DIGITAL_AUDIO_DEVICE_HDMI);
            }
            break;

        case NV_LAST_TUNED_CHANNEL:
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN," NV_LAST_TUNED_CHANNEL fieldmask[0x%x]", field_reset_mask));
            NvReset_LastTunedChannel();
            break;

        case NV_ENTRY_POINT:
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN," NV_ENTRY_POINT fieldmask[0x%x]", field_reset_mask));
            NvReset_TuningParamsToDefault(&reset_item_list[item_loop]);
            break;

        case NV_BLOCKED_CHANNEL:
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN," NV_BLOCKED_CHANNEL fieldmask[0x%x]", field_reset_mask));
            NvReset_ResetBlockedToDefault();
            break;

        case NV_FAVORITE_CHANNEL:
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN," NV_FAVORITE_CHANNEL fieldmask[0x%x]", field_reset_mask));
            NvReset_ResetFavouritesToDefault(E_NV_ALL_FIELD_MASK);

            if (fav_user_name_reset_status == FALSE)
            {
                NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN," NV_USER Reset fieldmask[0x%x]", field_reset_mask));
                NvReset_NVUser();
                fav_user_name_reset_status = TRUE;
            }
            break;

        case NV_USER:
            if (fav_user_name_reset_status == FALSE)
            {
                NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN," NV_USER Reset fieldmask[0x%x]", field_reset_mask));
                NvReset_NVUser();
                fav_user_name_reset_status = TRUE;
            }
            break;

            /*
            This method is invoked with NV_ALL_ITEM which clears the whole EPG AREA NVRAM
            except NV_BOOKED_PROGRAM,NV_CURRENCY_FORMAT,NV_BOOKED_PROGRAM_HISTORY
            */

        case NV_BOOKED_PROGRAM:
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN," NV_BOOKED_PROGRAM fieldmask[0x%x]", field_reset_mask));
            NvReset_AddItem(NV_BOOKED_PROGRAM, field_reset_mask);
            break;

        case NV_CURRENCY_FORMAT:
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN," NV_CURRENCY_FORMAT fieldmask[0x%x]", field_reset_mask));
            NvReset_AllCurrencyFormat();
            break;

        case NV_EPG_BUFFER:
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN," NV_EPG_BUFFER fieldmask[0x%x]", field_reset_mask));
            NvReset_EPGBufferSetings();
            break;

        case NV_LNB_CONFIG:
        case NV_NETWORK_CONFIG:
        case NV_NETWORK_INFO:
            if (lnb_network_reset_status == FALSE)
            {
                NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN," NV_LNB_CONFIG/NV_NETWORK_CONFIG/NV_NETWORK_INFO nvid[%d] fieldmask[0x%x]",
                    reset_item_list[item_loop].reset_item_id, field_reset_mask));
                NvReset_LNBConfigParamsToDefault();
                lnb_network_reset_status = TRUE;
            }
            break;

        case NV_OTHER_NETWORK_SERVICE_INFO:
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN," NV_OTHER_NETWORK_SERVICE_INFO fieldmask[0x%x]", field_reset_mask));
            NvReset_AddItem(NV_OTHER_NETWORK_SERVICE_INFO, field_reset_mask);
            break;

        case NV_SCART_SETTINGS:
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN," NV_SCART_SETTINGS fieldmask[0x%x]", field_reset_mask));
            NvReset_ScartSettings();
            break;

        case NV_HD_SETTINGS:
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN," NV_HD_SETTINGS fieldmask[0x%x]", field_reset_mask));

#ifdef FEATURE_HDSUPPORT
            NvReset_HDSettings(field_reset_mask);
            NvReset_AddItem(E_NV_HD_SETTINGS, field_reset_mask);
#endif
            break;

        case NV_SATCR_CONFIG:
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN," NV_SATCR_CONFIG fieldmask[0x%x]", field_reset_mask));
#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
            for(idx = 0 ; idx < EPGE_NV_SATCR_CONFIG; idx++)
#endif
            {
                NvReset_SATCRSettings(idx);
            }
            break;

        case NV_AUDIO_CONTROL:
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN," NV_AUDIO_CONTROL fieldmask[0x%x]", field_reset_mask));
            NvReset_AudioControl(STORAGE_DIGITAL_AUDIO_DEVICE_IEC958);
            if(CLIENT_Multi_Digital_Audio_Ports_Supported() == TRUE)
            {
                NvReset_AudioControl(STORAGE_DIGITAL_AUDIO_DEVICE_HDMI);
            }
            break;

        case NV_IPCONFIG_CONTROL:
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN," NV_IPCONFIG_CONTROL fieldmask[0x%x]", field_reset_mask));
            status = NvReset_IPConfigControl();
            if (status == OK)
            {
                NvReset_AddItem(NV_IPCONFIG_CONTROL, field_reset_mask);
            }
            break;

        case NV_AUTO_STANDBY_SETTINGS:
#ifdef FEATURE_AUTO_STANDBY
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN," NV_AUTO_STANDBY_SETTINGS fieldmask[0x%x]", field_reset_mask));
            NvReset_AutoStandbySettings(field_reset_mask);
#endif
            break;

        case NV_REMOTE_BOOKING:
#ifdef FEATURE_REMOTE_BOOKING
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN," NV_REMOTE_BOOKING fieldmask[0x%x]", field_reset_mask));
            /* REMOTEBOOK_ResetCmdIdToDefault();*/
#endif
            break;

        case NV_PPCCONFIG_PARAMS:
#ifdef FEATURE_IP_PDL
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN," NV_PPCCONFIG_PARAMS fieldmask[0x%x]", field_reset_mask));
            NvReset_PPCConfigControl();
#endif
            break;

        case NV_BOOKED_PROGRAM_HISTORY:
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN," NV_BOOKED_PROGRAM_HISTORY fieldmask[0x%x]", field_reset_mask));
            NvReset_AddItem(NV_BOOKED_PROGRAM_HISTORY, field_reset_mask);
            break;

        case NV_LNB_CONFIGEX:
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN," NV_LNB_CONFIGEX: No more supported."));
            break;

        case NV_BISS_CONFIG:
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN," NV_BISS_CONFIG fieldmask[0x%x]", field_reset_mask));
            NvReset_BissConfig();
            break;

        case NV_DU_CFG:
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN," NV_DU_CFG fieldmask[0x%x]", field_reset_mask));
#if ((defined FEATURE_GIRGIT_1_0) && (defined FEATURE_DU_TARGETING))
            NvReset_DUSettings();
#endif
            break;

        case NV_CALLER_ID:
#ifdef FEATURE_CALLER_ID_SUPPORT
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN," NV_CALLER_ID fieldmask[0x%x]", field_reset_mask));
            NvReset_CallerIDSettingsToDefault();
#endif
            break;

        case NV_CORE_MODEM_SETTINGS:
#ifdef FEATURE_PSTN_CALLBACK
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN," NV_CORE_MODEM_SETTINGS fieldmask[0x%x]", field_reset_mask));
            Reset_ModemSettings();
#endif
            break;

#if ((defined FEATURE_GIRGIT_1_0) && (defined FEATURE_DU_TARGETING))
        case NV_DU_DIAGNOSTICS:
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN," NV_DU_DIAGNOSTICS fieldmask[0x%x]", field_reset_mask));
            NvReset_DUDiagnostics();
            break;
#endif

        case NV_CARD_SLOT_PPVDATA:
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN," NV_CARD_SLOT_PPVDATA fieldmask[0x%x]", field_reset_mask));
            NvReset_NVRAMCardSlotPPVData();
            break;

        case NV_BOX_INFO:
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN," NV_BOX_INFO fieldmask[0x%x]", field_reset_mask));
            NvReset_BoxInfo();
            break;

        case NV_USER_MONITORING:
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN," NV_USER_MONITORING fieldmask[0x%x]", field_reset_mask));
            NvReset_UserMonitoring();
            break;

        case NV_HOME_TS_REF:
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN," NV_HOME_TS_REF fieldmask[0x%x]", field_reset_mask));
            NvReset_HomeTSRef();
            break;

        case NV_PIN_CONTROL:
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN," NV_PIN_CONTROL fieldmask[0x%x]", field_reset_mask));
            NvReset_PinControl();
            break;

        case NV_SECONDARY_PIN_CONTROL:
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN," NV_SECONDARY_PIN_CONTROL fieldmask[0x%x]", field_reset_mask));
            NvReset_SecondaryPinControl();
            break;

#ifdef FEATURE_IP_SUPPORT
        case NV_OCT_SERVER_INFO:
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN," NV_OCT_SERVER_INFO fieldmask[0x%x]", field_reset_mask));
            NvReset_OCTServerInfo();
            break;
#endif

        case NV_STORAGE_DEVICE_INFO:
#ifdef FEATURE_PLUGGABLE_DEVICE
            if(CLIENT_IsStorageDeviceInfoEnabled() == TRUE)
            {
                NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN," NV_STORAGE_DEVICE_INFO fieldmask[0x%x]", field_reset_mask));
                NvReset_StorageDeviceInfo();
            }
#endif
            break;

        case NV_THEME_INFO:
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN," NV_THEME_INFO fieldmask[0x%x]", field_reset_mask));
            NvReset_ThemeInfo();
            break;

        case NV_SCREENSAVER_SETTINGS:
            if (EPGE_NV_NUM_SCREENSAVER_SETTINGS > 0)
            {
                NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN," NV_SCREENSAVER_SETTINGS fieldmask[0x%x]", field_reset_mask));
                NvReset_ScreenSaverSettings();
            }
            break;

        case NV_CORE_GENERAL_SETTINGS:
            if (FALSE == core_settings_reset_status)
            {
                NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN," NV_CORE_GENERAL_SETTINGS fieldmask[0x%x]", field_reset_mask));
                NvReset_GeneralSettingsInCore(field_reset_mask);
            }
            break;

        case NV_STORAGE_DEVICE_CONTROL:
#ifdef FEATURE_PLUGGABLE_DEVICE
            if (EPGE_NV_ENABLE_STORAGE_DEVICE_CONTROL > 0)
            {
                NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN," NV_STORAGE_DEVICE_CONTROL fieldmask[0x%x]", field_reset_mask));
                NvReset_StorageDeviceControl();
            }
#endif
            break;

        case NV_FRONT_END_TYPE:
            if (EPGE_NV_ENABLE_FRONT_END_TYPE > 0)
            {
                NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN," NV_FRONT_END_TYPE fieldmask[0x%x]", field_reset_mask));
                NvReset_FrontEndType();
            }
            break;

        case NV_PSB_SETTINGS:
#ifdef FEATURE_PASSIVE_STANDBY
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN," NV_PSB_SETTINGS fieldmask[0x%x]", field_reset_mask));
            NvReset_PassiveStandbySettings(field_reset_mask);
#endif
            break;

        case NV_NIT_PASSPHRASE:
            if (TRUE == CLIENT_IsDynamicNITSigningEnabled())
            {
                NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN," NV_NIT_PASSPHRASE fieldmask[0x%x]", field_reset_mask));
                NvReset_NITPassphrase();
            }
            break;

        case NV_BAT_PASSPHRASE:
            if (TRUE == CLIENT_IsDynamicBATSigningEnabled())
            {
                NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN," NV_BAT_PASSPHRASE fieldmask[0x%x]", field_reset_mask));
                NvReset_BATPassphrase();
            }
            break;

#ifdef FEATURE_AUTO_FAVOURITES
        case NV_AUTOFAV_SUPPRESSED_SVCS:
            max_autofav_supp_services = EPGE_NV_MAX_AUTO_FAV_SUPPRESSED_SERVICES;

            if (max_autofav_supp_services > 0)
            {
                NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN," NV_AUTOFAV_SUPPRESSED_SVCS fieldmask[0x%x]",
                    field_reset_mask));
                NvReset_AutoFavSuppressedServices();
            }
            break;

        case NV_AUTOFAV_SUPPRESSED_GENRES:
            max_autofav_supp_genres = EPGE_NV_MAX_AUTO_FAV_SUPPRESSED_GENRES;

            if (max_autofav_supp_genres > 0)
            {
                NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN," NV_AUTOFAV_SUPPRESSED_GENRES fieldmask[0x%x]",
                    field_reset_mask));
                NvReset_AutoFavSuppressedGenres();
            }
            break;
#endif

        case NV_RETURNPATH_CONFIG:
#if defined(FEATURE_SELECT_NETWORK_INTERFACE)  || defined(FEATURE_NW_USER_PREF_WITHOUT_REBOOT)
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"NV_RETURNPATH_CONFIG fieldmask[0x%x]", field_reset_mask));
            NvReset_ReturnPathConfiguration();
#endif
            break;

        case NV_REGION_INFO:
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"NV_REGION_INFO fieldmask[0x%x]", field_reset_mask));
            NvReset_RegionInfo();
            break;

        case NV_USER_PROFILE:
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"NV_USER_PROFILE fieldmask[0x%x]", field_reset_mask));
            NvReset_UserProfileList(field_reset_mask);
            break;

        case NV_MEDIA_CONTROL:
            if (EPGE_NV_NUM_MEDIA_CONTROL > 0)
            {
                NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"NV_SLIDE_SHOW_SETTINGS fieldmask[0x%x]", field_reset_mask));
                NvReset_MediaControl();
            }
            break;

        case NV_STARTUP_SERVICE:
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"NV_STARTUP_SERVICE fieldmask[0x%x]", field_reset_mask));
            NvReset_StartupService();
            break;

        case NV_EPG_SRV_LIST_INFO:
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"NV_EPG_SRV_LIST_INFO fieldmask[0x%x]", field_reset_mask));
            NvReset_EPGServiceListInfo();
            break;

        case NV_GLOBAL_SEARCH_HISTORY:
#ifdef FEATURE_GLOBAL_SEARCH
            if (CLIENT_IsSearchHistoryStoredInNVRAM() == TRUE)
            {
                NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"NV_GLOBAL_SEARCH_HISTORY fieldmask[0x%x]", field_reset_mask));
                NvReset_GlobalSearchHistory();
            }
#endif
            break;

        case NV_GIRGIT_EMM_CFG:
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"NV_GIRGIT_EMM_CFG fieldmask[0x%x]", field_reset_mask));
            NvReset_GirgitEMMSettings();
            break;

        case NV_PROFILE_SERVICE_LIST:
#ifdef FEATURE_OPTIMIZED_SERVICE_LIST
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN," NV_PROFILE_SERVICE_LIST fieldmask[0x%x]", field_reset_mask));
            NvReset_AddItem(NV_PROFILE_SERVICE_LIST, field_reset_mask);
#endif /* FEATURE_OPTIMIZED_SERVICE_LIST */
            break;

#ifdef FEATURE_AUTO_FAVOURITES
        case NV_AUTOFAV_CONFIG:
            NvReset_AutoFavConfiguration();
            break;
#endif

        case NV_WIFI_INFORMATION:
            NvReset_WifiInformation();
            break;

        case NV_CUG_EPG_INFO:
            NvReset_CUGEpgInfo();
            break;

        case NV_SYSTEM_SETTINGS:
            NvReset_SystemSettings(field_reset_mask);
            break;

        case NV_UNIFIED_CONTENT_IDENTIFIER:
#if defined (FEATURE_ENABLE_GROUP_HISTORY) || defined (FEATURE_ENABLE_SUBSCRIPTION_HISTORY)
            NvReset_UnifiedContentIdentifier();
#endif
            break;

        default:
            break;
        }
    }

    if ((reset_type == E_NV_ALL_USER_SETTINGS) || (reset_type == NV_ALL_ITEM))
    {
        /* fill in the version info with default/new values */
        version._inuse_and_checksum = 0;
        version.format_version = EPGE_NVRAM_VERSION;
        version.update_version = CLIENT_GetNvramUpdateParamsVersion();
        if(CLIENT_IsFirstTimeInstallationNeeded() == FALSE)
        {
            version.setup_done = TRUE;
        }
        else
        {
            version.setup_done= FALSE;
        }


        /* Update Nvram Version with new ones, so as not to consider version
        * change again in the next power cycle and also ensure that all nvram
        * settings are got reset perfectly
        */
        NVRAM_PutVersion (&version);
    }

Exit:
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NvReset_ResetSettings","Exit"));
    return;
}
#endif

void NvReset_GeneralSettings(ULONG field_reset_mask)
{
    NVRAM_GENERAL_SETTINGS  nvramData = {0};
    ISO639 def_lang = {{0}};
    STATUS status = ERROR;
    /* Load all the default values as per client requirement in Engine NVRAM */
    status = NVRAM_GetGeneralSettings(&nvramData);

    if (field_reset_mask & E_NV_GS_ENTRY_POINT_FIELD_MASK )
    {
        nvramData.startup_entry_point_index = CLIENT_DefaultStartupEntryPointIndex ();
    }

    if (field_reset_mask & E_NV_GS_LOCAL_TIME_OFFSET_FIELD_MASK)
    {
        nvramData.local_time_offset =CLIENT_DefaultLocalTimeOffsetMins ();
    }

    if (field_reset_mask & E_NV_GS_BANNER_TIMEOUT_FIELD_MASK)
    {
        nvramData.banner_timeout = CLIENT_DefaultBannerTimeoutSecs ();
    }

    if (field_reset_mask & E_NV_GS_BOOKED_PROG_ALERT_TIME_FIELD_MASK)
    {
        nvramData.booked_program_alert_time = CLIENT_DefaultBookedProgramAlertTime ();
    }

    if (field_reset_mask & E_NV_GS_BOX_LANG_FIELD_MASK)
    {
        status = CLIENT_getDefaultBoxLang (&def_lang);
        if (status == OK)
        {
            memcpy((void*)&nvramData.box_language, (void*)&def_lang, sizeof(ISO639));
        }
    }

    if (field_reset_mask & E_NV_GS_BOOKED_PROG_AUTO_TUNE_FIELD_MASK)
    {
        nvramData.auto_tune_option = CLIENT_DefaultAutoTuneOption ();
    }

    if (field_reset_mask & E_NV_GS_NO_SUBT_ON_SAME_AUDIO_FIELD_MASK)
    {
        nvramData.no_subtitles_on_same_audio = CLIENT_DefaultNoSubtitlesOnSameAudioOption ();
    }

    if (field_reset_mask & E_NV_GS_URGENT_MAIL_ON_FIELD_MASK)
    {
        nvramData.urgent_mail_on = CLIENT_DefaultUrgentMailOn ();
    }

    if (field_reset_mask & E_NV_GS_REGION_ID_FIELD_MASK)
    {
        nvramData.region_id = CLIENT_DefaultRegionId ();
    }

    if (field_reset_mask & E_NV_GS_BROADCASTER_NW_ID_FIELD_MASK)
    {
        nvramData.broadcaster_network_id = CLIENT_GetPrimaryBroadcasterNetworkId();
    }

    if (field_reset_mask & E_NV_GS_REMOTE_TV_ENABLED_FIELD_MASK)
    {
        nvramData.remote_tv_enabled = (UBYTE)CLIENT_GetDefaultIRReceiverControlStatus();
    }

    if (field_reset_mask & E_NV_GS_NUM_OF_ACTIVE_LNB_FIELD_MASK)
    {
        nvramData.num_of_lnb_config = (UBYTE)EPGE_DEFAULT_ACTIVE_NUM_OF_LNB;
    }

    if (field_reset_mask & E_NV_GS_IR_UNIT_FIELD_MASK)
    {
        nvramData.active_ir_unit = CLIENT_GetDefaultIRUnitProtocol();
    }

    if (field_reset_mask & E_NV_GS_PPVPWD_ON_FIELD_MASK)
    {
        /* Set the PPV Password Setting Status to ON */
        CLIENT_getPPVPasswordStatus(&nvramData.PPV_password_on);
    }

    if (field_reset_mask & E_NV_GS_VIDEO_DISPLAY_MODE_FIELD_MASK)
    {
        nvramData.display_type = 0;
        nvramData.display_type |= ((UBYTE) CLIENT_GetDefaultVideoDisplayMode() & DISPLAY_FORMAT_MASK);
        nvramData.display_type |= ( CLIENT_DefaultAspectRatio() & 0x03) << ASPECT_RATIO_SHIFT;
    }

    if (field_reset_mask & E_NV_GS_EMM_BASED_BOUQUET_OFFSET_FIELD_MASK)
    {
        nvramData.emm_based_bouquet_offset = CLIENT_EMMBasedBouquetOffset();
    }

    if (field_reset_mask & E_NV_GS_TOP_OF_SEARCH_HISTORY_MASK)
    {
        nvramData.top_of_search_history = NVRAM_ILLEGAL_HISTORY_TOP_INDEX;
    }

    if (field_reset_mask & E_NV_GS_AUDIO_ROUTING_FIELD_MASK)
    {
        nvramData.audio_routing = CLIENT_GetDefaultAudioRouting();
    }

    if (field_reset_mask & E_NV_GS_PIN_STATUS_FIELD_MASK)
    {
        CLIENT_GetDefaultPinStatus(&nvramData.pin_status);
    }

    if (field_reset_mask & E_NV_GS_TV_TYPE_FIELD_MASK)
    {
        nvramData.tv_type = CLIENT_GetDefaultTVType();
    }

    if (field_reset_mask & E_NV_GS_SATCR_MODE_FIELD_MASK)
    {
        nvramData.satcr_mode = (CLIENT_GetDefaultLNBMode() & 0x0F);
    }

    if (field_reset_mask == E_NV_ALL_FIELD_MASK)
    {
        nvramData.ffs_list_start_index = GENERIC_MAPPER_VALUE_CURRENT;
    }

    status= NVRAM_PutGeneralSettings(&nvramData);

    if (field_reset_mask & E_NV_GS_CORE_GS_FIELD_MASK)
    {
        /* Load all the default values as per client requirement in Core NVRAM */
        NvReset_GeneralSettingsInCore(E_NV_ALL_FIELD_MASK);
    }
}

STATUS NvReset_NVUser(void)
{
    STATUS status = ERROR;
    USHORT user_size = 0;
    USHORT user_index  = 0;
    NVRAM_USER  user = {0};

    user_size = EPGE_NV_MAX_NUM_USERS;

    for (user_index = 0; user_index < user_size; user_index++)
    {
        STORAGECONFIG_GetUserConfig(user_index, &user);

        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"FAVOURITES_ResetFavouritesToDefault: Writing user info to NVRAM"));
        NVRAM_PutUser(&user, user_index);
        status = OK;
    }
    return status;
}

void NvReset_XtvSettings(ULONG field_reset_mask)
{
    NVRAM_XTV_GENERAL_SETTINGS xtv_general = {0};

    NVRAM_GetXtvGeneralSettings (&xtv_general);

    /* Load all the default values as per client requirement in Engine NVRAM */

    if (field_reset_mask & E_NV_XTV_GS_RB_DURATION_FIELD_MASK )
    {
        xtv_general.review_buffer_duration   = CLIENT_GetReviewBufferDuration();
    }
    if (field_reset_mask & E_NV_XTV_GS_START_GUARD_TIME_FIELD_MASK)
    {
        xtv_general.start_guard_time         = CLIENT_GetStartRecordGuardTime();
    }
    if (field_reset_mask & E_NV_XTV_GS_END_GUARD_TIME_FIELD_MASK)
    {
        xtv_general.end_guard_time           = CLIENT_GetEndRecordGuardTime ();
    }
    if (field_reset_mask & E_NV_XTV_GS_DISK_EVENT_DELETION_MODE_FIELD_MASK)
    {
        xtv_general.disk_event_deletion_mode = CLIENT_GetDeletionMode();
    }
    if (field_reset_mask & E_NV_XTV_GS_RB_START_TIME_FIELD_MASK)
    {
        xtv_general.rb_start_time            = CLIENT_GetRBStartTime();
    }
    if (field_reset_mask & E_NV_XTV_GS_RECORD_LATENCY_DURATION_FIELD_MASK)
    {
        xtv_general.record_latency_duration  = CLIENT_GetRecordAllowedLatency();
    }
#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
    if (field_reset_mask & E_NV_XTV_GS_RECORD_TRANSFER_THRESHOLD_FIELD_MASK)
    {
        xtv_general.transfer_threshold = CLIENT_GetContentTransferThreshold();
    }
#endif /* FEATURE_EPGE_NVRAM_TLV_FORMAT */

    /* Set the client default values on to NVRAM */
    NVRAM_PutXtvGeneralSettings(&xtv_general);
#ifndef FEATURE_XTV_TWO_STEP_INIT
    /* Initialise the values that are volatile in PSC */
    NvReset_AddItem(E_NV_XTV_GENERAL_SETTINGS, field_reset_mask);
#endif /* FEATURE_XTV_TWO_STEP_INIT */
}

void NvReset_DolbySettings(STORAGE_DIGITAL_AUDIO_DEVICE audioDeviceType)
{
    STATUS status = ERROR;
    NVRAM_DOLBY_DIGITAL_SETTINGS dolby_digital_settings = {0};
    DIGITAL_AUDIO_OUTPUT_FORMAT audioDeviceSupport = DIGITAL_AUDIO_FORMAT_NO_SUPPORT;
    UBYTE   audioOutputPreference = DIGITAL_AUDIO_FORMAT_UNDECODED_AC3_PREF;

    status = NvUtil_GetDolbyDecoderSupport(audioDeviceType,&f_isDolbyDecoderPresent, &audioDeviceSupport, &f_opModeSwitching);

    if (audioDeviceType == STORAGE_DIGITAL_AUDIO_DEVICE_IEC958)
    {
        f_iec958Support = audioDeviceSupport;
        audioOutputPreference = CLIENT_GetDefaultIEC958OutputPref();
    }
    else if (audioDeviceType == STORAGE_DIGITAL_AUDIO_DEVICE_HDMI)
    {
        f_hdmiSupport = audioDeviceSupport;
        audioOutputPreference = CLIENT_GetDefaultHDMIOutputPref();
    }


    if (status == OK)
    {
        if (!f_isDolbyDecoderPresent && audioDeviceSupport == DIGITAL_AUDIO_FORMAT_NO_SUPPORT)
        {
            dolby_digital_settings.dolbyDigitalEnableStatus = DD_NEVER;
        }
        else
        {
            dolby_digital_settings.dolbyDigitalOperationalMode = CLIENT_GetDefaultDolbydigitalOutputmode();
            dolby_digital_settings.dolbyDigitalEnableStatus = CLIENT_GetDefaultDolbydigitalEnableStatus();
            dolby_digital_settings.audioOutputPreference = audioOutputPreference;

            if (!f_isDolbyDecoderPresent || f_opModeSwitching == OPMODE_SWITCHABLE_NONE)
            {
                dolby_digital_settings.dolbyDigitalOperationalMode = OPMODE_SWITCHABLE_NONE;
            }

            status |= APISetDolbyDigitalOperationalMode((DOLBYDIGITAL_OPMODE)dolby_digital_settings.dolbyDigitalOperationalMode);

        }

        if (audioDeviceSupport != DIGITAL_AUDIO_FORMAT_NO_SUPPORT)
        {
            status |= NvUtil_SetAudioOutputPreference(audioDeviceType,dolby_digital_settings.audioOutputPreference);
        }

        status |= APISetDolbyDigitalEnableStatus((DOLBYDIGITAL_STATUS)dolby_digital_settings.dolbyDigitalEnableStatus);

        status = NVRAM_PutDolbyDigitalSettings(&dolby_digital_settings, (USHORT)audioDeviceType);

    }

}
/***************************************************************************************************
* Function           :     NvReset_AudioOutputDevType
* audioDeviceType    :     Audio output device that has to be reset with default values.
*
*                          This function is to reset Nvram settings of Audio output preferences based
*                          on mask added in nvcfg_project.h
*                          it will not reset dolby enable status and operation mode.
***************************************************************************************************/
void NvReset_AudioOutputDevType(STORAGE_DIGITAL_AUDIO_DEVICE audioDeviceType)
{
    STATUS status = ERROR;
    NVRAM_DOLBY_DIGITAL_SETTINGS dolby_digital_settings = {0};
    DIGITAL_AUDIO_OUTPUT_FORMAT audioDeviceSupport = DIGITAL_AUDIO_FORMAT_NO_SUPPORT;
    UBYTE   audioOutputPreference = DIGITAL_AUDIO_FORMAT_UNDECODED_AC3_PREF;

    status = NvUtil_GetDolbyDecoderSupport(audioDeviceType,&f_isDolbyDecoderPresent, &audioDeviceSupport, &f_opModeSwitching);

    if (audioDeviceType == STORAGE_DIGITAL_AUDIO_DEVICE_IEC958)
    {
        f_iec958Support = audioDeviceSupport;
        audioOutputPreference = CLIENT_GetDefaultIEC958OutputPref();
    }
    else if (audioDeviceType == STORAGE_DIGITAL_AUDIO_DEVICE_HDMI)
    {
        f_hdmiSupport = audioDeviceSupport;
        audioOutputPreference = CLIENT_GetDefaultHDMIOutputPref();
    }

    if (status == OK)
    {
        if (OK == NVRAM_GetDolbyDigitalSettings(&dolby_digital_settings, (USHORT)audioDeviceType))
        {
            dolby_digital_settings.audioOutputPreference = audioOutputPreference;
            if (audioDeviceSupport != DIGITAL_AUDIO_FORMAT_NO_SUPPORT)
            {
                status = NvUtil_SetAudioOutputPreference(audioDeviceType,dolby_digital_settings.audioOutputPreference);
                if (status == ERROR)
                {
                    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN, "Failed to Set audio output preference"));
                }
                NVRAM_PutDolbyDigitalSettings(&dolby_digital_settings, (USHORT)audioDeviceType);
            }
        }
    }
}
/***************************************************************************************************
* Function           :     NvReset_AudioOutputSettings
* field_reset_mask   :     Reset mask for which component you have to reset the NVram settings.
*
*                          Resetting of all all audio output formats is handled under if condition
*                          Else code is to handle the case where in the requirement is to reset
*                          individual audio output based on reset mask called in nvcfg_project.h
***************************************************************************************************/

void NvReset_AudioOutputSettings(ULONG field_reset_mask)
{
    USHORT max_doly_dgtl_setting = EPGE_NV_MAX_DOLBY_DIGITAL_SETTINGS;
    if (field_reset_mask == E_NV_ALL_FIELD_MASK)
    {
        NvReset_DolbySettings(STORAGE_DIGITAL_AUDIO_DEVICE_IEC958);
        if (max_doly_dgtl_setting > 1)
        {
            NvReset_DolbySettings(STORAGE_DIGITAL_AUDIO_DEVICE_HDMI);
        }
    }
    else
    {
        if ((field_reset_mask & E_NV_DOLBY_DIGITAL_SETTINGS_IEC958_FIELD_MASK) && (max_doly_dgtl_setting > 0))
        {
            NvReset_AudioOutputDevType(STORAGE_DIGITAL_AUDIO_DEVICE_IEC958);
        }
        if ((field_reset_mask & E_NV_DOLBY_DIGITAL_SETTINGS_HDMI_FIELD_MASK) && (max_doly_dgtl_setting > 1))
        {
            NvReset_AudioOutputDevType(STORAGE_DIGITAL_AUDIO_DEVICE_HDMI);
        }
    }
}

void NvReset_LastTunedChannel(void)
{
    NVRAM_LAST_TUNED_CHANNEL nvramData = {0};

    nvramData.last_tuned_ch = ILLEGAL_CHANNEL_NUMBER;
    nvramData.last_tuned_broadcaster_network_ch = ILLEGAL_CHANNEL_NUMBER;
    NVRAM_PutLastTunedChannel(&nvramData);
}

void NvReset_EPGBufferSetings(void)
{
    UBYTE *client_buffer= NULL ;
    USHORT buf_loop = 0;
    NVRAM_EPG_BUFFER nv_epg_buffer = {0};

    client_buffer = CLIENT_GetDefaultEpgBuffer();

    for (buf_loop=0; buf_loop < EPGE_NV_MAX_EPG_BUFFER_SIZE; buf_loop++)
    {
        nv_epg_buffer.epg_buff = client_buffer[buf_loop];
        NVRAM_PutEPGBuffer (&nv_epg_buffer,buf_loop);
    }
}

/* Sets the default active user to zero */
void NvReset_ResetActiveUser(void)
{
    NVRAM_ACTIVE_USER activeUser = {0};

    activeUser.user_id = 0;
    NVRAM_PutActiveUser(&activeUser);
}

void NvReset_AllCurrencyFormat(void)
{
    UBYTE currency_index = 0 ;
    UBYTE max_currency_format =(UBYTE)EPGE_NV_NUM_CURRENCY_FORMAT;
    NVRAM_CURRENCY_FORMAT currency_format = {0};

    STORAGECONFIG_CurrencyFormatInfoToDefault(&currency_format);
    for (currency_index = 0; currency_index < max_currency_format; currency_index++)
    {
        NVRAM_PutCurrencyFormat(&currency_format, currency_index);
    }
}


/* Reset the AUDIO Control [audio delay] from client specific default values in Core NVRAM */
void NvReset_AudioControl(STORAGE_DIGITAL_AUDIO_DEVICE audiodevicetype)
{
    STATUS status = ERROR ;
    NVRAM_AUDIO_CONTROL nvram_audio_control= {0};

    /* Get the default AUDIO DELAY related value from client */
    if (audiodevicetype == STORAGE_DIGITAL_AUDIO_DEVICE_IEC958)
    {
        nvram_audio_control.audio_delay = CLIENT_GetIEC958AudioDelay();
    }
    else if (audiodevicetype == STORAGE_DIGITAL_AUDIO_DEVICE_HDMI)
    {
        nvram_audio_control.audio_delay = CLIENT_GetHDMIAudioDelay();
    }

    status = NvUtil_SetAudioOutputDelay(audiodevicetype, nvram_audio_control.audio_delay);
    if (status != OK)
    {
        nvram_audio_control.audio_delay = 0;
    }

    nvram_audio_control.audio_delay = nvram_audio_control.audio_delay / NVRAM_AUDIO_DELAY_CONVERSION_UNIT;
    status = NVRAM_SetAudioControl(&nvram_audio_control,(USHORT)audiodevicetype);
}

/* Reset the PIN Control structure from client specific default values in NVRAM */
void NvReset_PinControl(void)
{
    STATUS status = ERROR ;
    USHORT count = 0;
    USHORT nv_index = 0;
    STORAGE_NVRAM_PIN_CONTROL storage_nv_pin_control = {0};

    /* Get the default PIN CONTROL from client */
    storage_nv_pin_control.status =
    CLIENT_GetDefaultPinControl(&(storage_nv_pin_control.nvram_pin_control.num_tries_left),
    &(storage_nv_pin_control.nvram_pin_control.num_time_left));
    CLIENT_GetPinControlTypeOrder(&storage_nv_pin_control.no_of_items, (void**)&storage_nv_pin_control.item_type);

    if (storage_nv_pin_control.status == OK)
    {
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"NvReset_PinControl: no_of_items %d", storage_nv_pin_control.no_of_items));
        for (count = 0; count < (storage_nv_pin_control.no_of_items); count++)
        {
            status = NvUtil_GetPinControlNvIndex(storage_nv_pin_control.item_type[count], &nv_index);
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"NvReset_PinControl: GetPinControlNVIndex():: status[%d]", status));
            if (status == OK)
            {
                status = NVRAM_PutPinControl(nv_index, &storage_nv_pin_control.nvram_pin_control);
                NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"NvReset_PinControl NVRAM_PutPinControl status = %d ", status));
            }
        }
    }
    else
    {
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN," NvReset_PinControl::GetDefaultPinControl() returns status ERROR "));
    }
}

/* Reset the Screensaver settings structure in NVRAM */
void NvReset_ScreenSaverSettings(void)
{
    STATUS status = ERROR;
    USHORT max_scr_setting = EPGE_NV_NUM_SCREENSAVER_SETTINGS;
    NVRAM_SCREENSAVER_SETTINGS nv_ss_settings = {0};

    if (max_scr_setting == 0)
        return;

    status = STORAGECONFIG_GetScreenSaverSettings(&nv_ss_settings);
    if (status == OK)
    {
        status = NVRAM_PutScreenSaverSettings(&nv_ss_settings);
    }
    else
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE,"NvReset_ScreenSaverSettings","NVRAM_PutScreenSaverSettings()"
            " returns status [%d]", status));
    }
}

/*  Reset the general settings from client specific default values in Core NVRAM
on new version */
void NvReset_GeneralSettingsInCore(ULONG field_reset_mask)
{
    STATUS status = ERROR;
    UBYTE ch =   0;
    ISO639 lang_pref[MAX_AUDIO_PREF_LANG] = {{{0}}};
    ISO639 sub_lang_pref[MAX_SUBTITLE_PREF_LANG] = {{{0}}};
    ISO639  lang_ca = {{0}};
    CHANNEL_MODE mode = EUR_UHF;
    VIDEO_STOP_MODES video_stop_mode = FZ_DEFAULT;
    TV_ASPECT_RATIOS aspect_ratio = TV_4_3;
    DEF_LINE_STD line_standard = (DEF_LINE_STD)0;
    VIDEO_STANDARDS video_standard_type;
    BYTE volume_percentage = 0;
    AUDIO_PREFERENCE aud_preference = AUDIO_LANGUAGE_PREFERRED_OVER_TYPE;

    /*Set the Default CA language*/
    CLIENT_getDefaultCALanguage(&lang_ca);
    APICaLanguageSetCurrent((CA_ISO639*)&lang_ca);

    /* Set the default audio language */
    CLIENT_getDefaultAudioPrefLang((ISO639*)&lang_pref);

    if (field_reset_mask & E_NV_CGS_PREFERRED_AUDIO_LANG_1_FIELD_MASK)
    {
        SetPreferenceLanguageInCore(LANG_TYPE_AUDIO, PREF1_LANG, &lang_pref[0]);
    }

    if (field_reset_mask & E_NV_CGS_PREFERRED_AUDIO_LANG_2_FIELD_MASK)
    {
        SetPreferenceLanguageInCore(LANG_TYPE_AUDIO, PREF2_LANG, &lang_pref[1]);
    }

    if (field_reset_mask & E_NV_CGS_PREFERRED_AUDIO_LANG_3_FIELD_MASK)
    {
        SetPreferenceLanguageInCore(LANG_TYPE_AUDIO, PREF3_LANG, &lang_pref[2]);
    }

    /* Set the default subtitle language */
    CLIENT_getDefaultSubtitlePrefLang((ISO639*)&sub_lang_pref);

    if (field_reset_mask & E_NV_CGS_PREFERRED_SUBT_LANG_1_FIELD_MASK)
    {
        SetPreferenceLanguageInCore(LANG_TYPE_SUBTITLE, PREF1_LANG, &sub_lang_pref[0]);
    }

    if (field_reset_mask & E_NV_CGS_PREFERRED_SUBT_LANG_2_FIELD_MASK)
    {
        SetPreferenceLanguageInCore(LANG_TYPE_SUBTITLE, PREF2_LANG, &sub_lang_pref[1]);
    }

    if (field_reset_mask & E_NV_CGS_PREFERRED_SUBT_LANG_3_FIELD_MASK)
    {
        SetPreferenceLanguageInCore(LANG_TYPE_SUBTITLE, PREF3_LANG, &sub_lang_pref[2]);
    }

    /*  Set the composite video output to default   */
    if (field_reset_mask & E_NV_CGS_COMPOSITE_VIDEO_OUTPUT_FIELD_MASK)
    {
        ch = CLIENT_DefaultUHFChannel();
        mode = CLIENT_DefaultUHFBandPlan();
        APISetCompositeVideoOutput(mode, ch);
    }

    /* setting default volume when box boots up for first time */
    if (field_reset_mask & E_NV_CGS_VOLUME_LEVEL_FIELD_MASK)
    {
        volume_percentage = CLIENT_DefaultPercentageVolLevel();

        status = APISetDefaultVolume ((volume_percentage|0x80),volume_percentage);
    }

    if (field_reset_mask & E_NV_CGS_VIDEO_STANDARD_TYPE_MASK)
    {
        line_standard = CLIENT_DefaultLineStd();
        video_standard_type = CLIENT_DefaultVideoStandardType();

        if (line_standard == dls_625_line)
        {
            status = APISetLineStandard(TRUE, FALSE);
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"ResetGeneralSettingsInCore: Line standard 625 status[%d]", status));
            APISet625LineCompStd(video_standard_type);
        }
        else
        {
            status = APISetLineStandard(FALSE, TRUE);
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"ResetGeneralSettingsInCore:Line standard 525 status[%d]", status));
            APISet525LineCompStd(video_standard_type);
        }
    }

#ifdef FEATURE_ALL_SUBTITLING_SERVICES
    NvReset_AddItem(E_NV_GENERAL_SETTINGS, field_reset_mask);
#endif /* FEATURE_ALL_SUBTITLING_SERVICES */


    if (field_reset_mask & E_NV_CGS_FREEZE_FRAME_MODE_FIELD_MASK)
    {
        video_stop_mode = CLIENT_GetVideoStopMode();

#if API==31
        APISetFreezeFrameMode(video_stop_mode);
#else
        APISetDefaultFreezeFrameMode(video_stop_mode);
#endif
    }
    /* Setting default aspect ratio with core NVRAM area. This required when project mapper
    requiring Aspect Ratio NVRAM value reset runs in conjunction with aspect ratio internal mapper */
    if (field_reset_mask & E_NV_CGS_ASPECT_RATIO_FIELD_MASK)
    {
        aspect_ratio = CLIENT_DefaultAspectRatio();
        status = APISetDisplayType(aspect_ratio);
    }

    if(field_reset_mask & E_NV_CGS_AUDIO_PREFERENCE_MASK)
    {
        if(TRUE == CLIENT_IsAudioTypePrefOverLanguage()){
            aud_preference = AUDIO_TYPE_PREFERRED_OVER_LANGUAGE;
        }
        status = APISetCoreConfigParam(SELECT_AUDIO_PREFERENCE, (TAG)aud_preference);

        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"ResetGeneralSettingsInCore:audio preference status[%d]", status));
    }
}

#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT

/* Reset the entry points held in the NVRAM to default values.
* NOTE: this function should be moved out of the NVRAM module when a module to
* handle entry points is created */
void NvReset_TuningParamsToDefault(_in_ NVRAM_RESET_SETTINGS *nvreset_item_list)
{
    USHORT nvram_index =   0;
    USHORT entry_point_index = 0;
    STATUS status = OK;
    USHORT entry_point_count = 0;
    NVRAM_ENTRY_POINT default_entry_point = {0};
    USHORT entry_point_type = CLIENT_EntryPointType();
    USHORT reset_entry_points[EPGE_NV_MAX_ENTRY_POINTS] = {0};
    UBYTE max_slots = 0;
    UBYTE *slot_list = NULL;

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"NvReset_TuningParamsToDefault()"));

    if (entry_point_type != IP_DELIVERY_TAG)
    {
        entry_point_count = EPGE_NV_MAX_ENTRY_POINTS;

        /* create the entry point list to reset */
        if (nvreset_item_list->field_reset_mask == E_NV_ALL_FIELD_MASK)
        {
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"NvReset_TuningParamsToDefault() <construct to reset all the items>"));

            for (nvram_index = 0; nvram_index < entry_point_count; nvram_index++)
            {
                reset_entry_points[nvram_index] = nvram_index;
            }
        }

        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"NvReset_TuningParamsToDefault: reset_entry_cnt[%d] tot_entry_cnt[%d]",
            entry_point_count, EPGE_NV_MAX_ENTRY_POINTS));

        /* Get the client defined value to know the max num of slots for user editable entry points */
        max_slots = CLIENT_GetMaxNumOfEditableEntryPointSlots();

        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,
                   "NvReset_TuningParamsToDefault: max_slots = %d\n", max_slots));

        /* Get the index list from client define */
        slot_list = CLIENT_GetEditableEntryPointIndexList();
#ifdef FEATURE_APPSTORE
        /* Reset PAIT/ACM cache read flags and statuses to their initial state */
        CLIENT_ResetPaitTransponderListFetchState();
#endif /* FEATURE_APPSTORE */        

        for (nvram_index = 0; nvram_index < entry_point_count; nvram_index++)
        {
            entry_point_index = reset_entry_points[nvram_index];

            if (isEditableEntryPoint(slot_list, max_slots, entry_point_index) == FALSE)
            {
                STORAGECONFIG_GetDefTuningParams(entry_point_index, &default_entry_point);
                /* write on the NVRAM the default satellite tuning data */
                status = NVRAM_PutEntryPoint(&default_entry_point, entry_point_index);
            }
        }
    }
}

static BOOLEAN  isEditableEntryPoint(UBYTE *client_editable_list,
    UBYTE client_editable_list_count, USHORT nv_slot_index)
{
    BOOLEAN isEdiatble = FALSE;
    USHORT loop_index = 0;

    if ((client_editable_list != NULL) && (client_editable_list_count > 0))
    {
        for (loop_index = 0; loop_index < client_editable_list_count; loop_index++)
        {
                if (client_editable_list[loop_index] == nv_slot_index)
                {
                     isEdiatble = TRUE;
                     break;
                }
        }
    }
    return isEdiatble;
}

#else

void NvReset_TuningParamsToDefault(_in_ NVRAM_RESET_SETTINGS *nvreset_item_list)
{
    USHORT nvram_index = 0;
    USHORT entry_point_index = 0;
    STATUS status = OK;
    USHORT entry_point_count = 0;
    NVRAM_ENTRY_POINT default_entry_point = {0};
    USHORT reset_entry_points[EPGE_NV_MAX_ENTRY_POINTS] = {0};
    USHORT entry_point_type = CLIENT_EntryPointType();

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"ResetTuningParamsToDefault()"));

    if (entry_point_type != IP_DELIVERY_TAG)
    {
        entry_point_count = EPGE_NV_MAX_ENTRY_POINTS;

        /* create the entry point list to reset */
        if ((nvreset_item_list->field_reset_mask == NV_ALL_FIELD_MASK) &&
            (NULL == nvreset_item_list->reset_item_list))
        {
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"ResetTuningParamsToDefault() <construct to reset all the items>"));

            for (nvram_index = 0; nvram_index < entry_point_count; nvram_index++)
            {
                reset_entry_points[nvram_index] = nvram_index;
            }
        }
        else if ((NULL != nvreset_item_list->reset_item_list) &&
            (NULL != nvreset_item_list->reset_item_list->list_array))
        {
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"ResetTuningParamsToDefault() <construct to user input list>"));

            for (nvram_index = 0; nvram_index < nvreset_item_list->reset_item_list->list_size;
                nvram_index++)
            {
                reset_entry_points[nvram_index]
                = nvreset_item_list->reset_item_list->list_array[nvram_index];
            }
            entry_point_count = nvreset_item_list->reset_item_list->list_size;
        }

        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"ResetTuningParamsToDefault: reset_entry_cnt[%d] tot_entry_cnt[%d]",
            entry_point_count, EPGE_NV_MAX_ENTRY_POINTS));

        for (nvram_index = 0; nvram_index < entry_point_count; nvram_index++)
        {
            entry_point_index = reset_entry_points[nvram_index];
            STORAGECONFIG_GetDefTuningParams(entry_point_index, &default_entry_point);
            /* write on the NVRAM the default satellite tuning data */
            status = NVRAM_PutEntryPoint(&default_entry_point, entry_point_index);
        }
    }
}

#endif


void NvReset_LNBConfigParamsToDefault()
{
    STATUS status = ERROR;
    NVRAM_NETWORK_INFO          nv_network_info     = {0}   ;
    NVRAM_NETWORK_CONFIG      nv_network_config   = {0}   ;
    NVRAM_LNB_CONFIG         nv_lnb_config       = {0}   ;
    USHORT                   nvram_index         = 0;
    LNB_CONFIG_EX             lnb_config          = {0}   ;
    USHORT satcr_no = 0;

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"NvReset_LNBConfigParamsToDefault()"));

    for(nvram_index = 0; nvram_index < EPGE_NV_MAX_NETWORK_INFO; nvram_index++)
    {
        STORAGECONFIG_GetNetworkInfo(nvram_index, &nv_network_info);
        STORAGECONFIG_GetLnbConfig(nvram_index, &lnb_config);
        STORAGECONFIG_GetNetworkConfig(nvram_index, &nv_network_config);

        status = NvReset_SetLNBConfigExWithCore(nvram_index, &lnb_config, nv_network_config.tuning_data.network.satellite.orbital_position,
            nv_network_config.tuning_data.network.satellite.west_east_flag, nv_network_info.diseqc_mode, satcr_no);

        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"NvReset_LNBConfigParamsToDefault NvReset_SetLNBConfigExWithCore status = %d ",status));

        if(status == OK)
        {
#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
            nv_lnb_config.flag = (lnb_config.polarisation_mode << NV_POLARISATION_BIT_POS)
                & NV_FPROP_POLARISATION_MASK;
            nv_lnb_config.flag |= (nv_network_config.tuning_data.network.satellite.west_east_flag
                << NV_EAST_WEST_BIT_POS)& FLAG_EAST_WEST_MASK;
            if (lnb_config.invert)
            {
                nv_lnb_config.flag |= NV_FLAG_INVERT_MASK ;
            }

            nv_lnb_config.lo1        = lnb_config.lo1;
            nv_lnb_config.lo2        = lnb_config.lo2;
            nv_lnb_config.extended_info[0]= lnb_config.lnb_type;
            if(EPGE_NV_LNB_CONFIG_SIZE >= 3 )
            {
            memcpy((void *)(&nv_lnb_config.extended_info[1]),(void *)&(lnb_config.lo3),sizeof(USHORT));
            }
            nv_lnb_config.sw_point   = lnb_config.sw_point;
            nv_lnb_config.nw_id      = nv_network_info.network_id;
            nv_lnb_config.diseqc_port_mapped = nv_network_info.diseqc_mode;
            nv_lnb_config.lnb_22khz_tone = lnb_config.lnb_22khz_tone;
#else
            nv_lnb_config.lnb.lo1                = lnb_config.lo1;
            nv_lnb_config.lnb.lo2                = lnb_config.lo2;
            nv_lnb_config.lnb.sw_point           = lnb_config.sw_point;
            nv_lnb_config.lnb.invert             = lnb_config.invert;
            nv_lnb_config.lnb.polarisation_mode  = lnb_config.polarisation_mode;
#endif
            NVRAM_PutNetworkConfig(&nv_network_config, nvram_index);
            NVRAM_PutLNBConfig(&nv_lnb_config, nvram_index);
            NVRAM_PutNetworkInfo(&nv_network_info, nvram_index);
        }
    }
    NvReset_NonActiveConfigLNBExToNoneWithCore();
}

/* Sets the LNB extended values to CORE */
STATUS NvReset_SetLNBConfigExWithCore(_in_ USHORT ts_index,
                                   _in_ LNB_CONFIG_EX *lnb, _in_ USHORT orbital_position,
                                   _in_ UBYTE west_east_flag, _in_ UBYTE diseqc_port_mapped, USHORT satcr_no)
{
    STATUS              status              = ERROR;
    LNB_CONFIG_EX       lnb_config_extended = {0};
    USHORT              num_of_lnb_config   = 0;

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE," NvReset_SetLNBConfigExWithCore","Entry"));
    if(lnb != NULL)
    {
        status = GetActiveNumOfLNBConfig(&num_of_lnb_config);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"NvReset_SetLNBConfigExWithCore : GetActiveNumOfLNBConfig status = %ld", status));
        if((status == OK) && (ts_index < num_of_lnb_config))
        {
            lnb_config_extended.lnb_type =lnb->lnb_type;
            lnb_config_extended.lo1 = lnb->lo1;
            lnb_config_extended.lo2 = lnb->lo2;
            lnb_config_extended.lo3 = lnb->lo3;
            lnb_config_extended.sw_point = lnb->sw_point;
            lnb_config_extended.invert = lnb->invert;
            lnb_config_extended.polarisation_mode = lnb->polarisation_mode;

            lnb_config_extended.orbital_position = orbital_position;
            lnb_config_extended.west_east_flag = west_east_flag;
            lnb_config_extended.diseqc_port_mapped = diseqc_port_mapped;
            lnb_config_extended.diseqc_satcr_no = satcr_no;
            lnb_config_extended.lnb_22khz_tone = lnb->lnb_22khz_tone;

            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"NvReset_SetLNBConfigExWithCore: APISetConfigLNBEx: Input: transport index = [%d]", ts_index));
            status = APISetConfigLNBEx(ts_index, lnb_config_extended);
        }
    }
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"NvReset_SetLNBConfigExWithCore: number of LNB config= %d, status = %d",num_of_lnb_config,status));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE," NvReset_SetLNBConfigExWithCore","Exit"));
    return status;
}

void NvReset_NonActiveConfigLNBExToNoneWithCore()
{
    STATUS status = ERROR;
    USHORT nv_index = 0;
    USHORT max_lnb_config = EPGE_NV_MAX_LNB_CONFIG;
    LNB_CONFIG_EX lnb_config_extended = {0};
    NVRAM_GENERAL_SETTINGS  nvram_general_settings  = {0};

    if (NVRAM_GetGeneralSettings(&nvram_general_settings) == OK)
    {
        if (nvram_general_settings.num_of_lnb_config < max_lnb_config)
        {
            lnb_config_extended.diseqc_port_mapped = DISEQC_MODE_VALUE_NONE;
            lnb_config_extended.lnb_22khz_tone = LNB_22KHZ_TONE_INVALID;
            for ((nv_index = nvram_general_settings.num_of_lnb_config); nv_index < max_lnb_config; nv_index++)
            {
                status = APISetConfigLNBEx(nv_index, lnb_config_extended);
                NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"NvReset_NonActiveConfigLNBExToNoneWithCore APISetConfigLNBEx status = %d",status));
            }
        }
    }
}

void NvReset_GirgitEMMSettings()
{
    USHORT nvram_index = 0;
    USHORT max_girgit_emm = EPGE_NV_NUM_GIRGIT_EMM_CFG;
    NVRAM_GIRGIT_EMM nvram_girgit_emm = {0};

    nvram_girgit_emm.category = EMM_INVALID;

    for(nvram_index=0; nvram_index < max_girgit_emm; nvram_index++)
    {
        NVRAM_PutGirgitEMM(&nvram_girgit_emm , nvram_index);
    }
}

#if ((defined FEATURE_GIRGIT_1_0) && (defined FEATURE_DU_TARGETING))
void NvReset_DUSettings()
{
    NVRAM_DU_CFG nv_du_cfg = {0};

    NVRAM_PutDUCfg(&nv_du_cfg);
}

void NvReset_DUDiagnostics()
{
    NVRAM_DU_DIAGNOSTICS nv_du_diag = {0};

    NVRAM_PutDUDiagnostics(&nv_du_diag);
}
#endif

void NvReset_HomeTSRef(void)
{
    USHORT nv_index = 0;
#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
    USHORT num_home_ts = EPGE_NV_NUM_HOME_TS_REF;
#else
    USHORT num_home_ts = EPGE_NV_MAX_ENTRY_POINTS;
#endif
    NVRAM_HOME_TS_REF nvram_ts_ref = {0};

    for (nv_index=0; nv_index < num_home_ts; nv_index++)
    {
        NVRAM_PutHomeTSRef(&nvram_ts_ref, nv_index);
    }
}

void NvReset_NVRAMCardSlotPPVData()
{
    USHORT ppv_card_slot_index = 0;
    NVRAM_CARD_SLOT_PPVDATA card_ppv_data = {0};
#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
    USHORT num_card_ppv_slot = (EPGE_NV_NUM_CARD_PPV_SLOT + EPGE_NV_NUM_ALLOWED_SUBSCRIPTION_BOOKINGS);
#else
    USHORT num_card_ppv_slot = EPGE_NV_NUM_ALLOWED_PPV_BOOKINGS;
#endif

    for (ppv_card_slot_index = 0; ppv_card_slot_index < num_card_ppv_slot; ppv_card_slot_index++)
    {
        card_ppv_data._inuse_and_checksum = (UBYTE) 0 ;
        card_ppv_data.purchase_date       = NVRAM_ILLEGAL_LONG_VALUE;
        card_ppv_data.expiration_date     = NVRAM_ILLEGAL_LONG_VALUE;
        card_ppv_data.viewed_flag         = NVRAM_ILLEGAL_BYTE_VALUE;
        card_ppv_data.reported_flag       = NVRAM_ILLEGAL_BYTE_VALUE;
        card_ppv_data.card_slot_ref       = NVRAM_ILLEGAL_SLOT_NUMBER;

        NVRAM_PutCardPPVData(&card_ppv_data, ppv_card_slot_index);
    }
}

#ifdef FEATURE_PASSIVE_STANDBY
/* Reset the PASSIVE STANDBY SETTINGS from client specific default values in NVRAM */
void NvReset_PassiveStandbySettings(ULONG field_reset_mask)
{
    STATUS status = ERROR;
    NVRAM_PSB_SETTINGS psb_settings = {0};

	status = NVRAM_GetPassiveStandbySettings(&psb_settings);
    if (status != OK)
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING, INS_FILE_LINE_FUN," Failed to get Passive standby settings from NVRAM"));
	}

    /* Get the default AUTO STANDBY Enabled state from client. Also read from client, if NVRAM READ fails. */
    if ((status != OK) || (field_reset_mask & E_NV_PSB_ENABLED_FIELD_MASK ))
    {
		psb_settings.psb_enabled = (UBYTE)CLIENT_IsPassiveStandbyEnabled();
    }

    /* Get the default AUTO STANDBY duration from client. Also read from client, if NVRAM READ fails. */
    if ((status != OK) || (field_reset_mask & E_NV_PSB_ACTIVE_DURATION_FIELD_MASK ))
    {
		psb_settings.active_to_passive_stdby_dur = CLIENT_GetActiveToPassiveStandbyDuration();
    }

    status = NVRAM_PutPassiveStandbySettings(&psb_settings);

    if (status != OK)
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING, INS_FILE_LINE_FUN," Passive standby settings is not set in NVRAM"));
    }
}
#endif /*FEATURE_PASSIVE_STANDBY*/

#ifdef FEATURE_AUTO_FAVOURITES
/* Resets the Service Suppression List for Auto Favorites in NVRAM.*/
STATUS NvReset_AutoFavSuppressedServices()
{
    STATUS status = ERROR;

#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
    NVRAM_AUTO_FAV_SUPPRESED_SERVICE nv_suppressed_svc = {0};
    USHORT idx = 0;

    for (idx = 0; idx < EPGE_NV_MAX_AUTO_FAV_SUPPRESSED_SERVICES; idx++)
    {
        status = NVRAM_PutAutoFavSuppressService(&nv_suppressed_svc, idx);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"NvReset_AutoFavSuppressedServices: NvReset_AutoFavSuppressedServices()"
            " returned status [%d]", status));
    }
#else
    NVRAM_AUTO_FAV_SVC_SUPPRESSION_LIST  nv_suppressed_svc_list = {0, {{0}}};

    status = NVRAM_PutAutoFavServiceSuppressionList(&nv_suppressed_svc_list);
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"NvReset_AutoFavSuppressedServices: NVRAM_PutAutoFavServiceSuppressionList()"
        " returned status [%d]", status));
#endif

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"NvReset_AutoFavSuppressedServices: status[%d]", status));
    return status;
}

/* Resets the Genre Suppression List for Auto Favorites in NVRAM. */
STATUS NvReset_AutoFavSuppressedGenres()
{
    STATUS status = ERROR;
    USHORT genre_index = 0;
    USHORT max_supp_genres = EPGE_NV_MAX_AUTO_FAV_SUPPRESSED_GENRES;
    NVRAM_AUTO_FAV_GENRE_SUPPRESSION_LIST nv_suppressed_genre_list = {0, 0, {0}};

    for (genre_index = 0; genre_index < max_supp_genres; genre_index++)
    {
        nv_suppressed_genre_list.genre_list[genre_index] = 0xFF; /* No Invalid Genre Exists. */
    }
    nv_suppressed_genre_list.suppressed_genre_count = 0;

    status = NVRAM_PutAutoFavGenreSuppressionList(&nv_suppressed_genre_list);
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"NvReset_AutoFavSuppressedGenres: NVRAM_PutAutoFavGenreSuppressionList()"
        " returned status [%d]", status));

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"NvReset_AutoFavSuppressedGenres: status[%d]", status));
    return status;
}
#endif

#if defined(FEATURE_SELECT_NETWORK_INTERFACE)  || defined(FEATURE_NW_USER_PREF_WITHOUT_REBOOT)
/*  Reset the ReturnPath Configuration to the CLIENT default values */
void NvReset_ReturnPathConfiguration(void)
{
    STATUS status = ERROR;
    NVRAM_RETURNPATH_CONFIG nvram_data = {0};

    STORAGECONFIG_GetReturnPathConfiguration(&nvram_data);

    status = NVRAM_PutReturnPathConfiguration (&nvram_data);
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"NVRAM_PutReturnPathConfiguration status = %d", status));

    NvUtil_InitReturnPathConfiguration();
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"NvReset_ReturnPathConfiguration: Done"));

}
#endif


#ifdef FEATURE_AUTO_STANDBY
/* Reset the AUTO STANDBY SETTINGS from client specific default values in Core NVRAM */
void NvReset_AutoStandbySettings(ULONG field_reset_mask)
{
    STATUS status = ERROR;
    NVRAM_AUTO_STANDBY_SETTINGS nv_standby_settings = {0};

    NVRAM_GetAutoStandbySettings(&nv_standby_settings);
    STORAGECONFIG_GetAutoStandbySettings(&nv_standby_settings,field_reset_mask);
    /* Update the Auto Standby settings to NVRAM */
    status = NVRAM_PutAutoStandbySettings(&nv_standby_settings);
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN," Updating the Auto Standby param: status = %d",status));
}
#endif

void NvReset_NITPassphrase(void)
{
    STATUS status = ERROR;
    USHORT nv_index = 0;
#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
    USHORT max_nit_passphrase = EPGE_NV_NUM_NIT_PASSPHRASE;
#else
    USHORT max_nit_passphrase = EPGE_NV_MAX_PASS_PHRASE_COUNT;
#endif
    NVRAM_PASSPHRASE nit_passphrase = {0};

    for (nv_index=0; nv_index < max_nit_passphrase; nv_index++)
    {
        status = NVRAM_PutNITPassphrase(&nit_passphrase, nv_index);
    }
}

void NvReset_PPVConfig(void)
{
    STATUS status = ERROR;
    NVRAM_PPV_CONFIGURATION nv_ppv_config = {0};

    nv_ppv_config.next_csb_reset_date = INVALID_CSB_RESET_DATE;

    status = NVRAM_PutPPVConfiguration(&nv_ppv_config);
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"NvReset_PPVConfig status = %d", status));
}

void NvReset_BATPassphrase(void)
{
    STATUS status = ERROR;
    USHORT nv_index = 0;
#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
    USHORT num_bat_passphrase = EPGE_NV_BAT_NUM_PASSPHRASE;
#else
    USHORT num_bat_passphrase = EPGE_NV_MAX_PASS_PHRASE_COUNT;
#endif

    NVRAM_PASSPHRASE bat_passphrase = {0};

    for (nv_index = 0; nv_index < num_bat_passphrase; nv_index++)
    {
        status = NVRAM_PutBATPassphrase(&bat_passphrase, nv_index);
    }
}

#ifdef FEATURE_PLUGGABLE_DEVICE
/* Reset the Storage device info to default value in NVRAM */
void NvReset_StorageDeviceInfo(void)
{
    USHORT device_idx = 0;
    USHORT max_devices = EPGE_NV_MAX_STORAGE_DEVICE;

#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
    NVRAM_STORAGE_DEVICE nv_storage_device = {0};

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"NvReset_StorageDeviceInfo"));

    for (device_idx = 0; device_idx < max_devices; device_idx++)
    {
        nv_storage_device.product_id = NVRAM_ILLEGAL_LONG_VALUE;
        nv_storage_device.vendor_id = NVRAM_ILLEGAL_LONG_VALUE;
        nv_storage_device.time= NVRAM_ILLEGAL_LONG_VALUE;

        NVRAM_SetStorageDevice(&nv_storage_device, device_idx);
    }

#else
    NVRAM_STORAGE_DEVICE_LIST nv_storage_device_list  = {0};

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"NvReset_StorageDeviceInfo"));

    for (device_idx = 0; device_idx < max_devices; device_idx++)
    {
        nv_storage_device_list.device[device_idx].product_id = NVRAM_ILLEGAL_LONG_VALUE;
        nv_storage_device_list.device[device_idx].vendor_id = NVRAM_ILLEGAL_LONG_VALUE;
        nv_storage_device_list.device[device_idx].time = NVRAM_ILLEGAL_LONG_VALUE;
    }

    NVRAM_SetStorageDeviceList(&nv_storage_device_list);
#endif
}

/* Reset the Storage device Control to default value in NVRAM */
void NvReset_StorageDeviceControl(void)
{
    UBYTE validation_mode = 0;
    NVRAM_STORAGE_DEVICE_CONTROL nv_storage_device_control = {0,0,{0}};
    STORAGECONFIG_GetStorageDeviceControl (&nv_storage_device_control);

    NVRAM_PutStorageDeviceControl(&nv_storage_device_control);
}

#endif/* FEATURE_PLUGGABLE_DEVICE */

/* Reset the Front End Type to default value in NVRAM */
void NvReset_FrontEndType(void)
{
    NVRAM_FRONT_END_TYPE nv_front_end_type = {0};

    STORAGECONFIG_GetDefFrontEndType (&nv_front_end_type);
    NVRAM_PutFrontEndType(&nv_front_end_type);
}

void NvReset_InstallationMode(void)
{
    NVRAM_INSTALLATION_MODE nv_installation_mode = {0};

    nv_installation_mode.installation_mode = CLIENT_GetDefaultInstallationMode();
    NVRAM_PutInstallationMode(&nv_installation_mode);
}

void NvReset_SecondaryPinControl(void)
{
    STATUS status = ERROR;
    USHORT counter = 0;
    USHORT max_entry = EPGE_NV_MAX_SECONDARY_PIN_CONTROL;
    NVRAM_SECONDARY_PIN_CONTROL nv_pin_info = {0};

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"NvReset_SecondaryPinControl"));

    for (counter = 0; counter < max_entry; ++counter)
    {
        memset(&nv_pin_info, 0, sizeof(NVRAM_SECONDARY_PIN_CONTROL));
        STORAGECONFIG_SecondaryPinControlToDefault(counter, &nv_pin_info);
        status = NVRAM_PutSecondaryPinControl(&nv_pin_info, counter);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"NvReset_SecondaryPinControl [NV_Put] status[%d]", status));
    }
}

#ifdef FEATURE_IP_SUPPORT
/* Write PAS,SNTP, OIG server information to NVRAM with
* the default values available in client.h
*/
void NvReset_OCTServerInfo(void)
{
    STATUS status = ERROR;
    USHORT oct_server_index = 0;
    USHORT max_number_of_oct_server_info = EPGE_NV_MAX_NUMBER_OF_OCT_SERVER_INFO;
    NVRAM_OCT_SERVER_INFO nvram_oct_server_info = {0};

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"NvReset_OCTServerInfo"));

    while(oct_server_index < max_number_of_oct_server_info)
    {
        STORAGECONFIG_GetOCTServerInfo(oct_server_index, &nvram_oct_server_info);
        status = NVRAM_PutOCTserverInfo(&nvram_oct_server_info, oct_server_index);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"NvReset_OCTServerInfo(): NVRAM_PutOCTserverInfo() returned status = %d", status));
        oct_server_index++;
    }
}
#endif /* FEATURE_IP_SUPPORT */

STATUS NvReset_AddItem(E_NVRAM_ITEM_ID nv_item_id, ULONG filed_mask)
{
#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
    USHORT all_items = E_NV_ALL_ITEM;
#else
    USHORT all_items = NV_ALL_ITEM;
#endif

    if (nv_item_id > all_items)
        return ERROR;

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"NvReset_AddItem  nv_item_id %d\n", nv_item_id));

    if (f_app_nv_reset_list.nv_reset_item[nv_item_id].reset_item_id != nv_item_id)
    {
        f_app_nv_reset_list.nv_reset_item[nv_item_id].reset_item_id = nv_item_id;
        f_app_nv_reset_list.nv_reset_item[nv_item_id].field_reset_mask = filed_mask;
        f_app_nv_reset_list.max_reset_items++;
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN," NvReset_AddItem nv_item_id[%d],filed_mask[%d]\n",
            f_app_nv_reset_list.nv_reset_item[nv_item_id].reset_item_id,
            f_app_nv_reset_list.nv_reset_item[nv_item_id].field_reset_mask));
    }
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"NvReset_AddItem  nv_item_id %d", nv_item_id));
    return OK;
}

APPLICATION_NV_RESET_LIST* NvReset_GetResetItemList(void)
{
    return &f_app_nv_reset_list;
}


void NvReset_ThemeInfo()
{
    NVRAM_THEME_INFO nv_theme_info = {0};

    NVRAM_PutThemeInfo(&nv_theme_info);
}

/* Method to reset userprofile settings */
void NvReset_UserProfileList(ULONG field_reset_mask)
{
    USHORT user_index = 0;
    STATUS status = OK;
#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
    USHORT max_profiles = EPGE_NV_NUM_USER_PROFILE;
#else
    USHORT max_profiles = EPGE_NV_MAX_NUM_USERS;
#endif

    if (TRUE == CLIENT_IsUserProfileEnabled())
    {
        for (user_index = 0; user_index < max_profiles; user_index++)
        {
            status |= NvReset_UserProfile(user_index, field_reset_mask);
        }
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"NvReset_UserProfileList status[%d]", status));
    }
    else
    {
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"Invalid UserProfile Setting "));
    }
}

void NvReset_BissConfig(void)
{
    USHORT idx = 0;
    USHORT num_biss_config = EPGE_NV_MAX_BISS_WORDS;
    BISS_CONFIG *biss_config = NULL;
    NVRAM_BISS_CONFIG nvram_biss_config[SAFE_ARRAY_SIZE(EPGE_NV_MAX_BISS_WORDS)] = {{0}};

    for (idx = 0; idx < num_biss_config; idx++)
    {
        biss_config = (BISS_CONFIG *)CLIENT_GetBissWord(idx);
        if (biss_config != NULL)
        {
            nvram_biss_config[idx].service_id = biss_config->biss_serv_ref.service_id;
            nvram_biss_config[idx].original_network_id = biss_config->biss_serv_ref.original_network_id;
            nvram_biss_config[idx].transport_stream_id = biss_config->biss_serv_ref.transport_stream_id;

            memcpy(nvram_biss_config[idx].biss_word, biss_config->biss_word, EPGE_NV_MAX_BISS_WORD_LENGTH);
        }

        nvram_biss_config[idx].biss_key_type = (idx < BISS_MAX_BROADCASTER_ENTRIES)?
        BISS_KEY_TYPE_BROADCASTED : BISS_KEY_TYPE_USER_EDITED;
    }
    NVRAM_PutBissConfigList(nvram_biss_config);
    return;
}

#ifdef FEATURE_CALLER_ID_SUPPORT
/* Reset the CallerID Settings to default in NVRAM */
void NvReset_CallerIDSettingsToDefault()
{
    NVRAM_CALLER_ID_SETTINGS nvram_caller_id_settings = {0};

    nvram_caller_id_settings.display_duration = CLIENT_GetDefaultCallerIDDisplayDuration();

    NVRAM_PutCallerIDSettings(&nvram_caller_id_settings);
}
#endif /* FEATURE_CALLER_ID_SUPPORT */

/*  Reset the IP Configuration to the CLIENT default values */
STATUS NvReset_IPConfigControl(void)
{
    STATUS status = ERROR ;
    USHORT nv_idx = 0;
    NVRAM_IPCONFIG_CONTROL nvram_ip = {0};
    for (nv_idx = 0; nv_idx < EPGE_NV_IP_CONFIG; nv_idx++)
    {
        STORAGECONFIG_GetNvramIPConfigControl (&nvram_ip,nv_idx);
        status = NVRAM_PutIPConfigControl (&nvram_ip,nv_idx);
    }
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"NvReset_IPConfigControl: IP Configuration Reset!!!"));

    return status;
}

void NvReset_RegionInfo(void)
{
    STATUS status = ERROR;
    NVRAM_REGION_INFO nvram_data = {0,0,{{0}}};
    COUNTRY_CODE country_code = {{0}};
#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
    USHORT override_card_region_id = EPGE_NV_OVERRIDE_REGIONID_FROM_CARD ? TRUE : FALSE;
#else
    USHORT override_card_region_id = CLIENT_IsOverrideCardRegionID();
#endif

    if (override_card_region_id == TRUE)
    {
        status = CLIENT_GetCountryCode(&country_code);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"NvReset_RegionInfo: CLIENT_GetCountryCode status = %d",status));
        nvram_data.region_id = CLIENT_GetOverriddenRegionId();
        nvram_data.country_code = country_code;
        status = NVRAM_PutRegionInfo(&nvram_data);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"NvReset_RegionInfo: NVRAM_PutRegionInfo status = %d",status));
    }
}

/*  Reset the PPC Configuration to the CLIENT default values */
#ifdef FEATURE_IP_PDL
void NvReset_PPCConfigControl(void)
{
    STATUS status = ERROR ;
    NVRAM_PPCCONFIG_PARAMS nvram_ppc = {0};

    STORAGECONFIG_GetNvramPPCConfigControl (&nvram_ppc);
    status = NVRAM_PutPPCConfigParams(&nvram_ppc);
}

#endif
/* Resets the client specific default SATCR values in NVRAM */
void NvReset_SATCRSettings(_in_ USHORT item_loop)
{
    STATUS              status               = ERROR;
    SATCR_CONFIG_INFO   satcr_config_info   = {0};

    STORAGECONFIG_GetSatCrDeviceInfo (&satcr_config_info, item_loop);

    status = NVRAM_PutSATCRConfig(&satcr_config_info.satcr_config, item_loop);

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"NvReset_SATCRSettings status[%d]", status));
}


void NvReset_ScartSettings()
{
    STATUS status = ERROR;
    NVRAM_SCART_SETTINGS scart_setting = {0};

    STORAGECONFIG_GetNvramScartSettings(&scart_setting);
    status = NVRAM_PutScartSettings(&scart_setting);
    if (status == OK)
    {
        if (status == OK)
        {
            APISetScartPin8 ((SCART_PIN8_LEVELS)scart_setting.vcr_pin8_level,
                (SCART_PIN8_LEVELS)scart_setting.tv_pin8_level);
            APISetScartVideoFormat((SCART_VIDEO_FORMATS)scart_setting.vcr_video_format,
                (SCART_VIDEO_FORMATS)scart_setting.tv_video_format);
        }
    }
}

/*  Reset the EPG service list informatios  Configuration to the CLIENT default values */
void NvReset_EPGServiceListInfo(void)
{
    STATUS status = ERROR ;
    UBYTE list_index = 0;
    USHORT max_srv_list = EPGE_NV_MAX_EPG_SERVICE_LIST_INFO_COUNT;
    NVRAM_EPG_SERVICE_LIST_INFO nvram_data = {0};

    STORAGECONFIG_GetNvramEPGServiceListInfo(&nvram_data);

    for (list_index = 0; list_index < max_srv_list; list_index++)
    {
        status = NVRAM_PutEPGServiceListInfo(&nvram_data, list_index);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"ResetEPGServiceListInfo NVRAM_PutEPGServiceListInfo status[%d]", status));
    }
}

/* Method to reset media control settings */
void NvReset_MediaControl(void)
{
    STATUS status = ERROR;
    NVRAM_MEDIA_CONTROL media_control = {0};

    media_control.slideshow_delay= CLIENT_GetDefaultSlideShowDelay();
    status = NVRAM_PutMediaControl(&media_control);
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"NvReset_MediaControl status[%d]", status));
}

void NvReset_StartupService(void)
{
    STATUS status = ERROR;
    NVRAM_STARTUP_SERVICE nv_startup_srv = {0};

    nv_startup_srv.pseudo_channel_num= CLIENT_GetDefaultStartupService();
    status = NVRAM_PutStartUpService(&nv_startup_srv);

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"ResetStartupService:pseudo_channel_num = [%d], status = [%d]",
        nv_startup_srv.pseudo_channel_num, status));
}

void NvReset_StartupServiceEx(void)
{
    STATUS status = ERROR;
    NVRAM_STARTUP_SERVICE_EX nv_startup_srv_ex = {0};

    status = NVRAM_PutStartUpServiceEx(&nv_startup_srv_ex);

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,
        "NvReset_StartupServiceEx:is_updated_via_emm = [%d], status = [%d]",
        nv_startup_srv_ex.is_updated_via_emm, status));
}

#ifdef FEATURE_GLOBAL_SEARCH
/* Method to reset the search history. */
void NvReset_GlobalSearchHistory()
{
    STATUS status = ERROR;
    USHORT user_index = 0;
    NVRAM_SEARCH_HISTORY nvram_search_history = {0};

    for (user_index = 0; user_index < EPGE_MAX_SEARCH_HISTORY_INFO; user_index++)
    {
        status = NVRAM_PutSearchHistory(&nvram_search_history, user_index);
    }
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"ResetGlobalSearchHistory status[%d]", status));
}
#endif

void NvReset_SubscriptionExpirationInfo(void)
{
    STATUS status = ERROR;

    STORAGE_SE_CONFIG storage_se_config = {0};

    STORAGECONFIG_GetDefSeConfig (&storage_se_config);
    status = NVRAM_PutSubscriptionExpirationInfo(&storage_se_config.se_info);
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"ResetSubscriptionExpirationInfo:status = [%d]", status));
}

void NvReset_PrepaidServiceExpirationInfo(void)
{
    STATUS status = ERROR;
    NVRAM_PREPAID_SERVICE_EXPIRATION nv_ps_expiration_info = {0};

    STORAGECONFIG_GetNvramPrepaidSvcExpInfo(&nv_ps_expiration_info);
    status = NVRAM_PutPrepaidServiceExpirationInfo(&nv_ps_expiration_info);
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"NvReset_PrepaidServiceExpirationInfo:status = [%d]", status));
}

STATUS NvReset_UserProfile(UBYTE user_index, ULONG field_reset_mask)
{
    STATUS status = ERROR;

    if (f_app_nv_reset_list.reset_profile_list.user_profile_ID[user_index] != TRUE )
    {
        f_app_nv_reset_list.reset_profile_list.user_profile_ID[user_index] = TRUE;
        NvReset_AddItem(E_NV_USER_PROFILE,field_reset_mask);
        status = OK;
    }
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"NvReset_UserProfile  user_index=[%d],status=[%d]", user_index, status));
    return status;
}

#ifndef FEATURE_EPGE_NVRAM_TLV_FORMAT
void NvReset_BoxInfo(void)
{
    STATUS          status      = ERROR;
    NVRAM_BOX_INFO  box_info    = {0};

    status = NVRAM_PutBoxInfo(&box_info);
}
#endif

/* Resets the UserMonitoring setting values in NVRAM.*/
STATUS NvReset_UserMonitoring(void)
{
    STATUS status = ERROR;
    NVRAM_USER_MONITORING_DATA user_monitoring ={0};

    user_monitoring.last_tuned_scrambled_ch = ILLEGAL_CHANNEL_NUMBER;
    status = NVRAM_PutUserMonitoring(&user_monitoring);

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"NvReset_UserMonitoring status[%d]", status));
    return status;
}

#ifdef FEATURE_AUTO_FAVOURITES
void NvReset_AutoFavConfiguration(void)
{
    STATUS status = ERROR;
    NVRAM_AUTO_FAV_CONFIG nvram_auto_config_data = {0};

    if (EPGE_NV_NUM_AUTO_FAV_CONFIG == 0)
    {
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"NvReset_AutoFavConfiguration() Structure Not Supported"));
        return;
    }
    STORAGECONFIG_GetNvramAutoFavConfig (&nvram_auto_config_data);
    status = NVRAM_PutAutoFavConfig(&nvram_auto_config_data);
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"NvReset_AutoFavConfiguration() :NVRAM_PutAutoFavConfig() returns [%d]",status));
}
#endif /* FEATURE_AUTO_FAVOURITES */

/* Method to reset the wifi information.List */
void NvReset_WifiInformation()
{
    USHORT nv_index = 0;

    for(nv_index = 0; nv_index < EPGE_NV_WIFI_INFO_COUNT; nv_index++)
    {
        NvReset_WifiInfo(nv_index);
    }
}

/* Reset individual element in wifi information.List for the given Index */
void NvReset_WifiInfo(_in_ USHORT wifi_info_index)
{
    STATUS  status = ERROR;
    NVRAM_WIFI_INFO  nvram_wifi_info = { 0, };
    UBYTE status_flag = 0;

    /*Default value connection type used to check
    default wifi persistent memory status */
    nvram_wifi_info.connection_type = NV_WIFI_CONNECTION_TYPE_NONE;

    /* Set the default values for status_flag while nvram reset */
    status_flag = 0;                                          /* operating_mode = WIFI_OPERATING_MODE_MANAGED */
    status_flag |= ((1 << 1) & 0);                            /* wep_auth_alg = WIFI_WEP_AUTH_ALG_OPEN */
    status_flag |= (0 << 2);                                  /* ascii_enable = FALSE */
    status_flag |= (TRUE == CLIENT_EnableWifiDeviceOnBootUp()) ? (1 << 3): (0 << 3);    /* wifi_enable = TRUE */
    status_flag |= (0 << 4);                                  /* is_active = FALSE */
    nvram_wifi_info.status_flag = status_flag;

    status = NVRAM_PutWifiInformation(&nvram_wifi_info,wifi_info_index);

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"NvReset_WifiInfo index [%d] status[%d]",
                wifi_info_index, status));
}

/* Method to reset the wifi ap params. */
void NvReset_WifiAccessPointParams(_in_ ULONG field_reset_mask)
{
    STATUS  status = ERROR;
    NVRAM_WIFI_ACCESS_POINT_PARAMS wifi_ap_settings = {0};

    NVRAM_GetWifiAccessPointParams(&wifi_ap_settings);
    STORAGECONFIG_WIFIAPSettings(&wifi_ap_settings,field_reset_mask);
    status = NVRAM_PutWifiAccessPointParams(&wifi_ap_settings);
    status = status;/*to remove warnings*/
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"NvReset_WifiAccessPointParams status[%d]", status));
}

/* Method to reset the UPNP device settings based on the reset mask. */
void NvReset_UpnpDeviceSettings(_in_ ULONG field_reset_mask)
{
    STATUS status = ERROR;
    NVRAM_UPNP_DEVICE_SETTINGS upnp_settings = {0};

    NVRAM_GetUpnpDeviceSetings(&upnp_settings);

    STORAGECONFIG_UpnpDeviceSettings(&upnp_settings,field_reset_mask);

    status = NVRAM_PutUpnpDeviceSetings(&upnp_settings);
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"NvReset_UpnpDeviceSettings: status[%d] ",status));
}

/* Method to reset the BT Adapter device settings based on the reset mask. */
void NvReset_BTAdapterDeviceSettings(_in_ ULONG field_reset_mask)
{
    STATUS status = ERROR;
    NVRAM_BT_ADAPTER_DEVICE_SETTINGS bt_adapter_device_settings = {0};

    NVRAM_GetBTAdapterDeviceSettings(&bt_adapter_device_settings);

    STORAGECONFIG_BTAdapterDeviceSettings(&bt_adapter_device_settings,field_reset_mask);

    status = NVRAM_PutBTAdapterDeviceSettings(&bt_adapter_device_settings);
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"NvReset_BTAdapterDeviceSettings: status[%d] ",status));
}

void NvReset_RecommendationSettings(_in_ ULONG field_reset_mask)
{
    STATUS status = ERROR;
    NVRAM_RECOMMENDATION_SETTINGS recommendation_settings = {0};

    NVRAM_GetRecommendationSettings(&recommendation_settings);

    STORAGECONFIG_RecommendationSettings(&recommendation_settings,field_reset_mask);

    status = NVRAM_PutRecommendationSettings(&recommendation_settings);
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"NvReset_RecommendationSettings: status[%d] ",status));
}

/* EULA - End User License Agreement */
void NvReset_EULASettings(void)
{
    STATUS status = ERROR;
    USHORT eula_settings_index = 0;
    USHORT num_eula_settings = EPGE_NV_NUM_EULA_SETTINGS;
    NVRAM_EULA_SETTINGS eula_settings = {0};

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"NvReset_EULASettings"));
    while (eula_settings_index < num_eula_settings)
    {
        STORAGECONFIG_EULASettings(eula_settings_index, &eula_settings);
        status = NVRAM_PutEULASettings(eula_settings_index, &eula_settings);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,
                        "NvReset_EULASettings: status[%d]  eula_settings_index[%d]",status, eula_settings_index));
        eula_settings_index++;
    }
}
void NvReset_MOCASettings(_in_ ULONG field_reset_mask)
{
    STATUS status = ERROR;
    NVRAM_MOCA_SETTINGS moca_settings = {0};

    STORAGECONFIG_MOCASettings(&moca_settings,field_reset_mask);

    status = NVRAM_PutMOCASettings(&moca_settings);

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"NvReset_MOCASettings: status[%d] ",status));
}


void NvReset_NUANCESettings(_in_ ULONG field_reset_mask)
{
    STATUS status = ERROR;
    NVRAM_NUANCE_SETTINGS nvram_nuance_settings={0,{0},{0}};

    STORAGECONFIG_NUANCESettings(&nvram_nuance_settings,field_reset_mask);
    status = NVRAM_PutNUANCESettings(&nvram_nuance_settings);
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"NvReset_NUANCESettings: status[%d] ",status));
}

#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
void NvReset_NVRAMCorruptionInfo(void)
{
    NVRAM_CORRUPTION_INFO corruption_info = {0};

    if (EPGE_NV_NUM_DATA_CORRUPTION > 0)
        NVRAM_PutCorruptionInfo(&corruption_info);
}

void NvReset_FrontEndConfiguration( void )
{
    STATUS status = ERROR;
    USHORT loop_index = 0;
    USHORT total_frontends = 0;
    STORAGE_FRONTEND_CONFIGURATION def_frontend_config = {{{0}}};

    STORAGECONFIG_GetFrontEndsConfiguration(&def_frontend_config);
    total_frontends = def_frontend_config.total_frontends;

    if ( def_frontend_config.status  == OK)
    {
        for(loop_index = 0; loop_index < total_frontends ; loop_index++)
        {
            status = NVRAM_SetFrontEndConfiguration(loop_index, &def_frontend_config.nv_config[loop_index]);
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"NvReset_FrontEndConfiguration: status[%d]", status));
        }
    }
}

void NvReset_NetworkConnectionPath( void )
{
    STATUS status = ERROR;
	USHORT idx = 0;
	USHORT loop = 0;
    USHORT max_port = EPGE_NV_MAX_PORT;
    USHORT max_path = EPGE_NV_MAX_NETWORK_CONNECTION_PATH;
	NVRAM_NETWORK_CONNECTION_PATH nv_path = {0};
	STORAGE_NETWORK_CONNECTION_PATH storage_config[EPGE_NV_MAX_NETWORK_CONNECTION_PATH];

    memset(storage_config, 0, (sizeof(STORAGE_NETWORK_CONNECTION_PATH)*EPGE_NV_MAX_NETWORK_CONNECTION_PATH));

    STORAGECONFIG_GetNetworkConnectionPath(storage_config);

    for(loop = 0; loop < max_path; loop++)
	{
		for(idx = 0; idx < max_port; idx++)
		{
			nv_path.connection_type[idx] = storage_config[loop].port_info[idx].connection_type;
			status = NVRAM_SetNetworkConnectionPath(loop, &nv_path);
	        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"NvReset_NetworkConnectionPath: status[%d]", status));
		}
    }
}

void NvReset_CustomOSDSettings(void)
{
    STATUS status = ERROR;
    NVRAM_CUSTOM_OSD_SETTINGS osd_settings = {0};

    status = CLIENT_GetDefaultCustomOSDSettings(&osd_settings.lang);
    if (status == OK)
    {
        NVRAM_PutCustomOSDSettings(&osd_settings);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"NvReset_CustomOSDSettings: Resetted"));
    }
}

/* Method to reset EPG pref lang settings. */
void NvReset_EpgPrefLangSettings(void)
{
    STATUS status = ERROR;
    UBYTE max_no_of_pref_lang = 0;
    UBYTE no_of_pref_lang = 0;
    NVRAM_EPG_PREF_LANG_SETTINGS epg_pref_lang_settings = {0};

    max_no_of_pref_lang = sizeof(epg_pref_lang_settings.epg_pref_language)/sizeof(ISO639);
    no_of_pref_lang = max_no_of_pref_lang;

    status = CLIENT_GetDefaultEPGPrefLang(epg_pref_lang_settings.epg_pref_language, &no_of_pref_lang);
    if (status == OK)
    {
        if (max_no_of_pref_lang != no_of_pref_lang)
        {
            NVRAM_ERROR((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NvReset_EpgPrefLangSettings()"," max_no_of_pref_lang=[%d] no_of_client_pref_lang[%d]", max_no_of_pref_lang, no_of_pref_lang));
        }
        status = NVRAM_PutEPGPrefLangSettings(&epg_pref_lang_settings);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"NvReset_EpgPrefLangSettings: Resetted status[%d]", status));
    }
}

void NvReset_StartUpServiceRef(void)
{
    NVRAM_STARTUP_SERVICE_REF default_service = {0};
    STATUS          status      = ERROR;

    default_service.service_id = NVRAM_ILLEGAL_SERVICE_ID;
    default_service.transport_stream_id = NVRAM_ILLEGAL_TRANSPORT_STREAM_ID;
    default_service.original_network_id = NVRAM_ILLEGAL_ORIGINAL_NETWORK_ID;
    status = NVRAM_PutStartUpServiceRef(&default_service);

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"NvReset_StartUpServiceRef: Resetted status[%d]", status));
}

void NvReset_StartUpServiceRefEnableStatus(void)
{
    STATUS          status      = ERROR;
    NVRAM_STARTUP_SERVICE_ENABLE_STATUS startup_serv_status = {0};

    startup_serv_status.is_startup_serv_enabled = CLIENT_GetDefaultStartUpServEnableStatus();
    status = NVRAM_PutStartUpServRefEnableStatus(&startup_serv_status);

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"NvReset_StartUpServiceRefEx: Reset status[%d]", status));
}

#ifdef FEATURE_HDSUPPORT
void NvReset_ActiveVideoOutputPorts(void)
{
    NVRAM_ACTIVE_VIDEO_OUTPUT_PORT video_port = {0};

    CLIENT_GetActiveOutputPortConfig(&video_port.port_mask);
    NVRAM_SetActiveVideoOutputPorts(&video_port);
    /*STORAGE_SetPortProperties();*/
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"NvReset_ActiveVideoOutputPorts: Resetted"));
}

void NvReset_PbitDCVideoMode(void)
{
	NVRAM_PBIT_DC_VIDEO_MODE video_mode = {0};
	STATUS status = ERROR;

	video_mode.restore_video_mode = CLIENT_GetDefaultVideoMode();

	status = NVRAM_PutPbitDCVideoMode(&video_mode);

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"NvReset_PbitDCVideoMode: Resetted status[%d]", status));
}
#endif /* FEATURE_HDSUPPORT */

void NvReset_CustomPlaybackControlSettings(ULONG field_reset_mask)
{
    NVRAM_PLAYBACK_CONTROL_SETTINGS playback_control_settings = {0};
    STATUS status = ERROR;

    /* Load all the default values as per client requirement in Engine NVRAM */
    NVRAM_GetPlaybackControlSettings(&playback_control_settings);
    if (field_reset_mask & E_NV_PC_JUMP_OFFSET_DURATION_FIELD_MASK )
    {
        playback_control_settings.jump_offset_duration = CLIENT_GetDefaultJumpOffsetDuration();
    }
    if (field_reset_mask & E_NV_PC_TRICKPLAY_BANNER_TIMEOUT_FIELD_MASK )
    {
        playback_control_settings.trickplay_banner_timeout = CLIENT_GetDefaultTrickplayBannerTimeout();
    }
    status = NVRAM_PutPlaybackControlSettings(&playback_control_settings);
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"NvReset_CustomPlaybackControlSettings: Resetted status is [%d]",status));
}

#ifdef FEATURE_TIME_BASED_BLOCK
void NvReset_TimeBasedBlockConfig()
{
    NVRAM_TIME_BASED_BLOCKED_CONFIG time_based_block_config = {0};
    USHORT slot_index = 0;

    if (slot_index < EPGE_NV_NUM_TIME_BASED_BLOCK_CONFIG &&
        OK == STORAGECONFIG_TimeBasedBlockSetting(NV_TIME_BASED_BLOCKED_MODE_SERVICE_LOCK,&time_based_block_config))
    {
            NVRAM_PutTimeBasedBlockConfig(&time_based_block_config,slot_index);
        slot_index++;
    }

    if (slot_index < EPGE_NV_NUM_TIME_BASED_BLOCK_CONFIG &&
        OK == STORAGECONFIG_TimeBasedBlockSetting(NV_TIME_BASED_BLOCKED_MODE_MASTER_LOCK,&time_based_block_config))
    {
        NVRAM_PutTimeBasedBlockConfig(&time_based_block_config,slot_index);
        slot_index++;
    }
}
#endif/*FEATURE_TIME_BASED_BLOCK*/
#endif /* FEATURE_EPGE_NVRAM_TLV_FORMAT */

void NvReset_SystemSettings(_in_ ULONG field_reset_mask)
{
    STATUS status = ERROR;
    NVRAM_SYSTEM_SETTINGS nvram_system_settings = {0};
    ULONG reset_mask_to_apply = field_reset_mask;

    status =NVRAM_GetSystemSettings(&nvram_system_settings);
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN, "NvReset_SystemSettings: NVRAM_GetSystemSettings:", " status[%d]", status));
    if(status != OK)
    {
      reset_mask_to_apply = E_NV_ALL_FIELD_MASK;
    }

    STORAGECONFIG_SystemSettings(&nvram_system_settings, reset_mask_to_apply);
    status = NVRAM_PutSystemSettings(&nvram_system_settings);
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN, "NvReset_SystemSettings reset %d : NVRAM_PutSystemSettings:", " status[%d]", reset_mask_to_apply,status));
}

void NvReset_GeneralSettingsEx(ULONG field_reset_mask)
{
    NVRAM_GENERAL_SETTINGS_EX general_settings_ex = {0};
    STATUS status = ERROR;

    /* Load all the default values as per client requirement in Engine NVRAM */
    status = NVRAM_GetGeneralSettingsEx(&general_settings_ex);

    NvUtil_InitGeneralSettingsEx(&general_settings_ex, field_reset_mask);

    status = NVRAM_PutGeneralSettingsEx(&general_settings_ex);
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"NvReset_GeneralSettingsEx: status[%d]", status));
}


void NvReset_ODUReprogramInfo(ULONG field_reset_mask)
{
    STATUS status = ERROR;
    NV_ODU_REPROGRAM_INFO odu_repogram_info = {0};

    NvUtil_InitODUReprogramInfo(&odu_repogram_info,field_reset_mask);
    status = NVRAM_PutODUReprogramInfo(&odu_repogram_info);
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"NvReset_ODUReprogramInfo: status[%d]", status));
}


void NvReset_CUGEpgInfo(void)
{
    NVRAM_CUG_EPG_INFO nv_cug_epg_info = {0};

    /* Set to NULL */
    NVRAM_PutCUGGroupInfo(&nv_cug_epg_info);

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"NvReset_CUGEpgInfo: Resetted"));
}

#ifdef FEATURE_GENERIC_QR_CODE_SUPPORT
void NvReset_QrcodeURLInformation(void)
{
    NVRAM_QRCODE_URL_INFO qrcode_url_config = {0};
    /* Set to NULL */
    NVRAM_PutQrcodeURL(&qrcode_url_config);

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"NvReset_QrcodeURLInformation: Resetted"));
}
#endif

/* Method to reset the wish List items. */
void NvReset_WishListItems()
{
    STATUS  status = ERROR;
    NVRAM_WISH_LIST_ITEM nv_wish_list[SAFE_ARRAY_SIZE(EPGE_NV_MAX_WISH_LIST_SIZE)] = {{0}};

    status = NVRAM_PutWishList(nv_wish_list);

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"ResetWishListContents status[%d]", status));
}

/* Write server URL information to NVRAM with default values */
void NvReset_ServerURLInformation(void)
{
    STATUS status = ERROR;
    USHORT config_size = 0;
    USHORT server_url_index = 0;
    SERVER_URL_INFO *server_url_config = NULL;
    NVRAM_SERVER_URL_INFO nv_server_url_info = {0};
    USHORT url_len = EPGE_MAX_SERVER_URL_LEN;

    status = CLIENT_GetDefaultServerURLConfig((void**)&(server_url_config), &(config_size));

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,
        "NvReset_ServerURLInformation: total no of server URL informations [%d]", config_size));

    if ((status == OK) && (config_size <= EPGE_NV_MAX_SERVER_URL_INFO_COUNT))
    {
        for (server_url_index =0; ((server_url_index < config_size) && (server_url_config[server_url_index].server_type != SERVER_TYPE_GPRS_AUTHENTICATION_SERVER)); server_url_index ++)
        {
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,
                "NvReset_ServerURLInformation: URL at index[%d] = %s",server_url_index,
                server_url_config[server_url_index].url));
            memcpy(nv_server_url_info.url,server_url_config[server_url_index].url,url_len);
            status = NVRAM_PutServerURL(&nv_server_url_info,server_url_index);
        }
    }
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,
        "NvReset_ServerURLInformation(): returned status = %d", status));
}

void NvReset_AppMenuBlockConfig()
{
    STATUS status = ERROR;
    APP_MENU_BLOCK_DEFAULT_CONFIG block_config = {0};
    NVRAM_APP_MENU_BLOCK_CONFIG nv_block_config = {0};

    status= CLIENT_GetApplicationMenuConfig(&block_config);

    /* Copy only block_state from client.h. */
    if (OK == status)
    {
        nv_block_config.block_state = block_config.block_state;
        status = NVRAM_PutAppMenuBlockConfig(&nv_block_config);
    }
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,
        "NvReset_AppMenuBlockConfig: status = %d",status));
}

/*Below funcation will reset the NVRAM_CARD_SLOT_PPVDATA STRUCTURE in nvram*/
XSTATUS NvReset_InitializeCardSlotPPVDataToDefault(
    NVRAM_CARD_SLOT_PPVDATA* card_slot_data)
{
    XSTATUS xstatus         =   XSTATUS_ERROR;
    if(card_slot_data != NULL)
    {
        card_slot_data->_inuse_and_checksum     = (UBYTE) 0 ;
        card_slot_data->purchase_date   = NVRAM_ILLEGAL_LONG_VALUE;
        card_slot_data->expiration_date = NVRAM_ILLEGAL_LONG_VALUE;
        card_slot_data->viewed_flag     = NVRAM_ILLEGAL_BYTE_VALUE;
        card_slot_data->reported_flag       = NVRAM_ILLEGAL_BYTE_VALUE;
        card_slot_data->card_slot_ref       = INVALID_NVRAM_SLOT_NUMBER;
        xstatus = XSTATUS_OK;
    }
    return(xstatus);
}

/* Set all the elements of CMD ID array of NVRAM    */
void NvReset_RemoteBookResetCmdIdToDefault(void)
{
    STATUS status = ERROR;
#ifdef FEATURE_REMOTE_BOOKING
    NVRAM_REMOTE_BOOK_CONFIG nvram_remote_book_data[EPGE_NV_MAX_REMOTE_BOOKING] = {{0}};

    status = NVRAM_PutRemoteBookConfigList(nvram_remote_book_data);
#endif /* FEATURE_REMOTE_BOOKING */
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"NvReset_RemoteBookResetCmdIdToDefault [STORAGE_PutRemoteBookConfigList status %d ]", status));
}

/*Clears the Booked Event of given Slot*/
XSTATUS NvReset_ResetBookedEventFromPPVHistory(XPROGHANDLE program_handle)
{
    XSTATUS status                  =  XSTATUS_ERROR;
    DVB_EVENT_REF dvb_event_ref     =  {0};
    NVRAM_BOOKED_PROGRAM_HISTORY booked_program_history = {0};

    STORAGECONFIG_InitializeBookedProgramHistoryDataToDefault(&booked_program_history);
    status = NVRAM_PutBookedProgramHistory(&booked_program_history,program_handle, &dvb_event_ref);
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"STORAGE_PutCardPPVData at ResetTheBookedEventFromPPVHistory status = %d",status));

    return status;
}

#ifdef FEATURE_HDSUPPORT
void NvReset_HDSettings(ULONG field_reset_mask)
{
    STATUS status = ERROR ;
    NVRAM_HD_SETTINGS nvram_hd_settings = {0} ;

    NVRAM_GetHDSettings(&nvram_hd_settings);
    STORAGECONFIG_GetHDSettings(&nvram_hd_settings,field_reset_mask);
    status = NVRAM_PutHDSettings(&nvram_hd_settings);
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN," Updating the HD parameters : status = %d",status));

}
#endif /* FEATURE_HDSUPPORT */

/* Set the preference language for the given component */
STATUS NvReset_SetPreferenceLanguage(LANG_TYPE langType, LANG_PREF pref, ISO639* lang)
{
    STATUS status = ERROR;
    SUBTITLE_INFO subt_info = {0};

    if ((pref >= PREF1_LANG) && (pref <= PREF3_LANG) && (lang != NULL))
    {
        switch (langType)
        {
        case LANG_TYPE_AUDIO:
            status = APISetAudioPreferenceLanguage(pref, lang);
            break;

        case LANG_TYPE_SUBTITLE:
            status = APISetSubtitlePreferenceLanguageEx(pref, lang,
                XCONNECTION_INVALID, &subt_info);
            break;

        default:
            NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE_FUN," Invalid Language Type"));
            break;
        }

    }
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN," SetPreferenceLanguage status = %d", status));
    return status;
}

/* Set all the elements of blocked channel array of NVRAM    */
void NvReset_ResetBlockedToDefault(void)
{
    STATUS status = ERROR;
    USHORT max_blocked_services = EPGE_NV_MAX_BLOCKED_SERVICES;
    USHORT blocked_index = 0;
    NVRAM_BLOCKED_CHANNEL blocked_channel[EPGE_NV_MAX_BLOCKED_SERVICES] = {{0}};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE," NvReset_ResetBlockedToDefault","Entry"));
    /*
    Set the NVRAM -  blocked channel's pseudo channel array to
    ILLEGAL_CHANNEL_NUMBER, indicating that NVRAM is in use, but list
    is empty.
    */
    for (blocked_index = 0; blocked_index < max_blocked_services; blocked_index++)
    {
        blocked_channel[blocked_index].pseudo_channel = ILLEGAL_CHANNEL_NUMBER;
    }

    /* Commit changes made to local variable, into NVRAM */
    status = NVRAM_PutBlockedChannelList(blocked_channel);
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE," NvReset_ResetBlockedToDefault","Exit"));
}

void NvReset_ResetFavouritesToDefault(ULONG field_reset_mask)
{
    USHORT fav_index = 0;
    USHORT      user_index  = 0;
    NVRAM_USER  nv_user    = {0};
    UBYTE user_id = (UBYTE) ILLEGAL_USER_ID;
    NVRAM_FAVORITE_CHANNEL favourite_list[EPGE_NV_MAX_FAV_SERVICES ]= {{0}};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE," NvReset_ResetFavouritesToDefault","Entry"));


    if (field_reset_mask == E_NV_FV_USER_ID_FILED_MASK)
    {
        NVRAM_GetFavoriteList(favourite_list);
        user_id = CLIENT_GetResetFavoriteUserID();
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN," NvReset_ResetFavouritesToDefault: User ID[%d]",user_id));
    }

    for(fav_index = 0; fav_index < EPGE_NV_MAX_FAV_SERVICES; fav_index++)
    {
        /* ULive01714635:Resetting the User ID filed in the Favorite channel structure in NVRAM.
            The E_NV_FV_USER_ID_FILED_MASK should be only used when project has to reset only if user id field is valid */
        if ((field_reset_mask  == E_NV_FV_USER_ID_FILED_MASK) && (favourite_list[fav_index].user_id  != (UBYTE)ILLEGAL_USER_ID))
        {
             favourite_list[fav_index].user_id   = user_id;
        }
        else
        {
             favourite_list[fav_index].pseudo_ch = ILLEGAL_CHANNEL_NUMBER;
             favourite_list[fav_index].user_id   = (UBYTE)ILLEGAL_USER_ID;
        }
    }

    /*  Commit changes made to local variable, into NVRAM   */
    NVRAM_PutFavoriteList(favourite_list);

    /*Reset the Nvram useer info*/
    for (user_index = 0; user_index < EPGE_NV_MAX_NUM_USERS ; user_index++)
    {
        STORAGECONFIG_GetUserConfig(user_index, &nv_user);
        NVRAM_PutUser(&nv_user, user_index);
    }
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE," NvReset_ResetFavouritesToDefault","Exit"));
}

#if defined (FEATURE_ENABLE_GROUP_HISTORY) || defined (FEATURE_ENABLE_SUBSCRIPTION_HISTORY)
void NvReset_UnifiedContentIdentifier(void)
{
   USHORT slot_index = 0;
   NVRAM_UNIFIED_CONTENT_IDENTIFIER nv_content_id = {0};
   USHORT total_slots = TOTAL_CONTENT_IDENTIFIER;

   for (slot_index = 0; slot_index < total_slots; slot_index++)
   {
       memset(&nv_content_id, 0,
                              sizeof(NVRAM_UNIFIED_CONTENT_IDENTIFIER));

       NVRAM_PutUnifiedContentIdentifier(&nv_content_id, slot_index);
   }

   NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE," NvReset_UnifiedContentIdentifier","Exit"));

 }
#endif

void NvReset_LNBConnectionConfig(void)
{
    STATUS status = ERROR;
    STORAGE_LNB_CONNECTION_CONFIG_INFO connection_info = {0};
    NVRAM_LNB_CONNECTION_CONFIG nv_connection_config = {0};

    status = CLIENT_GetDefaultLNBConnectionConfig(&connection_info);
    if (OK == status)
    {
        nv_connection_config.lnb_connection_type = connection_info.connection_type;
        nv_connection_config.are_tuners_looped = connection_info.are_tuners_looped;

        status = NVRAM_PutLNBConnectionConfig(&nv_connection_config);
    }
   NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE," NvReset_LNBConnectionConfig","Exit"));
}

#ifdef FEATURE_ACCOUNT_BALANCE
#if EPGE_NV_ENABLE_ACCOUNT_BALANCE_EX
void NvReset_AccountBalanceInfoEx(void)
{
    NVRAM_ACCOUNT_BALANCE_INFO_EX nvram_balance_info = {0};

    memset(&nvram_balance_info, 0xFF, sizeof(NVRAM_ACCOUNT_BALANCE_INFO_EX));
    nvram_balance_info._inuse_and_checksum = 0;

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE," NvReset_AccountBalanceInfoEx","Entry"));

    NVRAM_PutAccountBalanceInfoEx(&nvram_balance_info);

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE," NvReset_AccountBalanceInfoEx","Exit"));
}
#endif/*EPGE_NV_ENABLE_ACCOUNT_BALANCE_EX*/
void NvReset_AccountBalanceInfo(void)
{
    NVRAM_ACCOUNT_BALANCE_INFO nvram_balance_info = {0};

    memset(&nvram_balance_info, 0xFF, sizeof(NVRAM_ACCOUNT_BALANCE_INFO));
    nvram_balance_info._inuse_and_checksum = 0;

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE," NvReset_AccountBalanceInfo","Entry"));

    NVRAM_PutAccountBalanceInfo(&nvram_balance_info);

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE," NvReset_AccountBalanceInfo","Exit"));
}
#endif /* FEATURE_ACCOUNT_BALANCE */

void NvReset_LowBalanceInfo(void)
{
    NVRAM_LOW_BALANCE_INFO nvram_low_balance_info = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE," NvReset_LowbalanceInfo","Entry"));

    nvram_low_balance_info.bmail_read_status = TRUE;
    nvram_low_balance_info.threshold_type = 0;
    nvram_low_balance_info.subscription_exp_date=0;

    NVRAM_PutLowBalanceInfo(&nvram_low_balance_info);

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE," NvReset_LowbalanceInfo","Exit"));
}

void NvReset_CustomServices(void)
{
    UBYTE indx = 0;
    UBYTE max_custom_serv = EPGE_NV_MAX_CUSTOM_SERVICES;
    CUSTOM_SERVICE *custom_serv = NULL;
    NVRAM_CUSTOM_SERVICE nv_custom_serv[SAFE_ARRAY_SIZE(EPGE_NV_MAX_CUSTOM_SERVICES)] = {{0}};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE," NvReset_CustomServices","Entry"));

    for (indx = 0; indx < max_custom_serv; indx++)
    {
        custom_serv = (CUSTOM_SERVICE *)CLIENT_GetCustomService(indx);
        if (NULL != custom_serv)
        {
            nv_custom_serv[indx].purpose = custom_serv->purpose;
            nv_custom_serv[indx].id_type = custom_serv->id_type;
            nv_custom_serv[indx].service_identifier = custom_serv->service_identifier;
        }
    }
    NVRAM_PutCustomServiceList(nv_custom_serv);

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE," NvReset_CustomServices","Exit"));
}

void NvReset_BoxPurchaseMode(void)
{
    NVRAM_BOX_PURCHASE_MODE nv_box_mode = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE," NvReset_BoxPurchaseMode","Entry"));

    nv_box_mode.box_purchase_mode = CLIENT_GetBoxPurchaseMode();
    NVRAM_PutBoxPurchaseMode(&nv_box_mode);

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE," NvReset_BoxPurchaseMode","Exit"));
}

#ifdef ENABLE_ADV_REMIND_SUPPORT
void NvReset_ReminderAttributes(void)
{
    NVRAM_REMINDER_ATTRIBUTES reminder_attributes = {0};
    STORAGE_NVRAM_REMINDER_ATTRIBUTES storage_reminder_attributes = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE," NvReset_ReminderAttributes","Entry"));

    CLIENT_GetDefaultReminderAttributes((void*)&storage_reminder_attributes);

    reminder_attributes.consider_conflict_interval = storage_reminder_attributes.consider_conflict_interval;
    reminder_attributes.conflict_interval = storage_reminder_attributes.conflict_interval;

    NVRAM_PutReminderAttributes(&reminder_attributes);

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE," NvReset_ReminderAttributes","Exit"));
}
#endif /* ENABLE_ADV_REMIND_SUPPORT */

#ifdef FEATURE_SKIPPED_SERVICE
void NvReset_SkippedChannels(void)
{
    STATUS status = ERROR;
    USHORT idx = 0;
    NVRAM_SKIPPED_CHANNEL skipped_channel[SAFE_ARRAY_SIZE(EPGE_NV_MAX_SKIPPED_SERVICES)] = {{0}};
    USHORT max_skipped_services = EPGE_NV_MAX_SKIPPED_SERVICES;

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE," NvReset_ResetSkippedToDefault","Entry"));

    for (; idx < max_skipped_services; idx++)
    {
        skipped_channel[idx].user_id    = (UBYTE)ILLEGAL_USER_ID;
        skipped_channel[idx].pseudo_ch = (USHORT)ILLEGAL_CHANNEL_NUMBER;
    }

    /* Commit changes made to local variable, into NVRAM */
    status = NVRAM_PutSkippedChannelList(skipped_channel);
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE," NvReset_ResetSkippedToDefault","Exit"));
}
#endif /* FEATURE_SKIPPED_SERVICE */


#ifdef ERROR_PERSIST_MEDIUM_NVRAM
void NvReset_CriticalError(void)
{

	USHORT slot_index = 0;
	NVRAM_CRITICAL_ERROR nvram_critical_error = {0, {0}};
	USHORT total_slots = EPGE_NV_MAX_CRITICAL_ERRORS;

	NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE," NvReset_CriticalError","Entry"));

	for (slot_index = 0; slot_index < total_slots; slot_index++)
	{
		strncpy(nvram_critical_error.error_message,
					"No Information Available",
					strlen("No Information Available"));
		nvram_critical_error.state = STATE_UNUSED;
		NVRAM_PutCriticalError(&nvram_critical_error, slot_index);
	}

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE," NvReset_CriticalError","Exit"));
}
#endif /* ERROR_PERSIST_MEDIUM_NVRAM */

#if defined (FEATURE_MEDIA_GATEWAY_CLIENT) || defined (FEATURE_MRDVR_SRS_CLIENT)
void NvReset_MediaServerSettings(void)
{

	NVRAM_MEDIASERVER_SETTINGS nvram_mediaserver_settings;

	NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE," NvReset_MediaServerSettings","Entry"));

		memset(&nvram_mediaserver_settings, 0x0, sizeof(nvram_mediaserver_settings));
		NVRAM_PutMediaServerSettings(&nvram_mediaserver_settings);

    	NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE," NvReset_MediaServerSettings","Exit"));


}
#endif

void NvReset_EDIDConfig(void)
{
    NVRAM_EDID_CONFIG edid_setting= {0};
    STATUS status = ERROR;

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE," NvReset_EDIDConfig","Entry"));
#ifdef FEATURE_HDSUPPORT
    /* Load all the default values as per client requirement in Engine NVRAM */
    edid_setting.mode = CLIENT_GetClientDefaultEDIDMode();

    status = NVRAM_PutEDIDConfig(&edid_setting);
#endif
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"NvReset_EDIDConfig: status[%d]", status));

    return;
}
static STATUS GetActiveNumOfLNBConfig(_out_ USHORT *num_of_lnb_config)
{
    STATUS status = ERROR;
    NVRAM_GENERAL_SETTINGS  nvram_general_settings = {0};

    status = NVRAM_GetGeneralSettings(&nvram_general_settings);
    if (status == OK)
    {
        *num_of_lnb_config = nvram_general_settings.num_of_lnb_config;
    }
    return status;
}

static STATUS SetPreferenceLanguageInCore(_in_ LANG_TYPE langType,
    _in_ LANG_PREF pref, _in_ ISO639* lang)
{
    STATUS status = ERROR;
    SUBTITLE_INFO subt_info = {0};

    if((pref >= PREF1_LANG) && (pref <= PREF3_LANG))
    {
        switch(langType)
        {
        case LANG_TYPE_AUDIO:
            status = APISetAudioPreferenceLanguage(pref, lang);
            break;

        case LANG_TYPE_SUBTITLE:
            status = APISetSubtitlePreferenceLanguageEx(pref, lang,
                XCONNECTION_INVALID, &subt_info);
            break;

        default:
            NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE_FUN, "Invalid Language Type", " "));
            break;
        }
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN, "SetPreferenceLanguageInCore:", " status = %d", status));

    return status;
}

#ifdef FEATURE_EPG_ADS
void NvReset_EpgAdsConfig(void)
{
    STATUS status = ERROR;
    NVRAM_EPG_ADS_CONFIG  epg_ads_config = {0};

    epg_ads_config.acquisition_req = CLIENT_IsADAcquisitionRequiredOnBootUp();
    status = NVRAM_PutEpgAdsConfig(&epg_ads_config);

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN, "NvReset_EpgAdsConfig: NVRAM_PutEpgAdsConfig:", " status[%d]", status));
}

void NvReset_BootupAdConfig(void)
{
    STATUS status = ERROR;
    NVRAM_BOOTUP_AD_CONFIG  bootup_ad_config = {0};

    bootup_ad_config.ad_duration = CLIENT_GetDefaultBootupAdDuration();
    status = NVRAM_PutBootupAdConfig(&bootup_ad_config);

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN, "NvReset_BootupAdConfig: NVRAM_PutBootupAdConfig:", " status[%d]", status));
}
#endif

void NvReset_DynamicFontDownloadCfg(void)
{
    STATUS status = ERROR;
    NVRAM_DYNAMIC_FONT_DOWNLOAD_CONFIG font_download_config = {0};

    font_download_config.to_downalod = 0; /* FALSE */
    status = NVRAM_PutDynamicFontDownloadCfg(&font_download_config);

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN, "NvReset_DynamicFontDownloadCfg: NVRAM_PutDynamicFontDownloadCfg:", " status[%d]", status));
}

void NvReset_SDOSDSafeArea(void)
{
    STATUS status = ERROR;
    NVRAM_SD_OSD_SAFE_AREA sd_osd_area = {0};

    sd_osd_area.x_co_ordinate = 0;
    sd_osd_area.y_co_ordinate = 0;

    if (CLIENT_DefaultLineStd() == dls_525_line)
    {
        sd_osd_area.width         = SD_NTSC_SCREEN_WIDTH;
        sd_osd_area.height        = SD_NTSC_SCREEN_HEIGHT;
    }
    else
    {
        sd_osd_area.width         = SD_PAL_SCREEN_WIDTH;
        sd_osd_area.height        = SD_PAL_SCREEN_HEIGHT;
    }

    status = NVRAM_PutSDOSDSafeArea(&sd_osd_area);

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN, "NvReset_SDOSDSafeArea: NVRAM_PutSDOSDSafeArea:", " status[%d]", status));
}

/* Method to reset the wish List ext items. */
void NvReset_WishListExItems()
{
    STATUS  status = ERROR;
    NVRAM_WISH_LIST_EX_ITEM nv_wish_list[SAFE_ARRAY_SIZE(EPGE_NV_MAX_WISH_LIST_EX_ITEMS)] = {{0}};

    status = NVRAM_PutWishListEx(nv_wish_list);

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"NvReset_WishListExItems status[%d]", status));
}

void NvReset_PrimeTimeSettings(void)
{
    STATUS          status      = ERROR;
    NVRAM_PRIMETIME_SETTINGS nv_primetime_settings = {0};
    PRIMETIME_CONFIGURATION primetime_config = {0};

    CLIENT_GetPrimeTimeDefaultConfiguration(&primetime_config);

    nv_primetime_settings.is_enabled = primetime_config.enable_state;
    status = NVRAM_PutPrimeTimeSettings(&nv_primetime_settings);

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"NvReset_PrimeTimeSettings: Reset status[%d]", status));
}

void NvReset_PIPSettings(void)
{
    STATUS          status      = ERROR;
    NVRAM_PIP_SETTINGS nv_pip_settings = {0};

    /* By default PIP Auto Launch shall be enabled. Client macro can be
            added by project which needs a different behavior.*/
    nv_pip_settings.is_autolaunch_enabled = TRUE;
    status = NVRAM_PutPIPSettings(&nv_pip_settings);

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"NvReset_PipSettings: Reset status[%d]", status));
}


void NvReset_ParentalSettings(void)
{
    STATUS status = ERROR;
    NVRAM_PARENTAL_SETTINGS nv_parental_settings = {0};

    nv_parental_settings.parental_rating = CLIENT_GetDefaultParentalRating();
    status = NVRAM_PutParentalSettings(&nv_parental_settings);
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"NvReset_ParentalSettings"
        ": Reset status[%d]", status));
}

void NvReset_SatCRExtendedSettings(void)
{
    STATUS status = ERROR;
    NVRAM_SATCR_EXTENDED_SETTINGS nv_satcr_extended_settings = {0};

    nv_satcr_extended_settings.satcr_ub_config_set= CLIENT_GetDefaultSatCrUBConfigSet();
    status = NVRAM_PutSatCRExtendedSettings(&nv_satcr_extended_settings);
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"NvReset_SatCRExtendedSettings"
        ": Reset status[%d]", status));
}

void NvReset_AdultFilterSetting(void)
{
    STATUS status = ERROR;
    NVRAM_ADULT_FILTER_SETTINGS nv_adult_filter_settings = {0};

    nv_adult_filter_settings.is_adult_filter_enabled= CLIENT_GetDefaultAdultFiteringSetting();
    status = NVRAM_PutAdultFilterSetting(&nv_adult_filter_settings);
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"NvReset_AdultFilterSetting"
        ": Reset status[%d]", status));

}

void NvReset_HouseholdInfo(void)
{
    STATUS status = ERROR;
    NVRAM_HOUSEHOLD_INFO nv_hh_info = {0};

    status = NVRAM_PutHouseholdInfo(&nv_hh_info);
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"NvReset_HouseholdInfo"
        ": Reset status[%d]", status));
}

void NvReset_DAIInfo(void)
{
    STATUS status = ERROR;
    NVRAM_DAI_INFO dai_info = {0};
    status = NVRAM_PutDAIInfo(&dai_info);
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"NvReset_DAIInfo"
        ": Reset status[%d]", status));
}

void NvReset_ResetBlockedServiceCategoryToDefault(void)
{
    STATUS status = ERROR;
    NVRAM_SERVICE_CATEGORY blocked_srv_cat[SAFE_ARRAY_SIZE(EPGE_NV_MAX_BLOCKED_SERVICE_CATEGORIES)] = {{0}};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE," NvReset_ResetBlockedServiceCategoryToDefault","Entry"));

    /* Commit changes made to local variable, into NVRAM */
    status = NVRAM_PutBlockedServiceCategoryList(blocked_srv_cat);
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"NvReset_ResetBlockedServiceCategoryToDefault"
        ": Reset status[%d]", status));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE," NvReset_ResetBlockedServiceCategoryToDefault","Exit"));
}

void NvReset_IpcSwImageInfoToDefault(void)
{
    STATUS status = ERROR;
    NVRAM_IPC_SW_IMAGE_INFO ipc_image_info[SAFE_ARRAY_SIZE(EPGE_NV_MAX_IPC_SW_IMAGES)] = {{0}};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE," NvReset_IpcSwImageInfoToDefault","Entry"));

    status = NVRAM_PutIpcSwImageInfo(ipc_image_info);
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"NvReset_IpcSwImageInfoToDefault"
        ": Reset status[%d]", status));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE," NvReset_IpcSwImageInfoToDefault","Exit"));
}

void NvReset_LocalPVREnabledStatus(void)
{
    STATUS status = ERROR;
    NVRAM_LOCAL_PVR_INFO nv_local_pvr_info = {0};

    nv_local_pvr_info.is_local_PVR_enabled = CLIENT_GetLocalPVREnabledStatus();
    status = NVRAM_PutLocalPVRInfo(&nv_local_pvr_info);
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"NvReset_LocalPVREnabledStatus"
        ": Reset status[%d]", status));
}

void NvReset_OAuthInfo(void)
{
    STATUS status = ERROR;
    NVRAM_OAUTH_INFO *oauth_info = NULL;

    oauth_info = (NVRAM_OAUTH_INFO *)APIMalloc(sizeof(NVRAM_OAUTH_INFO));
    if (NULL != oauth_info)
    {
#ifdef ENABLE_SAFEC_LIB_SUPPORT
        memset_s(oauth_info, sizeof(NVRAM_OAUTH_INFO), 0, sizeof(NVRAM_OAUTH_INFO));
#else
        memset(oauth_info, 0, sizeof(NVRAM_OAUTH_INFO));
#endif

        status = NVRAM_PutOAuthInfo(oauth_info);

        APIFree(oauth_info);
        oauth_info = NULL;
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"NvReset_OAuthInfo"
        ": Reset status[%d]", status));
}

void NvReset_RTNInfo(void)
{
    STATUS status = ERROR;
    NVRAM_RTN_INFO rtn_info = {0};

    status = NVRAM_PutRTNInfo(&rtn_info);

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"NvReset_RTNInfo"
        ": Reset status[%d]", status));
}

void NvReset_DCSSLNBInfo(void)
{
    STATUS status = ERROR;
    NVRAM_DCSS_LNB_INFO dcss_info = {0};

    /*Default value of migration_id is zero, read PID from config */
    dcss_info.migration_id = 0;
    STORAGECONFIG_GetNonStdNITPID(&(dcss_info.nit_pid));
    status = NVRAM_PutDCSSLNBINFO(&dcss_info);

     NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"NvReset_DCSSLNBInfo"
        ": Reset status[%d]", status));
}

void NvReset_OnScreenLangEnable(void)
{
    STATUS status = ERROR;
    NVRAM_ON_SCREEN_LANG on_screen_lang = {0};

    STORAGECONFIG_GetOnScreenLangEnabled(&(on_screen_lang.on_screen_lang));
    status = NVRAM_PutOnScreenLangEnable(&on_screen_lang);

     NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"NvReset_OnScreenLangEnable"
        ": Reset status[%d]", status));
}

void NvReset_NoSignalDescData(void)
{
    STATUS status = ERROR;
    NVRAM_NOSIGNAL_DESC_DATA *nv_nosignal_desc_data = NULL;

    nv_nosignal_desc_data = (NVRAM_NOSIGNAL_DESC_DATA *)APIMalloc(sizeof(NVRAM_NOSIGNAL_DESC_DATA));
    if (NULL != nv_nosignal_desc_data)
    {
#ifdef ENABLE_SAFEC_LIB_SUPPORT
        memset_s(nv_nosignal_desc_data, sizeof(NVRAM_NOSIGNAL_DESC_DATA), 0, sizeof(NVRAM_NOSIGNAL_DESC_DATA));
#else
        memset(nv_nosignal_desc_data, 0, sizeof(NVRAM_NOSIGNAL_DESC_DATA));
#endif
        /* Initialize with client default values on reset */
        if (OK == CLIENT_GetDefaultNoSignalDescData(&(nv_nosignal_desc_data->desc_data_length),
                                                    nv_nosignal_desc_data->desc_data))
        {
            status = NVRAM_PutNoSignalDescData(nv_nosignal_desc_data);
             NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"NvReset_NoSignalDescData"
                ": Reset status[%d]", status));

        }
        APIFree(nv_nosignal_desc_data);
        nv_nosignal_desc_data = NULL;
    }
}

void NvReset_PeriodicRebootInfo(void)
{
    STATUS status = ERROR;
    NVRAM_PERIODIC_REBOOT_INFO periodic_reboot_info = {0};

    status = NVRAM_PutPeriodicRebootInfo(&periodic_reboot_info);

     NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"NvReset_PeriodicRebootInfo"
        ": Reset status[%d]", status));
}

void NvReset_ChannelSegmentationInfo(void)
{
    STATUS status = ERROR;
    NVRAM_CHANNEL_SEGMENTATION_INFO channel_seg_info = {0, 0, 0xFFFF, {0}};

    status = NVRAM_PutChannelSegmentationInfo(&channel_seg_info);

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"NvReset_ChannelSegmentationInfo"
        ": Reset status[%d]", status));
}

void NvReset_PAITTransponderListVersionInfo(void)
{
    STATUS status = ERROR;
    NVRAM_PAIT_TRANSPONDER_LIST_VERSION_INFO transponder_list_version_info = {0};

    status = NVRAM_PutPAITTransponderListVersionInfo(&transponder_list_version_info);

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"NvReset_PAITTransponderListVersionInfo"
        ": Reset status[%d]", status));
}

#ifdef FEATURE_HDMI_CEC_SUPPORT
void NvReset_CECSettings(void)
{
    STATUS status = ERROR;
    NVRAM_HDMI_CEC_SETTINGS nv_cec = {0};

    STORAGECONFIG_GetHDMICECSettings(&nv_cec);
    status = NVRAM_PutHDMICECSettings(&nv_cec);

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,
        "NvReset_CECSettings: Reset status[%d]", status));
}
#endif /* FEATURE_HDMI_CEC_SUPPORT */

#ifdef FEATURE_PSTN_CALLBACK
static void Reset_ModemSettings(void)
{
    STATUS status  = ERROR;
    MODEM_PARAMS modemConfig = {0};
    TELEPHONE_NUMBERS modemPrefix = {{0}};

    status = CLIENT_GetModemConfigParam(&modemConfig);
    if (OK == status)
    {
        APISetCaModemConfigure(&modemConfig, &modemPrefix);
    }
}
#endif

