/*
 * bondisecuritymgr.h
 * Copyright (C) 2009-2010 ACCESS Co.,Ltd.
 * All rights are reserved by ACCESS CO.,LTD.,
 * whether the whole or part of the source code
 * including any modifications is concerned.
 *
 * This is an unpublished source code of Access Co., Ltd., and must be
 * treated as confidential material.  The above copyright notice does
 * not evidence any actual or intended publication of this source code.
 */

#ifndef BONDI_SECURITY_MGR_H_PRIVATE
#define BONDI_SECURITY_MGR_H_PRIVATE

#include <slim/widget/bondisecuritymgr/bondisecuritymgr.h>
#include <slim/private/widget/bondisecuritymgr/bondi_policyparser.h>
#include <slim/private/widget/bondisecuritymgr/bondi_cert_storage.h>

#ifdef SLIM_CONFIG_USE_BONDI_SECURITY

SLIM_BEGIN_C_LINKAGE

enum {
	SLIM_BONDIPOLICY_PDPSTATE_NONE = 0,
	SLIM_BONDIPOLICY_PDPSTATE_STACKREADY,
	SLIM_BONDIPOLICY_PDPSTATE_DONE,
	SLIM_BONDIPOLICY_PDPSTATES
};

enum {
	SLIM_BONDIPOLICY_RESULT_INAPPLICABLE = 0,
	SLIM_BONDIPOLICY_RESULT_PERMIT,
	SLIM_BONDIPOLICY_RESULT_PROMPTBLANKET,
	SLIM_BONDIPOLICY_RESULT_PROMPTSESSION,
	SLIM_BONDIPOLICY_RESULT_PROMPTONESHOT,
	SLIM_BONDIPOLICY_RESULT_DENY,
	SLIM_BONDIPOLICY_RESULTS
};

enum {
	SLIM_BONDIPOLICY_CONDITION_MATCH = 0,
	SLIM_BONDIPOLICY_CONDITION_NOMATCH,
	SLIM_BONDIPOLICY_CONDITIONS
};

enum {
	SLIM_BONDIPOLICY_MODIFIERTYPE_NOMODIFY = 0,
	SLIM_BONDIPOLICY_MODIFIERTYPE_SCHEME,
	SLIM_BONDIPOLICY_MODIFIERTYPE_AUTHORITY,
	SLIM_BONDIPOLICY_MODIFIERTYPE_SCHEMEAUTHORITY,
	SLIM_BONDIPOLICY_MODIFIERTYPE_HOST,
	SLIM_BONDIPOLICY_MODIFIERTYPE_PATH
};

#define SLIM_BONDIPOLICY_DEVICECAP_HTTP (SLIM_T("io.http.client"))
#define SLIM_BONDIPOLICY_DEVICECAP_HTTPS (SLIM_T("io.https.client"))
#define SLIM_BONDIPOLICY_FEATURE_HTTP (SLIM_T("http://bondi.omtp.org/netaccess/http"))
#define SLIM_BONDIPOLICY_FEATURE_HTTP_LEN 36
#define SLIM_BONDIPOLICY_FEATURE_HTTPS (SLIM_T("http://bondi.omtp.org/netaccess/https"))
#define SLIM_BONDIPOLICY_FEATURE_HTTPS_LEN 37
#define SLIM_BONDIPOLICY_FEATURE_FILESCHEME (SLIM_T("http://access-company.com/nfw/api/1.0/filescheme"))
#define SLIM_BONDIPOLICY_FEATURE_FILESCHEME_LEN 48

/* TBONDISecurityManager */

struct iTBONDISecurityManager_ {
	BONDISecurityManager_PromptProc fPromptProc;
	slim_opaque fUserData;
	slim_handle fDeviceCapHTTP;		/* TFixedString */
	slim_handle fDeviceCapHTTPS;	/* TFixedString */
	TRegExpClass fRegExpClass;
	TBONDIPolicyParser fPolicyParser;
	TBONDICertStorage fCertStorage;
};

#define TBONDISecurityManager_Lock(self) slim_handle_lock((slim_handle)(self))
#define TBONDISecurityManager_Unlock(self) slim_handle_unlock((slim_handle)(self))
#define TBONDISecurityManager_Locate(self) slim_handle_locate((slim_handle)(self))
#define TBONDISecurityManager_Unlocate(self) slim_handle_unlocate((slim_handle)(self))

#define TBONDISecurityManager_DeviceCapHTTP(self) ((slim_handle)slim_handle_peek_ptr((self), SLIM_OFFSETOF(iTBONDISecurityManager, fDeviceCapHTTP)))
#define TBONDISecurityManager_DeviceCapHTTPS(self) ((slim_handle)slim_handle_peek_ptr((self), SLIM_OFFSETOF(iTBONDISecurityManager, fDeviceCapHTTPS)))

slim_int TBONDISecurityManager_GetDERCertNum(TBONDISecurityManager self);
slim_int TBONDISecurityManager_GetDERCert(TBONDISecurityManager self, slim_int in_domain_id, TBONDIDERCert *out_cert);
slim_int TBONDISecurityManager_RootCN(TBONDISecurityManager self, slim_int in_domain_id, TString *out_str);
void TBONDISecurityManager_PromptProc(TBONDISecurityManager self, TBONDISecurityExecution in_execution, TBONDISecurityPromptInfo *in_info);
slim_int TBONDISecurityManager_Match(TBONDISecurityManager self, TString in_str, slim_char *in_s, slim_int in_len, slim_int in_type);

/* TBONDIConfigWidgetAttributeInfo */

struct TBONDIConfigWidgetAttributeInfo_ {
	TString fID;
	TString fVersion;
	slim_int fWidth;
	slim_int fHeight;
};
typedef struct TBONDIConfigWidgetAttributeInfo_ TBONDIConfigWidgetAttributeInfo;

/* TBONDICertificateInfo */

struct TBONDICertificateInfo_ {
	TString fKeyCN;
	TString fKeyRootCN;
};
typedef struct TBONDICertificateInfo_ TBONDICertificateInfo;

/* TBONDISubjectAttributeInfo */

struct TBONDISubjectAttributeInfo_ {
	slim_char *fClassName;
	TString fInstallURI;
	TString fID;
	TString fName;
	TString fVersion;
	slim_int fNetworkAccesses;
	slim_handle fNetworkAccessList; /* TString */
	TBONDICertificateInfo fDistributorKeyInfo;
	TBONDICertificateInfo fAuthorKeyInfo;
	TBONDIConfigWidgetAttributeInfo fWidgetAttribute;
};
typedef struct TBONDISubjectAttributeInfo_ TBONDISubjectAttributeInfo;

void TBONDISubjectAttributeInfo_Initialize(TBONDISubjectAttributeInfo *self);
void TBONDISubjectAttributeInfo_Finalize(TBONDISubjectAttributeInfo *self);

/* TBONDIResourceAttributeInfo */

struct TBONDIResourceAttributeInfo_ {
	slim_int fDeviceCaps;
	slim_handle fDeviceCapList; /* TFixedString */
	slim_char *fFeature;
	/* todo: param name
	slim_int fParams;
	slim_hendle fParamList;
	*/
};
typedef struct TBONDIResourceAttributeInfo_ TBONDIResourceAttributeInfo;

slim_int TBONDIResourceAttributeInfo_Initialize(TBONDIResourceAttributeInfo *self);
void TBONDIResourceAttributeInfo_Finalize(TBONDIResourceAttributeInfo *self);

/* TBONDISecurityInformation */

/*
 * in_user_data is argument of BONDISecurityExecution_New().
 */
typedef slim_int (*BONDISecurityInformation_GetSubjectAttributeProc)(slim_opaque in_user_data, TBONDISubjectAttributeInfo *out_info);
typedef slim_int (*BONDISecurityInformation_FinalizeSubjectAttributeProc)(slim_opaque in_user_data, TBONDISubjectAttributeInfo *in_info);

struct TBONDISecurityInformation_ {
	slim_opaque fUserData; /* argument of BONDISecurityExecution_New(). */
	BONDISecurityInformation_GetSubjectAttributeProc fGetSubjectAttributeProc;
	BONDISecurityInformation_FinalizeSubjectAttributeProc fFinalizeSubjectAttributeProc;
};
typedef struct TBONDISecurityInformation_ TBONDISecurityInformation;

slim_int TBONDISecurityInformation_Initialize(TBONDISecurityInformation *self, slim_opaque in_user_data);
void TBONDISecurityInformation_Finalize(TBONDISecurityInformation *self);
void TBONDISecurityInformation_SetSubjectAttributeCallback(TBONDISecurityInformation *self, BONDISecurityInformation_GetSubjectAttributeProc in_get_func, BONDISecurityInformation_FinalizeSubjectAttributeProc in_finalize_func);
slim_int TBONDISecurityInformation_GetSubjectAttributeInfo(TBONDISecurityInformation *self, TBONDISubjectAttributeInfo *out_info);
slim_int TBONDISecurityInformation_FinalizeSubjectAttributeInfo(TBONDISecurityInformation *self, TBONDISubjectAttributeInfo *in_info);
slim_int TBONDISecurityInformation_GetResourceAttributeInfo(TBONDISecurityInformation *self, TBONDISecurityManager in_manager, slim_char *in_feature,
		slim_opaque in_jscustom_mgr, slim_pix in_method_pix, slim_opaque in_argv, slim_int in_argc, TBONDIResourceAttributeInfo *out_info);
slim_int TBONDISecurityInformation_GetEnvironmentAttributeInfo(TBONDISecurityInformation *self, TBONDIEnvironmentAttributeInfo *out_info);

slim_int slimBondiGetResourceAttributePeer(slim_opaque in_manager, slim_char *in_feature, slim_opaque in_jscustom_mgr,
		slim_pix in_method_pix, slim_opaque in_argv, slim_int in_argc, TBONDIResourceAttributeInfo *out_info);

/* TBONDIPromptCache */

#define BONDI_PREF_PROMPTSTORAGE_ENTRY_DATA_SIZE				(4)	/* byte */
#define BONDI_PREF_PROMPTSTORAGE_HEADER_DATA_SIZE (1 + BONDI_PREF_PROMPTSTORAGE_ENTRY_DATA_SIZE) /* SLIM_CONFIG_WIDGET_BONDI_STORAGE_PREFERENCE_SEPARATOR + iself->fBONDIRuleNums */
#define BONDI_PREF_PROMPTSTORAGE_PREFERENCE_SEPARATOR 0xFE

enum {
	SLIM_BONDI_PROMPTSTORAGE_COOKIE_TYPE_LOAD = 0,
	SLIM_BONDI_PROMPTSTORAGE_COOKIE_TYPE_SAVE,
	SLIM_BONDI_PROMPTSTORAGE_COOKIE_TYPES
};

enum {
	SLIM_BONDI_PROMPTSTORAGE_COOKIE_STATE_NONE = 0,
	SLIM_BONDI_PROMPTSTORAGE_COOKIE_STATE_RULENUMS,
	SLIM_BONDI_PROMPTSTORAGE_COOKIE_STATE_RULE,
	SLIM_BONDI_PROMPTSTORAGE_COOKIE_STATES
};

struct TBONDIPromptCache_ {
	slim_bool fStorageDirty;
	slim_int fUsedCount;
	slim_int fAllocatedCount;
	slim_int fSerializedRuleNums;
	slim_vhandle fPromptData;
};
typedef struct TBONDIPromptCache_ TBONDIPromptCache;

struct TBONDIPromptStorageCookie_ {
	slim_int fType;
	slim_int fState;
	slim_int fRemain;
	slim_int fSize;
	slim_int fReadSize;
	slim_word fLoadBuf;
};
typedef struct TBONDIPromptStorageCookie_ TBONDIPromptStorageCookie;

slim_int TBONDIPromptCache_SetPromptResult(TBONDIPromptCache *self, slim_pix in_rule_pix, slim_int in_result,
										   slim_bool in_storage_needed);
slim_int TBONDIPromptCache_FindPromptResult(TBONDIPromptCache *self, slim_pix in_rule_pix, slim_int *out_result);
void TBONDIPromptCache_Initialize(TBONDIPromptCache *self);
void TBONDIPromptCache_Finalize(TBONDIPromptCache *self);
void TBONDIPromptStorageCookie_Initialize(TBONDIPromptStorageCookie *self, slim_int in_type);
void TBONDIPromptStorageCookie_Finalize(TBONDIPromptStorageCookie *self);
slim_int TBONDIPromptCache_SerializeStorage(TBONDIPromptCache *self, TBONDIPromptStorageCookie *inout_cookie,
											slim_char *out_buf, slim_int in_len, slim_int *out_len);
slim_int TBONDIPromptCache_DeserializeStorage(TBONDIPromptCache *self, TBONDIPromptStorageCookie *inout_cookie,
											  slim_char *in_buf, slim_int in_len, slim_int *out_len);
slim_int TBONDIPromptCache_IsStorageChanged(TBONDIPromptCache *self, slim_bool* out_changed);
slim_int TBONDIPromptCache_SerializedStorageSize(TBONDIPromptCache *self);
slim_int TBONDIPromptCache_PromptCacheInfo(TBONDIPromptCache *self,
										  TBONDISecurityPromptCacheInfo **out_info, slim_int *out_num);
void TBONDIPromptCache_ClearPromptData(TBONDIPromptCache *self);

/* TBONDISecurityDecision */

struct TBONDIElementStateInfo_ {
	slim_int fType;
	slim_pix fPolicyTreePix;
	slim_pix fCurrentChildPix;
	slim_int fPrevResult;
	slim_pix fPrevRulePix;
};
typedef struct TBONDIElementStateInfo_ TBONDIElementStateInfo;

#define TBONDIPolicyStack TOpaqueList

struct TBONDISecurityDecision_ {
	slim_int fPDPState;
	slim_int fResult;
	slim_int fPromptType;
	slim_int fPromptResult;
	slim_pix fRulePix;
	TBONDIPolicyStack fStack;
	TBONDISecurityManager fSecurityManager;
	TBONDISecurityExecution fPEP; /* for prompt callback function */
	TBONDISecurityInformation fPIP;
	TBONDISubjectAttributeInfo fSubjectAttr;
	TBONDIResourceAttributeInfo fResourceAttr;
	TBONDIEnvironmentAttributeInfo fEnvironmentAttr;
	TBONDIPromptCache fPromptCache;
};
typedef struct TBONDISecurityDecision_ TBONDISecurityDecision;

slim_int TBONDISecurityDecision_Initialize(TBONDISecurityDecision *self, TBONDISecurityManager in_security_manager,
										   TBONDISecurityExecution in_execution, slim_opaque in_user_data);
void TBONDISecurityDecision_Finalize(TBONDISecurityDecision *self);
slim_int TBONDISecurityDecision_CheckPolicy(TBONDISecurityDecision *self, slim_char *in_feature,
						slim_opaque in_jscustom_manager, slim_pix in_method_pix,
						slim_opaque in_argv, slim_int in_argc, slim_int *out_result);
void TBONDISecurityDecision_ReplyPrompt(TBONDISecurityDecision *self, slim_int in_result);
slim_int TBONDISecurityDecision_IsPromptStorageChanged(TBONDISecurityDecision *self, slim_bool* out_changed);
slim_int TBONDISecurityDecision_SerializedPromptStorageSize(TBONDISecurityDecision *self, slim_int* out_size);
slim_int TBONDISecurityDecision_SerializePromptStorage(TBONDISecurityDecision *self, TBONDIPromptStorageCookie *inout_cookie,
													   slim_char *out_buf, slim_int in_len, slim_int *out_len);
slim_int TBONDISecurityDecision_DeserializePromptStorage(TBONDISecurityDecision *self, TBONDIPromptStorageCookie *inout_cookie,
														 slim_char *in_buf, slim_int in_len, slim_int *out_len);
slim_int TBONDISecurityDecision_PromptCacheInfo(TBONDISecurityDecision *self,
										  TBONDISecurityPromptCacheInfo **out_info, slim_int *out_num);
void TBONDISecurityDecision_ClearPromptData(TBONDISecurityDecision *self);

/* TBONDISecurityExecution */

struct iTBONDISecurityExecution_ {
	TBONDISecurityDecision fPDP;
};
typedef struct iTBONDISecurityExecution_ iTBONDISecurityExecution;

#define TBONDISecurityExecution_Lock(self) slim_handle_lock((slim_handle)(self))
#define TBONDISecurityExecution_Unlock(self) slim_handle_unlock((slim_handle)(self))
#define TBONDISecurityExecution_Locate(self) slim_handle_locate((slim_handle)(self))
#define TBONDISecurityExecution_Unlocate(self) slim_handle_unlocate((slim_handle)(self))

/*
 * in_user_data is TWidget or TWidgetInstaller instance.
 * used in GetSubjectAttributeProc function.
 */
TBONDISecurityExecution BONDISecurityExecution_New(TBONDISecurityManager in_manager, slim_opaque in_user_data);
void TBONDISecurityExecution_SetSubjectAttributeCallback(TBONDISecurityExecution self, BONDISecurityInformation_GetSubjectAttributeProc in_get_func, BONDISecurityInformation_FinalizeSubjectAttributeProc in_finalize_func);
slim_int TBONDISecurityExecution_CheckPolicy(TBONDISecurityExecution self, slim_char *in_feature,
						slim_opaque in_jscustom_manager, slim_pix in_method_pix,
						slim_opaque in_argv, slim_int in_argc, slim_int *out_result);
void TBONDISecurityExecution_Delete(TBONDISecurityExecution self);
slim_int TBONDISecurityExecution_IsPromptStorageChanged(TBONDISecurityExecution self, slim_bool* out_changed);
slim_int TBONDISecurityExecution_SerializedPromptStorageSize(TBONDISecurityExecution self, slim_int* out_size);
slim_int TBONDISecurityExecution_SerializePromptStorage(TBONDISecurityExecution self, TBONDIPromptStorageCookie *inout_cookie,
														slim_char *out_buf, slim_int in_len, slim_int *out_len);
slim_int TBONDISecurityExecution_DeserializePromptStorage(TBONDISecurityExecution self, TBONDIPromptStorageCookie *inout_cookie,
														  slim_char *in_buf, slim_int in_len, slim_int *out_len);
slim_int TBONDISecurityExecution_PromptCacheInfo(TBONDISecurityExecution self,
										  TBONDISecurityPromptCacheInfo **out_info, slim_int *out_num);
void TBONDISecurityExecution_ClearPromptData(TBONDISecurityExecution self);

SLIM_END_C_LINKAGE

#endif /* SLIM_CONFIG_USE_BONDI_SECURITY */

#endif /* WIDGET_SECURITY_MGR_H_PRIVATE */
