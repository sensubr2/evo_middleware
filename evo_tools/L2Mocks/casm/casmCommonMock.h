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
 * casmCommonMock.h
 * ============================
 *
 * @Author - GitHub CoPilot
 * @Created date - 12-06-2025
 *
 * @brief This file contains the Mock Class header file GTest L2 Test cases
    for casm Interfaces it uses Unique class object to handle C to CPP call transition.
 */

#ifndef CASM_COMMON_MOCK_HEADER
#define CASM_COMMON_MOCK_HEADER

#include <gtest/gtest.h>
#include <gmock/gmock.h>

/* ANSI includes */
#include <assert.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>


#ifdef __cplusplus
extern "C" {
#endif
#include "type.h"
#include "apitype.h"
/* API includes */
#include "apicagen.h"
#include "apicaprv.h"

/* Intermodule includes */
#include "ucos.h"

/* Intramodule includes */
#include "n3t009.h"
#include "syntypes.h"
#include "caemail.h"
#include "caerr.h"
#include "cautil.h"
#include "apicaprv.h"
#include "capurchase.h"

#include "vgc_drm.h"
#include "vg_common.h"
#include "sac_support.h"
#include "vg_drm.h"
#include "vg_dsam.h"

#include "dverkcm.h"
#include "dvernpnc.h"

#ifdef __cplusplus
}
#endif

#include "EvoMockBase.h"

using namespace ::testing;

class casmCommonMock :public EvoModuleMock
{
public:
    virtual ~casmCommonMock(){}

    /* Mocks of casm apicaprv.h */
    MOCK_METHOD(GCA_STATUS, APICaRegisterCallback, (CA_EVENT_CALLBACK callback), ());
    MOCK_METHOD(GCA_STATUS, APICaUnRegisterCallback, (CA_EVENT_CALLBACK callback), ());
    MOCK_METHOD(GCA_STATUS, APIGetCardInfo, (CA_EVENT_INFO_CARD_INFO *card_info), ());
    MOCK_METHOD(GCA_STATUS, APICaRegionGetProperties, (UBYTE *num_of_region_blocks, UBYTE *individual_block_lengths), ());
    MOCK_METHOD(GCA_STATUS, APICaRegionBlockRead, (UBYTE region_block, UBYTE *region_data), ());
    MOCK_METHOD(GCA_STATUS, APICaLanguageSetCurrent, (CA_ISO639 *ca_ird_language), ());
    MOCK_METHOD(GCA_STATUS, APICaLanguageGetCurrent, (CA_ISO639 *ca_ird_language), ());
    MOCK_METHOD(GCA_STATUS, APICaCustomerIdSet, (USHORT customer_id), ());
    MOCK_METHOD(GCA_STATUS, APICaUserSetIndividualSpendingLimit, (UBYTE user_id, CA_PRICE *individual), ());
    MOCK_METHOD(GCA_STATUS, APICaUserGetIndividualSpendingLimit, (UBYTE user_id, CA_DATA *individual), ());
    MOCK_METHOD(GCA_STATUS, APICaUserSetCumulativeSpendingLimit, (UBYTE user_id, CA_PRICE *cumulative, UBYTE *user_pin, UBYTE pin_len), ());
    MOCK_METHOD(GCA_STATUS, APICaUserGetCumulativeSpendingLimit, (UBYTE user_id, CA_DATA *cumulative, UBYTE *user_pin, UBYTE pin_len), ());
    MOCK_METHOD(GCA_STATUS, APICaDiagnosticGetData, (UBYTE *diag_data, USHORT *card_sw_version), ());
    MOCK_METHOD(GCA_STATUS, APICaProximityDiagnosticGetData, (PROXIMITY_DIAGNOSTICS_DATA* diag_data), ());
    MOCK_METHOD(GCA_STATUS, APICaGetMasterCardIDAndCheckDigit, (ULONG * masterCardID, USHORT * checkdigit), ());
    MOCK_METHOD(GCA_STATUS, APICaEmailLockDB, (), ());
    MOCK_METHOD(GCA_STATUS, APICaEmailUnlockDB, (), ());
    MOCK_METHOD(GCA_STATUS, APICaEmailGetNumMsgs, (UBYTE *num_unread_email, UBYTE *total_num_email), ());
    MOCK_METHOD(GCA_STATUS, APICaEmailGetProperties, (UBYTE message_index, CA_EMAIL_RECORD *email_record), ());
    MOCK_METHOD(GCA_STATUS, APICaEmailDelete, (USHORT email_id), ());
    MOCK_METHOD(GCA_STATUS, APICaEmailMarkAsRead, (USHORT email_id), ());
    MOCK_METHOD(GCA_STATUS, APICaChainCard, (), ());
    MOCK_METHOD(GCA_STATUS, APICaKeepAliveResponse, (ULONG request_id), ());
    MOCK_METHOD(GCA_STATUS, APIVGVDiagnosticGetData, (ULONG *diagStrlen, UBYTE *diagStr,ULONG vgv_diag_prop), ());
    MOCK_METHOD(GCA_STATUS, APICaEmailGetText, (USHORT email_id, ULONG text_offset, ULONG text_length, UBYTE *email_text), ());

    /* Mocks of casm apicagen.h */
    MOCK_METHOD(GCA_STATUS, APICaEventStatusDisable, (), ());
    MOCK_METHOD(GCA_STATUS, APICaEventStatusEnable, (), ());
    MOCK_METHOD(GCA_STATUS, APICaEventFreezePurchaseOffer, (const DVB_EVENT_REF *event_ref, BOOLEAN freeze), ());
    MOCK_METHOD(GCA_STATUS, APICaEventEnquiry, (const DVB_EVENT_REF *event_ref), ());
    MOCK_METHOD(GCA_STATUS, APICaContentEnquiry, (TAG xconnection, const DVB_EVENT_REF* event_ref, UBYTE* purchase_bundle), ());
    MOCK_METHOD(GCA_STATUS, APICaEventGetFirstPurchaseOptionByType, (const DVB_EVENT_REF *event_ref, TAG *option_tag, UBYTE *type, UBYTE *status, CA_DATA *price, ULONG *problem, UBYTE extra_info_type, void *extra_info), ());
    MOCK_METHOD(GCA_STATUS, APICaEventGetFirstPurchaseOptionByTypeEx, (const DVB_EVENT_REF *event_ref, TAG *option_tag, UBYTE *type, UBYTE *status, CA_DATA *price, UBYTE extra_info_type, void *extra_info), ());
    MOCK_METHOD(GCA_STATUS, APICaEventGetNextPurchaseOptionEx, (const DVB_EVENT_REF *event_ref, TAG *option_tag, UBYTE *type, UBYTE *status, CA_DATA *price, ULONG *problem, void *extra_info), ());
    MOCK_METHOD(GCA_STATUS, APICaEventGetNextPurchaseOptionByType, (const DVB_EVENT_REF *event_ref, TAG *option_tag, UBYTE *type, UBYTE *status, CA_DATA *price, ULONG *problem, UBYTE extra_info_type, void *extra_info), ());
    MOCK_METHOD(GCA_STATUS, APICaEventGetNextPurchaseOptionByTypeEx, (const DVB_EVENT_REF *event_ref, TAG *option_tag, UBYTE *type, UBYTE *status, CA_DATA *price, UBYTE extra_info_type, void *extra_info), ());
    MOCK_METHOD(GCA_STATUS, APICaEventPurchase, (const DVB_EVENT_REF *event_ref, TAG option_tag, TAG *account_tag, ULONG *problem, void *extra_info), ());
    MOCK_METHOD(GCA_STATUS, APICaEventPurchaseEx, (const DVB_EVENT_REF *event_ref, TAG option_tag, CA_PURCHASE_INFO *ca_purchase_data), ());
    MOCK_METHOD(GCA_STATUS, APICaActionRequestPurchaseData, (CA_PURCHASE_DATA_REQ *purchase_req), ());
    MOCK_METHOD(GCA_STATUS, APICaGetPurchaseHistory, (PURCHASE_HISTORY_REQUEST *history_request, ULONG *history_handle), ());
    MOCK_METHOD(GCA_STATUS, APICaGetPurchaseHistoryData, (ULONG history_handle, UBYTE *buffer, ULONG *purchase_history_buffer_size), ());
    MOCK_METHOD(GCA_STATUS, APICaEventCancelPurchase, (TAG account_tag), ());
    MOCK_METHOD(GCA_STATUS, APICaEventReadAccountSlotByTag, (UBYTE account_slot_type, TAG account_tag, void *account_slot_data, void *extra_info), ());
    MOCK_METHOD(GCA_STATUS, APICaReadCardSlot, (UBYTE account_slot_type, TAG account_tag, void *account_slot_data, UBYTE extra_info_type, void *extra_info), ());
    MOCK_METHOD(GCA_STATUS, APICaUserGetNumberSupported, (UBYTE *number_users), ());
    MOCK_METHOD(GCA_STATUS, APICaUserLogOn, (UBYTE user_id, UBYTE *password, UBYTE password_length), ());
    MOCK_METHOD(GCA_STATUS, APICaUserLogOff, (), ());
    MOCK_METHOD(GCA_STATUS, APICaUserSetPassword, (UBYTE user_id, UBYTE *password, UBYTE password_length), ());
    MOCK_METHOD(GCA_STATUS, APICaUserSetPasswordWithMasterPin, (UBYTE user_id, UBYTE *password, UBYTE password_length, UBYTE *magic_pin, UBYTE magic_pin_len), ());
    MOCK_METHOD(GCA_STATUS, APICaUserVerifyPassword, (UBYTE user_id, UBYTE *password, UBYTE password_length), ());
    MOCK_METHOD(GCA_STATUS, APICaUserEnableRestrictions, (), ());
    MOCK_METHOD(GCA_STATUS, APICaUserDisableRestrictionWithMasterPin, (), ());
    MOCK_METHOD(GCA_STATUS, APICaUserRequestRestrictionsStatus, (UBYTE *restriction_status), ());
    MOCK_METHOD(GCA_STATUS, APICaUserSetParentalRating, (UBYTE user_id, UBYTE param_value), ());
    MOCK_METHOD(GCA_STATUS, APICaUserGetPriceDisplayFormat, (CA_PRICE_DISPLAY *price_display), ());
    MOCK_METHOD(GCA_STATUS, APICaMessageGetText, (ULONG msg_handle, CA_DATA *msg_data), ());
    MOCK_METHOD(GCA_STATUS, APICaMessageCancel, (ULONG msg_handle), ());
    MOCK_METHOD(GCA_STATUS, APICaIsCurrentServiceScrambledEx, (ULONG *scrambledStreams, TAG connection), ());
    MOCK_METHOD(GCA_STATUS, APICaIsCurrentServiceScrambled, (ULONG *scrambledStreams), ());
    MOCK_METHOD(GCA_STATUS, APICaGetPriceString, (ULONG token_price, CA_DATA *price_string), ());
    MOCK_METHOD(GCA_STATUS, APICaGetCaSTBIDEx, (CA_STB_IDENTITY_EX *ca_stb_identity_ex), ());
    MOCK_METHOD(GCA_STATUS, APICaGetCaSTBID, (CA_STB_IDENTITY *ca_stb_identity), ());
    MOCK_METHOD(GCA_STATUS, APICAGetSTBIdentity, (CA_STB_IDENTITY_INFO *ca_stb_identity_info), ());
    MOCK_METHOD(GCA_STATUS, APICaGetInformation, (CA_INFO *ca_info), ());
    MOCK_METHOD(GCA_STATUS, APICaRegisterOvertFingerprintCLUT, (const OSDYUVCOLOUR *overt_fp_clut, UBYTE fp_clut_color_depth), ());
    MOCK_METHOD(GCA_STATUS, APICaCheckSwSignature, (CA_SW_CHECK_REASON reason, UBYTE *data, ULONG data_length, UBYTE *security_field), ());
    MOCK_METHOD(void, APICaSetDefaultCurrencyTable, (UBYTE *default_cpt, ULONG size), ());
    MOCK_METHOD(GCA_STATUS, APICaFormPriceString, (ULONG price, CA_PRICE_DISPLAY *currency_format, CA_DATA *price_str), ());
    MOCK_METHOD(GCA_STATUS, APICaSetSafetyPreferences, (USHORT flag, UBYTE max_wrong_attempts_allowed, USHORT freeze_time), ());
    MOCK_METHOD(GCA_STATUS, APICaGetNumPinTriesLeft, (UBYTE *num_wrong_attempts_left), ());
    MOCK_METHOD(GCA_STATUS, APICaDoCaCallBack, (UBYTE callback_type, LONG data_length, void *data), ());
    MOCK_METHOD(GCA_STATUS, APICaAuthenticate, (UBYTE *nonce, UBYTE *user_name, UBYTE *response), ());
    MOCK_METHOD(GCA_STATUS, APICaCancelContentEnquiry, (const DVB_EVENT_REF* event_ref), ());
    MOCK_METHOD(void, APICaControlClearModePermission, (CA_CONTROL_CLEAR_MODE_VIEWING state), ());
    MOCK_METHOD(GCA_STATUS, APICaControlClearModePermissionEx, (CA_CONTROL_CLEAR_MODE_VIEWING state, DVB_EVENT_REF* event_ref, UBYTE no_of_services), ());
    MOCK_METHOD(GCA_STATUS, APICaGetCaServiceSubscriptionStatus, (ULONG ca_service_id,SUBSCRIPTION_STATUS* subscription_status), ());
    MOCK_METHOD(GCA_STATUS, APICalculateHash, (UBYTE *data, ULONG data_len, UBYTE *result, HASH_ALGORITHM_TYPE algorithm_type), ());
    MOCK_METHOD(GCA_STATUS, APICaGetVerifierEventPayload, (ULONG event_id, ULONG payload_handle, ULONG buffer_size, ULONG *data_length, UBYTE *data_buffer), ());
    MOCK_METHOD(GCA_STATUS, APICaDrmGetDiagnosticParam, (CADRM_DIAGNOSTIC_TYPE diagnostic_type, CADRM_DIAGNOSTIC_PARAMETER* diagnostic_parameter), ());
    MOCK_METHOD(GCA_STATUS, APICASetContentViewStatus, (ULONG offer_id, UBYTE no_of_params, HEP_METADATA_TAG_VALUE *pHep_metadata_info), ());
    MOCK_METHOD(GCA_STATUS, APIDRMGetDRMAStatus, (VGDRM_DRMA_STATUS *drma_status), ());
    MOCK_METHOD(GCA_STATUS, APIDRMGetActiveServices, (VGDRM_ACTIVE_SERVICE *active_services), ());
    MOCK_METHOD(GCA_STATUS, APIDRMTriggerSACConnection, (), ());
    MOCK_METHOD(GCA_STATUS, APIDRMGetDomainId, (UBYTE *domain_id, USHORT *domain_id_len), ());
    MOCK_METHOD(GCA_STATUS, APIDRMGetDRMDeviceId, (UBYTE *device_id, USHORT *device_id_len), ());
    MOCK_METHOD(GCA_STATUS, APIDRMPerformOperation, (CA_DSAM_OPERATION_TYPE dsam_operation), ());
    MOCK_METHOD(GCA_STATUS, APICasmCheckAuthorization, (const CASM_AUTHORIZATION_CHECK_REQUEST *authorize_data, CASM_API_AUTHORIZATION_RESPONSE_LISTENER call_back, CASM_REQUEST_TAG *request_tag), ());
    MOCK_METHOD(GCA_STATUS, APICasmGetAuthorizationStatus, (const CASM_REQUEST_TAG request_tag, const CASM_OFFERID_LIST_REQUEST_TYPE type, const OFFER_ID_LIST *req_list, CASM_GET_AUTHORIZATION_STATUS *authorize_status), ());
    MOCK_METHOD(GCA_STATUS, APICasmDestoryAuthorizationStatus, (const CASM_REQUEST_TAG request_tag), ());
    MOCK_METHOD(GCA_STATUS, APICasmDoPurchase, (const CASM_PURCHASE_REQ_BUY *pur_req_info, CASM_API_MAKE_PURCHASE_RESPONSE_LISTENER call_back, CASM_REQUEST_TAG *request_tag), ());
    MOCK_METHOD(GCA_STATUS, CaResetECMSet, (), ());
    MOCK_METHOD(GCA_STATUS, APICaSetHEPHostHeader, (UBYTE *host_hdr), ());
    MOCK_METHOD(GCA_STATUS, APICasmRequestPullEmm, (ULONG offer_id , CASM_API_PULLEMM_RESPONSE_LISTENER callback), ());
    MOCK_METHOD(void, ApiCaSetTempClearmodeViewingPermission, (TEMP_CLEAR_MODE_VIEWING_PERMISSION clear_mode_view_permission), ());
    MOCK_METHOD(GCA_STATUS, APICasmPerformCrypto, (const CASM_CRYPTO_CONTROL_INFO *ctrl_msg, CASM_CRYPTO_DATA_INFO *data_buffer), ());
    MOCK_METHOD(GCA_STATUS, APICasmSetContentViewStatus, (const CASM_PURCHASE_VIEWED_INFO *view_report, CASM_API_VIEWED_REPORT_RESPONSE_LISTENER call_back, CASM_REQUEST_TAG *request_tag), ());
    MOCK_METHOD(GCA_STATUS, APICaGetAccountSlotDataByTag, (UBYTE account_slot_type, TAG account_tag, UBYTE *account_slot_data, ULONG *acc_slot_data_size), ());
    MOCK_METHOD(GCA_STATUS, APICaGetExtDiagnosticData, (UBYTE *input_data, ULONG input_data_size, UBYTE *output_data, ULONG *output_data_size), ());
    MOCK_METHOD(GCA_STATUS, APICaGetCaSubscriptionMonitoringStatus, (SUBSCRIPTION_STATUS *subscription_status), ());
    MOCK_METHOD(GCA_STATUS, APIDRMGetActivationStatus, (VGDRM_DRMA_STATUS *activation_status), ());
    MOCK_METHOD(GCA_STATUS, APIDRMGetReceptionData, (uint32_t *type, uint32_t *timedate), ());
    MOCK_METHOD(GCA_STATUS, APIGetServiceBitmapRecords, (USHORT *number_of_service_bitmap_blocks, USHORT *service_bitmap_block_record_length), ());
    MOCK_METHOD(GCA_STATUS, APICaSetDeploymentMode, (CA_DEPLOYMENT_MODE deployment_mode), ());
    MOCK_METHOD(void, APICAUpdateInputResolution, (), ());
    MOCK_METHOD(void, APICAHandleResolutionUpdateForScrollFP, (), ());
    MOCK_METHOD(GCA_STATUS, APICaGetCaApiVersion, (USHORT *ca_version), ());
    MOCK_METHOD(GCA_STATUS, APICaUserDisableRestrictions, (), ());
    MOCK_METHOD(GCA_STATUS, APICaUserGetParentalRating,(UBYTE user_id, UBYTE *param_value), ());
    MOCK_METHOD(GCA_STATUS, APISetFPAnimProperties, (FP_ANIM_PROPS *fp_anim_props), ());
	// Mock APIs for vg_dsam.h public functions
    MOCK_METHOD(USHORT, CA_RegisterForDRMServiceStatus, (DRM_SERVICE_NOTIFY_TYPE service_request, DRM_SERVICE_STATUS_NOTIFY_CB service_cb_func), ());
    MOCK_METHOD(void, VGDRM_Support_InitActivationObject, (), ());
    MOCK_METHOD(STATUS, VGDRM_Support_DestroyActivationObj, (), ());
    MOCK_METHOD(void, VGDRM_Support_ResetActivationObjectInfo, (), ());
    MOCK_METHOD(void, VGDRM_Support_ProcessActivationObj, (void *payload), ());
    MOCK_METHOD(void, VGDRM_Support_ActionDsamPerformOperation, (void *payload), ());
    MOCK_METHOD(void, VGDRM_Support_ActionDsamSetSGWAddress, (), ());
    MOCK_METHOD(STATUS, VGDRM_Support_GetActivationStatus, (VGDRM_DRMA_STATUS *p_app_status), ());
    MOCK_METHOD(void, VGDRM_Support_DRMServiceStatusClientRegistrationHdlr, (void *payload), ());
    MOCK_METHOD(void, VGDRM_Support_InitDRMServiceStatusInfo, (), ());
    MOCK_METHOD(VGDRM_DRMA_STATUS, VGDRM_CheckActivationStatusUpdate, (), ());
    MOCK_METHOD(void, VGDRM_Support_GetActivationObjectHandle, (uint32_t *handle), ());
#ifdef FEATURE_DASH_WIDEVINE_DRM
    MOCK_METHOD(void, VGDRM_RemoveWVProvisonCertificate, (), ());
    MOCK_METHOD(void, VGDRM_RemoveServiceCertificate, (), ());
    MOCK_METHOD(STATUS, VGDRM_Support_CheckWidevineDRMHardeningService, (), ());
#endif
    MOCK_METHOD(STATUS, VGDRM_Support_GetLastReceptionData, (uint32_t *type, uint32_t *timedate), ());
    
    /* Mock APIs for VGC DRM Maintenance */
    MOCK_METHOD(VGC_DRM_STATUS, VGC_DRM_Maintenance_GetVersionString, (VGC_DRM_HANDLE obj_handle, uint8_t version_string[VGC_DRM_VERSION_STRING_SIZE_MAX], uint8_t timestamp_string[VGC_DRM_TIMESTAMP_STRING_SIZE_MAX]), ());
    MOCK_METHOD(VGC_DRM_STATUS, VGC_DRM_Maintenance_CreateObject, (OUT VGC_DRM_HANDLE *obj_handle), ());
    MOCK_METHOD(VGC_DRM_STATUS, VGC_DRM_Maintenance_DestroyObject, (VGC_DRM_HANDLE obj_handle), ());
    
    /* Mock APIs for SHA Hash Calculation */
    MOCK_METHOD(NDS_STATUS, CalculateSHAHash, (NDS_BYTE *data, NDS_ULONG data_len, NDS_BYTE *result, ALGORITHM_ID algorithm_type), ());
    
    /* Mock APIs for Currency Code */
    MOCK_METHOD(void, CA_GetCurrencyCode, (USHORT *currency_code), ());
    
    /* Mock APIs for VGC User Profile */
    MOCK_METHOD(int, iVG_GetUserProfileURI, (char *app_id_desc, unsigned char *application_permission, unsigned char *uri, int *property_value_length, unsigned char *property_value), ());
    
    /* Mock APIs for Native Client Registration */
    MOCK_METHOD(int, NPRegisterNativeClient, (int client_id, NP_NATIVE_CLIENT *func, unsigned char usage_group, unsigned short min_name, unsigned short max_name), ());
    
    /* Mock APIs for VGC CA Properties */
    MOCK_METHOD(int, iVG_GetCaProperties, (unsigned long request_handle, int property_id, int *property_value_length, unsigned char *property_value), ());

    /* Mock APIs for CASM version */
    MOCK_METHOD(char *, GetMHCoreCASMRcsId, (), ());

    /* Mock APIs for CA service control */
    MOCK_METHOD(int, CA_DisableService, (TAG connection), ());
    
};
#endif /* CASM_COMMON_MOCK_HEADER */
