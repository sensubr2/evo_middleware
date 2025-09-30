/*
	bondi_security_peer.c
	Copyright(c) 2009-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/


#include <slim/slim.h>

#ifdef SLIM_CONFIG_USE_BONDI_SECURITY

#include <slim/widget/widgetplayer/widget/widget.h>
#include <slim/private/widget/widgetplayer/widget/widget.h>
#include <slim/private/widget/widgetplayer/widget/jscustom.h>
#include <slim/widget/widgetmanager/libwidgetmgr/wm_peer_security.h>
#include <slim/private/widget/bondisecuritymgr/bondisecuritymgr.h>

#include <slim/private/widget/widgetmanager/libwidgetmgr/wm_appdata_p.h>

static slim_int
GetSubjectAttributeProc(slim_opaque in_user_data, TBONDISubjectAttributeInfo *out_info)
{
	TWidget widget;
	TWidgetContent content;
	iTWidgetContent *icontent;
	slim_int ret;
	slim_bool trusted;

	widget = (TWidget)in_user_data;

	content = TWidget_WidgetContent(widget);
	icontent = TWidgetContent_Lock(content);
	out_info->fClassName = SLIM_T("widget");
	out_info->fInstallURI = icontent->fConfigXMLInfo.fXWidget.fDistributeURL;
	out_info->fID = icontent->fConfigXMLInfo.fID;
	out_info->fName = icontent->fConfigXMLInfo.fTitle;
	out_info->fVersion = icontent->fConfigXMLInfo.fVersion;
	if (icontent->fConfigXMLInfo.fEngineVersion == SLIM_WIDGET_CONTENT_ENGINE_VERSION_NFW2X) {
		out_info->fDistributorKeyInfo.fKeyCN = icontent->fSignatureCNInfo.fKeyCN;
		ret = TWidget_RootCN(widget, &icontent->fSignatureCNInfo.fKeyRootCN, WM_SIGNATURE_TYPE_SIGNATURE, &trusted);
		if (ret == SLIM_E_OK) {
			out_info->fDistributorKeyInfo.fKeyRootCN = icontent->fSignatureCNInfo.fKeyRootCN;
		} else {
			out_info->fDistributorKeyInfo.fKeyRootCN = slim_nil;
		}
		if (!trusted) {
			out_info->fDistributorKeyInfo.fKeyCN = slim_nil;
		}
	} else { /* SLIM_WIDGET_CONTENT_ENGINE_VERSION_NFW30 */
		out_info->fDistributorKeyInfo.fKeyCN = icontent->fDistributorSignatureCNInfo.fKeyCN;
		ret = TWidget_RootCN(widget, &icontent->fDistributorSignatureCNInfo.fKeyRootCN,
							WM_SIGNATURE_TYPE_DISTRIBUTORSIGNATURE, &trusted);
		if (ret == SLIM_E_OK) {
			out_info->fDistributorKeyInfo.fKeyRootCN = icontent->fDistributorSignatureCNInfo.fKeyRootCN;
		} else {
			out_info->fDistributorKeyInfo.fKeyRootCN = slim_nil;
		}
		if (!trusted) {
			out_info->fDistributorKeyInfo.fKeyCN = slim_nil;
		}
		out_info->fAuthorKeyInfo.fKeyCN = icontent->fAuthorSignatureCNInfo.fKeyCN;
		ret = TWidget_RootCN(widget, &icontent->fAuthorSignatureCNInfo.fKeyRootCN,
							WM_SIGNATURE_TYPE_AUTHORSIGNATURE, &trusted);
		if (ret == SLIM_E_OK) {
			out_info->fAuthorKeyInfo.fKeyRootCN = icontent->fAuthorSignatureCNInfo.fKeyRootCN;
		} else {
			out_info->fAuthorKeyInfo.fKeyRootCN = slim_nil;
		}
		if (!trusted) {
			out_info->fAuthorKeyInfo.fKeyCN = slim_nil;
		}
	}
	out_info->fWidgetAttribute.fID = out_info->fID;
	out_info->fWidgetAttribute.fVersion = out_info->fVersion;
	out_info->fWidgetAttribute.fWidth = icontent->fConfigXMLInfo.fWidth;
	out_info->fWidgetAttribute.fHeight = icontent->fConfigXMLInfo.fHeight;

	out_info->fNetworkAccesses = icontent->fNetworkAccesses;
	out_info->fNetworkAccessList = icontent->fNetworkAccessList;

	TWidgetContent_Unlock(content);

	return SLIM_E_OK;
}

static slim_int
FinalizeSubjectAttributeProc(slim_opaque in_user_data, TBONDISubjectAttributeInfo *in_info)
{
	return SLIM_E_OK;
}

slim_opaque
slimWidgetCreateSecurityExecutionPeer(slim_opaque in_manager, slim_opaque in_user_data)
{
	TBONDISecurityExecution execution;

	execution = BONDISecurityExecution_New((TBONDISecurityManager)in_manager, in_user_data);
	if (execution == slim_nil) {
		return slim_nil;
	}

	TBONDISecurityExecution_SetSubjectAttributeCallback(execution, GetSubjectAttributeProc, FinalizeSubjectAttributeProc);

	return (slim_opaque)execution;
}

void
slimWidgetDeleteSecurityExecutionPeer(slim_opaque in_execution)
{
	TBONDISecurityExecution_Delete((TBONDISecurityExecution)in_execution);
}

slim_int
slimBondiGetResourceAttributePeer(slim_opaque in_manager, slim_char *in_feature, slim_opaque in_jscustom_mgr, slim_pix in_method_pix,
					slim_opaque in_argv, slim_int in_argc, TBONDIResourceAttributeInfo *out_info)
{
	TJSCustomProperty_Method *property;
	slim_bool ok;

	SLIM_ASSERT(in_feature != slim_nil);

	out_info->fFeature = in_feature;

	/* todo: feature install url */
	/* todo: feature Cert info */

	if ((TJSCustomManager *)in_jscustom_mgr == slim_nil) {
		if (slim_ss_streq_ss(in_feature, SLIM_BONDIPOLICY_FEATURE_FILESCHEME_LEN,
			SLIM_BONDIPOLICY_FEATURE_FILESCHEME, SLIM_BONDIPOLICY_FEATURE_FILESCHEME_LEN)) {
			out_info->fDeviceCaps = 0;
			out_info->fDeviceCapList = slim_nil;
			return SLIM_E_OK;
		}
		out_info->fDeviceCaps = 1;
		ok = slim_ss_streq_ss(in_feature, SLIM_BONDIPOLICY_FEATURE_HTTPS_LEN, SLIM_BONDIPOLICY_FEATURE_HTTPS, SLIM_BONDIPOLICY_FEATURE_HTTPS_LEN);
		if (ok) {
			out_info->fDeviceCapList = TBONDISecurityManager_DeviceCapHTTPS((TBONDISecurityManager)in_manager);
		} else {
			out_info->fDeviceCapList = TBONDISecurityManager_DeviceCapHTTP((TBONDISecurityManager)in_manager);
		}
		return SLIM_E_OK;
	}
	
	if (in_method_pix == slim_pix_nil) {
		out_info->fDeviceCaps = 0;
		out_info->fDeviceCapList = slim_nil;
		return SLIM_E_OK;
	}

	property = TJSCustomManager_LocateItem((TJSCustomManager *)in_jscustom_mgr, in_method_pix);
	out_info->fDeviceCaps = property->fDeviceCaps;
	out_info->fDeviceCapList = property->fDeviceCapList;
	TJSCustomManager_UnlocateItem((TJSCustomManager *)in_jscustom_mgr, in_method_pix);

	/* todo: param name*/

	return SLIM_E_OK;
}

slim_int
slimWidgetCheckSecurityPolicyByPropertyPeer(slim_opaque in_execution, slim_char *in_feature,
									   slim_opaque in_jscustom_manager, slim_pix in_property_pix,
									   slim_opaque in_argv, slim_int in_argc, slim_int *out_result)
{
	slim_int result, policy;

	result = TBONDISecurityExecution_CheckPolicy((TBONDISecurityExecution)in_execution, in_feature,
								in_jscustom_manager, in_property_pix, in_argv, in_argc, &policy);

	if (result != SLIM_E_OK) {
		return result;
	}

	*out_result = SLIM_BONDI_SECURITYPOLICY_DENY;
	if (policy == SLIM_BONDIPOLICY_RESULT_PERMIT) {
		*out_result = SLIM_WIDGET_SECURITYPOLICY_PERMISSION_ALLOW;
	}

	return SLIM_E_OK;
}

slim_int
slimWidgetCheckSecurityPolicyByNetaccessPeer(slim_opaque in_execution, TURLString in_url, slim_int in_method,
											 slim_char *in_conn, slim_int *out_result)
{
	TJSCustomValue *argv;
	slim_char *feature, *url;
	slim_int i, argc, result, policy;

	policy = SLIM_BONDIPOLICY_RESULT_DENY;
	argc = 3;
	argv = slim_memory_alloc(argc * sizeof(TJSCustomValue));
	if (argv == slim_nil) {
		return SLIM_E_NOMEM;
	}

	for (i = 0; i < argc; i++) {
		TJSCustomValue_Initialize(&argv[i]);
	}
	TJSCustomValue_SetInteger(&argv[0], in_method);
	TJSCustomValue_SetObject(&argv[1], (slim_opaque)in_url);
	TJSCustomValue_SetString(&argv[2], in_conn);
	/**
	 * When type of value is SLIM_JSCUSTOMVALUE_TYPE_ERROR in TJSCustomValue_SetString(),
	 * it is memory shortage. 
	 */
	if (TJSCustomValue_Type(&argv[2]) == SLIM_JSCUSTOMVALUE_TYPE_ERROR) {
		result = SLIM_E_NOMEM;
		goto exit;
	}

	url = TURLString_Locate(in_url);
	if (slim_ss_streq_ss(url, 8, SLIM_T("https://"), 8)) {
		feature = SLIM_BONDIPOLICY_FEATURE_HTTPS;
	} else if (slim_ss_streq_ss(url, 7, SLIM_T("http://"), 7)){
		feature = SLIM_BONDIPOLICY_FEATURE_HTTP;
	} else {
		TURLString_Unlocate(in_url);
		result = SLIM_E_OK;
		policy = SLIM_BONDIPOLICY_RESULT_PERMIT;
		goto exit;
	}
	TURLString_Unlocate(in_url);

	result = TBONDISecurityExecution_CheckPolicy((TBONDISecurityExecution)in_execution, feature,
								slim_nil, slim_pix_nil, (slim_opaque)argv, argc, &policy);

exit:
	for (i = 0; i < argc; i++) {
		TJSCustomValue_Finalize(&argv[i]);
	}

	slim_memory_free(argv);

	if (result != SLIM_E_OK) {
		return result;
	}

	*out_result = SLIM_BONDI_SECURITYPOLICY_DENY;
	if (policy == SLIM_BONDIPOLICY_RESULT_PERMIT) {
		*out_result = SLIM_BONDI_SECURITYPOLICY_PERMIT;
	} 

	return SLIM_E_OK;
}

slim_int
slimWidgetCheckSecurityPolicyBySchemePeer(slim_opaque in_execution, slim_int *out_result)
{
	slim_int policy, result;

	result = TBONDISecurityExecution_CheckPolicy((TBONDISecurityExecution)in_execution, SLIM_BONDIPOLICY_FEATURE_FILESCHEME, slim_nil,
										slim_pix_nil, slim_nil, 0, &policy);
	if (result != SLIM_E_OK) {
		return result;
	}

	*out_result = SLIM_BONDI_SECURITYPOLICY_DENY;
	if (policy == SLIM_BONDIPOLICY_RESULT_PERMIT) {
		*out_result = SLIM_BONDI_SECURITYPOLICY_PERMIT;
	} 

	return SLIM_E_OK;
}

static slim_int
JSCustomManagerCheckSecurityPolicyByObject(slim_opaque in_manager, slim_opaque in_execution,
					slim_char *in_feature, slim_pix in_property_pix, slim_int *out_result)
{
	TJSCustomManager *manager;
	TJSCustomProperty *property;
	slim_pix pix;
	slim_int type, ret, policy;
	slim_char *feature;
	slim_bool ignore_policy;

	manager = (TJSCustomManager *)in_manager;

	policy = SLIM_BONDIPOLICY_RESULT_DENY;

	pix = TJSCustomManager_FirstChild(manager, in_property_pix);
	SLIM_ASSERT(pix != slim_pix_nil);
	/* todo: handling for pix == slim_pix_nil */
	while (pix != slim_pix_nil) {
		property = TJSCustomManager_LockItem(manager, pix);
		type = property->uCommon.fType;
		ignore_policy = property->uCommon.fFlag & SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_POLICY;
		if (ignore_policy) {
			TJSCustomManager_UnlockItem(manager, pix);
			pix = TJSCustomManager_NextItem(manager, pix);
			continue;
		}
		switch (type) {
		case SLIM_JSCUSTOMPROPERTY_TYPE_METHOD:
		case SLIM_JSCUSTOMPROPERTY_TYPE_ATTRIBUTE:
			feature = TFixedString_Lock(property->uCommon.fFeature);
			ret = TBONDISecurityExecution_CheckPolicy((TBONDISecurityExecution)in_execution, feature,
												in_manager, pix, slim_nil, 0, &policy);
			TFixedString_Unlock(property->uCommon.fFeature);
			break;
		case SLIM_JSCUSTOMPROPERTY_TYPE_OBJECT:
			ret = SLIM_E_OK;
			policy = SLIM_BONDIPOLICY_RESULT_PERMIT;
			break;
		default:
			SLIM_ASSERT(slim_false);
			ret = SLIM_E_GENERIC;
		}
		TJSCustomManager_UnlockItem(manager, pix);
		if (ret != SLIM_E_OK) {
			return ret;
		}

		if (policy != SLIM_BONDIPOLICY_RESULT_PERMIT) {
			*out_result = policy;
			return SLIM_E_OK;
		}

		pix = TJSCustomManager_NextItem(manager, pix);
	}

	*out_result = SLIM_BONDIPOLICY_RESULT_PERMIT;
	return SLIM_E_OK;
}

slim_int
widgetmgrCheckSecurityPolicyPeer(slim_opaque in_widget_class, slim_opaque in_execution, slim_char *in_feature,
								 slim_pix in_property_pix, slim_int *out_result)
{
	TWidgetClass *widget_class;
	slim_opaque jscustom_manager;
	TJSCustomProperty *property;
	slim_int type, result, policy;
	slim_bool ignore_policy;

	widget_class = (TWidgetClass *)in_widget_class;

	jscustom_manager = (slim_opaque)&widget_class->fJSCustomClass.fJSCustomManager;

	property = TJSCustomManager_LockItem(&widget_class->fJSCustomClass.fJSCustomManager, in_property_pix);
	type = property->uCommon.fType;
	ignore_policy = property->uCommon.fFlag & SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_POLICY;
	TJSCustomManager_UnlockItem(&widget_class->fJSCustomClass.fJSCustomManager, in_property_pix);
	if (ignore_policy) {
		*out_result = WIDGETMGR_SECURITYPOLICY_PERMIT;
		return SLIM_E_OK;
	}

	SLIM_ASSERT(in_feature != slim_nil);
	policy = SLIM_BONDIPOLICY_RESULT_DENY;
	switch (type) {
	case SLIM_JSCUSTOMPROPERTY_TYPE_OBJECT:
		result = JSCustomManagerCheckSecurityPolicyByObject(jscustom_manager, in_execution, in_feature,
								in_property_pix, &policy);
		break;
	case SLIM_JSCUSTOMPROPERTY_TYPE_ATTRIBUTE:
	case SLIM_JSCUSTOMPROPERTY_TYPE_METHOD:
		result = TBONDISecurityExecution_CheckPolicy((TBONDISecurityExecution)in_execution, in_feature,
								jscustom_manager, in_property_pix, slim_nil, 0, &policy);
		break;
	default:
		SLIM_ASSERT(slim_false);
		result = SLIM_E_GENERIC;
		break;
	}

	if (result != SLIM_E_OK) {
		return result;
	}

	*out_result = WIDGETMGR_SECURITYPOLICY_DENY;
	if (policy == SLIM_BONDIPOLICY_RESULT_PERMIT) {
		*out_result = WIDGETMGR_SECURITYPOLICY_PERMIT;
	}

	return SLIM_E_OK;
}

slim_int
slimWidgetPromptCacheInfoPeer(slim_opaque in_execution, TBONDISecurityPromptCacheInfo **out_info,
								slim_int *out_num)
{
	return TBONDISecurityExecution_PromptCacheInfo((TBONDISecurityExecution)in_execution, out_info, out_num);
}

void
slimWidgetClearPromptDataPeer(slim_opaque in_execution)
{
	TBONDISecurityExecution_ClearPromptData((TBONDISecurityExecution)in_execution);
}

void
slimWidgetShowBONDIPromptPeer(slim_opaque in_manager, slim_opaque in_execution, TBONDISecurityPromptInfo *in_prompt_info)
{
	TBONDISecurityManager_PromptProc((TBONDISecurityManager)in_manager, (TBONDISecurityExecution)in_execution, in_prompt_info);
}

slim_int
slimWidgetGetPromptResultPeer(slim_opaque in_execution)
{
	return TBONDISecurityExecution_PromptResult((TBONDISecurityExecution)in_execution);
}

void
slimWidgetSetPromptResultPeer(slim_opaque in_execution, slim_int in_prompt_result)
{
	TBONDISecurityExecution_SetPromptResult((TBONDISecurityExecution)in_execution, in_prompt_result);
}

slim_int
slimWidgetSecurityRootCNPeer(slim_opaque in_security_mgr, slim_int in_domain_id, TString *out_str)
{
	TBONDISecurityManager security_mgr;
	slim_int result;

	security_mgr = (TBONDISecurityManager)in_security_mgr;

	result = TBONDISecurityManager_RootCN(security_mgr, in_domain_id, out_str);

	return result;
}

slim_int
widgetmgrGetWidgetCertNumPeer(slim_opaque in_userdata)
{
	return TBONDISecurityManager_GetDERCertNum((TBONDISecurityManager)in_userdata);
}

slim_int
widgetmgrGetWidgetCertPeer(TWMCertListImportInfo *out_cert, slim_int in_domain_id, slim_opaque in_userdata)
{
	slim_int result;
	TBONDIDERCert der_cert;
	iTBONDIDERCert *ider_cert;
	slim_byte *value;

	result = TBONDISecurityManager_GetDERCert((TBONDISecurityManager)in_userdata, in_domain_id, &der_cert);
	if (result != SLIM_E_OK) {
		return result;
	}

	out_cert->fStoreType = WIDGETMGR_SECURITY_STORE_TYPE_ROM;
	ider_cert = TBONDIDERCert_Lock(der_cert);
	out_cert->fDERCert = slim_memory_alloc(ider_cert->fDERCertLen * sizeof(slim_byte));
	if (out_cert->fDERCert == slim_nil) {
		TBONDIDERCert_Unlock(der_cert);
		return SLIM_E_NOMEM;
	}
	value = (slim_byte*)slim_handle_locate(ider_cert->fDERCert);
	slim_memcpy(out_cert->fDERCert, value, ider_cert->fDERCertLen);
	out_cert->fDERCertLen = ider_cert->fDERCertLen;
	slim_handle_unlocate(ider_cert->fDERCert);
	TBONDIDERCert_Unlock(der_cert);
	out_cert->fName = slim_nil;

	return SLIM_E_OK;
}

void
widgetmgrFreeWidgetCertPeer(TWMCertListImportInfo *in_cert, slim_int in_domain_id, slim_opaque in_userdata)
{
	if (in_cert->fName != slim_nil) {
		slim_memory_free(in_cert->fName);
	}
	if (in_cert->fDERCert != slim_nil) {
		slim_memory_free(in_cert->fDERCert);
	}
}
#endif /* SLIM_CONFIG_USE_BONDI_SECURITY */
