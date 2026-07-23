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
 * casmCommonMock.cpp
 * ============================
 *
 * @Author - GitHub CoPilot
 * @Created date - 24-06-2025
 *
 * @brief This file contains the Mock Class and Test class for GTest L2 Test cases
    for casm APIs. it uses Unique class object to handle C to CPP call transition.
 */

#include "casmCommonMock.h"

extern "C"
{
/* Mocks of casm apicaprv.h file*/
GCA_STATUS APICaRegisterCallback(CA_EVENT_CALLBACK callback)
{
    return (GetInstance<casmCommonMock>().APICaRegisterCallback(callback));
}

GCA_STATUS APICaUnRegisterCallback(CA_EVENT_CALLBACK callback)
{
    return (GetInstance<casmCommonMock>().APICaUnRegisterCallback(callback));
}

GCA_STATUS APIGetCardInfo(CA_EVENT_INFO_CARD_INFO *card_info)
{
    return (GetInstance<casmCommonMock>().APIGetCardInfo(card_info));
}

GCA_STATUS APICaRegionGetProperties(UBYTE *num_of_region_blocks, UBYTE *individual_block_lengths)
{
    return (GetInstance<casmCommonMock>().APICaRegionGetProperties(num_of_region_blocks, individual_block_lengths));
}

GCA_STATUS APICaRegionBlockRead(UBYTE region_block, UBYTE *region_data)
{
    return (GetInstance<casmCommonMock>().APICaRegionBlockRead(region_block, region_data));
}

GCA_STATUS APICaLanguageSetCurrent(CA_ISO639 *ca_ird_language)
{
    return (GetInstance<casmCommonMock>().APICaLanguageSetCurrent(ca_ird_language));
}

GCA_STATUS APICaLanguageGetCurrent(CA_ISO639 *ca_ird_language)
{
    return (GetInstance<casmCommonMock>().APICaLanguageGetCurrent(ca_ird_language));
}

GCA_STATUS APICaCustomerIdSet(USHORT customer_id)
{
    return (GetInstance<casmCommonMock>().APICaCustomerIdSet(customer_id));
}

GCA_STATUS APICaUserSetIndividualSpendingLimit(UBYTE user_id, CA_PRICE *individual)
{
    return (GetInstance<casmCommonMock>().APICaUserSetIndividualSpendingLimit(user_id, individual));
}

GCA_STATUS APICaUserGetIndividualSpendingLimit(UBYTE user_id, CA_DATA *individual)
{
    return (GetInstance<casmCommonMock>().APICaUserGetIndividualSpendingLimit(user_id, individual));
}

GCA_STATUS APICaUserSetCumulativeSpendingLimit(UBYTE user_id, CA_PRICE *cumulative, UBYTE *user_pin, UBYTE pin_len)
{
    return (GetInstance<casmCommonMock>().APICaUserSetCumulativeSpendingLimit(user_id, cumulative, user_pin, pin_len));
}

GCA_STATUS APICaUserGetCumulativeSpendingLimit(UBYTE user_id, CA_DATA *cumulative, UBYTE *user_pin, UBYTE pin_len)
{
    return (GetInstance<casmCommonMock>().APICaUserGetCumulativeSpendingLimit(user_id, cumulative, user_pin, pin_len));
}

GCA_STATUS APICaDiagnosticGetData(UBYTE *diag_data, USHORT *card_sw_version)
{
    return (GetInstance<casmCommonMock>().APICaDiagnosticGetData(diag_data, card_sw_version));
}

GCA_STATUS APICaProximityDiagnosticGetData(PROXIMITY_DIAGNOSTICS_DATA* diag_data)
{
    return (GetInstance<casmCommonMock>().APICaProximityDiagnosticGetData(diag_data));
}

GCA_STATUS APICaGetMasterCardIDAndCheckDigit(ULONG * masterCardID, USHORT * checkdigit)
{
    return (GetInstance<casmCommonMock>().APICaGetMasterCardIDAndCheckDigit(masterCardID, checkdigit));
}

GCA_STATUS APICaEmailLockDB(void)
{
    return (GetInstance<casmCommonMock>().APICaEmailLockDB());
}

GCA_STATUS APICaEmailUnlockDB(void)
{
    return (GetInstance<casmCommonMock>().APICaEmailUnlockDB());
}

GCA_STATUS APICaEmailGetNumMsgs(UBYTE *num_unread_email, UBYTE *total_num_email)
{
    return (GetInstance<casmCommonMock>().APICaEmailGetNumMsgs(num_unread_email, total_num_email));
}

GCA_STATUS APICaEmailGetProperties(UBYTE message_index, CA_EMAIL_RECORD *email_record)
{
    return (GetInstance<casmCommonMock>().APICaEmailGetProperties(message_index, email_record));
}

GCA_STATUS APICaEmailDelete(USHORT email_id)
{
    return (GetInstance<casmCommonMock>().APICaEmailDelete(email_id));
}

GCA_STATUS APICaEmailMarkAsRead(USHORT email_id)
{
    return (GetInstance<casmCommonMock>().APICaEmailMarkAsRead(email_id));
}

GCA_STATUS APICaChainCard(void)
{
    return (GetInstance<casmCommonMock>().APICaChainCard());
}

GCA_STATUS APICaKeepAliveResponse(ULONG request_id)
{
    return (GetInstance<casmCommonMock>().APICaKeepAliveResponse(request_id));
}

GCA_STATUS APIVGVDiagnosticGetData(ULONG *diagStrlen, UBYTE *diagStr,ULONG vgv_diag_prop)
{
    return (GetInstance<casmCommonMock>().APIVGVDiagnosticGetData(diagStrlen, diagStr, vgv_diag_prop));
}

/* Mocks of casm apicagen.h file*/
GCA_STATUS APICaEventStatusDisable(void)
{
    return (GetInstance<casmCommonMock>().APICaEventStatusDisable());
}

GCA_STATUS APICaEventStatusEnable(void)
{
    return (GetInstance<casmCommonMock>().APICaEventStatusEnable());
}

GCA_STATUS APICaEventFreezePurchaseOffer(const DVB_EVENT_REF *event_ref, BOOLEAN freeze)
{
    return (GetInstance<casmCommonMock>().APICaEventFreezePurchaseOffer(event_ref, freeze));
}

GCA_STATUS APICaEventEnquiry(const DVB_EVENT_REF *event_ref)
{
    return (GetInstance<casmCommonMock>().APICaEventEnquiry(event_ref));
}

GCA_STATUS APICaContentEnquiry(TAG xconnection, const DVB_EVENT_REF* event_ref, UBYTE* purchase_bundle)
{
    return (GetInstance<casmCommonMock>().APICaContentEnquiry(xconnection, event_ref, purchase_bundle));
}

GCA_STATUS APICaEventGetFirstPurchaseOptionByType(const DVB_EVENT_REF *event_ref, TAG *option_tag, UBYTE *type, UBYTE *status, CA_DATA *price, ULONG *problem, UBYTE extra_info_type, void *extra_info)
{
    return (GetInstance<casmCommonMock>().APICaEventGetFirstPurchaseOptionByType(event_ref, option_tag, type, status, price, problem, extra_info_type, extra_info));
}

GCA_STATUS APICaEventGetFirstPurchaseOptionByTypeEx(const DVB_EVENT_REF *event_ref, TAG *option_tag, UBYTE *type, UBYTE *status, CA_DATA *price, UBYTE extra_info_type, void *extra_info)
{
    return (GetInstance<casmCommonMock>().APICaEventGetFirstPurchaseOptionByTypeEx(event_ref, option_tag, type, status, price, extra_info_type, extra_info));
}

GCA_STATUS APICaEventGetNextPurchaseOptionEx(const DVB_EVENT_REF *event_ref, TAG *option_tag, UBYTE *type, UBYTE *status, CA_DATA *price, ULONG *problem, void *extra_info)
{
    return (GetInstance<casmCommonMock>().APICaEventGetNextPurchaseOptionEx(event_ref, option_tag, type, status, price, problem, extra_info));
}

GCA_STATUS APICaEventGetNextPurchaseOptionByType(const DVB_EVENT_REF *event_ref, TAG *option_tag, UBYTE *type, UBYTE *status, CA_DATA *price, ULONG *problem, UBYTE extra_info_type, void *extra_info)
{
    return (GetInstance<casmCommonMock>().APICaEventGetNextPurchaseOptionByType(event_ref, option_tag, type, status, price, problem, extra_info_type, extra_info));
}

GCA_STATUS APICaEventGetNextPurchaseOptionByTypeEx(const DVB_EVENT_REF *event_ref, TAG *option_tag, UBYTE *type, UBYTE *status, CA_DATA *price, UBYTE extra_info_type, void *extra_info)
{
    return (GetInstance<casmCommonMock>().APICaEventGetNextPurchaseOptionByTypeEx(event_ref, option_tag, type, status, price, extra_info_type, extra_info));
}

GCA_STATUS APICaEventPurchase(const DVB_EVENT_REF *event_ref, TAG option_tag, TAG *account_tag, ULONG *problem, void *extra_info)
{
    return (GetInstance<casmCommonMock>().APICaEventPurchase(event_ref, option_tag, account_tag, problem, extra_info));
}

GCA_STATUS APICaGetCaApiVersion(USHORT *ca_version)
{
    return (GetInstance<casmCommonMock>().APICaGetCaApiVersion(ca_version));
}

GCA_STATUS APICaUserDisableRestrictions(void)
{
    return (GetInstance<casmCommonMock>().APICaUserDisableRestrictions());
}

GCA_STATUS APICaUserGetParentalRating(UBYTE user_id, UBYTE *param_value)
{
    return (GetInstance<casmCommonMock>().APICaUserGetParentalRating(user_id, param_value));
}

GCA_STATUS APICaEventPurchaseEx(const DVB_EVENT_REF *event_ref, TAG option_tag, CA_PURCHASE_INFO *ca_purchase_data)
{
    return (GetInstance<casmCommonMock>().APICaEventPurchaseEx(event_ref, option_tag, ca_purchase_data));
}

GCA_STATUS APICaActionRequestPurchaseData(CA_PURCHASE_DATA_REQ *purchase_req)
{
    return (GetInstance<casmCommonMock>().APICaActionRequestPurchaseData(purchase_req));
}

GCA_STATUS APICaGetPurchaseHistory(PURCHASE_HISTORY_REQUEST *history_request, ULONG *history_handle)
{
    return (GetInstance<casmCommonMock>().APICaGetPurchaseHistory(history_request, history_handle));
}

GCA_STATUS APICaGetPurchaseHistoryData(ULONG history_handle, UBYTE *buffer, ULONG *purchase_history_buffer_size)
{
    return (GetInstance<casmCommonMock>().APICaGetPurchaseHistoryData(history_handle, buffer, purchase_history_buffer_size));
}

GCA_STATUS APICaEventCancelPurchase(TAG account_tag)
{
    return (GetInstance<casmCommonMock>().APICaEventCancelPurchase(account_tag));
}

GCA_STATUS APICaEventReadAccountSlotByTag(UBYTE account_slot_type, TAG account_tag, void *account_slot_data, void *extra_info)
{
    return (GetInstance<casmCommonMock>().APICaEventReadAccountSlotByTag(account_slot_type, account_tag, account_slot_data, extra_info));
}

GCA_STATUS APICaReadCardSlot(UBYTE account_slot_type, TAG account_tag, void *account_slot_data, UBYTE extra_info_type, void *extra_info)
{
    return (GetInstance<casmCommonMock>().APICaReadCardSlot(account_slot_type, account_tag, account_slot_data, extra_info_type, extra_info));
}

GCA_STATUS APICaUserGetNumberSupported(UBYTE *number_users)
{
    return (GetInstance<casmCommonMock>().APICaUserGetNumberSupported(number_users));
}

GCA_STATUS APICaUserLogOn(UBYTE user_id, UBYTE *password, UBYTE password_length)
{
    return (GetInstance<casmCommonMock>().APICaUserLogOn(user_id, password, password_length));
}

GCA_STATUS APICaUserLogOff(void)
{
    return (GetInstance<casmCommonMock>().APICaUserLogOff());
}

GCA_STATUS APICaUserSetPassword(UBYTE user_id, UBYTE *password, UBYTE password_length)
{
    return (GetInstance<casmCommonMock>().APICaUserSetPassword(user_id, password, password_length));
}

GCA_STATUS APICaUserSetPasswordWithMasterPin(UBYTE user_id, UBYTE *password, UBYTE password_length, UBYTE *magic_pin, UBYTE magic_pin_len)
{
    return (GetInstance<casmCommonMock>().APICaUserSetPasswordWithMasterPin(user_id, password, password_length, magic_pin, magic_pin_len));
}

GCA_STATUS APICaUserVerifyPassword(UBYTE user_id, UBYTE *password, UBYTE password_length)
{
    return (GetInstance<casmCommonMock>().APICaUserVerifyPassword(user_id, password, password_length));
}

GCA_STATUS APICaUserEnableRestrictions(void)
{
    return (GetInstance<casmCommonMock>().APICaUserEnableRestrictions());
}

GCA_STATUS APICaUserDisableRestrictionWithMasterPin(void)
{
    return (GetInstance<casmCommonMock>().APICaUserDisableRestrictionWithMasterPin());
}

GCA_STATUS APICaUserRequestRestrictionsStatus(UBYTE *restriction_status)
{
    return (GetInstance<casmCommonMock>().APICaUserRequestRestrictionsStatus(restriction_status));
}

GCA_STATUS APICaUserSetParentalRating(UBYTE user_id, UBYTE param_value)
{
    return (GetInstance<casmCommonMock>().APICaUserSetParentalRating(user_id, param_value));
}

GCA_STATUS APICaUserGetPriceDisplayFormat(CA_PRICE_DISPLAY *price_display)
{
    return (GetInstance<casmCommonMock>().APICaUserGetPriceDisplayFormat(price_display));
}

GCA_STATUS APICaMessageGetText(ULONG msg_handle, CA_DATA *msg_data)
{
    return (GetInstance<casmCommonMock>().APICaMessageGetText(msg_handle, msg_data));
}

GCA_STATUS APICaMessageCancel(ULONG msg_handle)
{
    return (GetInstance<casmCommonMock>().APICaMessageCancel(msg_handle));
}

GCA_STATUS APICaIsCurrentServiceScrambledEx(ULONG *scrambledStreams, TAG connection)
{
    return (GetInstance<casmCommonMock>().APICaIsCurrentServiceScrambledEx(scrambledStreams, connection));
}

GCA_STATUS APICaIsCurrentServiceScrambled(ULONG *scrambledStreams)
{
    return (GetInstance<casmCommonMock>().APICaIsCurrentServiceScrambled(scrambledStreams));
}

GCA_STATUS APICaGetPriceString(ULONG token_price, CA_DATA *price_string)
{
    return (GetInstance<casmCommonMock>().APICaGetPriceString(token_price, price_string));
}

GCA_STATUS APICaGetCaSTBIDEx(CA_STB_IDENTITY_EX *ca_stb_identity_ex)
{
    return (GetInstance<casmCommonMock>().APICaGetCaSTBIDEx(ca_stb_identity_ex));
}

GCA_STATUS APICaGetCaSTBID(CA_STB_IDENTITY *ca_stb_identity)
{
    return (GetInstance<casmCommonMock>().APICaGetCaSTBID(ca_stb_identity));
}

GCA_STATUS APICAGetSTBIdentity(CA_STB_IDENTITY_INFO *ca_stb_identity_info)
{
    return (GetInstance<casmCommonMock>().APICAGetSTBIdentity(ca_stb_identity_info));
}

GCA_STATUS APICaGetInformation(CA_INFO *ca_info)
{
    return (GetInstance<casmCommonMock>().APICaGetInformation(ca_info));
}

GCA_STATUS APICaRegisterOvertFingerprintCLUT(const OSDYUVCOLOUR *overt_fp_clut, UBYTE fp_clut_color_depth)
{
    return (GetInstance<casmCommonMock>().APICaRegisterOvertFingerprintCLUT(overt_fp_clut, fp_clut_color_depth));
}

GCA_STATUS APICaCheckSwSignature(CA_SW_CHECK_REASON reason, UBYTE *data, ULONG data_length, UBYTE *security_field)
{
    return (GetInstance<casmCommonMock>().APICaCheckSwSignature(reason, data, data_length, security_field));
}

void APICaSetDefaultCurrencyTable(UBYTE *default_cpt, ULONG size)
{
    GetInstance<casmCommonMock>().APICaSetDefaultCurrencyTable(default_cpt, size);
}

GCA_STATUS APICaFormPriceString(ULONG price, CA_PRICE_DISPLAY *currency_format, CA_DATA *price_str)
{
    return (GetInstance<casmCommonMock>().APICaFormPriceString(price, currency_format, price_str));
}

GCA_STATUS APICaSetSafetyPreferences(USHORT flag, UBYTE max_wrong_attempts_allowed, USHORT freeze_time)
{
    return (GetInstance<casmCommonMock>().APICaSetSafetyPreferences(flag, max_wrong_attempts_allowed, freeze_time));
}

GCA_STATUS APICaGetNumPinTriesLeft(UBYTE *num_wrong_attempts_left)
{
    return (GetInstance<casmCommonMock>().APICaGetNumPinTriesLeft(num_wrong_attempts_left));
}

GCA_STATUS APICaDoCaCallBack(UBYTE callback_type, LONG data_length, void *data)
{
    return (GetInstance<casmCommonMock>().APICaDoCaCallBack(callback_type, data_length, data));
}

GCA_STATUS APICaAuthenticate(UBYTE *nonce, UBYTE *user_name, UBYTE *response)
{
    return (GetInstance<casmCommonMock>().APICaAuthenticate(nonce, user_name, response));
}

GCA_STATUS APICaCancelContentEnquiry(const DVB_EVENT_REF* event_ref)
{
    return (GetInstance<casmCommonMock>().APICaCancelContentEnquiry(event_ref));
}

void APICaControlClearModePermission(CA_CONTROL_CLEAR_MODE_VIEWING state)
{
    GetInstance<casmCommonMock>().APICaControlClearModePermission(state);
}

GCA_STATUS APICaControlClearModePermissionEx(CA_CONTROL_CLEAR_MODE_VIEWING state, DVB_EVENT_REF* event_ref, UBYTE no_of_services)
{
    return (GetInstance<casmCommonMock>().APICaControlClearModePermissionEx(state, event_ref, no_of_services));
}

GCA_STATUS APICaGetCaServiceSubscriptionStatus(ULONG ca_service_id,SUBSCRIPTION_STATUS* subscription_status)
{
    return (GetInstance<casmCommonMock>().APICaGetCaServiceSubscriptionStatus(ca_service_id, subscription_status));
}

GCA_STATUS APICalculateHash(UBYTE *data, ULONG data_len, UBYTE *result, HASH_ALGORITHM_TYPE algorithm_type)
{
    return (GetInstance<casmCommonMock>().APICalculateHash(data, data_len, result, algorithm_type));
}

GCA_STATUS APICaGetVerifierEventPayload(ULONG event_id, ULONG payload_handle, ULONG buffer_size, ULONG *data_length, UBYTE *data_buffer)
{
    return (GetInstance<casmCommonMock>().APICaGetVerifierEventPayload(event_id, payload_handle, buffer_size, data_length, data_buffer));
}

GCA_STATUS APICaDrmGetDiagnosticParam(CADRM_DIAGNOSTIC_TYPE diagnostic_type, CADRM_DIAGNOSTIC_PARAMETER* diagnostic_parameter)
{
    return (GetInstance<casmCommonMock>().APICaDrmGetDiagnosticParam(diagnostic_type, diagnostic_parameter));
}

GCA_STATUS APICaEmailGetText(USHORT email_id, ULONG text_offset, ULONG text_length, UBYTE *email_text)
{
    return (GetInstance<casmCommonMock>().APICaEmailGetText(email_id, text_offset, text_length, email_text));
}

GCA_STATUS APICASetContentViewStatus(ULONG offer_id, UBYTE no_of_params, HEP_METADATA_TAG_VALUE *pHep_metadata_info)
{
    return (GetInstance<casmCommonMock>().APICASetContentViewStatus(offer_id, no_of_params, pHep_metadata_info));
}

GCA_STATUS APIDRMGetDRMAStatus(VGDRM_DRMA_STATUS *drma_status)
{
    return (GetInstance<casmCommonMock>().APIDRMGetDRMAStatus(drma_status));
}

GCA_STATUS APIDRMGetActiveServices(VGDRM_ACTIVE_SERVICE *active_services)
{
    return (GetInstance<casmCommonMock>().APIDRMGetActiveServices(active_services));
}

GCA_STATUS APIDRMTriggerSACConnection(void)
{
    return (GetInstance<casmCommonMock>().APIDRMTriggerSACConnection());
}

GCA_STATUS APIDRMGetDomainId(UBYTE *domain_id, USHORT *domain_id_len)
{
    return (GetInstance<casmCommonMock>().APIDRMGetDomainId(domain_id, domain_id_len));
}

GCA_STATUS APIDRMGetDRMDeviceId(UBYTE *device_id, USHORT *device_id_len)
{
    return (GetInstance<casmCommonMock>().APIDRMGetDRMDeviceId(device_id, device_id_len));
}

GCA_STATUS APIDRMPerformOperation(CA_DSAM_OPERATION_TYPE dsam_operation)
{
    return (GetInstance<casmCommonMock>().APIDRMPerformOperation(dsam_operation));
}

GCA_STATUS APICasmCheckAuthorization(const CASM_AUTHORIZATION_CHECK_REQUEST *authorize_data, CASM_API_AUTHORIZATION_RESPONSE_LISTENER call_back, CASM_REQUEST_TAG *request_tag)
{
    return (GetInstance<casmCommonMock>().APICasmCheckAuthorization(authorize_data, call_back, request_tag));
}

GCA_STATUS APICasmGetAuthorizationStatus(const CASM_REQUEST_TAG request_tag, const CASM_OFFERID_LIST_REQUEST_TYPE type, const OFFER_ID_LIST *req_list, CASM_GET_AUTHORIZATION_STATUS *authorize_status)
{
    return (GetInstance<casmCommonMock>().APICasmGetAuthorizationStatus(request_tag, type, req_list, authorize_status));
}

GCA_STATUS APICasmDestoryAuthorizationStatus(const CASM_REQUEST_TAG request_tag)
{
    return (GetInstance<casmCommonMock>().APICasmDestoryAuthorizationStatus(request_tag));
}

GCA_STATUS APICasmDoPurchase(const CASM_PURCHASE_REQ_BUY *pur_req_info, CASM_API_MAKE_PURCHASE_RESPONSE_LISTENER call_back, CASM_REQUEST_TAG *request_tag)
{
    return (GetInstance<casmCommonMock>().APICasmDoPurchase(pur_req_info, call_back, request_tag));
}

GCA_STATUS CaResetECMSet(void)
{
    return (GetInstance<casmCommonMock>().CaResetECMSet());
}

GCA_STATUS APICaSetHEPHostHeader(UBYTE *host_hdr)
{
    return (GetInstance<casmCommonMock>().APICaSetHEPHostHeader(host_hdr));
}

GCA_STATUS APICasmRequestPullEmm(ULONG offer_id , CASM_API_PULLEMM_RESPONSE_LISTENER callback)
{
    return (GetInstance<casmCommonMock>().APICasmRequestPullEmm(offer_id, callback));
}

void ApiCaSetTempClearmodeViewingPermission(TEMP_CLEAR_MODE_VIEWING_PERMISSION clear_mode_view_permission)
{
    GetInstance<casmCommonMock>().ApiCaSetTempClearmodeViewingPermission(clear_mode_view_permission);
}

GCA_STATUS APICasmPerformCrypto(const CASM_CRYPTO_CONTROL_INFO *ctrl_msg, CASM_CRYPTO_DATA_INFO *data_buffer)
{
    return (GetInstance<casmCommonMock>().APICasmPerformCrypto(ctrl_msg, data_buffer));
}

GCA_STATUS APICasmSetContentViewStatus(const CASM_PURCHASE_VIEWED_INFO *view_report, CASM_API_VIEWED_REPORT_RESPONSE_LISTENER call_back, CASM_REQUEST_TAG *request_tag)
{
    return (GetInstance<casmCommonMock>().APICasmSetContentViewStatus(view_report, call_back, request_tag));
}

GCA_STATUS APICaGetAccountSlotDataByTag(UBYTE account_slot_type, TAG account_tag, UBYTE *account_slot_data, ULONG *acc_slot_data_size)
{
    return (GetInstance<casmCommonMock>().APICaGetAccountSlotDataByTag(account_slot_type, account_tag, account_slot_data, acc_slot_data_size));
}

GCA_STATUS APICaGetExtDiagnosticData(UBYTE *input_data, ULONG input_data_size, UBYTE *output_data, ULONG *output_data_size)
{
    return (GetInstance<casmCommonMock>().APICaGetExtDiagnosticData(input_data, input_data_size, output_data, output_data_size));
}

GCA_STATUS APICaGetCaSubscriptionMonitoringStatus(SUBSCRIPTION_STATUS *subscription_status)
{
    return (GetInstance<casmCommonMock>().APICaGetCaSubscriptionMonitoringStatus(subscription_status));
}

GCA_STATUS APIDRMGetActivationStatus(VGDRM_DRMA_STATUS *activation_status)
{
    return (GetInstance<casmCommonMock>().APIDRMGetActivationStatus(activation_status));
}

GCA_STATUS APIDRMGetReceptionData(uint32_t *type, uint32_t *timedate)
{
    return (GetInstance<casmCommonMock>().APIDRMGetReceptionData(type, timedate));
}

GCA_STATUS APIGetServiceBitmapRecords(USHORT *number_of_service_bitmap_blocks, USHORT *service_bitmap_block_record_length)
{
    return (GetInstance<casmCommonMock>().APIGetServiceBitmapRecords(number_of_service_bitmap_blocks, service_bitmap_block_record_length));
}

GCA_STATUS APICaSetDeploymentMode(CA_DEPLOYMENT_MODE deployment_mode)
{
    return (GetInstance<casmCommonMock>().APICaSetDeploymentMode(deployment_mode));
}

void APICAUpdateInputResolution(void)
{
    GetInstance<casmCommonMock>().APICAUpdateInputResolution();
}

void APICAHandleResolutionUpdateForScrollFP(void)
{
    GetInstance<casmCommonMock>().APICAHandleResolutionUpdateForScrollFP();
}

GCA_STATUS APISetFPAnimProperties(FP_ANIM_PROPS *fp_anim_props)
{
    return (GetInstance<casmCommonMock>().APISetFPAnimProperties(fp_anim_props));
}

USHORT CA_RegisterForDRMServiceStatus(DRM_SERVICE_NOTIFY_TYPE service_request, DRM_SERVICE_STATUS_NOTIFY_CB service_cb_func)
{
    return (GetInstance<casmCommonMock>().CA_RegisterForDRMServiceStatus(service_request, service_cb_func));
}

void VGDRM_Support_InitActivationObject(void)
{
    GetInstance<casmCommonMock>().VGDRM_Support_InitActivationObject();
}

STATUS VGDRM_Support_DestroyActivationObj(void)
{
    return (GetInstance<casmCommonMock>().VGDRM_Support_DestroyActivationObj());
}

void VGDRM_Support_ResetActivationObjectInfo(void)
{
    GetInstance<casmCommonMock>().VGDRM_Support_ResetActivationObjectInfo();
}

void VGDRM_Support_ProcessActivationObj(void *payload)
{
    GetInstance<casmCommonMock>().VGDRM_Support_ProcessActivationObj(payload);
}

void VGDRM_Support_ActionDsamPerformOperation(void *payload)
{
    GetInstance<casmCommonMock>().VGDRM_Support_ActionDsamPerformOperation(payload);
}

void VGDRM_Support_ActionDsamSetSGWAddress(void)
{
    GetInstance<casmCommonMock>().VGDRM_Support_ActionDsamSetSGWAddress();
}

STATUS VGDRM_Support_GetActivationStatus(VGDRM_DRMA_STATUS *p_app_status)
{
    return (GetInstance<casmCommonMock>().VGDRM_Support_GetActivationStatus(p_app_status));
}

void VGDRM_Support_DRMServiceStatusClientRegistrationHdlr(void *payload)
{
    GetInstance<casmCommonMock>().VGDRM_Support_DRMServiceStatusClientRegistrationHdlr(payload);
}

void VGDRM_Support_InitDRMServiceStatusInfo(void)
{
    GetInstance<casmCommonMock>().VGDRM_Support_InitDRMServiceStatusInfo();
}

VGDRM_DRMA_STATUS VGDRM_CheckActivationStatusUpdate(void)
{
    return (GetInstance<casmCommonMock>().VGDRM_CheckActivationStatusUpdate());
}

void VGDRM_Support_GetActivationObjectHandle(uint32_t *handle)
{
    GetInstance<casmCommonMock>().VGDRM_Support_GetActivationObjectHandle(handle);
}

#ifdef FEATURE_DASH_WIDEVINE_DRM
void VGDRM_RemoveWVProvisonCertificate(void)
{
    GetInstance<casmCommonMock>().VGDRM_RemoveWVProvisonCertificate();
}

void VGDRM_RemoveServiceCertificate(void)
{
    GetInstance<casmCommonMock>().VGDRM_RemoveServiceCertificate();
}

STATUS VGDRM_Support_CheckWidevineDRMHardeningService(void)
{
    return (GetInstance<casmCommonMock>().VGDRM_Support_CheckWidevineDRMHardeningService());
}
#endif

STATUS VGDRM_Support_GetLastReceptionData(uint32_t *type, uint32_t *timedate)
{
    return (GetInstance<casmCommonMock>().VGDRM_Support_GetLastReceptionData(type, timedate));
}

/* Mock Function Implementation - VGC DRM Maintenance */
VGC_DRM_STATUS VGC_DRM_Maintenance_GetVersionString(VGC_DRM_HANDLE obj_handle, uint8_t version_string[VGC_DRM_VERSION_STRING_SIZE_MAX], uint8_t timestamp_string[VGC_DRM_TIMESTAMP_STRING_SIZE_MAX])
{
    return (GetInstance<casmCommonMock>().VGC_DRM_Maintenance_GetVersionString(obj_handle, version_string, timestamp_string));
}

VGC_DRM_STATUS VGC_DRM_Maintenance_CreateObject(OUT VGC_DRM_HANDLE *obj_handle)
{
    return (GetInstance<casmCommonMock>().VGC_DRM_Maintenance_CreateObject(obj_handle));
}

VGC_DRM_STATUS VGC_DRM_Maintenance_DestroyObject(VGC_DRM_HANDLE obj_handle)
{
    return (GetInstance<casmCommonMock>().VGC_DRM_Maintenance_DestroyObject(obj_handle));
}

/* Mock Function Implementation - SHA Hash Calculation */
NDS_STATUS CalculateSHAHash(NDS_BYTE *data, NDS_ULONG data_len, NDS_BYTE *result, ALGORITHM_ID algorithm_type)
{
    return (GetInstance<casmCommonMock>().CalculateSHAHash(data, data_len, result, algorithm_type));
}

/* Mock Function Implementation - Currency Code */
void CA_GetCurrencyCode(USHORT *currency_code)
{
    GetInstance<casmCommonMock>().CA_GetCurrencyCode(currency_code);
}

/* Mock Function Implementation - VGC User Profile */
int iVG_GetUserProfileURI(char *app_id_desc, unsigned char *application_permission, unsigned char *uri, int *property_value_length, unsigned char *property_value)
{
    return (GetInstance<casmCommonMock>().iVG_GetUserProfileURI(app_id_desc, application_permission, uri, property_value_length, property_value));
}

/* Mock Function Implementation - Native Client Registration */
int NPRegisterNativeClient(int client_id, NP_NATIVE_CLIENT *func, unsigned char usage_group, unsigned short min_name, unsigned short max_name)
{
    return (GetInstance<casmCommonMock>().NPRegisterNativeClient(client_id, func, usage_group, min_name, max_name));
}

/* Mock Function Implementation - VGC CA Properties */
int iVG_GetCaProperties(unsigned long request_handle, int property_id, int *property_value_length, unsigned char *property_value)
{
    return (GetInstance<casmCommonMock>().iVG_GetCaProperties(request_handle, property_id, property_value_length, property_value));
}

/* Mock Function Implementation - CASM version */
char * GetMHCoreCASMRcsId(void)
{
    return (GetInstance<casmCommonMock>().GetMHCoreCASMRcsId());
}

/* Mock Function Implementation - CA service control */
int CA_DisableService(TAG connection)
{
    return (GetInstance<casmCommonMock>().CA_DisableService(connection));
}

}
