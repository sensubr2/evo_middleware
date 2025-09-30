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

#include "locator.h"
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"
#include "istorage.h"
#if 0
#include "nvram.h"
#include "nvreset.h"
#include "nvrecover.h"
#include "nvutil.h"
#include "storage_ffs.h"
#include "storage_config.h"
#include "client_cfg.h"
#include "nvmap.h"
#endif /* 0 */

static NVRAM_SYSTEM_SETTINGS g_nvram_system_settings;
static NVRAM_GENERAL_SETTINGS_EX g_general_settings_ex;
static NVRAM_GENERAL_SETTINGS    g_general_settings;
static NVRAM_CUSTOM_OSD_SETTINGS g_OSDSettings;
static NVRAM_LAST_TUNED_CHANNEL g_last_tuned_channel;
static NVRAM_STARTUP_SERVICE g_starup_service;
static NVRAM_AUDIO_CONTROL g_nvram_audio_control;
static NVRAM_HD_SETTINGS g_nvram_hd_settings;
static NVRAM_AUTO_STANDBY_SETTINGS g_nvram_auto_standby_settings;
static NVRAM_FAVORITE_CHANNEL g_fav_chanl;
static NVRAM_REGION_INFO g_region_info;
static NVRAM_WISH_LIST_EX_ITEM g_wish_list_item;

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

    memcpy(general_settings,&g_general_settings_ex,sizeof(g_general_settings));

    return status;
}

STATUS  STORAGE_API_PutGeneralSettingsEx(_out_ NVRAM_GENERAL_SETTINGS_EX *general_settings)
{
    STATUS status = OK;

    memcpy(&g_general_settings_ex,general_settings,sizeof(g_general_settings));

    return status;
}

STATUS  STORAGE_API_GetGeneralSettings(_out_ NVRAM_GENERAL_SETTINGS* general_settings)
{
    STATUS status = OK;

    memcpy(general_settings,&g_general_settings,sizeof(g_general_settings));

    return status;
}

/*TODO: change to a generic api, so that other values can also be mocked.*/
void MOCK_STORAGE_API_UpdateGeneralSettings(NVRAM_GENERAL_SETTINGS* general_settings)
{
    if(general_settings)
    {
        memcpy(&g_general_settings,general_settings,sizeof(NVRAM_GENERAL_SETTINGS));
    }

}

STATUS  STORAGE_API_PutGeneralSettings(_out_ NVRAM_GENERAL_SETTINGS* general_settings)
{
    STATUS status = OK;

    memcpy(&g_general_settings,general_settings,sizeof(g_general_settings));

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

STATUS STORAGE_API_GetBlockedChannelList(NVRAM_BLOCKED_CHANNEL * blocked_channels)
{
    return (OK);
}

STATUS STORAGE_API_PutBlockedChannelList(NVRAM_BLOCKED_CHANNEL * blk_list)
{
    return (OK);
}

STATUS STORAGE_API_PutFavoriteList(NVRAM_FAVORITE_CHANNEL * fav_list)
{
    return (OK);
}

STATUS STORAGE_API_GetWishListEx(NVRAM_WISH_LIST_EX_ITEM *wish_list_item)
{
    return OK;
}

FFS_ERROR STORAGE_API_GetFile(_in_ UBYTE *file_name, _in_ OPEN_MODE file_open_mode, _in_ ULONG file_size,
    _in_ BOOLEAN create, _out_ ULONG* file_id)
{
    return OK;
}

FFS_ERROR STORAGE_API_CloseFile(_in_ ULONG file_id)
{
    return 0;
}

UBYTE STORAGE_API_CheckSum(const void *data, USHORT len)
{
    return 0;
}

STATUS  STORAGE_API_GetOtherNetworkServiceInfo(_out_ NVRAM_OTHER_NETWORK_SERVICE_INFO* serv_info)
{
    return 0;
}

FFS_ERROR  STORAGE_API_DeleteFile(_in_ UBYTE* file_name)
{
    return 0;
}

FFS_ERROR STORAGE_API_ReadFile(_in_ ULONG file_id, _in_ ULONG offset, _out_ UBYTE *data, _in_ ULONG* size)
{
    return 0;
}

FFS_ERROR STORAGE_API_WriteFile(_in_ ULONG file_id, _in_ ULONG offset, _in_ UBYTE *data, _in_ ULONG size)
{
    return 0;
}

STATUS  STORAGE_API_GetNetworkInfo(NVRAM_NETWORK_INFO* entry, USHORT network_info_index)
{
    return 0;
}

FFS_ERROR STORAGE_API_GetFileSize(_in_ ULONG file_id, _out_ ULONG* file_size)
{
    return 0;
}

STATUS  STORAGE_API_PutOtherNetworkServiceInfo(_in_ NVRAM_OTHER_NETWORK_SERVICE_INFO* serv_info)
{
    return 0;
}

STATUS ENGAPIStorageGetIPParameter (_in_ IP_PARAMETER ip_parameter,
    _out_ UBYTE* address, _out_ IP_VERSION* ip_version)
{
    return OK;
}

STATUS STORAGE_API_GetActiveUser(_out_ NVRAM_ACTIVE_USER* activeUser)
{
    return OK;
}

