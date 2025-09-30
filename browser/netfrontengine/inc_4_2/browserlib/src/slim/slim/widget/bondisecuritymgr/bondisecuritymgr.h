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

#ifndef BONDI_SECURITY_MGR_H
#define BONDI_SECURITY_MGR_H

#include <slim/slim.h>

#ifdef SLIM_CONFIG_USE_BONDI_SECURITY

SLIM_BEGIN_C_LINKAGE

/* This is an instance to check security. */
typedef struct iTBONDISecurityExecution_ **TBONDISecurityExecution;

/* TBONDIEnvironmentAttributeInfo */

struct TBONDIEnvironmentAttributeInfo_ {
	slim_char *fRoaming;
	slim_char *fBearerType;
};
typedef struct TBONDIEnvironmentAttributeInfo_ TBONDIEnvironmentAttributeInfo;

/**
 * Get environment attribute information
 *
 * @param[out]  out_info     TBONDIEnvironmentAttributeInfo instance
 *
 * @retval  SLIM_E_OK        Succeeded
 * @retval  SLIM_E_GENERIC   Other error
 *
 * When environment attribute doesn't support it, out_info members are slim_nil.
 * There is no timing to free memory region after calling this peer.
 * Once out_info retrieved, this variable must not be changed during an application is running..
 */
SLIM_API slim_int slimBondiGetEnvironmentAttrPeer(TBONDIEnvironmentAttributeInfo *out_info);

/* TBONDISecurityPromptInfo */
enum {
	SLIM_BONDIPOLICY_PROMPT_TYPE_BLANKET = 0,
	SLIM_BONDIPOLICY_PROMPT_TYPE_SESSION,
	SLIM_BONDIPOLICY_PROMPT_TYPE_ONESHOT,
	SLIM_BONDIPOLICY_PROMPT_TYPE_NETWORKACCESS,
	SLIM_BONDIPOLICY_PROMPT_TYPES
};

enum {
	SLIM_BONDIPOLICY_PROMPT_RESULT_ALLOW = 0,
	SLIM_BONDIPOLICY_PROMPT_RESULT_DISALLOW,
	SLIM_BONDIPOLICY_PROMPT_RESULT_DISALLOWALWAYS,
	SLIM_BONDIPOLICY_PROMPT_RESULTS
};

struct TBONDISecurityPromptCacheInfo_ {
	slim_int fRulePix;
	slim_int fSettingType;
	slim_int fSelectedRuleResult;
};
typedef struct TBONDISecurityPromptCacheInfo_ TBONDISecurityPromptCacheInfo;

struct TBONDISecurityPromptInfo_ {
	slim_int fPromptType;
	TString fWidgetId;
	TString fWidgetName;
	slim_char *fFeature;
	slim_int fDeviceCaps;
	slim_handle fDeviceCapList;
};
typedef struct TBONDISecurityPromptInfo_ TBONDISecurityPromptInfo;

/**
 * Prompt callback function
 *
 * @param[in]  in_user_data  user data of TBONDISecurityManager
 * @param[in]  in_execution  TBONDISecurityExecution instance
 * @param[in]  in_info       TBONDISecurityPromptInfo instance
 *
 * @retval  None
 */
typedef void (*BONDISecurityManager_PromptProc)(slim_opaque in_user_data, TBONDISecurityExecution in_execution, TBONDISecurityPromptInfo *in_info);

/**
 * Reply prompt result
 *
 * @param[in]  self          TBONDISecurityExecution instance, argument of Prompt callback function
 * @param[in]  in_result     Prompt result, reference enum
 *
 * @retval  None
 */
SLIM_API void TBONDISecurityExecution_ReplyPrompt(TBONDISecurityExecution self, slim_int in_result);

/**
 * Gets prompt result
 *
 * @param[in]  self          TBONDISecurityExecution instance, argument of Prompt callback function
 *
 * @retval  prompt result, reference enum
 */
SLIM_API slim_int TBONDISecurityExecution_PromptResult(TBONDISecurityExecution self);

/**
 * Sets prompt result
 *
 * @param[in]  self          TBONDISecurityExecution instance, argument of Prompt callback function
 * @param[in]  in_result     prompt_result
 *
 * @retval  void
 */
SLIM_API void TBONDISecurityExecution_SetPromptResult(TBONDISecurityExecution self, slim_int in_result);

/* TBONDISecurityManager */

typedef struct iTBONDISecurityManager_ iTBONDISecurityManager;
typedef struct iTBONDISecurityManager_ **TBONDISecurityManager;

/**
 * Create TBONDISecurityManager
 *
 * @param[in]  in_user_data  User data
 *
 * @retval  TBONDISecurityManager instance
 */
SLIM_API TBONDISecurityManager BONDISecurityManager_New(slim_opaque in_user_data);

/**
 * Apply policy xml
 *
 * @param[in]  self          TBONDISecurityManager instance
 * @param[in]  in_xml        Policy xml string
 * @param[in]  in_len        Length of in_xml
 *
 * @retval  SLIM_E_OK        Succeeded
 * @retval  SLIM_E_NOMEM     Insufficient memory
 * @retval  SLIM_E_INVAL     Policy xml parse error
 * @retval  SLIM_E_GENERIC   Other error
 */
SLIM_API slim_int TBONDISecurityManager_ApplyPolicyXML(TBONDISecurityManager self, slim_char *in_xml, slim_int in_len);

/**
 * Set prompt callback function
 *
 * @param[in]  self           TBONDISecurityManager instance
 * @param[in]  in_func        Callback function
 *
 * @retval  None
 */
SLIM_API void TBONDISecurityManager_SetPromptSecurityCallback(TBONDISecurityManager self, BONDISecurityManager_PromptProc in_func);

/**
 * Delete TBONDISecurityManager
 *
 * @param[in]  self TBONDISecurityManager instance
 *
 * @return  None
 */
SLIM_API void TBONDISecurityManager_Delete(TBONDISecurityManager self);

enum {
	SLIM_BONDI_E_CERT_FULL = SLIM_E_enum_tail - 22,
	SLIM_BONDI_E_DECODE,
	SLIM_BONDI_E_SAME,
	SLIM_BONDI_E_EXPIRED,
	SLIM_BONDI_E_SELFSIGN,
	SLIM_BONDI_E_VERIFY_XML_SIGNATURE
};

SLIM_API slim_int TBONDISecurityManager_ImportCert(TBONDISecurityManager self, TCertListImportInfo *in_info);
SLIM_API slim_int TBONDISecurityManager_ImportCertForContents(TBONDISecurityManager self, TCertListImportInfo *in_info);

/* Debug Symbols */

#ifdef SLIM_CONFIG_DEBUG

/*
 * Define the following symbol if you want to use TBONDISecurityManager_TEST() in order to do unit
 * test for the BONDI Security Manager.
 */
#define SLIM_CONFIG_DEBUG_WIDGET_BONDI_SECURITYMGR_TEST
#ifdef SLIM_CONFIG_DEBUG_WIDGET_BONDI_SECURITYMGR_TEST
SLIM_API void TBONDISecurityManager_TEST(void);
#endif /* SLIM_CONFIG_DEBUG_WIDGET_BONDI_SECURITYMGR_TEST */

/*
 * Define the following symbol if you want to use TBONDISecurityDecision_TEST() in order to do unit
 * test for the BONDI Security Policy Decision Point.
 */
#define SLIM_CONFIG_DEBUG_WIDGET_BONDI_DECISION_TEST
#ifdef SLIM_CONFIG_DEBUG_WIDGET_BONDI_DECISION_TEST
SLIM_API void TBONDISecurityDecision_TEST(void);
#endif /* SLIM_CONFIG_DEBUG_WIDGET_BONDI_DECISION_TEST */

/*
 * Define the following symbol if you want to use TBONDIPolicyParser_TEST() in order to do unit
 * test for the BONDI Security Policy Administration Point.
 */
#define SLIM_CONFIG_DEBUG_WIDGET_BONDI_POLICYPARSER_TEST
#ifdef SLIM_CONFIG_DEBUG_WIDGET_BONDI_POLICYPARSER_TEST
SLIM_API void TBONDIPolicyParser_TEST(void);
#endif /* SLIM_CONFIG_DEBUG_WIDGET_BONDI_POLICYPARSER_TEST */

/*
 * Define the following symbol if you want to use TBONDIPromptCache_TEST() in order to do unit
 * test for the BONDI Prompt Cache.
 */
#define SLIM_CONFIG_DEBUG_WIDGET_BONDI_PROMPTCACHE
#ifdef SLIM_CONFIG_DEBUG_WIDGET_BONDI_PROMPTCACHE
SLIM_API void TBONDIPromptCache_TEST(void);
#endif /* SLIM_CONFIG_DEBUG_WIDGET_BONDI_PROMPTCACHE */

#endif /* SLIM_CONFIG_DEBUG */


SLIM_END_C_LINKAGE

#endif /* SLIM_CONFIG_USE_BONDI_SECURITY */

#endif /* WIDGET_SECURITY_MGR_H */
