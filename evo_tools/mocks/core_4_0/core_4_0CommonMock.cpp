/*
 * Copyright (c) Synamedia Limited 2025
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * Synamedia Limited and may not be used except in accordance with the terms
 * of the licence that you have entered into with Synamedia Limited.
 * Use of this material without an express license from Synamedia Limited
 * shall be an infringement of copyright and any other intellectual
 * property rights that may be incorporated with this material.
 */

/**
 * ============================
 * compctrl.cpp
 * ============================
 *
 * @Author - Sajith Kumar
 * @Created date - 12-06-2025
 *
 * @brief This file contains the Mock Class and Test class for GTest L2 Test cases
    for core_4_0 APIs. it uses Unique class object to handle C to CPP call transition.
 */

#include "core_4_0Mock.h"

SVM_TIMER svm_timers_array[MAX_TIMERS_SVM];
OS_EVENT *SVM_EV_QUEUE;
OS_EVENT *APP_EV_QUEUE;
extern "C"
{
STATUS  APIAbortNetworkSearch(void)
{
    return GetInstance<Core_4_0_Mock>().APIAbortNetworkSearch();
}
STATUS APIActivateSevenSegmentDigit (UBYTE digit_number, UBYTE segments)
{
    return GetInstance<Core_4_0_Mock>().APIActivateSevenSegmentDigit(digit_number, segments);
}


STATUS APIAddSecondsToNdsTime(NDS_TIME *nds_time, LONG seconds)
{
    return GetInstance<Core_4_0_Mock>().APIAddSecondsToNdsTime(nds_time, seconds);
}

STATUS APIAnsiTimeTypeToNdsTime(const ULONG *ansi_time_t, NDS_TIME *nds_time)
{
    return GetInstance<Core_4_0_Mock>().APIAnsiTimeTypeToNdsTime(ansi_time_t, nds_time);
}

STATUS APIBleep(_in_ UBYTE duration)
{
    return GetInstance<Core_4_0_Mock>().APIBleep(duration);
}

STATUS APIBouquetName(USHORT bouquet_id, UBYTE *name, UBYTE max_size)
{
    return GetInstance<Core_4_0_Mock>().APIBouquetName(bouquet_id, name, max_size);
}

STATUS APIBouquetServiceRef(UBYTE service_type, USHORT bouquet_id, USHORT service_number, SERVICE_REF *service_ref)
{
    return GetInstance<Core_4_0_Mock>().APIBouquetServiceRef(service_type, bouquet_id, service_number, service_ref);
}

GCA_STATUS APICaCancelContentEnquiry(const DVB_EVENT_REF* event_ref)
{
    return GetInstance<Core_4_0_Mock>().APICaCancelContentEnquiry(event_ref);
}

GCA_STATUS APICaChainCard(void)
{
    return GetInstance<Core_4_0_Mock>().APICaChainCard();
}

GCA_STATUS APICaContentEnquiry(TAG xconnection, const DVB_EVENT_REF* event_ref, UBYTE* purchase_bundle)
{
    return GetInstance<Core_4_0_Mock>().APICaContentEnquiry(xconnection, event_ref, purchase_bundle);
}

void APICaControlClearModePermission (CA_CONTROL_CLEAR_MODE_VIEWING state)
{
    return GetInstance<Core_4_0_Mock>().APICaControlClearModePermission(state);
}

GCA_STATUS APICaControlClearModePermissionEx (CA_CONTROL_CLEAR_MODE_VIEWING state, DVB_EVENT_REF* event_ref, UBYTE no_of_services)
{
    return GetInstance<Core_4_0_Mock>().APICaControlClearModePermissionEx(state, event_ref, no_of_services);
}

GCA_STATUS APICaDiagnosticGetData(UBYTE *diag_data, USHORT *card_sw_version)
{
    return GetInstance<Core_4_0_Mock>().APICaDiagnosticGetData(diag_data, card_sw_version);
}

GCA_STATUS APICaDoCaCallBack (UBYTE callback_type, LONG data_length, void *data)
{
    return GetInstance<Core_4_0_Mock>().APICaDoCaCallBack(callback_type, data_length, data);
}

GCA_STATUS APICaDrmGetDiagnosticParam(CADRM_DIAGNOSTIC_TYPE diagnostic_type, CADRM_DIAGNOSTIC_PARAMETER* diagnostic_parameter)
{
    return GetInstance<Core_4_0_Mock>().APICaDrmGetDiagnosticParam(diagnostic_type, diagnostic_parameter);
}

GCA_STATUS APICaEmailDelete(USHORT email_id)
{
    return GetInstance<Core_4_0_Mock>().APICaEmailDelete(email_id);
}

GCA_STATUS APICaEmailGetNumMsgs(UBYTE *num_unread_email, UBYTE *total_num_email)
{
    return GetInstance<Core_4_0_Mock>().APICaEmailGetNumMsgs(num_unread_email, total_num_email);
}

GCA_STATUS APICaEmailGetProperties(UBYTE message_index, CA_EMAIL_RECORD *email_record)
{
    return GetInstance<Core_4_0_Mock>().APICaEmailGetProperties(message_index, email_record);
}

GCA_STATUS APICaEmailGetText(USHORT email_id, ULONG text_offset, ULONG text_length, UBYTE *email_text)
{
    return GetInstance<Core_4_0_Mock>().APICaEmailGetText(email_id, text_offset, text_length, email_text);
}

GCA_STATUS APICaEmailLockDB(void)
{
    return GetInstance<Core_4_0_Mock>().APICaEmailLockDB();
}

GCA_STATUS APICaEmailMarkAsRead(USHORT email_id)
{
    return GetInstance<Core_4_0_Mock>().APICaEmailMarkAsRead(email_id);
}

GCA_STATUS APICaEmailUnlockDB(void)
{
    return GetInstance<Core_4_0_Mock>().APICaEmailUnlockDB();
}

GCA_STATUS APICaEventCancelPurchase(TAG account_tag)
{
    return GetInstance<Core_4_0_Mock>().APICaEventCancelPurchase(account_tag);
}

GCA_STATUS APICaEventEnquiry(const DVB_EVENT_REF *event_ref)
{
    return GetInstance<Core_4_0_Mock>().APICaEventEnquiry(event_ref);
}

GCA_STATUS APICaEventGetFirstPurchaseOptionByTypeEx(const DVB_EVENT_REF *event_ref, TAG *option_tag, UBYTE *ent_type, UBYTE *ent_status, CA_DATA *price, UBYTE extra_info_type, void *extra_info)
{
    return GetInstance<Core_4_0_Mock>().APICaEventGetFirstPurchaseOptionByTypeEx(event_ref, option_tag, ent_type, ent_status, price, extra_info_type, extra_info);
}

GCA_STATUS APICaEventGetNextPurchaseOptionByTypeEx(const DVB_EVENT_REF *event_ref, TAG *option_tag, UBYTE *ent_type, UBYTE *ent_status, CA_DATA *price, UBYTE extra_info_type, void *extra_info)
{
    return GetInstance<Core_4_0_Mock>().APICaEventGetNextPurchaseOptionByTypeEx(event_ref, option_tag, ent_type, ent_status, price, extra_info_type, extra_info);
}

GCA_STATUS APICaEventPurchase(const DVB_EVENT_REF *event_ref, TAG option_tag, TAG *account_tag, ULONG *problem, void *extra_info)
{
    return GetInstance<Core_4_0_Mock>().APICaEventPurchase(event_ref, option_tag, account_tag, problem, extra_info);
}

GCA_STATUS APICaEventReadAccountSlotByTag(UBYTE account_slot_type, TAG account_tag, void *account_slot_data, void *extra_info)
{
    return GetInstance<Core_4_0_Mock>().APICaEventPurchase(account_slot_type, account_tag, account_slot_data, extra_info);
}
GCA_STATUS APICaEventStatusEnable(void)
{
    return GetInstance<Core_4_0_Mock>().APICaEventStatusEnable();
}

STATUS APICCaptionSetFonts(CLIENT_FONT_EX *default_font, CLIENT_FONT_EX *font1, CLIENT_FONT_EX *font2, CLIENT_FONT_EX *font3,
         CLIENT_FONT_EX *font4, CLIENT_FONT_EX *font5, CLIENT_FONT_EX *font6, CLIENT_FONT_EX *font7)
{
    return (GetInstance<AppEngine_apiMock>().APICCaptionSetFonts(default_font, font1, font2, font3, font4, font5, font6, font7));
}

STATUS APIChangeKeyHandlingMode(KEY_HANDLING_MODE new_mode)
{
    GetInstance<AppEngine_apiMock>().APIChangeKeyHandlingMode(new_mode);
}

STATUS APIClearArea(TAG area_tag, UBYTE bg_colour)
{
    GetInstance<AppEngine_apiMock>().APIClearArea(area_tag, bg_colour);
}

STATUS APIClientSelfDestroy(IPC_CONNECTED_CLIENT *client)
{
    GetInstance<AppEngine_apiMock>().APIClientSelfDestroy(client);
}

STATUS APICloseIvg()
{
    GetInstance<AppEngine_apiMock>().APICloseIvg();
}

STATUS APIConfigureCompositePort(BOOLEAN enable_composite)
{
    GetInstance<AppEngine_apiMock>().APIConfigureCompositePort(enable_composite);
}

STATUS APIContextPrioritisePipVideoPlane(CONTEXT_ID context_id, BOOLEAN enable)
{
    GetInstance<AppEngine_apiMock>().APIContextPrioritisePipVideoPlane(context_id, enable);
}

STATUS APIControlHardwareDevices(HDW_CTRL_ACTION action_req)
{
    GetInstance<AppEngine_apiMock>().APIControlHardwareDevices(control);
}

STATUS APIConvertAnsiTimeToNdsTime(struct tm *ansi_time,NDS_TIME *nds_time)
{
    return (GetInstance<AppEngine_apiMock>().APIConvertAnsiTimeToNdsTime(ansi_time, nds_time));
}

STATUS APIConvertLocalTimeToUtcTime(NDS_TIME *nds_time)
{
    return (GetInstance<AppEngine_apiMock>().APIConvertLocalTimeToUtcTime(nds_time));
}

STATUS APIConvertNdsTimeToAnsiTime(NDS_TIME *nds_time, struct tm *ansi_time)
{
    return (GetInstance<AppEngine_apiMock>().APIConvertNdsTimeToAnsiTime(nds_time, ansi_time));
}

STATUS APIConvertUtcTimeToLocalTime(NDS_TIME *nds_time)
{
    return GetInstance<AppEngine_apibaseMock>().APIConvertUtcTimeToLocalTime(nds_time);
}

STATUS APICreatePlayer(PLAYER_TYPE type, ULONG *handle)
{
    return GetInstance<AppEngine_apibaseMock>().APICreatePlayer(type, handle);
}

STATUS APICreatePlayerSessionEx(ULONG player_handle, ULONG *session_handle)
{
    return GetInstance<AppEngine_apibaseMock>().APICreatePlayerSessionEx(player_handle, session_handle);
}

STATUS APICreateUserAgentString(UBYTE *dest, const UBYTE *product, const UBYTE *version_str, UBYTE **comments, USHORT number_of_comments)
{
    return GetInstance<AppEngine_apibaseMock>().APICreateUserAgentString(dest, product, version_str, comments, number_of_comments);
}

STATUS APICurrentComponentStatus(SERVICE_REF *service, COMPONENT_TYPE component_type, COMPONENT_STATUS *component_status, XCONNECTION xconnection)
{
    return GetInstance<AppEngine_apibaseMock>().APICurrentComponentStatus(service, component_type, component_status, XCONNECTION);
}

STATUS APICurrentServiceStatus(SERVICE_REF *service, SERVICE_STATUS *status, XCONNECTION xconnection)
{
    return GetInstance<AppEngine_apibaseMock>().APICurrentServiceStatus(service, status, xconnection);
}

STATUS APIDaiSdkSetCAInfo(E_XCONN_DAI_SESSION_CA_INFO_TYPE ca_info_type)
{
    return GetInstance<AppEngine_apibaseMock>().APIDaiSdkSetCAInfo(ca_info_type);
}

STATUS APIDataServiceAction(DATA_SERVICE_ACTION_TYPE ds_action, DATA_SERVICE_ACTION_PARAM *ds_action_param)
{
    return GetInstance<AppEngine_apibaseMock>().APIDataServiceAction(ds_action, ds_action_param);
}

STATUS APIDcssStartReprogram(DCSS_PROGRAM_DATA *reprogram_data)
{
    return (GetInstance<AppEngine_externalDavinciMock>().APIDcssStartReprogram(reprogram_data));
}

STATUS APIDcssStopReprogram(DCSS_VENDOR_TYPE odu_vendor_type)
{
    return (GetInstance<AppEngine_externalDavinciMock>().APIDcssStopReprogram(odu_vendor_type));
}

STATUS APIDebug(UBYTE comp_id, char *file_name, char *func_name, ULONG line, ULONG severity, const char *msg, ...)
{
    return (GetInstance<AppEngine_externalDavinciMock>().APIDebug(debugInfo));
}

STATUS APIDeleteObject(TAG tag)
{
    return (GetInstance<AppEngine_externalApiMock>().APIDeleteObject(tag));
}

STATUS APIDestroyPlayer(ULONG handle)
{
    return (GetInstance<AppEngine_externalApiMock>().APIDestroyPlayer(handle));
}

STATUS APIDestroyPlayerSession(ULONG player_handle, ULONG session_handle)
{
    return (GetInstance<AppEngine_externalApiMock>().APIDestroyPlayerSession(player_handle, session_handle));
}

STATUS APIDisableBouquet()
{
    return (GetInstance<AppEngine_externalApiMock>().APIDisableBouquet());
}

STATUS APIDisableEitService(const SERVICE_REF *service_ref, TABLE_TYPE table)
{
    return (GetInstance<AppEngine_externalApiMock>().APIDisableEitService(service_ref, table));
}

STATUS APIDownloadEMMPerformOperation(DOWNLOAD_EMM_OPERATION emm_operation, DOWNLOAD_EMM_OPERATION_PARAM *emm_param)
{
    return (GetInstance<AppEngine_externalApiMock>().APIDownloadEMMPerformOperation(emm_operation, emm_param));
}

STATUS APIDrawDataToStillPlane(UBYTE *i_frame, ULONG num_bytes, USHORT x, USHORT y, UBYTE event_qualifier)
{
    return (GetInstance<AppEngine_externalApiMock>().APIDrawDataToStillPlane(i_frame, num_bytes, x, y, event_qualifier));
}

STATUS APIEitscScanControl(EITSC_SCAN_COMMAND eitsc_scan_cmd)
{
    return (GetInstance<AppEngine_externalApiMock>().APIEitscScanControl(eitsc_scan_cmd));
}

STATUS APIEnableAudioSync(BOOLEAN enable)
{
    return (GetInstance<AppEngine_externalApiMock>().APIEnableAudioSync(enable));
}

STATUS APIEnableAVOutputPort(AV_OUTPUT_PORT port, BOOLEAN enable)
{
    return (GetInstance<AppEngine_externalApiMock>().APIEnableAVOutputPort(port, enable));
}

STATUS APIEnableBouquet(USHORT bouquet_id)
{
    return (GetInstance<AppEngine_externalApiMock>().APIEnableBouquet(bouquet_id));
}

STATUS APIEnableBouquetEx(ADDITIONAL_BOUQUET_INFO* bouquets, USHORT no_of_bouquets)
{
    return (GetInstance<AppEngine_externalApiMock>().APIEnableBouquetEx(bouquets, no_of_bouquets));
}

STATUS APIEnableComponent(COMPONENT_TYPE component, BOOLEAN enable, XCONNECTION xconnection)
{
    return (GetInstance<AppEngine_externalApiMock>().APIEnableComponent(component, enable, xconnection));
}

STATUS APIEnableEitService(const SERVICE_REF *service_ref, TABLE_TYPE table)
{
    return (GetInstance<AppEngine_apiMock>().APIEnableEitService(service_ref, table));
}

STATUS APIEnableFeature(FEATURE_ID feature, BOOLEAN enabled)
{
    return (GetInstance<AppEngine_apiMock>().APIEnableFeature(feature, enabled));
}

STATUS APIEnableGFXClients(BOOLEAN gfx_actions_enable)
{
    return (GetInstance<AppEngine_apiMock>().APIEnableGFXClients(gfx_actions_enable));
}

STATUS APIEnableIOVideoWindowsXt(UBYTE video_op_group_id, BOOLEAN input_enable, BOOLEAN output_enable)
{
    return (GetInstance<AppEngine_apiMock>().APIEnableIOVideoWindowsXt(video_op_group_id, input_enable, output_enable));
}

STATUS APIEnableIRReceiverPower(BOOLEAN enabled)
{
    return (GetInstance<AppEngine_apiMock>().APIEnableIRReceiverPower(enabled));
}

STATUS APIEnableStillPlane(BOOLEAN still_plane_enabled)
{
    return (GetInstance<AppEngine_apiMock>().APIEnableStillPlane(still_plane_enabled));
}

STATUS APIEnableTimeCodeEvent(BOOLEAN bEnable)
{
    return (GetInstance<AppEngine_apiMock>().APIEnableTimeCodeEvent(bEnable));
}

STATUS APIEnableVideoPlane(BOOLEAN video_plane_enabled)
{
    return (GetInstance<AppEngine_apiMock>().APIEnableVideoPlane(video_plane_enabled));
}

STATUS APIEndTuningMonitoring(XCONNECTION xconnection)
{
    return (GetInstance<AppEngine_apiMock>().APIEndTuningMonitoring(xconnection));
}

STATUS APIEnquireAudioLimits(BYTE *min_level,BYTE *max_level,BOOLEAN *balance)
{
    return (GetInstance<AppEngine_apiMock>().APIEnquireAudioLimits(min_level, max_level, balance));
}

STATUS APIEnquireCurrentAudioIndex(XCONNECTION xconnection,USHORT *audio_index)
{
    return (GetInstance<AppEngine_apiMock>().APIEnquireCurrentAudioIndex(xconnection, audio_index));
}

STATUS APIEnquireDriverVersion(const UBYTE **driver_version)
{
    return (GetInstance<AppEngine_apiMock>().APIEnquireDriverVersion(driver_version));
}

STATUS APIEnquireSTBIdentity(STB_IDENTITY *identity)
{
    return (GetInstance<AppEngine_apiMock>().APIEnquireSTBIdentity(identity));
}

STATUS APIEnquireVideoParameters(VIDEO_CONFIG *vc, XCONNECTION xconnection)
{
    return (GetInstance<AppEngine_apiMock>().APIEnquireVideoParameters(vc, xconnection));
}

STATUS APIEraseNvramComponentArea(NVRAM_AREA_TYPE nvram_area_type)
{
    return (GetInstance<AppEngine_apiMock>().APIEraseNvramComponentArea(nvram_area_type));
}

FFS_ERROR APIFFS_Close(const ULONG file_id)
{
    return (GetInstance<AppEngine_apiMock>().APIFFS_Close(file_id));
}

FFS_ERROR APIFFS_CreateDirectory(UBYTE *dir_name)
{
    return (GetInstance<AppEngine_apiMock>().APIFFS_CreateDirectory(dir_name));
}

FFS_ERROR APIFFS_Delete(const UBYTE *filename)
{
    return (GetInstance<AppEngine_apiMock>().APIFFS_Delete(filename));
}

FFS_ERROR APIFFS_DeleteDirectory(UBYTE *dir_name)
{
    return (GetInstance<AppEngine_apiMock>().APIFFS_DeleteDirectory(dir_name));
}

FFS_ERROR APIFFS_GetAllActiveFileNames(UBYTE *dir_name, FFS_ACTIVE_FILES_INFO *ffs_active_file_info)
{
    return (GetInstance<AppEngine_apiMock>().APIFFS_GetAllActiveFileNames(dir_name, ffs_active_file_info));
}

FFS_ERROR APIFFS_GetFileInfo(const UBYTE *filename, ULONG *file_id, ULONG *file_size)
{
    return (GetInstance<AppEngine_apiMock>().APIFFS_GetFileInfo(filename, file_id, file_size));
}

FFS_ERROR APIFFS_GetFileSize(const ULONG file_id, ULONG *file_size)
{
    return (GetInstance<AppEngine_apiMock>().APIFFS_GetFileSize(file_id, file_size));
}

FFS_ERROR APIFFS_GetNoOfActiveFileNames(UBYTE *dir_name, ULONG *p_no_of_active_files)
{
    return (GetInstance<AppEngine_apiMock>().APIFFS_GetNoOfActiveFileNames(dir_name, p_no_of_active_files));
}

FFS_ERROR APIFFS_Open(const UBYTE *filename,OPEN_MODE open_mode, const ULONG file_size, const BOOLEAN create,  ULONG *file_id, const ULONG open_flag)
{
    return (GetInstance<AppEngine_apiMock>().APIFFS_Open(filename, open_mode, file_size, create, file_id, open_flag));
}

FFS_ERROR APIFFS_Read(const ULONG file_id, const ULONG offset, UBYTE *data,  ULONG * length)
{
    return (GetInstance<AppEngine_apiMock>().APIFFS_Read(file_id, offset, data, length));
}

FFS_ERROR APIFFS_Write(const ULONG file_id, const ULONG offset, const UBYTE *data, const ULONG length,const ULONG write_flag)
{
    return (GetInstance<AppEngine_apiMock>().APIFFS_Write(file_id, offset, size, data, length, write_flag));
}

void APIFree(void *p)
{
    GetInstance<AppEngine_apiMock>().APIFree(p);
}

STATUS APIFreeOSDArea(TAG area_tag)
{
    GetInstance<AppEngine_apiMock>().APIFreeOSDArea(area_tag);
}

STATUS APIGetABRDiagnosticParameter(XCONNECTION xconn , void* diagnostic_info , UBYTE res)
{
    return (GetInstance<AppEngine_apiMock>().APIGetABRDiagnosticParameter(xconn, diagnostic_info, res));
}

STATUS APIGetActiveIfaceAndNWDevType(IP_IF_TYPE *interface_type, NW_DEV_TYPE * nw_device_type)
{
    return (GetInstance<AppEngine_apiMock>().APIGetActiveIfaceAndNWDevType(interface_type, nw_device_type));
}

STATUS APIGetAspectRatioAndDisplayFormat(UBYTE video_out_group_id, DF_SETTINGS_TYPE df_type, TV_ASPECT_RATIOS *aspect_ratio, DISPLAY_FORMAT *display_format, DF_OVERRIDE_TYPE* override_type)
{
    return (GetInstance<AppEngine_apiMock>().APIGetAspectRatioAndDisplayFormat(video_out_group_id, df_type, aspect_ratio, display_format, override_type));
}

STATUS APIGetAudioLangDescEx(XCONNECTION xconnection, SERVICE_REF *service_ref, USHORT start_index, USHORT *total_num_audios, AUDIO_DESC_EX *descriptor)
{
    return (GetInstance<AppEngine_apiMock>().APIGetAudioLangDescEx(xconnection, service_ref, start_index, total_num_audios, descriptor));
}

STATUS APIGetAudioResourcesReleaseStatus(BOOLEAN *is_released)
{
    return (GetInstance<AppEngine_apiMock>().APIGetAudioResourcesReleaseStatus(is_released));
}

STATUS APIGetAudioRouting(AUDIO_ROUTING *ar)
{
    return (GetInstance<AppEngine_apiMock>().APIGetAudioRouting(ar));
}

STATUS APIGetAVOutputPorts(AVAIL_AV_PORTS *av_output_ports)
{
    return (GetInstance<AppEngine_apiMock>().APIGetAVOutputPorts(av_output_ports));
}

STATUS APIGetAVOutputPortStatus(AV_OUTPUT_PORT port, BOOLEAN *enabled)
{
    return (GetInstance<AppEngine_apiMock>().APIGetAVOutputPortStatus(port, enabled));
}

STATUS APIGetAVPortDiagnostics(AV_OUTPUT_PORT port, AV_PORT_DIAGS *diagnostics)
{
    return (GetInstance<AppEngine_apiMock>().APIGetAVPortDiagnostics(port, diagnostics));
}

STATUS APIGetAVPortEDID(AV_OUTPUT_PORT av_port, UBYTE *edid_buffer, USHORT *pBuffer_len)
{
    return (GetInstance<AppEngine_apiMock>().APIGetAVPortEDID(av_port, edid_buffer, pBuffer_len));
}

STATUS APIGetAVPortHDCPStatus(AV_OUTPUT_PORT port, HDCP_STATUS *cp_status)
{
    return (GetInstance<AppEngine_apiMock>().APIGetAVPortHDCPStatus(port, cp_status));
}

STATUS APIGetAVPortHotPlugStatus(AV_OUTPUT_PORT port, BOOLEAN *connected)
{
    return (GetInstance<AppEngine_apiMock>().APIGetAVPortHotPlugStatus(port, connected));
}

STATUS APIGetAVPortResolution(AV_OUTPUT_PORT port, VIDEO_MODE *mode)
{
    return (GetInstance<AppEngine_apiMock>().APIGetAVPortResolution(port, mode));
}

STATUS APIGetAVPortVideoMode(AV_OUTPUT_PORT port, USHORT video_mode_num, VIDEO_MODE_EXT *video_mode_num)
{
    return (GetInstance<AppEngine_apiMock>().APIGetAVPortVideoMode(port, video_mode_num, video_mode_num));
}

STATUS APIGetCommonXconnId(XCONNECTION *xconn)
{
    return (GetInstance<AppEngine_apiMock>().APIGetCommonXconnId(xconn));
}

STATUS APIGetComponentDescriptor(XCONNECTION xconnection, TABLE_TYPE table_type, COMPONENT_DESC_DATA *desc_input_data, void *info_buffer, USHORT *info_buffer_length)
{
    return (GetInstance<AppEngine_apiMock>().APIGetComponentDescriptor(xconnection, table_type, desc_input_data, info_buffer, info_buffer_length));
}

STATUS APIGetComponentEsInfo(XCONNECTION xconnection, ES_COMPONENT comp_type, MODULE_ES_INFO* info, UBYTE *num_of_modules)
{
    return (GetInstance<AppEngine_apiMock>().APIGetComponentEsInfo(xconnection, comp_type, info, num_of_modules));
}

STATUS APIGetContext(CONTEXT_ID context_id, ULONG context_type_mask, CONTEXT *context)
{
    return (GetInstance<AppEngine_apiMock>().APIGetContext(context_id, context_type_mask, context));
}

STATUS APIGetContextIDbyXConnection(XCONNECTION xconn, CONTEXT_ID *context_id)
{
    return (GetInstance<AppEngine_apiMock>().APIGetContextIDbyXConnection(xconn, context_id));
}

STATUS APIGetCopyProtectionInfo(XCONNECTION xconnection, ULONG *copy_protection_info)
{
    return (GetInstance<AppEngine_apiMock>().APIGetCopyProtectionInfo(xconnection, copy_protection_info));
}

STATUS APIGetCurrencyCodeFromCurrencyId(USHORT currency_id, UBYTE *currency_code)
{
    return (GetInstance<AppEngine_apiMock>().APIGetCurrencyCodeFromCurrencyId(currency_id, currency_code));
}

STATUS APIGetCurrentDisplayFormat(UBYTE video_out_group_id, TV_ASPECT_RATIOS *aspect_ratio, DISPLAY_FORMAT *display_format)
{
    return (GetInstance<AppEngine_apiMock>().APIGetCurrentDisplayFormat(video_out_group_id, aspect_ratio, display_format));
}

KEY_HANDLING_MODE APIGetCurrentKeyHandlingMode()
{
    return (GetInstance<AppEngine_apiMock>().APIGetCurrentKeyHandlingMode());
}

STATUS APIGetCurrentSubtitleInfo(LANG_PREF *preference, ISO639 *lang, SUBTITLE_INFO * subtitle_info, XCONNECTION xconnection)
{
    return (GetInstance<AppEngine_apiMock>().APIGetCurrentSubtitleInfo(preference, lang, subtitle_info, xconnection));
}

STATUS APIGetCurrentTransportRef(XCONNECTION xconnection, TRANSPORT_REF *transport_ref)
{
    return (GetInstance<AppEngine_apiMock>().APIGetCurrentTransportRef(xconnection, transport_ref));
}

STATUS APIGetDecodingComponentsInfo(XCONNECTION xconnection, DECODING_COMP_INFO *pdec_info)
{
    return (GetInstance<AppEngine_apiMock>().APIGetDecodingComponentsInfo(xconnection, pdec_info));
}

STATUS APIGetDeliveryDescByXconnection(DELIVERY_DESC* delivery, XCONNECTION xconnection)
{
    return (GetInstance<AppEngine_apiMock>().APIGetDeliveryDescByXconnection(delivery, xconnection));
}

STATUS APIGetDeliveryDescriptor(const SERVICE_REF *transport_ref, DELIVERY_DESC *delivery)
{
    return (GetInstance<AppEngine_apiMock>().APIGetDeliveryDescriptor(transport_ref, delivery));
}

STATUS APIGetDeliveryDescriptors(USHORT network_id, DELIVERY_DESC *delivery_desc, UBYTE *num_of_delivery_desc)
{
    return (GetInstance<AppEngine_apiMock>().APIGetDeliveryDescriptors(network_id, delivery_desc, num_of_delivery_desc));
}

STATUS APIGetDescriptor(DESC_TAG desc,TABLE_TYPE table_id,ULONG priv_desc,DESC_INPUT_DATA  desc_input, UBYTE* info_buffer,USHORT *info_buffer_length)
{
    return (GetInstance<AppEngine_apiMock>().APIGetDescriptor(desc, table_id, priv_desc, desc_input, info_buffer, info_buffer_length));
}

STATUS APIGetDeviceInfoByXconnection(XCONNECTION xconnection, API_DEVICE_TYPE device_type, API_DEVICE_INFO *device_info)
{
    return (GetInstance<AppEngine_apiMock>().APIGetDeviceInfoByXconnection(xconnection, device_type, device_info));
}

STATUS APIGetDeviceTemperature(API_DEVICE_TYPE device, API_DEVICE_NUMBER device_number, API_DEVICE_TEMPERATURE *temperature)
{
    return (GetInstance<AppEngine_apiMock>().APIGetDeviceTemperature(device, device_number, temperature));
}

STATUS APIGetDeviceTemperatureState(API_DEVICE_TYPE device_type,DEVICE_NO device_no,TEMP_WARNING_STATES *current_warning_state)
{
    return (GetInstance<AppEngine_apiMock>().APIGetDeviceTemperatureState(device_type, device_no, current_warning_state));
}

STATUS APIGetDiagErrorInfo(DIAG_ERROR_TYPE error_type, DIAG_ERROR_INFO * error_info,UBYTE * size)
{
    return (GetInstance<AppEngine_apiMock>().APIGetDiagErrorInfo(error_type, error_info, size));
}

STATUS APIGetDiagnosticParameter(DIAGNOSTIC_TYPE diagnostic_type, DIAGNOSTIC_PARAMETER* diagnostic_parameter)
{
    return (GetInstance<AppEngine_apiMock>().APIGetDiagnosticParameter(diagnostic_type, diagnostic_parameter));
}

STATUS APIGetDiagnosticParameterEx(DIAGNOSTIC_TYPE diagnostic_type, DIAGNOSTIC_PARAMETER* diagnostic_parameter,ULONG nw_dev_type)
{
    return (GetInstance<AppEngine_apiMock>().APIGetDiagnosticParameterEx(diagnostic_type, diagnostic_parameter, nw_dev_type));
}

STATUS APIGetDigitalMuteStatus(BOOLEAN *digital_mute)
{
    return (GetInstance<AppEngine_apiMock>().APIGetDigitalMuteStatus(digital_mute));
}

STATUS APIGetDolbyDigitalEnableStatus(DOLBYDIGITAL_STATUS *dd_status)
{
    return (GetInstance<AppEngine_apiMock>().APIGetDolbyDigitalEnableStatus(dd_status));
}

STATUS APIGetDolbyDigitalInfo(DIGITAL_AUDIO_OUTPUT_TYPE audio_output , BOOLEAN *dd_decoder_present, DIGITAL_AUDIO_OUTPUT_FORMAT *audio_format, OPMODE_SUPPORT *op_mode_switching)
{
    return (GetInstance<AppEngine_apiMock>().APIGetDolbyDigitalInfo(audio_output, dd_decoder_present, audio_format, op_mode_switching));
}

STATUS APIGetDolbyDigitalSupport(BOOLEAN *dd_decoder_present, IEC958_SUPPORT *iec_958_support, OPMODE_SUPPORT *op_mode_switching)
{
    return (GetInstance<AppEngine_apiMock>().APIGetDolbyDigitalSupport(dd_decoder_present, iec_958_support, op_mode_switching));
}

STATUS APIGetDownloadDiagnostic(DLD_DIAGNOSTIC *dld_diagnostic)
{
    return (GetInstance<AppEngine_apiMock>().APIGetDownloadDiagnostic(dld_diagnostic));
}

STATUS APIGetFDCAInfo(FDCA_DATA_IDENTIFIER_TYPE type, SRC_TYPE_FOR_FDCA_INFO src_type, DLD_FDCA_INFO *fdca_info)
{
    return (GetInstance<AppEngine_apiMock>().APIGetFDCAInfo(type, src_type, fdca_info));
}

STATUS APIGetFrontEndTypes(FRONTEND_TYPE *frontend_type, UBYTE *num_of_frontend_types)
{
    return (GetInstance<AppEngine_apiMock>().APIGetFrontEndTypes(frontend_type, num_of_frontend_types));
}

STATUS APIGetLastPcrAndPts(XCONNECTION xconnection, COMPONENT_TYPE component, APP_PTS *pts, APP_PCR *pcr)
{
    return (GetInstance<AppEngine_apiMock>().APIGetLastPcrAndPts(xconnection, component, pts, pcr));
}

STATUS APIGetLinkageDescriptorEx(LINKAGE_DESC_REQUEST_INFO *linkage_desc_req_info, USHORT start_index, USHORT *num_linkage_desc_info, LINKAGE_DESC_INFO *linkage_desc_info)
{
    return (GetInstance<AppEngine_apiMock>().APIGetLinkageDescriptorEx(linkage_desc_req_info, start_index, num_linkage_desc_info, linkage_desc_info));
}

STATUS APIGetLocalNdsCurrentTime(NDS_TIME *nds_time)
{
    return (GetInstance<AppEngine_apiMock>().APIGetLocalNdsCurrentTime(nds_time));
}

STATUS APIGetLocalTimeOffsetSeconds(LONG *seconds)
{
    return (GetInstance<AppEngine_apiMock>().APIGetLocalTimeOffsetSeconds(seconds));
}

STATUS APIGetMuteStatus(BOOLEAN *mute)
{
    return (GetInstance<AppEngine_apiMock>().APIGetMuteStatus(mute));
}

STATUS APIGetNITLinkageDescriptor(USHORT network_id, UBYTE linkage_type, UBYTE* private_data_buffer, USHORT* private_data_len, SERVICE_REF* linkage_service)
{
    return (GetInstance<AppEngine_apiMock>().APIGetNITLinkageDescriptor(network_id, linkage_type, private_data_buffer, private_data_len, linkage_service));
}

STATUS APIGetNoOfContexts(USHORT *max_no_contexts, USHORT *used_no_contexts)
{
    return (GetInstance<AppEngine_apiMock>().APIGetNoOfContexts(max_no_contexts, used_no_contexts));
}

STATUS APIGetNumAVPortVideoModes(AV_OUTPUT_PORT port, USHORT *num_video_modes, BOOLEAN *ready)
{
    return (GetInstance<AppEngine_apiMock>().APIGetNumAVPortVideoModes(port, num_video_modes, ready));
}

STATUS APIGetNumberOfDeliveryDescriptors(USHORT network_id, UBYTE delivery_tag, ULONG *num_descriptors)
{
    return (GetInstance<AppEngine_apiMock>().APIGetNumberOfDeliveryDescriptors(network_id, delivery_tag, num_descriptors));
}

STATUS APIGetNumberOfTuners(FRONTEND_TYPE frontend_type, UBYTE *num_active_tuners , UBYTE *total_num_tuners  )
{
    return (GetInstance<AppEngine_apiMock>().APIGetNumberOfTuners(frontend_type, num_active_tuners, total_num_tuners));
}

NW_DEV_TYPE APIGetNWDevType()
{
    return (GetInstance<AppEngine_apiMock>().APIGetNWDevType());
}

STATUS APIGetOPPVEventPriceInfo(const DVB_EVENT_REF *event_reference, OPPV_EVENT_PRICE_INFO *price_info)
{
    return (GetInstance<AppEngine_apiMock>().APIGetOPPVEventPriceInfo(event_reference, price_info));
}

STATUS APIGetOSTime(ULONG *ticks)
{
    return (GetInstance<AppEngine_apiMock>().APIGetOSTime(ticks));
}

STATUS APIGetPlayerError(ULONG player_handle, ULONG session_handle, USHORT *player_error)
{
    return (GetInstance<AppEngine_apiMock>().APIGetPlayerError(player_handle, session_handle, player_error));
}

STATUS APIGetPlayerSessionParameter(ULONG player_handle, ULONG session_handle, PLAYER_PARAMETER_TYPE parameter_type, PLAYER_PARAMETER *parameter)
{
    return (GetInstance<AppEngine_apiMock>().APIGetPlayerSessionParameter(player_handle, session_handle, parameter_type, parameter));
}

STATUS APIGetPlayerStreamStatus(ULONG player_handle, ULONG session_handle, PLAYER_STREAM_STATUS *stream_status)
{
    return (GetInstance<AppEngine_apiMock>().APIGetPlayerStreamStatus(player_handle, session_handle, stream_status));
}

STATUS APIGetPnPDeviceInfoList(PNP_DEVICE_INFO_EX *pnp_dev_info,USHORT *num_of_device, PNP_BUS_TYPE bus_type, PNP_DEVICE_TYPE_EX device_type)
{
    return (GetInstance<AppEngine_apiMock>().APIGetPnPDeviceInfoList(pnp_dev_info, num_of_device, bus_type, device_type));
}

STATUS APIGetPosition(ULONG player_handle, ULONG session_handle, ULONG *position)
{
    return (GetInstance<AppEngine_apiMock>().APIGetPosition(player_handle, session_handle, position));
}

STATUS APIGetProvisionInformation(PROV_INFO_TYPE prov_info_type, PROVISION_INFORMATION  *provision_info)
{
    return (GetInstance<AppEngine_apiMock>().APIGetProvisionInformation(prov_info_type, provision_info));
}

STATUS APIGetRandTimeBasedOnSTBIDsha256HashKey(CA_STB_IDENTITY_EX  *ca_stb_identity_ex ,uint32_t  duration,uint32_t *rand)
{
    return (GetInstance<AppEngine_apiMock>().APIGetRandTimeBasedOnSTBIDsha256HashKey(ca_stb_identity_ex, duration, rand));
}

STATUS APIGetReplacementServiceBATLinkage(USHORT bouquet_id, UBYTE linkage_type, UBYTE* private_data_buffer, USHORT* private_data_len, SERVICE_REF* linkage_service)
{
    return (GetInstance<AppEngine_apiMock>().APIGetReplacementServiceBATLinkage(bouquet_id, linkage_type, private_data_buffer, private_data_len, linkage_service));
}

STATUS APIGetRfSignalStrengthCapability(FRONTEND_TYPE frontend_type, DEVICE_NO tuner_no, RF_STRENGTH_CAPABILITY *rf_strength_cap)
{
    return (GetInstance<AppEngine_apiMock>().APIGetRfSignalStrengthCapability(frontend_type, tuner_no, rf_strength_cap));
}

STATUS APIGetSoftwareDownloadScheduleInfo(ULONG *time_to_start, BOOLEAN *is_available)
{
    return (GetInstance<AppEngine_apiMock>().APIGetSoftwareDownloadScheduleInfo(time_to_start, is_available));
}

STATUS APIGetSpeed(ULONG player_handle, ULONG session_handle, SHORT *speed_num, USHORT *speed_den)
{
    return (GetInstance<AppEngine_apiMock>().APIGetSpeed(player_handle, session_handle, speed_num, speed_den));
}

STATUS APIGetStandby(OPERATING_MODES *standby)
{
    return (GetInstance<AppEngine_apiMock>().APIGetStandby(standby));
}

STATUS APIGetStartupOperatingMode(OPERATING_MODES *operating_mode)
{
    return (GetInstance<AppEngine_apiMock>().APIGetStartupOperatingMode(operating_mode));
}

STATUS APIGetSTBOperatingMode(OPERATING_MODES *mode)
{
    return (GetInstance<AppEngine_apiMock>().APIGetSTBOperatingMode(mode));
}

STATUS APIGetSTBProperty(ULONG property, ULONG max_length, UBYTE *data, ULONG *actual_length)
{
    return (GetInstance<AppEngine_apiMock>().APIGetSTBProperty(property, max_length, data, actual_length));
}

STATUS APIGetSubtitleInfo(const SERVICE_REF *service_ref, USHORT language_number, ISO639 * language, SUBTITLE_INFO * subtitle_info, XCONNECTION xconnection)
{
    return (GetInstance<AppEngine_apiMock>().APIGetSubtitleInfo(service_ref, language_number, language, subtitle_info, xconnection));
}

STATUS APIGetTableVersion(const TABLE_TYPE table_type,TABLE_PARAMS *table_params, UBYTE *version_number, XCONNECTION xconn)
{
    return (GetInstance<AppEngine_apiMock>().APIGetTableVersion(table_type, table_params, version_number, xconn));
}

STATUS APIGetThirdPartySWInfo(ULONG tps_id, THIRD_PARTY_SW_INFO *pswinfo)
{
    return (GetInstance<AppEngine_apiMock>().APIGetThirdPartySWInfo(tps_id, pswinfo));
}

STATUS APIGetTimeCode(ULONG *timecode)
{
    return (GetInstance<AppEngine_apiMock>().APIGetTimeCode(timecode));
}

STATUS APIGetTSBufferLevel(XCONNECTION xconnection, ULONG *pbufferlevel)
{
    return (GetInstance<AppEngine_apiMock>().APIGetTSBufferLevel(xconnection, pbufferlevel));
}

STATUS APIGetTunerSignalQuality(FRONTEND_TYPE frontend_type, DEVICE_NO tuner_no, SIGNAL_QUALITY_XT *signal_quality)
{
    return (GetInstance<AppEngine_apiMock>().APIGetTunerSignalQuality(frontend_type, tuner_no, signal_quality));
}

STATUS APIGetTunerStatusEx(FRONTEND_TYPE frontend_type, DEVICE_NO tuner_no, TUNER_STATUS *tuner_status)
{
    return (GetInstance<AppEngine_apiMock>().APIGetTunerStatusEx(frontend_type, tuner_no, tuner_status));
}

STATUS APIGetUtcNdsCurrentTime(NDS_TIME *nds_time)
{
    return (GetInstance<AppEngine_apiMock>().APIGetUtcNdsCurrentTime(nds_time));
}

STATUS APIGetVideoConfig(VIDEO_CONFIG *video_config)
{
    return (GetInstance<AppEngine_apiMock>().APIGetVideoConfig(video_config));
}

STATUS APIGetVideoOutputGroups(AVAILABLE_VIDEO_OUTPUT_GROUPS* pVideo_output_groups)
{
    return (GetInstance<AppEngine_apiMock>().APIGetVideoOutputGroups(pVideo_output_groups));
}

STATUS APIGetVideoPlaneEnableStatus(BOOLEAN *video_plane_enabled)
{
    return (GetInstance<AppEngine_apiMock>().APIGetVideoPlaneEnableStatus(video_plane_enabled));
}

STATUS APIGetVolume(BYTE *left_level,BYTE *right_level)
{
    return (GetInstance<AppEngine_apiMock>().APIGetVolume(left_level, right_level));
}

STATUS APIGetXconnByType(XCONNECTION *xconnection,  XCONNTYPE xconn_type)
{
    return (GetInstance<AppEngine_apiMock>().APIGetXconnByType(xconnection, xconn_type));
}

STATUS APIGetXConnectionByType(XCONNECTION *xconnection, XCONNTYPE conn_type)
{
    return (GetInstance<AppEngine_apiMock>().APIGetXConnectionByType(xconnection, conn_type));
}

STATUS APIGetXConnectionType(XCONNECTION xconnection, XCONNTYPE *conn_type)
{
    return (GetInstance<AppEngine_apiMock>().APIGetXConnectionType(xconnection, conn_type));
}

STATUS APIGFXKeyEvent_RegisterKeyEvents(KeyEventHandler keyEventHandler, GFX_INPROC_CLIENT_TYPE inproc_client_type)
{
    return (GetInstance<AppEngine_apiMock>().APIGFXKeyEvent_RegisterKeyEvents(keyEventHandler, inproc_client_type));
}

STATUS APIInitialiseContext(CONTEXT *context, CONTEXT_ID *context_id)
{
    return (GetInstance<AppEngine_apiMock>().APIInitialiseContext(context, context_id));
}

STATUS APIInitiateManualDownload(const SW_DWLD_TYPE  dwldtype, const USHORT sw_dwld_version)
{
    return (GetInstance<AppEngine_apiMock>().APIInitiateManualDownload(dwldtype, sw_dwld_version));
}

STATUS APIInitiateThirdPartySWDld(ULONG tps_id, ULONG device_id)
{
    return (GetInstance<AppEngine_apiMock>().APIInitiateThirdPartySWDld(tps_id, device_id));
}

STATUS APIInitIvg(UBYTE *szStartUrl)
{
    return (GetInstance<AppEngine_apiMock>().APIInitIvg(szStartUrl));
}

STATUS APIInterfaceReset(UBYTE *iface_name)
{
    return (GetInstance<AppEngine_apiMock>().APIInterfaceReset(iface_name));
}

BOOLEAN APIIsPassThroughAudioOnHDMI(BOOLEAN *is_pass_through_audio)
{
    return (GetInstance<AppEngine_apiMock>().APIIsPassThroughAudioOnHDMI(is_pass_through_audio));
}

STATUS APIIsThirdPartySWDldRequired(ULONG tps_id, ULONG current_version)
{
    return (GetInstance<AppEngine_apiMock>().APIIsThirdPartySWDldRequired(tps_id, current_version));
}

STATUS APILogAMSInteractiveEvent(ULONG app_id, ULONG provider_id, USHORT event_type, UBYTE *data, USHORT data_length)
{
    return (GetInstance<AppEngine_apiMock>().APILogAMSInteractiveEvent(app_id, provider_id, event_type, data, data_length));
}

void* APIMalloc(size_t size)
{
    return (GetInstance<AppEngine_apiMock>().APIMalloc(size));
}

STATUS APIManualTune(DELIVERY_DESC *tuning_data, XCONNECTION xconnection)
{
    return (GetInstance<AppEngine_apiMock>().APIManualTune(tuning_data, xconnection));
}

size_t APIMemsize(const void* ptr)
{
    return (GetInstance<Api4_0Mock>().APIMemsize(ptr));
}

STATUS APIMountStoragePartition(UBYTE *mount_path, STORAGE_PARTITIONS_INFO *partition_info, ULONG mount_flag, FS_MOUNT_OPTIONS_INFO *mount_data)
{
    return (GetInstance<Api4_0Mock>().APIMountStoragePartition(mount_path, partition_info, mount_flag, mount_data));
}

STATUS APIMoveOutputVideoWindowXt(UBYTE video_output_group_id, USHORT x, USHORT y, USHORT width, USHORT height,  USHORT steps)
{
    return (GetInstance<Api4_0Mock>().APIMoveOutputVideoWindowXt(video_output_group_id, x, y, width, height, steps));
}

STATUS APINdsTimeToAnsiTimeType(const NDS_TIME *nds_time, ULONG *ansi_time_t)
{
    return (GetInstance<Api4_0Mock>().APINdsTimeToAnsiTimeType(nds_time, ansi_time_t));
}

STATUS APINetworkName(UBYTE *name, UBYTE max_size)
{
    return (GetInstance<Api4_0Mock>().APINetworkName(name, max_size));
}

STATUS APINetworkServiceRef(UBYTE service_type, USHORT service_number, SERVICE_REF *service_ref)
{
    return (GetInstance<Api4_0Mock>().APINetworkServiceRef(service_type, service_number, service_ref));
}

STATUS APINotifySystemd(SD_MW_STATE_NOTIFY index)
{
    GetInstance<Api4_0Mock>().APINotifySystemd(index);
}

STATUS APINumAudioLangs(const SERVICE_REF *service_ref, USHORT *language_count, XCONNECTION xconnection)
{
    return (GetInstance<Api4_0Mock>().APINumAudioLangs(service_ref, language_count, xconnection));
}

STATUS APINumSubtitleLangs(const SERVICE_REF * service_ref, USHORT * language_count, XCONNECTION xconnection)
{
    return (GetInstance<Api4_0Mock>().APINumSubtitleLangs(service_ref, language_count, xconnection));
}

STATUS APIOfsConfigProxyServer(PROXY_SERVER *proxy_config)
{
    return (GetInstance<Api4_0Mock>().APIOfsConfigProxyServer(proxy_config));
}

STATUS APIOfsConfigProxyServerEx(PROXY_SERVER *proxy_config, OFSFNCLBK OFSSendClientEven)
{
    return (GetInstance<Api4_0Mock>().APIOfsConfigProxyServerEx(proxy_config, OFSSendClientEven));
}

STATUS APIOfsConfigReturnPath(IP_NETWK_IFACE *netwk_if_config)
{
    return (GetInstance<Api4_0Mock>().APIOfsConfigReturnPath(netwk_if_config));
}

STATUS APIOfsConfigReturnPathEx(IP_NETWK_IFACE *netwk_if_config, OFSFNCLBK OFSSendClientEvent)
{
    return (GetInstance<Api4_0Mock>().APIOfsConfigReturnPathEx(netwk_if_config, OFSSendClientEvent));
}

STATUS APIOfsConfigUserAgent(const UBYTE *user_agent)
{
    return (GetInstance<Api4_0Mock>().APIOfsConfigUserAgent(user_agent));
}

STATUS APIOfsEnableWifiDevice(UBYTE device_number, BOOLEAN select_flag)
{
    return (GetInstance<Api4_0Mock>().APIOfsEnableWifiDevice(device_number, select_flag));
}

STATUS APIOfsGetArchiveInformation(OFS_ARCHIVE_INFO_REQUEST *ofs_archive_info_req, OFS_ARCHIVE_INFORMATION *archive_obj_info)
{
    return (GetInstance<Api4_0Mock>().APIOfsGetArchiveInformation(ofs_archive_info_req, archive_obj_info));
}

STATUS APIOfsGetCommLinkState(COMM_LINK_IF_TYPE comm_link_type, UBYTE if_device_no, COMM_LINK_STATE * comm_link_state)
{
    return (GetInstance<Api4_0Mock>().APIOfsGetCommLinkState(comm_link_type, if_device_no, comm_link_state));
}

STATUS APIOfsGetObjectAttributes(UBYTE *object_name, OFS_OBJECT_ATTRIBUTES *pobjectattr)
{
    return (GetInstance<Api4_0Mock>().APIOfsGetObjectAttributes(object_name, pobjectattr));
}

STATUS APIOfsGetObjectProperty(OBJ_TAG object_tag, OFS_OBJ_PROPERTY *obj_property)
{
    return (GetInstance<Api4_0Mock>().APIOfsGetObjectProperty(object_tag, obj_property));
}

STATUS APIOfsObjectClose(OBJ_TAG object_tag)
{
    return (GetInstance<Api4_0Mock>().APIOfsObjectClose(object_tag));
}

STATUS APIOfsObjectOpen(const UBYTE *object_name, UBYTE  *open_mode, ULONG size, OBJ_TAG *object_tag)
{
    return (GetInstance<Api4_0Mock>().APIOfsObjectOpen(object_name, open_mode, size, object_tag));
}

STATUS APIOfsObjectOpenSync(const UBYTE *object_name, UBYTE  *open_mode, UBYTE **file_base, ULONG *size, OBJ_TAG *object_tag)
{
    return (GetInstance<Api4_0Mock>().APIOfsObjectOpenSync(object_name, open_mode, file_base, size, object_tag));
}

STATUS APIOfsObjectReadData(OBJ_TAG object_tag, UBYTE *buffer, ULONG bytes_to_read, BOOLEAN sync_flag, ULONG *bytes_read)
{
    return (GetInstance<Api4_0Mock>().APIOfsObjectReadData(handle, buf, count));
}

STATUS APIOfsObjectRemove(const UBYTE *object_name)
{
    return (GetInstance<Api4_0Mock>().APIOfsObjectRemove(object_name));
}

STATUS APIOfsObjectSeek(OBJ_TAG objtag, OFS_SEEK_MODE whence, MW_LONG64 *poffset)
{
    return (GetInstance<Api4_0Mock>().APIOfsObjectSeek(objtag, whence, poffset));
}

STATUS APIOfsObjectWriteData(OBJ_TAG objtag, const UBYTE *pbuffer, ULONG bytes_to_write, BOOLEAN sync_flag, ULONG *bytes_written)
{
    return (GetInstance<Api4_0Mock>().APIOfsObjectWriteData(objtag, pbuffer, bytes_to_write, sync_flag, bytes_written));
}

STATUS APIOfsReadStartUrlTriggerPayload(TAG tag, UBYTE *ptr, UBYTE ptr_len)
{
    return (GetInstance<Api4_0Mock>().APIOfsReadStartUrlTriggerPayload(tag, ptr, ptr_len));
}

STATUS APIOfsSelectNwDevAndPort(NW_DEV_TYPE dev_type, USHORT port_index)
{
    return (GetInstance<Api4_0Mock>().APIOfsSelectNwDevAndPort(dev_type, port_index));
}

STATUS APIPcmPlayerInjectData(PCM_AUDIO_DATA pcm_data)
{
    return (GetInstance<Api4_0Mock>().APIPcmPlayerInjectData(pcm_data));
}

STATUS APIPcmPlayerStopInjectingData()
{
    return (GetInstance<Api4_0Mock>().APIPcmPlayerStopInjectingData());
}

STATUS APIPfEventDescription(const DVB_EVENT_REF *dvb_event_ref, UBYTE *event_description, UBYTE max_size)
{
    return (GetInstance<Api4_0Mock>().APIPfEventDescription(dvb_event_ref, event_description, max_size));
}

STATUS APIPfEventName(const DVB_EVENT_REF *dvb_event_ref, UBYTE *event_name, UBYTE max_size)
{
    return (GetInstance<Api4_0Mock>().APIPfEventName(dvb_event_ref, event_name, max_size));
}

STATUS APIPingRemoteHost(const BYTE* remote_address, USHORT  timeout, USHORT max_retries, PINGFNCLBK ping_callback_fn, PING_HANDLE *ping_handle)
{
    return (GetInstance<Api4_0Mock>().APIPingRemoteHost(remote_address, timeout, max_retries, ping_callback_fn, ping_handle));
}

STATUS APIPingRemoteHostEx(const BYTE* remote_address, USHORT  timeout, USHORT max_retries, ULONG nw_device_type, PINGFNCLBK ping_callback_fn,  PING_HANDLE *ping_handle)
{
    return (GetInstance<Api4_0Mock>().APIPingRemoteHostEx(remote_address,timeout, max_retries, nw_device_type, ping_callback_fn, ping_handle));
}

STATUS APIPnPGetDevicePartitionType(UBYTE device_number, PNP_PARTITION_TYPE *partition_type)
{
    return (GetInstance<Api4_0Mock>().APIPnPGetDevicePartitionType(device_number, partition_type));
}

PROVISION_STATUS APIProvisionCheckIfProvisionStarting(const uint8_t* app_name, BOOLEAN* prov_starting_immediate)
{
    return (GetInstance<Api4_0Mock>().APIProvisionCheckIfProvisionStarting(app_name, prov_starting_immediate));
}

PROVISION_STATUS APIProvisionGetStatus(const uint8_t* app_name, ottapp_prov_info* ott_info)
{
    return (GetInstance<Api4_0Mock>().APIProvisionGetStatus(app_name, ott_info));
}

void APIProvisionSetOTTAppState(PROVISION_INFO_APP_ID app_id,PROVISION_APP_STATE app_state,uint8_t* app_name)
{
    (GetInstance<Api4_0Mock>().APIProvisionSetOTTAppState(app_id, app_state, app_name));
}

STATUS APIReacquireAudioResources()
{
    return (GetInstance<Api4_0Mock>().APIReacquireAudioResources());
}

STATUS APIReadNVRAM(NVRAM_AREA_TYPE nvram_area_type, USHORT addr, USHORT data_length, void *data_addr)
{
    return (GetInstance<Api4_0Mock>().APIReadNVRAM(nvram_area_type, addr, data_length, data_addr));
}

void* APIRealloc(void *ptr, size_t size)
{
    (GetInstance<Api4_0Mock>().APIRealloc(ptr, size));
}

STATUS APIRefEventDescription(const DVB_EVENT_REF *dvb_event_ref, UBYTE *event_description, UBYTE max_size)
{
    return (GetInstance<Api4_0Mock>().APIRefEventDescription(dvb_event_ref, event_description, max_size));
}

STATUS APIRegisterAlternateFrontEndDeliveryDescriptor(DELIVERY_DESC *delivery_desc)
{
    return (GetInstance<Api4_0Mock>().APIRegisterAlternateFrontEndDeliveryDescriptor(delivery_desc));
}

STATUS APIRegisterBATPassphrase(UBYTE num_bat_passphrases, BAT_PASSPHRASE *bat_passphrase)
{
    return (GetInstance<Api4_0Mock>().APIRegisterBATPassphrase(num_bat_passphrases, bat_passphrase));
}

STATUS APIRegisterFont(CORE_FONT *font)
{
    return (GetInstance<Api4_0Mock>().APIRegisterFont(font));
}

unsigned int APIRegisterForGFXKeyEvents()
{
    return (GetInstance<Api4_0Mock>().APIRegisterForGFXKeyEvents());
}

STATUS APIRegisterInterfaceWithIPCServer(MW_INTERFACE_INFO *intf_info)
{
    return (GetInstance<Api4_0Mock>().APIRegisterInterfaceWithIPCServer(intf_info));
}

STATUS APIRegisterNITPassphrase(UBYTE num_nit_passphrases, NIT_PASSPHRASE *nit_passphrase)
{
    return (GetInstance<Api4_0Mock>().APIRegisterNITPassphrase(num_nit_passphrases, nit_passphrase));
}

STATUS APIRegisterRegion(USHORT region)
{
    return (GetInstance<Api4_0Mock>().APIRegisterRegion(region));
}

STATUS APIRegisterSIMonitoringTS(SERVICE_REF *service_ref, UBYTE num_of_ts, ULONG reserved)
{
    return (GetInstance<Api4_0Mock>().APIRegisterSIMonitoringTS(service_ref, num_of_ts, reserved));
}

STATUS APIRegisterSubtitleFonts(const SUBTITLE_FONTS *subtitle_fonts, USHORT count)
{
    return (GetInstance<Api_4_0Mock>().APIRegisterSubtitleFonts(subtitle_fonts, count));
}

STATUS APIRegisterTeletextTriplets(const TELETEXT_TRIPLET_DETAILS * teletext_triplet_details, USHORT count)
{
    return (GetInstance<Api_4_0Mock>().APIRegisterTeletextTriplets(teletext_triplet_details, count));
}

STATUS APIReleaseAudioResources()
{
    return (GetInstance<Api_4_0Mock>().APIReleaseAudioResources());
}

STATUS APIRequestEventInfo(TAG *tag, EVENT_INFO_REQ *event_info_req, EVENT_INFO_RES *event_info_res)
{
    return (GetInstance<Api_4_0Mock>().APIRequestEventInfo(tag, event_info_req, event_info_res));
}

STATUS APIRequestMinuteTick(BOOLEAN enable)
{
    return (GetInstance<Api_4_0Mock>().APIRequestMinuteTick(enable));
}

STATUS APIRequestNVRAM(NVRAM_AREA_TYPE nvram_area_type, USHORT number_bytes)
{
    return (GetInstance<Api_4_0Mock>().APIRequestNVRAM(nvram_area_type, number_bytes));
}

STATUS APIRequestOffscreenArea(const OSDAREA *area, TAG *area_tag)
{
    return (GetInstance<Api_4_0Mock>().APIRequestOffscreenArea(area, area_tag));
}

STATUS APIRequestOSDArea(const OSDAREA *area, TAG *area_tag)
{
    return (GetInstance<Api_4_0Mock>().APIRequestOSDArea(area, area_tag));
}

STATUS APIRequestSecondTick(BOOLEAN enable)
{
    return (GetInstance<Api_4_0Mock>().APIRequestSecondTick(enable));
}

STATUS APIRequestSignalQualityEvents(BOOLEAN enable, XCONNECTION xconnection)
{
    return (GetInstance<Api_4_0Mock>().APIRequestSignalQualityEvents(enable, xconnection));
}

STATUS APIRequestSignalQualityEventsXt(BOOLEAN state, XCONNECTION xconnection)
{
    return (GetInstance<Api_4_0Mock>().APIRequestSignalQualityEventsXt(state, xconnection));
}

STATUS APIResetFrontEndInfoBySourceConnectionType(SOURCE_CONNECTION_TYPE source_connection)
{
    return (GetInstance<Api_4_0Mock>().APIResetFrontEndInfoBySourceConnectionType(source_connection));
}

STATUS APISchEventDescription(const DVB_EVENT_REF *dvb_event_ref, NDS_TIME *date_time, UBYTE *event_description, UBYTE *max_size, BOOLEAN time_search)
{
    return (GetInstance<Api_4_0Mock>().APISchEventDescription(dvb_event_ref, date_time, event_description, max_size, time_search));
}

STATUS APISchEventServiceGroup(SERVICE_REF *service_reference, UBYTE present_following, UBYTE max_size, GENRE_SCH_GRID_EVENT *grid_event, UBYTE *num_events, BOOLEAN use_on_demand_requests)
{
    return (GetInstance<Api_4_0Mock>().APISchEventServiceGroup(service_reference, present_following, max_size, grid_event, num_events, use_on_demand_requests));
}

STATUS APISchGetContentIdentifier(USHORT event_id, SERVICE_REF service_ref, CONTENT_IDENTIFIER_TYPE content_identifier_type, CONTENT_IDENTIFIER *content_identifier)
{
    return (GetInstance<Api_4_0Mock>().APISchGetContentIdentifier(event_id, service_ref, content_identifier_type, content_identifier));
}

STATUS APISchGetEventInfoByRefEventNum(const SERVICE_REF *nvod_ref, USHORT ref_event_number, BOOLEAN short_form_flag, NVOD_GENRE_REF_EVENT *p_event)
{
    return (GetInstance<Api_4_0Mock>().APISchGetEventInfoByRefEventNum(nvod_ref, ref_event_number, short_form_flag, p_event));
}

STATUS APISchNumRefEvent(const SERVICE_REF *nvod_ref, USHORT *p_count)
{
    return (GetInstance<Api_4_0Mock>().APISchNumRefEvent(nvod_ref, p_count));
}

STATUS APISchNumTimeShiftEvent(const DVB_EVENT_REF *dvb_event_ref, USHORT *p_count)
{
    return (GetInstance<Api_4_0Mock>().APISchNumTimeShiftEvent(dvb_event_ref, p_count));
}

STATUS APISchTimeShiftEvent(const DVB_EVENT_REF *dvb_event_ref, USHORT ts_event_number, NVOD_TIME_SHIFT_EVENT *p_event)
{
    return (GetInstance<Api_4_0Mock>().APISchTimeShiftEvent(dvb_event_ref, ts_event_number, p_event));
}

STATUS APISelectComponent(const SERVICE_REF *service_ref, UBYTE component_tag, XCONNECTION xconnection)
{
    return (GetInstance<Api_4_0Mock>().APISelectComponent(service_ref, component_tag, xconnection));
}

STATUS APISelectOverrideLanguageEx(XCONNECTION xconn, ISO639 *language, COMPONENT_OVERRIDE_SELECTION_INFO *info)
{
    return (GetInstance<Api_4_0Mock>().APISelectOverrideLanguageEx(xconn, language, info));
}

STATUS APISelectOverrideLanguageInAdvanceEx(XCONNECTION xconnection, COMPONENT_OVERRIDE_SELECTION_INFO *info, ISO639 *language, SUBTITLE_INFO * subtitle_info, XCONNTYPE next_xconn_type)
{
    return (GetInstance<Api_4_0Mock>().APISelectOverrideLanguageInAdvanceEx(xconnection, info, language, subtitle_info, next_xconn_type));
}

STATUS APISendMsgToClient(IPC_CONNECTED_CLIENT *client, IPCUtil_Message *msg, IPC_MSG_TYPE msg_type)
{
    return (GetInstance<Api_4_0Mock>().APISendMsgToClient(client, msg, msg_type));
}

STATUS APIServiceInfo(const SERVICE_REF *service_ref, SERV_INFO *service_info)
{
    return (GetInstance<Api_4_0Mock>().APIServiceInfo(service_ref, service_info));
}

STATUS APIServiceName(const SERVICE_REF *service_ref, UBYTE *name, UBYTE max_size)
{
    return (GetInstance<Api_4_0Mock>().APIServiceName(service_ref, name, max_size));
}

STATUS APIServiceProvider(const SERVICE_REF *service_ref, UBYTE *provider, UBYTE max_size)
{
    return (GetInstance<Api_4_0Mock>().APIServiceProvider(service_ref, provider, max_size));
}

STATUS APIServiceRef(UBYTE service_type, USHORT service_number, SERVICE_REF *service_ref)
{
    return (GetInstance<Api_4_0Mock>().APIServiceRef(service_type, service_number, service_ref));
}

STATUS APIServiceRefToPseudoCh(const SERVICE_REF *service_ref, USHORT *ch_no, TABLE_TYPE table)
{
    return (GetInstance<Api_4_0Mock>().APIServiceRefToPseudoCh(service_ref, ch_no, table));
}

STATUS APIServiceType(const SERVICE_REF *service_ref, UBYTE *service_type)
{
    return (GetInstance<Api_4_0Mock>().APIServiceType(service_ref, service_type));
}

STATUS APISet22KHzTone(const BOOLEAN b22KHzflag)
{
    return (GetInstance<Api_4_0Mock>().APISet22KHzTone(b22KHzflag));
}

STATUS APISet525LineCompStd(VIDEO_STANDARDS std)
{
    return (GetInstance<Api_4_0Mock>().APISet525LineCompStd(std));
}

STATUS APISet625LineCompStd(VIDEO_STANDARDS std)
{
    return (GetInstance<Api_4_0Mock>().APISet625LineCompStd(std));
}

STATUS APISetActiveIRUnit(UBYTE ir_unit)
{
    return (GetInstance<Api_4_0Mock>().APISetActiveIRUnit(ir_unit));
}

STATUS APISetAlarmCall(ULONG ticks)
{
    return (GetInstance<Api_4_0Mock>().APISetAlarmCall(ticks));
}

STATUS APISetAlternateLangCode(ALTERNATE_LANG_CODES *alt_lang_codes)
{
    return (GetInstance<Api_4_0Mock>().APISetAlternateLangCode(alt_lang_codes));
}

STATUS APISetAppExclusiveArea(OSD_WINDOW *app_exclusive_area)
{
    return (GetInstance<Api_4_0Mock>().APISetAppExclusiveArea(app_exclusive_area));
}

STATUS APISetAreaPalette(TAG area_tag, const OSDYUVCOLOUR *palette)
{
    return (GetInstance<Api_4_0Mock>().APISetAreaPalette(area_tag, palette));
}

STATUS APISetAspectRatioAndDisplayFormat(UBYTE video_out_group_id, DF_SETTINGS_TYPE df_type, TV_ASPECT_RATIOS aspect_ratio, DISPLAY_FORMAT display_format, DF_OVERRIDE_TYPE override_type)
{
    return (GetInstance<Api_4_0Mock>().APISetAspectRatioAndDisplayFormat(video_out_group_id, df_type, aspect_ratio, display_format, override_type));
}

STATUS APISetAudioPreference(AUDIO_PREFERENCE aud_preference)
{
    return (GetInstance<ApiSetMocks>().APISetAudioPreference(aud_preference));
}

STATUS APISetAudioPreferenceLanguage(LANG_PREF preference, ISO639 *lang)
{
    return (GetInstance<ApiSetMocks>().APISetAudioPreferenceLanguage(preference, lang));
}

STATUS APISetAudioRouting(AUDIO_ROUTING ar)
{
    return (GetInstance<ApiSetMocks>().APISetAudioRouting(ar));
}

STATUS APISetAVPortPrefVideoModes(AV_OUTPUT_PORT port, USHORT num_video_modes, const VIDEO_MODE *user_video_modes)
{
    return (GetInstance<ApiSetMocks>().APISetAVPortPrefVideoModes(port, num_video_modes, user_video_modes));
}

STATUS APISetAVPortResolution(AV_OUTPUT_PORT port, VIDEO_MODE mode)
{
    return (GetInstance<ApiSetMocks>().APISetAVPortResolution(port, mode));
}

STATUS APISetBackground(OSDYUVCOLOUR *colour_p)
{
    return (GetInstance<ApiSetMocks>().APISetBackground(colour_p));
}

STATUS APISetCaModemConfigure(MODEM_PARAMS *configuration,    TELEPHONE_NUMBERS *phone_nos)
{
    return (GetInstance<ApiSetMocks>().APISetCaModemConfigure(configuration, phone_nos));
}

STATUS APISetCompositeVideoOutput(CHANNEL_MODE channel_mode, UBYTE channel_number)
{
    return (GetInstance<ApiSetMocks>().APISetCompositeVideoOutput(channel_mode, channel_number));
}

STATUS APISetConfigLNBEx(UBYTE lnb_number, LNB_CONFIG_EX lnb_config_ex)
{
    return (GetInstance<ApiSetMocks>().APISetConfigLNBEx(lnb_number, lnb_config_ex));
}

STATUS APISetConstrainedImageSize(AV_OUTPUT_PORT port, USHORT horizontal, USHORT vertical)
{
    return (GetInstance<ApiSetMocks>().APISetConstrainedImageSize(port, horizontal, vertical));
}

STATUS APISetCoreConfigParam(CORE_CONFIG_PARAM param, TAG config_data)
{
    return (GetInstance<ApiSetMocks>().APISetCoreConfigParam(param, config_data));
}

STATUS APISetCountryAndRegion(COUNTRY_CODE country, UBYTE region)
{
    return (GetInstance<ApiSetMocks>().APISetCountryAndRegion(country, region));
}

STATUS APISetDefaultFreezeFrameMode(VIDEO_STOP_MODES mode)
{
    return (GetInstance<ApiSetMocks>().APISetDefaultFreezeFrameMode(mode));
}

STATUS APISetDefaultVolume(BYTE left_level,BYTE right_level)
{
    return (GetInstance<ApiSetMocks>().APISetDefaultVolume(left_level, right_level));
}

STATUS APISetDefLineStandard(DEF_LINE_STD def_standard)
{
    return (GetInstance<ApiSetMocks>().APISetDefLineStandard(def_standard));
}

STATUS APISetDeliveryType(DELIVERY_DESC *default_params,void *info)
{
    return (GetInstance<ApiSetMocks>().APISetDeliveryType(default_params, info));
}

STATUS APISetDigitalAudioDelay(DIGITAL_AUDIO_OUTPUT_TYPE output,USHORT audio_delay)
{
    return (GetInstance<ApiSetMocks>().APISetDigitalAudioDelay(output, audio_delay));
}

STATUS APISetDigitalAudioOutputPreference(DIGITAL_AUDIO_OUTPUT_TYPE audio_output ,DIGITAL_AUDIO_FORMAT_PREFERNCE audio_preference)
{
    return (GetInstance<ApiSetMocks>().APISetDigitalAudioOutputPreference(audio_output, audio_preference));
}

STATUS APISetDigitalMuteStatus(BOOLEAN digital_mute)
{
    return (GetInstance<ApiSetMocks>().APISetDigitalMuteStatus(digital_mute));
}

STATUS APISetDiSEqCSwitchMode(DISEQC_SWITCH_MODE diseqc_mode)
{
    return (GetInstance<ApiSetMocks>().APISetDiSEqCSwitchMode(diseqc_mode));
}

STATUS APISetDisplayType(TV_ASPECT_RATIOS display_type)
{
    return (GetInstance<ApiSetMocks>().APISetDisplayType(display_type));
}

STATUS APISetDolbyDigitalEnableStatus(DOLBYDIGITAL_STATUS dd_status)
{
    return (GetInstance<ApiSetMocks>().APISetDolbyDigitalEnableStatus(dd_status));
}

STATUS APISetDolbyDigitalOperationalMode(DOLBYDIGITAL_OPMODE dd_opmode)
{
    return (GetInstance<ApiSetMocks>().APISetDolbyDigitalOperationalMode(dd_opmode));
}

STATUS APISetDownloadWiFiParameters(WIFI_PARAMS *wifi_params)
{
    return (GetInstance<ApiSetMocks>().APISetDownloadWiFiParameters(wifi_params));
}

STATUS APISetEEDIDPreference(UBYTE  mode)
{
    return (GetInstance<ApiSetMocks>().APISetEEDIDPreference(mode));
}

STATUS APISetEmailIndicator(BOOLEAN on_off)
{
    return (GetInstance<ApiSetMocks>().APISetEmailIndicator(on_off));
}

STATUS APISetEventCallback(FP_SEND_CORE_EVENT_TO_APPLICATION fpEventCallbackFunction)
{
    return (GetInstance<ApiSetMocks>().APISetEventCallback(fpEventCallbackFunction));
}

STATUS APISetFrontEndTypes(FRONTEND_TYPE *frontend_type, UBYTE num_of_frontend_types)
{
    return (GetInstance<ApiSetMocks>().APISetFrontEndTypes(frontend_type, num_of_frontend_types));
}

STATUS APISetFrontPanelIndicator(UBYTE indicator, BOOLEAN on)
{
    return (GetInstance<ApiSetMocks>().APISetFrontPanelIndicator(indicator, on));
}

STATUS APISetHDCPCopyProtection(XCONNECTION xconnection, BOOLEAN enable_hdcp)
{
    return (GetInstance<ApiSetMocks>().APISetHDCPCopyProtection(xconnection, enable_hdcp));
}

STATUS APISetInputVideoWindowXt(UBYTE video_out_group_id, USHORT horz_ratio, USHORT vert_ratio, USHORT width_ratio, USHORT height_ratio)
{
    return (GetInstance<ApiSetMocks>().APISetInputVideoWindowXt(video_out_group_id, horz_ratio, vert_ratio, width_ratio, height_ratio));
}

STATUS APISetKeyRepeatPeriod(UBYTE hold_time, UBYTE repeat_period)
{
    return (GetInstance<ApiSetMocks>().APISetKeyRepeatPeriod(hold_time, repeat_period));
}

STATUS APISetLanguageTable(const UBYTE *const table[], const ISO639 *lang, USHORT len)
{
    return (GetInstance<ApiSetMocks>().APISetLanguageTable(table, lang, len));
}

STATUS APISetLineStandard(BOOLEAN allow_625, BOOLEAN allow_525)
{
    return (GetInstance<ApiSetMocks>().APISetLineStandard(allow_625, allow_525));
}

STATUS APISetLNBPower(UBYTE lnb_no, BOOLEAN lnb_power, POLARISATION_MODES polarisation_mode)
{
    return (GetInstance<ApiSetMocks>().APISetLNBPower(lnb_no, lnb_power, polarisation_mode));
}

STATUS APISetLocalTimeOffsetSeconds(LONG seconds)
{
    return (GetInstance<ApiSetMocks>().APISetLocalTimeOffsetSeconds(seconds));
}

STATUS APISetMarkerEvent(ULONG marker)
{
    return (GetInstance<ApiSetMocks>().APISetMarkerEvent(marker));
}

STATUS APISetMuteStatus(BOOLEAN mute)
{
    return (GetInstance<ApiSetMocks>().APISetMuteStatus(mute));
}

STATUS APISetNetworkId(USHORT network_id)
{
    return (GetInstance<ApiSetMocks>().APISetNetworkId(network_id));
}

STATUS APISetNetworkParameters(NETWORK_PARAMETERS net_params, INTERFACE_TYPE interface_type)
{
    return (GetInstance<ApiSetMocks>().APISetNetworkParameters(net_params, interface_type));
}

STATUS APISetNetworkSearchConfiguration(NETWORK_SEARCH_CONFIG *config)
{
    return (GetInstance<ApiSetMocks>().APISetNetworkSearchConfiguration(config));
}

STATUS APISetNetworkSearchTable(const USHORT table_entries, const DELIVERY_DESC *search_table)
{
    return (GetInstance<Api4_0Mock>().APISetNetworkSearchTable(table_entries, search_table));
}

STATUS APISetNumberOfTuners(FRONTEND_TYPE frontend_type, UBYTE num_of_tuners)
{
    return (GetInstance<Api4_0Mock>().APISetNumberOfTuners(frontend_type, num_of_tuners));
}

STATUS APISetOSDLanguage(const ISO639 *lang)
{
    return (GetInstance<Api4_0Mock>().APISetOSDLanguage(lang));
}

STATUS APISetOutputVideoWindowXt(UBYTE video_out_group_id, USHORT x, USHORT y, USHORT width, USHORT height)
{
    return (GetInstance<Api4_0Mock>().APISetOutputVideoWindowXt(video_out_group_id, x, y, width, height));
}

STATUS APISetPlayerSessionParameter(ULONG player_handle, ULONG session_handle, PLAYER_PARAMETER_TYPE parameter_type, PLAYER_PARAMETER *parameter)
{
    return (GetInstance<Api4_0Mock>().APISetPlayerSessionParameter(player_handle, session_handle, parameter_type, parameter));
}

STATUS APISetPosition(ULONG player_handle, ULONG session_handle, ULONG offset, UBYTE whence)
{
    return (GetInstance<Api4_0Mock>().APISetPosition(player_handle, session_handle, offset, whence));
}

STATUS APISetProvisionInformation(PROV_INFO_TYPE prov_info_type, PROVISION_INFORMATION  *provision_info)
{
    return (GetInstance<Api4_0Mock>().APISetProvisionInformation(prov_info_type, provision_info));
}

STATUS APISetSatCRUserBandConfigType(ULONG ub_set_used)
{
    return (GetInstance<Api4_0Mock>().APISetSatCRUserBandConfigType(ub_set_used));
}

STATUS APISetSatCRUserBandInfoEx(SATCR_USER_BAND_INFO_EX *info)
{
    return (GetInstance<Api4_0Mock>().APISetSatCRUserBandInfoEx(info));
}

STATUS APISetScartPin8(SCART_PIN8_LEVELS vcr_pin8_level, SCART_PIN8_LEVELS tv_pin8_level)
{
    return (GetInstance<Api4_0Mock>().APISetScartPin8(vcr_pin8_level, tv_pin8_level));
}

STATUS APISetScartVideoFormat(SCART_VIDEO_FORMATS vcr_video_format, SCART_VIDEO_FORMATS tv_video_format)
{
    return (GetInstance<Api4_0Mock>().APISetScartVideoFormat(vcr_video_format, tv_video_format));
}

STATUS APISetScreenOffset(SHORT horizontal, SHORT vertical)
{
    return (GetInstance<Api4_0Mock>().APISetScreenOffset(horizontal, vertical));
}

STATUS APISetSiCountryCode(COUNTRY_CODE country)
{
    return (GetInstance<Api4_0Mock>().APISetSiCountryCode(country));
}

STATUS APISetSiDefaultLang(ISO639 language)
{
    return (GetInstance<Api4_0Mock>().APISetSiDefaultLang(language));
}

STATUS APISetSiLang(ISO639 language)
{
    return (GetInstance<Api4_0Mock>().APISetSiLang(language));
}

STATUS APISetSntpConfig(SNTPC_CONFIG *server_details)
{
    return (GetInstance<Api4_0Mock>().APISetSntpConfig(server_details));
}

STATUS APISetSpeed(ULONG player_handle, ULONG session_handle, SHORT speed_numerator, USHORT speed_denominator, ULONG position)
{
    return (GetInstance<Api4_0Mock>().APISetSpeed(player_handle, session_handle, speed_numerator, speed_denominator, position));
}

STATUS APISetSTBOperatingMode(OPERATING_MODES mode, ULONG timer)
{
    return (GetInstance<Api4_0Mock>().APISetSTBOperatingMode(mode, timer));
}

STATUS APISetSubtitleFont(const FONT *font)
{
    return (GetInstance<Api4_0Mock>().APISetSubtitleFont(font));
}

STATUS APISetSubtitlePreferenceLanguageEx(LANG_PREF preference, ISO639 * lang, XCONNECTION xconnection, SUBTITLE_INFO * subtitle_info)
{
    return (GetInstance<Api4_0Mock>().APISetSubtitlePreferenceLanguageEx(preference, lang, xconnection, subtitle_info));
}

STATUS APISetSubtitleTypePreference(SUBTITLE_TYPE_PREF subtitle_type)
{
    return (GetInstance<Api4_0Mock>().APISetSubtitleTypePreference(subtitle_type));
}

STATUS APISetSubtitleUserPref(SUBTITLE_USER_PREF sub_user_pref, XCONNECTION xconnection)
{
    return (GetInstance<Api4_0Mock>().APISetSubtitleUserPref(sub_user_pref, xconnection));
}

STATUS APISetTablePID(TABLE_TYPE table_type, USHORT pid)
{
    return (GetInstance<Api4_0Mock>().APISetTablePID(table_type, pid));
}

STATUS APISetTSBufferInputThreshold(XCONNECTION xconnection, ULONG high_threshold, ULONG low_threshold)
{
    return (GetInstance<Api4_0Mock>().APISetTSBufferInputThreshold(xconnection, high_threshold, low_threshold));
}

STATUS APISetVolume(BYTE left_level,BYTE right_level)
{
    return (GetInstance<Api4_0Mock>().APISetVolume(left_level, right_level));
}

STATUS APIShowArea(TAG area_tag, BOOLEAN show)
{
    return (GetInstance<Api4_0Mock>().APIShowArea(area_tag, show));
}

INT APISprintf(UBYTE charset, UBYTE *dest, const UBYTE *format, ...)
{
    // For varargs, just forward the first two parameters for mocking
    return (GetInstance<Api4_0Mock>().APISprintf(charset, dest, format));
}

STATUS APIStartPlay(ULONG player_handle, ULONG session_handle, GENERIC_EVENT_REF ev_ref, UBYTE *contentLocation, USHORT contentLocation_len,   ULONG start_position, ULONG stop_position, SHORT speed_num, USHORT speed_den, PLAY_PARAMS *play_params)
{
    return (GetInstance<Api4_0Mock>().APIStartPlay(player_handle, session_handle, ev_ref, contentLocation, contentLocation_len, start_position, stop_position, speed_num, speed_den, play_params));
}

STATUS APIStartPlayerSession(ULONG player_handle, ULONG session_handle)
{
    return (GetInstance<Api4_0Mock>().APIStartPlayerSession(player_handle, session_handle));
}

STATUS APIStartTuningMonitoring(const TUNING_MONITORING_INFO* tuning_mon_info, XCONNECTION* xconnection)
{
    return (GetInstance<Api4_0Mock>().APIStartTuningMonitoring(tuning_mon_info, xconnection));
}

STATUS APIStartVideoDecoding(XCONNECTION xconnection)
{
    return (GetInstance<Api4_0Mock>().APIStartVideoDecoding(xconnection));
}

STATUS APIStopPlay(ULONG player_handle, ULONG session_handle)
{
    return (GetInstance<Api4_0Mock>().APIStopPlay(player_handle, session_handle));
}

STATUS APIStopVideoDecoding(VIDEO_STOP_MODES mode, XCONNECTION xconnection)
{
    return (GetInstance<Api4_0Mock>().APIStopVideoDecoding(mode, xconnection));
}

STATUS APIStoreDiagErrorInfo(DIAG_ERROR_TYPE error_type, DIAG_ERROR_INFO * error_info, UBYTE size)
{
    return (GetInstance<Api4_0Mock>().APIStoreDiagErrorInfo(error_type, error_info, size));
}

STATUS APIStrCat(UBYTE *dest, const UBYTE *src)
{
    return (GetInstance<Api4_0Mock>().APIStrCat(dest, src));
}

STATUS APIStrCmp(const UBYTE *string1, const UBYTE *string2, BOOLEAN *same)
{
    return (GetInstance<Api4_0Mock>().APIStrCmp(string1, string2, same));
}

STATUS* APIStrCpy(UBYTE *dest, const UBYTE *src)
{
    return (GetInstance<Api4_0Mock>().APIStrCpy(dest, src));
}

STATUS APISwapContextComponents(CONTEXT_ID context_a, CONTEXT_ID context_b)
{
    return (GetInstance<Api4_0Mock>().APISwapContextComponents(context_a, context_b));
}

STATUS APITriggerStreamRefresh(COMPONENT_TYPE component_type)
{
    return (GetInstance<Api4_0Mock>().APITriggerStreamRefresh(component_type));
}

unsigned int APIUnRegisterGXFKeyEvents(void)
{
    return (GetInstance<Api4_0Mock>().APIUnRegisterGXFKeyEvents());
}

STATUS APIUpdateAudioEncodingFormat(ULONG encoding_format)
{
    return (GetInstance<Api4_0Mock>().APIUpdateAudioEncodingFormat(encoding_format));
}

STATUS APIUpdateContext(CONTEXT_ID context_id, CONTEXT *context, ULONG context_type_mask)
{
    return (GetInstance<Api4_0Mock>().APIUpdateContext(context_id, context, context_type_mask));
}

STATUS APIUpdateHDMIHotplugStatus(BOOLEAN hotplug_status)
{
    return (GetInstance<Api4_0Mock>().APIUpdateHDMIHotplugStatus(hotplug_status));
}

STATUS APIUpdateSoftwareDownloadInfo(W_DWLD_ACTION action, void * p_action_data)
{
    return (GetInstance<Api4_0Mock>().APIUpdateSoftwareDownloadInfo(action, p_action_data));
}

STATUS APIWifiGetParam(UBYTE device_number, WIFI_GET_PARAM_TYPE get_param_type, WIFI_GET_PARAM *get_param)
{
    return (GetInstance<Api4_0Mock>().APIWifiGetParam(device_number, get_param_type, get_param));
}

STATUS APIWifiPerformOperation(UBYTE device_number, WIFI_OPERATION_TYPE operation_type, WIFI_OPERATION_PARAM *operation_param)
{
    return (GetInstance<Api4_0Mock>().APIWifiPerformOperation(device_number, operation_type, operation_param));
}

STATUS APIWifiSetParam(UBYTE device_number, WIFI_SET_PARAM_TYPE set_param_type, WIFI_SET_PARAM *set_param)
{
    return (GetInstance<Api4_0Mock>().APIWifiSetParam(device_number, set_param_type, set_param));
}

STATUS APIWriteNVRAM(NVRAM_AREA_TYPE nvram_area_type, USHORT addr, USHORT data_length, void *data_addr)
{
    return (GetInstance<Api4_0Mock>().APIWriteNVRAM(nvram_area_type, addr, data_length, data_addr));
}

STATUS APIXLocatorEventMake(XBOOL valid_event_id, const DVB_EVENT_REF *p_dvb_event_ref, XLOCATOR_EVENT *p_xloc_event)
{
    return (GetInstance<Api4_0Mock>().APIXLocatorEventMake(valid_event_id, p_dvb_event_ref, p_xloc_event));
}

STATUS APIXSwitchSystemModeApp()
{
    return (GetInstance<Api4_0Mock>().APIXSwitchSystemModeApp());
}

STATUS APIXSwitchSystemModeExternal()
{
    return (GetInstance<Api4_0Mock>().APIXSwitchSystemModeExternal());
}

STATUS XCGetCoreConnection (XCONNECTION xconnection, CORE_CONNECTION **pccon)
{
    return GetInstance<Core_4_0_Mock>().XCGetCoreConnection(xconnection, pccon);
}
XC_DECODER_CONSUMER dec_cons;
XC_DECODER_CONSUMER *XCGetDecoderConsumer(CORE_CONNECTION *pcc)
{
    return GetInstance<Core_4_0_Mock>().XCGetDecoderConsumer(*pcc);
}

BOOLEAN GetCurrentServiceId(CORE_CONNECTION *pcc, USHORT *service_id)
{
    return GetInstance<Core_4_0_Mock>().GetCurrentServiceId(pcc, service_id);
}

void MockUpdatePid(MODULE *self, USHORT service_id)
{
    GetInstance<Core_4_0_Mock>().UpdatePid(self,service_id);
}
void InitSVMVideoModule(void)
{
    GetInstance<Core_4_0_Mock>().InitSVMVideoModule();
}
void InitSVMAudioModule(void)
{
    GetInstance<Core_4_0_Mock>().InitSVMAudioModule();
}
void InitSVMLowSpdModule(void)
{
    GetInstance<Core_4_0_Mock>().InitSVMLowSpdModule();
}
void InitSVMSubtitleModule(void)
{
    GetInstance<Core_4_0_Mock>().InitSVMSubtitleModule();
}
void InitSVMTeletextModule(void)
{
    GetInstance<Core_4_0_Mock>().InitSVMTeletextModule();
}
void InitSVMDsmccModule(void)
{
    GetInstance<Core_4_0_Mock>().InitSVMDsmccModule();
}
void InitSVMNDSPrivateTriggerModule(void)
{
    GetInstance<Core_4_0_Mock>().InitSVMNDSPrivateTriggerModule();
}
MODULE * GetSVMVideoModule (UBYTE module_indx)
{
    return(GetInstance<Core_4_0_Mock>().GetSVMVideoModule(module_indx));
}
MODULE * GetSVMAudioModule (UBYTE module_indx)
{
    return(GetInstance<Core_4_0_Mock>().GetSVMAudioModule(module_indx));
}
MODULE* GetSVMLowSpdModule (UBYTE module_indx)
{
    return(GetInstance<Core_4_0_Mock>().GetSVMLowSpdModule(module_indx));
}
MODULE * GetSVMSubtitleModule (UBYTE module_indx)
{
    return(GetInstance<Core_4_0_Mock>().GetSVMSubtitleModule(module_indx));
}
MODULE * GetSVMTeletextModule (UBYTE module_indx)
{
    return(GetInstance<Core_4_0_Mock>().GetSVMTeletextModule(module_indx));
}
MODULE *GetSVMDsmccModule (UBYTE module_indx)
{
    return(GetInstance<Core_4_0_Mock>().GetSVMDsmccModule(module_indx));
}
MODULE * GetSVMNDSPrivateTriggerModule (UBYTE module_indx)
{
    return(GetInstance<Core_4_0_Mock>().GetSVMNDSPrivateTriggerModule(module_indx));
}
void ConvertDeviceTypeToSpecficConsType(CORE_DEVICE_CLASS *dev_class, CONSUMER_DEV_TYPE *cons_dev_type)
{
    GetInstance<Core_4_0_Mock>().ConvertDeviceTypeToSpecficConsType(dev_class, cons_dev_type);
}
USHORT XCGetServiceId(CORE_CONNECTION *pcc)
{
    return(GetInstance<Core_4_0_Mock>().XCGetServiceId(pcc));
}
STATUS ExtractStreamTypeFromPid(USHORT service_id, UBYTE *stream_type, UBYTE *aac_type_byte, UBYTE *ac3_desc_type, USHORT es_pid, XCONNECTION xconnection)
{
    return(GetInstance<Core_4_0_Mock>().ExtractStreamTypeFromPid(service_id, stream_type, aac_type_byte, ac3_desc_type, es_pid, xconnection));
}
BOOLEAN XCIsNWFilePlaybackXConnection (XCONNECTION xconnection)
{
    return(GetInstance<Core_4_0_Mock>().XCIsNWFilePlaybackXConnection (xconnection));
}
BOOLEAN IsNWFilePbkPMTUpdated(XCONNECTION xconnection)
{
    return(GetInstance<Core_4_0_Mock>().IsNWFilePbkPMTUpdated(xconnection));
}
BOOLEAN IsNWFilePlaybackCodecChangeDetected(XCONNECTION xconnection)
{
    return(GetInstance<Core_4_0_Mock>().IsNWFilePlaybackCodecChangeDetected(xconnection));
}
STATUS XCGetLock(void)
{
    return(GetInstance<Core_4_0_Mock>().XCGetLock());
}
STATUS XCFreeLock()
{
    return(GetInstance<Core_4_0_Mock>().XCFreeLock());
}
BOOLEAN GetDigitalAudioInterfaceCapab(void)
{
    return(GetInstance<Core_4_0_Mock>().GetDigitalAudioInterfaceCapab());
}
void GetAudioPortInfo(DIGITAL_AUDIO_OUTPUT_TYPE output_type,DIGITAL_AUDIO_PORT_INFO *audio_port_info)
{
    GetInstance<Core_4_0_Mock>().GetAudioPortInfo(output_type, audio_port_info);
}
HDI_STATUS HDISetDigitalAudioSourceXt(DEVICE_NO decoder, DIGITAL_AUDIO_OUTPUT output, DIGITAL_AUDIO_SOURCES source)
{
    return(GetInstance<Core_4_0_Mock>().HDISetDigitalAudioSourceXt(decoder, output, source));
}
void SetAudioPortInfo(DIGITAL_AUDIO_PORT_INFO port_info)
{
    GetInstance<Core_4_0_Mock>().SetAudioPortInfo(port_info);
}
IEC958_SUPPORT GetIEC958Support(void)
{
    return(GetInstance<Core_4_0_Mock>().GetIEC958Support());
}
void GetIEC958AudioSourceResult(DIGITAL_AUDIO_SOURCES *audio_result)
{
    GetInstance<Core_4_0_Mock>().GetIEC958AudioSourceResult(audio_result);
}
HDI_STATUS HDISetIEC958AudioSourceXt(DEVICE_NO decoder, DIGITAL_AUDIO_SOURCES source)
{
    return(GetInstance<Core_4_0_Mock>().HDISetIEC958AudioSourceXt(decoder,source));
}
BOOLEAN IsClearPidSupported(DEVICE_NO device_no)
{
    return(GetInstance<Core_4_0_Mock>().IsClearPidSupported(device_no));
}
XCONNID GetXconnIdForAbrVod(void)
{
    return(GetInstance<Core_4_0_Mock>().GetXconnIdForAbrVod());
}
HDI_STATUS HDIDisablePcrRecoveryXt(DEVICE_NO demux_device)
{
    return(GetInstance<Core_4_0_Mock>().HDIDisablePcrRecoveryXt(demux_device));
}
STATUS SetConsumerPids (DEVICE_NO device_no, XCONNECTION xconnection, UBYTE num_components, ESDESC *es_desc)
{
    return(GetInstance<Core_4_0_Mock>().SetConsumerPids (device_no, xconnection, num_components, es_desc));
}
STATUS TimerClearTimerEx (UBYTE source_id, ULONG timer_id)
{
    return(GetInstance<Core_4_0_Mock>().TimerClearTimerEx(source_id, timer_id));
}
void ParsePMTForAudioComponents( UBYTE *section_data, AUDIO_COMPONENT_IN_PMT *audio_info_in_pmt, UBYTE* total_num_audio_in_pmt, UBYTE max_num_audios )
{
    GetInstance<Core_4_0_Mock>().ParsePMTForAudioComponents(section_data, audio_info_in_pmt, total_num_audio_in_pmt, max_num_audios );
}
AUDIO_PREFERENCE GetAudioTypePreference(void)
{
    return(GetInstance<Core_4_0_Mock>().GetAudioTypePreference());
}
DOLBYDIGITAL_STATUS GetDolbyDigitalEnableStatus(void)
{
    return(GetInstance<Core_4_0_Mock>().GetDolbyDigitalEnableStatus());
}
STATUS XCGetPmtContext(XCONNECTION xconnection, XC_PMT_TABLE_ACCESS *pmt_context)
{
    return(GetInstance<Core_4_0_Mock>().XCGetPmtContext(xconnection,pmt_context));
}
void CheckAndStopAudioFilePlay(void)
{
    GetInstance<Core_4_0_Mock>().CheckAndStopAudioFilePlay();
}
SERVICE_CONTROL_STATUS ServiceControlState(CORE_CONNECTION *pcc)
{
    return(GetInstance<Core_4_0_Mock>().ServiceControlState(pcc));
}
UBYTE OSGetTaskID (void)
{
    return(GetInstance<Core_4_0_Mock>().OSGetTaskID());
}
STATUS TimerSetTimerEx(ULONG *timer_id, ULONG delay, OS_EVENT *pevent,
                      UBYTE dest_id, UBYTE source_id, ULONG msg_ev )
{
    return(GetInstance<Core_4_0_Mock>().TimerSetTimerEx(timer_id, delay, pevent, dest_id, source_id, msg_ev));
}
int CA_DisableService(TAG connection)
{
    return(GetInstance<Core_4_0_Mock>().CA_DisableService(connection));
}
STATUS CONTEXT_GetContextByXconnection(XCONNECTION xconn, CONTEXT **pcontext)
{
    return(GetInstance<Core_4_0_Mock>().CONTEXT_GetContextByXconnection(xconn, pcontext));
}
BOOLEAN IsModuleEnabled(MODULE *module, CONTEXT *context)
{
    return(GetInstance<Core_4_0_Mock>().IsModuleEnabled(module, context));
}
XCONNID GetXconnIdForStreamFromVerticalDevice(void)
{
    return(GetInstance<Core_4_0_Mock>().GetXconnIdForStreamFromVerticalDevice());
}
STATUS ExtractPcrPid(USHORT service_id, USHORT *pcr_pid, XCONNECTION xconnection)
{
    return(GetInstance<Core_4_0_Mock>().ExtractPcrPid(service_id, pcr_pid, xconnection));
}
HDI_STATUS HDIEnablePcrRecoveryXt(DEVICE_NO demux_device)
{
    return(GetInstance<Core_4_0_Mock>().HDIEnablePcrRecoveryXt(demux_device));
}
void UpdateNWFilePlaybackCodecChangeFlag(XCONNECTION xconnection, BOOLEAN flag)
{
    GetInstance<Core_4_0_Mock>().UpdateNWFilePlaybackCodecChangeFlag(xconnection, flag);
}
void GetCurrentServiceRef(CORE_CONNECTION *pcc, SERVICE_REF *service_ref)
{
    GetInstance<Core_4_0_Mock>().GetCurrentServiceRef(pcc, service_ref);
}
void ConvertXLocatorToDVB(const XLOCATOR_EVENT *event_ref, DVB_EVENT_REF *dvb_event_ref)
{
    GetInstance<Core_4_0_Mock>().ConvertXLocatorToDVB(event_ref, dvb_event_ref);
}
OS_STATUS OSQEasyPostDlyLoop(void *payload, UBYTE payload_size, OS_EVENT *pevent, UBYTE source_id, UBYTE dest_id, ULONG msg_ev, USHORT delay, USHORT attempts)
{
    return(GetInstance<Core_4_0_Mock>().OSQEasyPostDlyLoop(payload, payload_size, pevent, source_id, dest_id, msg_ev, delay, attempts));
}
STATUS AMSMGR_GenerateStreamStatus (USHORT es_pid, PL_COMPONENT_STATUS *payload)
{
    return(GetInstance<Core_4_0_Mock>().AMSMGR_GenerateStreamStatus (es_pid, payload));
}
STATUS SearchPmtForCurrentAudioInfo( XCONNECTION xconnection, USHORT current_es_pid,
                                     ISO639 current_lang, CURRENT_AUDIO_INFO *audio_info, USHORT service_id )
{
    return(GetInstance<Core_4_0_Mock>().SearchPmtForCurrentAudioInfo( xconnection, current_es_pid, current_lang, audio_info, service_id ));
}
STATUS GetAudioPref(LANG_PREF preference, ISO639 *lang)
{
    return(GetInstance<Core_4_0_Mock>().GetAudioPref(preference, lang));
}
STATUS GetSubtitlesPref(LANG_PREF preference,ISO639 *lang)
{
    return(GetInstance<Core_4_0_Mock>().GetSubtitlesPref(preference, lang));
}
STATUS ExtractComponentType(USHORT service_id, UBYTE component_tag,
                            COMPONENT_TYPE *component_type, XCONNECTION xconnection)
{
    return(GetInstance<Core_4_0_Mock>().ExtractComponentType(service_id, component_tag, component_type, xconnection));
}
STATUS ExtractSelectedComponentInfo( USHORT service_id, XCONNECTION xconnection,
                                     SELECTED_COMPONENT_INFO *comp_info)
{
    return(GetInstance<Core_4_0_Mock>().ExtractSelectedComponentInfo(service_id, xconnection, comp_info));
}
STATUS ActionEnableCaService(void *payload)
{
    return(GetInstance<Core_4_0_Mock>().ActionEnableCaService(payload));
}
OS_STATUS OSQEasyPost (void *payload, UBYTE payload_size, OS_EVENT *pevent,
                    UBYTE source_id, UBYTE dest_id, ULONG msg_ev)
{
    return(GetInstance<Core_4_0_Mock>().OSQEasyPost(payload, payload_size, pevent, source_id, dest_id, msg_ev));
}
STATUS RESGetConsumerClass(CORE_DEVICE_TYPE cons_type, CONSUMER_CLASS **cons_class)
{
    return(GetInstance<Core_4_0_Mock>().RESGetConsumerClass(cons_type, cons_class));
}
HDI_STATUS HDISetAudioRouting(AUDIO_ROUTING routing_mode)
{
    return(GetInstance<Core_4_0_Mock>().HDISetAudioRouting(routing_mode));
}
BOOLEAN isAlternateLanguageMatched(ULONG preflang, ULONG isolang)
{
    return(GetInstance<Core_4_0_Mock>().isAlternateLanguageMatched(preflang,isolang));
}
BOOLEAN GetDolbyDigitalDecoderSupport(void)
{
    return(GetInstance<Core_4_0_Mock>().GetDolbyDigitalDecoderSupport());
}
DOLBYDIGITAL_OPMODE GetDolbyDigitalOperationalMode (void)
{
    return(GetInstance<Core_4_0_Mock>().GetDolbyDigitalOperationalMode());
}
HDI_STATUS HDISetDolbyDigitalOpMode(DOLBY_OP_MODE mode)
{
    return(GetInstance<Core_4_0_Mock>().HDISetDolbyDigitalOpMode(mode));
}
void GetIEC958OutputPref(IEC958_OUTPUT_PREF* iec958Pref)
{
    GetInstance<Core_4_0_Mock>().GetIEC958OutputPref(iec958Pref);
}
void SetIEC958AudioSourceResult(DIGITAL_AUDIO_SOURCES audio_result)
{
    GetInstance<Core_4_0_Mock>().SetIEC958AudioSourceResult(audio_result);
}
STATUS XCGetXconnType(XCONNECTION xconnection, XCONNTYPE * xconn_type)
{
    return(GetInstance<Core_4_0_Mock>().XCGetXconnType(xconnection, xconn_type));
}
STATUS XCGetDefaultContextPcc(CORE_CONNECTION **pccon)
{
    return(GetInstance<Core_4_0_Mock>().XCGetDefaultContextPcc(pccon));
}
HDI_STATUS HDISHIM_SetDigitalAudioOutputPreference(DEVICE_NO decoder,DIGITAL_AUDIO_OUTPUT output_device ,DIGITAL_AUDIO_USER_PREFERNCE output_preference)
{
    return GetInstance<Core_4_0_Mock>().HDISHIM_SetDigitalAudioOutputPreference(decoder,output_device,output_preference);
}
BOOLEAN IsAllMediaDevicesClosed(void)
{
    return(GetInstance<Core_4_0_Mock>().IsAllMediaDevicesClosed());
}
XCONNECTION XCGetAudioDecoderXconnection(void)
{
    return(GetInstance<Core_4_0_Mock>().XCGetAudioDecoderXconnection());
}
HDI_STATUS HDIStopAudioXt(DEVICE_NO decoder)
{
    return(GetInstance<Core_4_0_Mock>().HDIStopAudioXt(decoder));
}
HDI_STATUS HDIStartAudioXt(DEVICE_NO decoder)
{
    return(GetInstance<Core_4_0_Mock>().HDIStartAudioXt(decoder));
}
HDI_STATUS HDIReleaseAudioResources(XCONNECTION xconn, BOOLEAN ms_audio_stop_needed, BOOLEAN *is_ms_audio_stop_done)
{
    return(GetInstance<Core_4_0_Mock>().HDIReleaseAudioResources(xconn, ms_audio_stop_needed, is_ms_audio_stop_done));
}
HDI_STATUS HDIReaquireAudioResources(XCONNECTION xconn, BOOLEAN ms_audio_start_needed)
{
    return(GetInstance<Core_4_0_Mock>().HDIReaquireAudioResources(xconn, ms_audio_start_needed));
}
void MockDisablePid(MODULE *self)
{
    GetInstance<Core_4_0_Mock>().DisablePid(self);
}
STATUS CONTEXT_HandlePendingSwap(void)
{
    GetInstance<Core_4_0_Mock>().CONTEXT_HandlePendingSwap();
}
}
