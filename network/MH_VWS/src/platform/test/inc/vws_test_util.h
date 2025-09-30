#ifndef __VWS_TEST_UTIL_H__
#define __VWS_TEST_UTIL_H__

/*identifies function defined in vws_mock_engine.c*/
typedef enum _VWS_MOCK_ENGINE_API_VALUE
{
    VWS_MOCK_ENGAPISTREAMSTATEGETPLAYPOSITION_STATUS,
    VWS_MOCK_ENGAPISTREAMSTATEGETSPEED_STATUS,
    VWS_MOCK_ENGAPISTREAMGETREALDURATION_DURATION,
    VWS_MOCK_ENGAPISTREAMSTATEGETPLAYPOSITION_POSITION,
    VWS_MOCK_ENGAPIXTVEIMISVALIDXTVPROGRAMID_STATUS,
    VWS_MOCK_ENGAPIDIAGNOSTICSGETCACHIPID_STATUS,
    VWS_MOCK_ENGAPIDIAGNOSTICSGETCACHIPID_NUM_BYTES,
    VWS_MOCK_ENGAPIDIAGNOSTICSGETCACHIPID_CHIP_ID,
    VWS_MOCK_ENGAPISTREAMSTATEGETCURRENTDECODERINFOEX_STREAMTYPE,
    VWS_MOCK_ENGAPISTREAMSTATEGETCURRENTDECODERLOCATOREX_LOC_TYPE,
    VWS_MOCK_XTVREVIEWBUFFER_GETRBSTATE_STATE,
    VWS_MOCK_XTVREVIEWBUFFER_ISRBSTARTALLOWED_RETURNVALUE,
    VWS_MOCK_XTVREVIEWBUFFER_ISRBSTARTALLOWED_RBERROR,
    VWS_MOCK_XTV_CONTROL_DISKFULLSIZE,
    VWS_MOCK_XTV_CONTROL_DISKFREESIZE,
#ifdef FEATURE_WIFI_USB_CLIENT_SUPPORT
    VWS_MOCK_ENGAPIWIFIGETPOWERMODE_STATE,
    VWS_MOCK_ENGAPIWIFIGET_WIFIDEVICEHANDLE
#endif /*FEATURE_WIFI_USB_CLIENT_SUPPORT */

}VWS_MOCK_ENGINE_API_VALUE;

/*identifies function defined in vws_mock_lps.c*/
typedef enum _VWS_MOCK_LPS_API_UTIL_GETLOCATORFROMCU_VALUE
{
    VWS_MOCK_LPS_API_UTIL_GETLOCATORFROMCU_STATUS,
    VWS_MOCK_LPS_API_UTIL_GETLOCATORFROMCU_LOCATOR

}VWS_MOCK_LPS_API_UTIL_GETLOCATORFROMCU_VALUE;

typedef enum _VWS_MOCK_DP_API_VALUE
{
    VWS_MOCK_DP_DPA_JSON_REF_GETCONTENTINSTANCESEX_STATUS,
    VWS_MOCK_DP_DBP_GETCONTENTPROPERTIES_EX_STATUS,
    VWS_MOCK_DP_DBP_GETCONTENTPROPERTIES_EX_RESULT,
    VWS_MOCK_DP_DPPEVENT_API_GETEVENTIDFROMSTARTTIMESERVREF_STATUS
}VWS_MOCK_DP_API_VALUE;

typedef enum _VWS_MOCK_CORE_API_VALUE
{
    VWS_MOCK_CORE_APIGETUTCNDSCURRENTTIME_STATUS,
    VWS_MOCK_CORE_APINDSTIMETOANSITIMETYPE_STATUS
}VWS_MOCK_CORE_API_VALUE;

typedef enum _VWS_MOCK_VWSCORE_NWM_API_VALUE
{
    VWS_MOCK_VWSCORE_VWSNWMISCONNECTED_BOOLEAN
}VWS_MOCK_VWSCORE_NWM_API_VALUE;

typedef OS_STATUS (*OSQEasyPost_Stub_PushThrough)(void *payload, UBYTE payload_size, OS_EVENT *pevent, UBYTE source_id, UBYTE dest_id, ULONG msg_ev);

/*sets return value of a function in mh_vws/core/nwm/src/*/
void Mock_Set_VWS_Core_nwmApi_Return_Value(VWS_MOCK_VWSCORE_NWM_API_VALUE api, void* value);

/*sets return value of a function in vws_mock_engine.c*/
void Mock_Set_Engine_Api_Return_Value(VWS_MOCK_ENGINE_API_VALUE api, void* value);

/*Can be called at test suit init to re-set return values to defaults.in vws_mock_engine.c*/
void Mock_ReSet_All_Engine_Api_Return_Values();

/*sets return value of a function in vws_mock_lps.c*/
void Mock_Set_LPS_Return_Value(VWS_MOCK_LPS_API_UTIL_GETLOCATORFROMCU_VALUE api, void* value);

/*sets return value of a function in vws_mock_dp.c*/
void Mock_Set_DP_Return_Value(VWS_MOCK_DP_API_VALUE api, void* value);

void registerOSQEasyPost_Stub_PushThrough(OSQEasyPost_Stub_PushThrough * pushThroughFunction);

int vws_test_util_overwrite_file(const char * name, char * buffer);
int vws_test_util_rename_file(const char *from,const char* to);

/*sets return value of a function in vws_mock_api.c*/
void Mock_Set_CORE_Return_Value(VWS_MOCK_CORE_API_VALUE api, void* value);

/*sets value of a function in vws_mock_storage_util.c*/
void Mock_Set_Storage_Api_FavoriteList_Value(NVRAM_FAVORITE_CHANNEL *fav_chanl);

#endif /*__VWS_TEST_UTIL_H__*/

