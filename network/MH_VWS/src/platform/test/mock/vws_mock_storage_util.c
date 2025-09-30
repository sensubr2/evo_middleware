#include "type.h"
#include "device.h"
#include "xtv1_037.h"
#include "apitype.h"
#include "api_ffs.h"
#include "apisvm.h"
#include "apigui.h"
#include "apiofs.h"
#include "apiinit.h"
#include "apiprov.h"
#include "apicagen.h"
#include "apidlddg.h"

#include "apihdtv.h"
#include "locator.h"
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "xtvtypes.h"
#include "apidld.h"
#include "apicontext.h"


/* Nvram Includes */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/*AppEngine includes */
#include "nvcfg.h"
#include "cfg.h"
#include "appbase.h"
#include "appevent.h"
#include "transportstream.h"
#include "networksearch.h"
#include "xtvcontrol.h"
#include "istorage.h"
#include "dvbsim.h"
#include "system.h"
#include "favourites.h"


static NVRAM_SYSTEM_SETTINGS g_nvram_system_settings;
static NVRAM_GENERAL_SETTINGS_EX g_general_settings_ex = {0};
static NVRAM_GENERAL_SETTINGS    g_general_settings;
static NVRAM_CUSTOM_OSD_SETTINGS g_OSDSettings;
static NVRAM_LAST_TUNED_CHANNEL g_last_tuned_channel;
static NVRAM_STARTUP_SERVICE g_starup_service;
static NVRAM_AUDIO_CONTROL g_nvram_audio_control;
static NVRAM_HD_SETTINGS g_nvram_hd_settings;
static NVRAM_AUTO_STANDBY_SETTINGS g_nvram_auto_standby_settings;
static NVRAM_FAVORITE_CHANNEL g_fav_chanl = {0, ILLEGAL_USER_ID, ILLEGAL_CHANNEL_NUMBER};
static NVRAM_BLOCKED_CHANNEL g_lck_chanl = {0, ILLEGAL_CHANNEL_NUMBER};
static NVRAM_REGION_INFO g_region_info;
static NVRAM_WISH_LIST_EX_ITEM g_wish_list_item;
static NVRAM_SECONDARY_PIN_CONTROL g_nv_secondary_pin_control;
static NVRAM_XTV_GENERAL_SETTINGS g_xtv_general_settings;
static NVRAM_UPNP_DEVICE_SETTINGS g_nvram_upnp_settings;
static NVRAM_DOLBY_DIGITAL_SETTINGS g_nvram_dolby_digital_settings;

void Mock_Set_Storage_Api_FavoriteList_Value(NVRAM_FAVORITE_CHANNEL *fav_chanl)
{
    if(fav_chanl)
    {
        memcpy(&g_fav_chanl, fav_chanl, sizeof(g_fav_chanl));
    }
}

STATUS  STORAGE_API_PutSecondaryPinControl(
    _in_ NVRAM_SECONDARY_PIN_CONTROL *nv_secondary_pin_control,
    _in_ USHORT nvram_index)
{
    STATUS status = OK;

    memcpy(&g_nv_secondary_pin_control,nv_secondary_pin_control,sizeof(g_nv_secondary_pin_control));

    return status;

}

STATUS STORAGE_API_GetSystemSettings(_out_ NVRAM_SYSTEM_SETTINGS *nvram_system_settings)
{
    STATUS status = OK;

    memcpy(nvram_system_settings,&g_nvram_system_settings,sizeof(g_nvram_system_settings));

    return status;
}

STATUS STORAGE_API_PutSystemSettings(_out_ NVRAM_SYSTEM_SETTINGS *nvram_system_settings)
{
    STATUS status = OK;

    memcpy(&g_nvram_system_settings,nvram_system_settings,sizeof(g_nvram_system_settings));

    return status;
}

STATUS  STORAGE_API_GetGeneralSettingsEx(_out_ NVRAM_GENERAL_SETTINGS_EX *general_settings)
{
    STATUS status = OK;

    memcpy(general_settings,&g_general_settings_ex,sizeof(NVRAM_GENERAL_SETTINGS_EX));

    return status;
}

STATUS  STORAGE_API_PutGeneralSettingsEx(_out_ NVRAM_GENERAL_SETTINGS_EX *general_settings)
{
    STATUS status = OK;

    memcpy(&g_general_settings_ex,general_settings,sizeof(NVRAM_GENERAL_SETTINGS_EX));

    return status;
}

STATUS  STORAGE_API_GetGeneralSettings(_out_ NVRAM_GENERAL_SETTINGS* general_settings)
{
    STATUS status = OK;

    memcpy(general_settings,&g_general_settings,sizeof(NVRAM_GENERAL_SETTINGS));

    return status;
}

STATUS  STORAGE_API_PutGeneralSettings(_out_ NVRAM_GENERAL_SETTINGS* general_settings)
{
    STATUS status = OK;

    memcpy(&g_general_settings,general_settings,sizeof(NVRAM_GENERAL_SETTINGS));

    return status;
}

STATUS STORAGE_API_PutCustomOSDSettings(_in_ NVRAM_CUSTOM_OSD_SETTINGS *OSDSettings)
{
    STATUS status = OK;

    memcpy(&g_OSDSettings,OSDSettings,sizeof(g_OSDSettings));

    return status;
}

STATUS  STORAGE_API_GetLastTunedChannel(
    NVRAM_LAST_TUNED_CHANNEL *last_tuned_channel)
{
    STATUS status = OK;

    memcpy(last_tuned_channel,&g_last_tuned_channel,sizeof(g_last_tuned_channel));

    return status;
}

STATUS  STORAGE_API_PutLastTunedChannel(
    NVRAM_LAST_TUNED_CHANNEL *last_tuned_channel)
{
    STATUS status = OK;

    memcpy(&g_last_tuned_channel,last_tuned_channel,sizeof(g_last_tuned_channel));

    return status;
}

STATUS  STORAGE_API_GetStartUpService(_out_ NVRAM_STARTUP_SERVICE *starup_service)
{
    STATUS status = OK;

    memcpy(starup_service,&g_starup_service,sizeof(g_starup_service));

    return status;
}

STATUS  STORAGE_API_PutStartUpService(_in_ NVRAM_STARTUP_SERVICE *starup_service)
{
    STATUS status = OK;

    memcpy(&g_starup_service,starup_service,sizeof(g_starup_service));

    return status;
}

STATUS  STORAGE_API_GetAudioControl(
                                    _out_ NVRAM_AUDIO_CONTROL *nvram_audio_control,_in_ USHORT nvram_index)
{
    STATUS status = OK;

    memcpy(nvram_audio_control,&g_nvram_audio_control,sizeof(g_nvram_audio_control));

    return status;
}

STATUS  STORAGE_API_SetAudioControl(
                                      _in_ NVRAM_AUDIO_CONTROL *nvram_audio_control,_in_ USHORT nvram_index)
{
    STATUS status = OK;

    memcpy(&g_nvram_audio_control,nvram_audio_control,sizeof(g_nvram_audio_control));

    return status;
}

STATUS  STORAGE_API_SetAudioOutputDelay(_in_ STORAGE_DIGITAL_AUDIO_DEVICE audio_device ,_in_ USHORT delay)
{
    STATUS status = OK;

    return status;
}


STATUS  STORAGE_API_PutDolbyDigitalSettings(
    NVRAM_DOLBY_DIGITAL_SETTINGS *nvram_dd_settings, USHORT nvram_index)
{

    STATUS status = OK;
    memcpy(&g_nvram_dolby_digital_settings,nvram_dd_settings,sizeof(g_nvram_dolby_digital_settings));
    return status;
}

STATUS  STORAGE_API_GetDolbyDigitalSettings(
    NVRAM_DOLBY_DIGITAL_SETTINGS *dolby_digital_settings,USHORT nvram_index)
{
    STATUS status = OK;
    memcpy(dolby_digital_settings,&g_nvram_dolby_digital_settings,sizeof(g_nvram_dolby_digital_settings));
    return status;
}

STATUS  STORAGE_API_GetHDSettings(_out_ NVRAM_HD_SETTINGS *nvram_hd_settings)
{
    STATUS status = OK;

    memcpy(nvram_hd_settings,&g_nvram_hd_settings,sizeof(g_nvram_hd_settings));

    return status;
}

STATUS  STORAGE_API_PutHDSettings(_in_ NVRAM_HD_SETTINGS *nvram_hd_settings)
{
    STATUS status = OK;

    memcpy(&g_nvram_hd_settings,nvram_hd_settings,sizeof(g_nvram_hd_settings));

    return status;
}

STATUS  STORAGE_API_GetFavoriteList(_out_ NVRAM_FAVORITE_CHANNEL *fav_chanl)
{
    STATUS status = OK;

    memcpy(fav_chanl,&g_fav_chanl,sizeof(g_fav_chanl));

    return status;
}

STATUS  STORAGE_API_GetBlockedChannelList(_out_ NVRAM_BLOCKED_CHANNEL *lck_chanl)
{
    STATUS status = OK;

    memcpy(lck_chanl,&g_lck_chanl,sizeof(g_lck_chanl));

    return status;
}

STATUS  STORAGE_API_GetSecondaryPinControlNvIndex(
    _in_ PIN_CONTROL_ITEM_ID pin_item_id, _out_ USHORT *nv_index)

{
    STATUS status = OK;

    return status;
}

STATUS  STORAGE_API_GetSecondaryPinControl(
    _out_ NVRAM_SECONDARY_PIN_CONTROL *nv_secondary_pin_control,
    _in_ USHORT nvram_index)
{
    STATUS status = OK;

    return status;
}

STATUS  STORAGE_API_GetRegionInfo(_out_ NVRAM_REGION_INFO *region_info)
{
    STATUS status = OK;

    memcpy(region_info,&g_region_info,sizeof(g_region_info));

    return status;
}

STATUS  STORAGE_API_GetAutoStandbySettings(
    _out_ NVRAM_AUTO_STANDBY_SETTINGS *nvram_auto_standby_settings)
{
    STATUS status = OK;

    memcpy(nvram_auto_standby_settings,&g_nvram_auto_standby_settings,sizeof(g_nvram_auto_standby_settings));

    return status;
}

STATUS  STORAGE_API_PutAutoStandbySettings(
    _in_ NVRAM_AUTO_STANDBY_SETTINGS *nvram_auto_standby_settings)
{
    STATUS status = OK;

    memcpy(&g_nvram_auto_standby_settings,nvram_auto_standby_settings,sizeof(g_nvram_auto_standby_settings));

    return status;
}

STATUS STORAGE_API_PutWishListEx(_in_ NVRAM_WISH_LIST_EX_ITEM *wish_list_item)
{
    STATUS status = OK;

    memcpy(&g_wish_list_item,wish_list_item,sizeof(g_wish_list_item));

    return status;
}

STATUS ENGAPIStorageGetUser (_in_ USHORT nvram_index, _out_ USER* user)
{
    user->userID = 1;
    strcpy(user->userName, "USER1");
    user->surf_mode = SURF_MODE_FAV;
    user->prof_pref->hoh_subtitle_flag = TRUE;
    user->prof_pref->subtitle_lang.lang[0] = 's';
    user->prof_pref->subtitle_lang.lang[1] = 'w';
    user->prof_pref->subtitle_lang.lang[2] = 'e';
    user->prof_pref->subtitle_display_flag = TRUE;
    user->prof_pref->banner_display_Timeout = 10;
    user->prof_pref->reminder_notification_time = 20;
    user->prof_pref->trick_mode_jump_time = 30;
    return OK;
}

STATUS ENGAPIStorageSetUser (_in_ USHORT nvram_index, _out_ USER* user)
{
    return OK;
}
STATUS ENGAPIStorageGetIPParameter (_in_ IP_PARAMETER ip_parameter,
    _out_ UBYTE* address, _out_ IP_VERSION* ip_version)
{
    *ip_version = IP_VERSION_IPV4;
    return OK;
}

STATUS  STORAGE_API_GetXtvGeneralSettings(_out_ NVRAM_XTV_GENERAL_SETTINGS* xtv_settings)
{
    memcpy(xtv_settings,&g_xtv_general_settings,sizeof(g_xtv_general_settings));
    return OK;
}

STATUS  STORAGE_API_PutXtvGeneralSettings(_in_ NVRAM_XTV_GENERAL_SETTINGS* xtv_settings)
{
    memcpy(&g_xtv_general_settings,xtv_settings,sizeof(g_xtv_general_settings));
    return OK;
}

STATUS  STORAGE_API_GetUpnpDeviceSetings(
    _out_ NVRAM_UPNP_DEVICE_SETTINGS *nvram_upnp_settings)
{
    memcpy(nvram_upnp_settings, &g_nvram_upnp_settings, sizeof(g_nvram_upnp_settings));
    return OK;
}

STATUS  STORAGE_API_PutUpnpDeviceSetings(
    _in_ NVRAM_UPNP_DEVICE_SETTINGS *nvram_upnp_settings)
{
    memcpy(&g_nvram_upnp_settings, nvram_upnp_settings, sizeof(g_nvram_upnp_settings));
    return OK;
}

STATUS STORAGE_API_GetActiveUser(_out_ NVRAM_ACTIVE_USER* activeUser)
{
    return OK;
}

STATUS STORAGE_API_GetUser(NVRAM_USER *user, USHORT idx)
{
    return OK;
}

STATUS STORAGE_API_GetParentalSettings(_out_ STORAGE_PARENTAL_SETTINGS *parental_settings)
{
    return OK;
}

STATUS STORAGE_API_PutParentalSettings(_in_ STORAGE_PARENTAL_SETTINGS *parental_settings)
{
    return OK;
}

STATUS  STORAGE_API_UpdateGeneralSettingsExSyncFlag(USHORT mask, BOOLEAN reset)
{
    if(reset)
    {
        g_general_settings_ex.cloud_sync_flag = g_general_settings_ex.cloud_sync_flag ^ mask;
    }
    else
    {
        g_general_settings_ex.cloud_sync_flag = g_general_settings_ex.cloud_sync_flag | mask;
    }
    return OK;
}

STATUS STORAGE_API_GetLocalPVRInfo(_out_ UBYTE *is_local_pvr_enabled)
{
    return OK;
}

STATUS  STORAGE_API_PutLocalPVRInfo(_in_ UBYTE is_local_pvr_enabled)
{
    return OK;
}

STATUS STORAGE_API_GetRTNInfo(_out_ STORAGE_RTN_INFO *rtn_info)
{
    return OK;
}

STATUS STORAGE_API_PutRTNInfo(_in_ STORAGE_RTN_INFO *rtn_info)
{
    return OK;
}

