/*
	widgetinstall.c
	Copyright(c) 2007-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libcore.h>
#include <slim/widget/widgetmanager/libwidgetmgr/wm_storage.h>
#include <slim/widget/widgetmanager/libwidgetmgr/wm_appdata.h>
#include <slim/widget/widgetmanager/libwidgetmgr/wm_security.h>
#include <slim/private/widget/widgetmanager/libwidgetmgr/widgetdownloader.h>
#include <slim/widget/widgetmanager/libwidgetmgr/widgetinstall.h>
#include <slim/private/widget/widgetmanager/libwidgetmgr/widgetinstall_p.h>
#include <slim/widget/widgetmanager/libwidgetmgr/wmconfig.h>
#include <slim/widget/widgetmanager/libwidgetmgr/wm_peer_security.h>
#include <slim/private/widget/widgetmanager/libwidgetmgr/wm_appdata_p.h>
#include <slim/private/widget/widgetmanager/libwidgetmgr/wm_packageunzip_p.h>
#include <slim/private/widget/widgetmanager/libwidgetmgr/wm_package_p.h>
#include <slim/private/widget/widgetmanager/libwidgetmgr/wm_wdf_p.h>
#include <slim/widget/widgetutil/widgetutil.h>

#ifdef SLIM_CONFIG_USE_WIDGETMANAGER

#ifdef SLIM_CONFIG_USE_BONDI_SECURITY

static slim_int
GetSubjectAttributeProc(slim_opaque in_user_data, TBONDISubjectAttributeInfo *out_info)
{
	TWidgetInstaller self;
	iTWidgetInstaller *iself;
	TWMAppData appdata;
	iTWMAppData *iappdata;
	slim_char *attr;
	slim_int result, width, height;
	slim_char *uri;
	slim_int uri_len;
	slim_int i;
	TString *networkaccess;
	slim_int engine_version;

	self = (TWidgetInstaller)in_user_data;
	iself = TWidgetInstaller_Locate(self);
	appdata = iself->fNewAppData;
	result = TWMAppData_AttributeInteger(iself->fNewAppData, WM_TAG_WIDGET_ENGINE_VERSION, &engine_version);
	if (result != SLIM_E_OK) {
		SLIM_ASSERT(slim_false);
		/* for safety */
		engine_version = SLIM_WIDGET_CONTENT_ENGINE_VERSION_NFW30;
	}
	if (engine_version == SLIM_WIDGET_CONTENT_ENGINE_VERSION_NFW2X) {
		out_info->fDistributorKeyInfo.fKeyCN = iself->fSignatureCertInfo.fKeyCN;
		out_info->fDistributorKeyInfo.fKeyRootCN = iself->fSignatureCertInfo.fKeyRootCN;
	} else { /* SLIM_WIDGET_CONTENT_ENGINE_VERSION_NFW30 */
		out_info->fDistributorKeyInfo.fKeyCN = iself->fDistributorSignatureCertInfo.fKeyCN;
		out_info->fDistributorKeyInfo.fKeyRootCN = iself->fDistributorSignatureCertInfo.fKeyRootCN;
		out_info->fAuthorKeyInfo.fKeyCN = iself->fAuthorSignatureCertInfo.fKeyCN;
		out_info->fAuthorKeyInfo.fKeyRootCN = iself->fAuthorSignatureCertInfo.fKeyRootCN;
	}
	TWidgetInstaller_Unlocate(self);

	iappdata = TWMAppData_Lock(appdata);

	result = TWMWdf_Get(&iappdata->fManifest, WM_TAG_WIDGET_WIDTH, 0, &attr);
	SLIM_ASSERT(result >= 0); /* result was checked with TWMAppData_DefaultCheckPackage() */
	width = slim_ss_atoi(attr, result, slim_nil, slim_nil);
	SLIM_ASSERT(width >= 0); /* width was checked with TWMAppData_DefaultCheckPackage() */

	result = TWMWdf_Get(&iappdata->fManifest, WM_TAG_WIDGET_HEIGHT, 0, &attr);
	SLIM_ASSERT(result >= 0); /* result was checked with TWMAppData_DefaultCheckPackage() */
	height = slim_ss_atoi(attr, result, slim_nil, slim_nil);
	SLIM_ASSERT(height >= 0); /* height was checked with TWMAppData_DefaultCheckPackage() */

	TWMAppData_Unlock(appdata);

	out_info->fClassName = SLIM_T("widget");
	uri_len = TWMAppData_AttributeString(appdata, WM_TAG_WIDGET_XWIDGET_DISTRIBUTEURL, &uri);
	if (uri_len <= 0) {
		out_info->fInstallURI = slim_nil;
	} else {
		out_info->fInstallURI = String_NewSS(uri, uri_len);
	}
	out_info->fID = TWMAppData_IDName(appdata);
	out_info->fName = TWMAppData_Name(appdata);
	out_info->fVersion = TWMAppData_Version(appdata);
	out_info->fWidgetAttribute.fID = out_info->fID;
	out_info->fWidgetAttribute.fVersion = out_info->fVersion;
	out_info->fWidgetAttribute.fWidth = width;
	out_info->fWidgetAttribute.fHeight = height;

	i = 0;
	do {
		uri_len = TWMAppData_AttributeString_M(appdata, WM_TAG_WIDGET_BONDI_NETWORKACCESS_URI, i, slim_nil);
		i++;
	} while (uri_len >= 0);
	out_info->fNetworkAccesses = i - 1;

	out_info->fNetworkAccessList = slim_handle_alloc(sizeof(TString) * i);
	if (out_info->fNetworkAccessList == slim_nil) {
		return SLIM_E_NOMEM;
	}
	networkaccess = slim_handle_lock(out_info->fNetworkAccessList);

	for (i = 0; i < out_info->fNetworkAccesses; i++) {
		uri_len = TWMAppData_AttributeString_M(appdata, WM_TAG_WIDGET_BONDI_NETWORKACCESS_URI, i, &uri);
		if (uri_len < 0) {
			SLIM_ASSERT(slim_false);
			result = SLIM_E_GENERIC;
			goto error_exit;
		}
		*networkaccess = String_NewSS(uri, uri_len);
		if (*networkaccess == slim_nil) {
			result = SLIM_E_NOMEM;
			goto error_exit;
		}
		networkaccess++;
	}
	slim_handle_unlock(out_info->fNetworkAccessList);

	return SLIM_E_OK;

error_exit:
	slim_handle_unlock(out_info->fNetworkAccessList);
	if (result == SLIM_E_NOMEM) {
		for (; i > 0; i--) {
			networkaccess--;
			TString_Delete(*networkaccess);
		}
	}
	return result;
}

static slim_int
FinalizeSubjectAttributeProc(slim_opaque in_user_data, TBONDISubjectAttributeInfo *in_info)
{
	slim_int i;
	TString *networkaccess;

	if (in_info->fInstallURI != slim_nil) {
		TString_Delete(in_info->fInstallURI);
	}
	if (in_info->fNetworkAccessList != slim_nil) {
		networkaccess = slim_handle_lock(in_info->fNetworkAccessList);
		for (i = 0; i < in_info->fNetworkAccesses; i++) {
			if (*networkaccess != slim_nil) {
				TString_Delete(*networkaccess);
			}
			networkaccess++;
		}
		slim_handle_unlock(in_info->fNetworkAccessList);
		slim_handle_free(in_info->fNetworkAccessList);
	}
	return SLIM_E_OK;
}

slim_opaque
widgetmgrCreateSecurityExecutionPeer(slim_opaque in_manager, slim_opaque in_user_data)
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
widgetmgrDeleteSecurityExecutionPeer(slim_opaque in_execution)
{
	TBONDISecurityExecution_Delete((TBONDISecurityExecution)in_execution);
}

static void
WidgetInstaller_ConvertCertList(TWMCertListImportInfo *in_wmcert_list, slim_int in_num, TCertListImportInfo *out_cert_list)
{
	slim_int i;
	
	for(i = 0; i<in_num; i++){
		out_cert_list[i].fStoreType = SLIM_CERT_STORE_TYPE_MEM;
		out_cert_list[i].fCertType = SLIM_CERT_TYPE_ROOT;
		out_cert_list[i].fRecFlag = SLIM_CDBREC_FLAG_TRUST_FOR_ALL;
		out_cert_list[i].fName = in_wmcert_list[i].fName;
		out_cert_list[i].fDERCert = in_wmcert_list[i].fDERCert;
		out_cert_list[i].fDERCertLen = in_wmcert_list[i].fDERCertLen;
		out_cert_list[i].fDERPrKey = slim_nil;
		out_cert_list[i].fDERPrKeyLen = 0;
	}
	return;
}

static slim_int
WidgetInstaller_GetRootCert(TWMSecurity inout_security, slim_opaque in_userdata)
{
	TWMCertListImportInfo wmcert_info;
	TCertListImportInfo cert_info;
	slim_int domain_id;
	slim_int cert_num;
	slim_int index;
	slim_int ret;

	/*get total cert num*/
	cert_num = widgetmgrGetWidgetCertNumPeer(in_userdata);
	if (cert_num <= 0){
		ret = SLIM_E_OK;
		goto bailout_0;
	}

	for (index = 0; index < cert_num; index++){
		slim_memset(&wmcert_info, 0, sizeof(TWMCertListImportInfo));
		slim_memset(&cert_info, 0, sizeof(TCertListImportInfo));
		domain_id = index + 1;
		ret = widgetmgrGetWidgetCertPeer(&wmcert_info, domain_id, in_userdata);
		if (ret != SLIM_E_OK) {
			ret = SLIM_E_GENERIC;
			goto bailout_0;
		}

		WidgetInstaller_ConvertCertList(&wmcert_info, 1, &cert_info);

		/*add root cert list of current domain ID*/
		ret = TWMSecurity_AddRootCert(inout_security, domain_id, &cert_info, 1);
		widgetmgrFreeWidgetCertPeer(&wmcert_info, domain_id, in_userdata);
		if (ret != SLIM_E_OK){
			goto bailout_0;
		}
	}

	return SLIM_E_OK;

bailout_0:
	return ret;
}

#endif /* SLIM_CONFIG_USE_BONDI_SECURITY */

static slim_int TWidgetInstaller_CheckRedirction(TWidgetInstaller self);

static slim_bool
WidgetInstaller_CheckAllowedURLScheme(slim_char *in_url, slim_int in_url_len, slim_char *in_allowed_urlscheme)
{
	slim_int len_urlscheme;
	slim_bool result = slim_false;

	len_urlscheme = slim_strlen(in_allowed_urlscheme);
	if (in_url_len < len_urlscheme) {
		return slim_false;
	}
	result = slim_ss_streq_cs(in_url, len_urlscheme, in_allowed_urlscheme);

	return result;
}

static slim_int
WidgetInstaller_ConvertErrorCodeFromWMLib(slim_int in_code)
{
	switch (in_code) {
	case SLIM_WM_E_FILEIO:
	case SLIM_WM_E_OPEN:
	case SLIM_WM_E_READ:
	case SLIM_WM_E_EXIST:
		return WIDGETINSTALL_E_FILEIO;
	case SLIM_WM_E_ILLEGAL_STATE:
		return WIDGETINSTALL_E_ILLEGAL_STATE;
	case SLIM_WM_E_EXPIRED:
	case SLIM_WM_E_SELFSIGN:
		return WIDGETINSTALL_E_CERTIFY;
	case SLIM_WM_E_PACKAGE_SIZE_MISMATCH:
		return WIDGETINSTALL_E_PACKAGE_SIZE_MISMATCH;
	case SLIM_WM_E_ATTRIBUTE_MISMATCH:
		return WIDGETINSTALL_E_ATTRIBUTE_MISMATCH;
	case SLIM_WM_E_INVALID_DESCRIPTOR:
		return WIDGETINSTALL_E_INVALID_DESCRIPTOR;
	case SLIM_WM_E_INVALID_PACKAGE:
		return WIDGETINSTALL_E_INVALID_PACKAGE;
	case SLIM_WM_E_TOOMANY:
		return WIDGETINSTALL_E_TOOMANY;
	case SLIM_WM_E_CERT_FULL:
		return SLIM_E_NOMEM;
	case SLIM_WM_E_PACKAGESIZE_LARGE:
		return WIDGETINSTALL_E_PACKAGESIZE_LARGE;
	case SLIM_WM_E_PROFILE_UNSUPPORT:
		return WIDGETINSTALL_E_PROFILE_UNSUPPORT;
	case SLIM_WM_E_NO_DOMAIN:
	case SLIM_WM_E_NO_FG:
	case SLIM_WM_E_NO_PERMISSION:
	case SLIM_WM_E_NEED_RECOVER:
		SLIM_ASSERT(slim_false);  /* not used */
		return SLIM_E_GENERIC;
	case SLIM_WM_E_DESCRIPTORSIZE_LARGE:
		return WIDGETINSTALL_E_DESCRIPTORSIZE_LARGE;
	default:
		SLIM_ASSERT(SLIM_E_enum_tail <= in_code && in_code <= SLIM_E_OK);
		return in_code;
	}
}

static slim_int
TWidgetInstaller_Initialize(TWidgetInstaller self, TWidgetInstallerNewParam *in_param)
{
	iTWidgetInstaller *iself;
	slim_int ret;

	iself = TWidgetInstaller_Lock(self);
	slim_memcpy(&iself->fParam, in_param, sizeof(TWidgetInstallerNewParam));
	iself->fDescriptorURL = slim_nil;
	iself->fPackageURL = slim_nil;
	iself->fDescriptor = slim_nil;
	iself->fDescriptorLen = -1;
	iself->fPackage = slim_nil;
	iself->fPackageLen = -1;
	iself->fPackageSizeFromDesc = -1;
	iself->fUpdatingNode = WM_STORAGE_INVALID_NODE;
	iself->fSavedNode = WM_STORAGE_INVALID_NODE;
	iself->fDownloader = slim_nil;
	
	iself->fState.fUpdateChecked = slim_false;
	iself->fState.fDescriptorChecked = slim_false;
	iself->fState.fPackageChecked = slim_false;
	iself->fState.fDownloading = slim_false;
	iself->fState.fSaving = slim_false;
	iself->fNewAppData = WMAppData_New();
	if (iself->fNewAppData == slim_nil) {
		ret = SLIM_E_NOMEM;
		goto error_0;
	}

	iself->fCertList = slim_nil;

	iself->fSecurity = WMSecurity_New();
	if (iself->fSecurity == slim_nil) {
		iself->fVerifier = slim_nil;
		ret = SLIM_E_NOMEM;
		goto error_0;
	}
	
	iself->fVerifier = WMVerifier_New(iself->fSecurity);
	if (iself->fVerifier == slim_nil){
		ret = SLIM_E_NOMEM;
		goto error_1;
	}

#ifdef SLIM_CONFIG_USE_BONDI_SECURITY
	ret = WidgetInstaller_GetRootCert(iself->fSecurity, in_param->fUserData);
	if (ret != SLIM_E_OK) {
		iself->fVerifier = slim_nil;
		goto error_1;
	}

	iself->fSecurityExecution = widgetmgrCreateSecurityExecutionPeer(in_param->fBONDISecurityManager, (slim_opaque)self);
	if (iself->fSecurityExecution == slim_nil) {
		ret = SLIM_E_NOMEM;
		TWMVerifier_Delete(iself->fVerifier);
		iself->fVerifier = slim_nil;
		goto error_1;
	}

	iself->fSecurityManager = in_param->fBONDISecurityManager;
	iself->fSignatureCertInfo.fKeyCN = slim_nil;
	iself->fSignatureCertInfo.fKeyRootCN = slim_nil;
	iself->fDistributorSignatureCertInfo.fKeyCN = slim_nil;
	iself->fDistributorSignatureCertInfo.fKeyRootCN = slim_nil;
	iself->fAuthorSignatureCertInfo.fKeyCN = slim_nil;
	iself->fAuthorSignatureCertInfo.fKeyRootCN = slim_nil;
	iself->fOldSignatureFound = slim_false;
	iself->fAuthorFound = slim_false;
	iself->fDistributorFileIDList = slim_nil;
	iself->fDistributorFileIDNums = 0;
#endif /* SLIM_CONFIG_USE_BONDI_SECURITY */

	TWidgetInstaller_Unlock(self);

	return SLIM_E_OK;

error_1:
	TWMSecurity_Delete(iself->fSecurity);
	iself->fSecurity = slim_nil;
error_0:
	TWidgetInstaller_Unlock(self);
	return ret;
}

/*
 * @brief Create new instance of TWidgetInstaller.
 */
TWidgetInstaller
WidgetInstaller_New(TWidgetInstallerNewParam *in_param)
{
	TWidgetInstaller self;
	slim_int ret;

	self = (TWidgetInstaller)slim_handle_alloc(sizeof(iTWidgetInstaller));
	if (self == slim_nil) {
		return slim_nil;
	}

	ret = TWidgetInstaller_Initialize(self, in_param);

	if (ret != SLIM_E_OK) {
		slim_handle_free((slim_handle)self);
		return slim_nil;
	}

	return self;
}

static void
TWidgetInstaller_Finalize(TWidgetInstaller self)
{
	iTWidgetInstaller *iself;

	iself = TWidgetInstaller_Lock(self);

	if (iself->fDownloader) {
		TWidgetDownloader_Delete(iself->fDownloader);
	}
	if (iself->fDescriptorURL) {
		TURLString_Delete(iself->fDescriptorURL);
	}
	if (iself->fPackageURL) {
		TURLString_Delete(iself->fPackageURL);
	}
	if (iself->fNewAppData) {
		TWMAppData_TidyWDF(iself->fNewAppData);
		TWMAppData_TidyPackage(iself->fNewAppData);
		TWMAppData_Delete(iself->fNewAppData);
	}
	if (iself->fDescriptor) {
		slim_memory_free(iself->fDescriptor);
	}
	if (iself->fPackage) {
		slim_vhandle_free(iself->fPackage);
	}

	if (iself->fSecurity) {
		TWMSecurity_Delete(iself->fSecurity);
	}
	if (iself->fVerifier) {
		TWMVerifier_Delete(iself->fVerifier);
	}
	if (iself->fCertList){
		TCertList_Delete(iself->fCertList);
	}
#ifdef SLIM_CONFIG_USE_BONDI_SECURITY
	if (iself->fSecurityExecution){
		widgetmgrDeleteSecurityExecutionPeer(iself->fSecurityExecution);
	}
	if (iself->fSignatureCertInfo.fKeyCN) {
		TString_Delete(iself->fSignatureCertInfo.fKeyCN);
		iself->fSignatureCertInfo.fKeyCN = slim_nil;
	}
	if (iself->fSignatureCertInfo.fKeyRootCN) {
		TString_Delete(iself->fSignatureCertInfo.fKeyRootCN);
		iself->fSignatureCertInfo.fKeyRootCN = slim_nil;
	}
	if (iself->fDistributorSignatureCertInfo.fKeyCN) {
		TString_Delete(iself->fDistributorSignatureCertInfo.fKeyCN);
		iself->fDistributorSignatureCertInfo.fKeyCN = slim_nil;
	}
	if (iself->fDistributorSignatureCertInfo.fKeyRootCN) {
		TString_Delete(iself->fDistributorSignatureCertInfo.fKeyRootCN);
		iself->fDistributorSignatureCertInfo.fKeyRootCN = slim_nil;
	}
	if (iself->fAuthorSignatureCertInfo.fKeyCN) {
		TString_Delete(iself->fAuthorSignatureCertInfo.fKeyCN);
		iself->fAuthorSignatureCertInfo.fKeyCN = slim_nil;
	}
	if (iself->fAuthorSignatureCertInfo.fKeyRootCN) {
		TString_Delete(iself->fAuthorSignatureCertInfo.fKeyRootCN);
		iself->fAuthorSignatureCertInfo.fKeyRootCN = slim_nil;
	}
	if (iself->fDistributorFileIDList != slim_nil) {
		slim_memory_free(iself->fDistributorFileIDList);
		iself->fDistributorFileIDList = slim_nil;
	}
#endif /* SLIM_CONFIG_USE_BONDI_SECURITY */

	TWidgetInstaller_Unlock(self);

}

/*
 * @brief Delete an instance of TWidgetInstaller.
 */
void
TWidgetInstaller_Delete(TWidgetInstaller self)
{
	TWidgetInstaller_Finalize(self);
	slim_handle_free((slim_handle)self);
}

/*
 * @brief Set updating node for later update operation.
 */
slim_int
TWidgetInstaller_SetUpdatingNodeID(TWidgetInstaller self, slim_int  in_node_id)
{
	iTWidgetInstaller *iself;
	TWMAppData old_appdata;
	TURLString url;
	slim_char *p_url;
	slim_int url_len;
	slim_int ret;
	TWMStorageNode update_node;

	iself = TWidgetInstaller_Lock(self);
	if (iself->fParam.fStorage == slim_nil) {
		ret = SLIM_E_INVAL;
		goto bailout;
	}

	update_node =  TWMStorage_FindNodeFromNodeID(iself->fParam.fStorage, in_node_id);
	
	if (update_node == WM_STORAGE_INVALID_NODE) {
		ret = SLIM_E_INVAL;
		goto bailout;
	}
	iself->fUpdatingNode = update_node;

	/* Set descriptor or package URL */
	ret = TWMStorage_AppData(iself->fParam.fStorage, update_node, &old_appdata);
	if (ret != SLIM_E_OK) {
		goto bailout;
	}
	url = TWMAppData_WDFURL(old_appdata);
	if (url != slim_nil) {
		url_len = TURLString_Length(url);
		p_url = TURLString_Lock(url);
		ret = TWidgetInstaller_SetDescriptorURL(self, p_url, url_len);
		TURLString_Unlock(url);
	} else {
		url = TWMAppData_PackageURL(old_appdata);
		SLIM_ASSERT(url != slim_nil);
		url_len = TURLString_Length(url);
		p_url = TURLString_Lock(url);
		ret = TWidgetInstaller_SetPackageURL(self, p_url, url_len);
		TURLString_Unlock(url);
	}
	TWMStorage_DeleteAppData(iself->fParam.fStorage, old_appdata);

bailout:
	TWidgetInstaller_Unlock(self);
	return ret;
}

/*
 * @brief Set URL of descriptor.
 */
slim_int
TWidgetInstaller_SetDescriptorURL(TWidgetInstaller self,
								  slim_char *in_url, slim_int in_url_len)
{
	iTWidgetInstaller *iself;
	slim_int ret=SLIM_E_OK;

	if (in_url_len <= 0 || in_url == slim_nil) {
		return SLIM_E_INVAL;
	}
	if (!WidgetInstaller_CheckAllowedURLScheme(in_url, in_url_len, SLIM_T("http://"))
		&& !WidgetInstaller_CheckAllowedURLScheme(in_url, in_url_len, SLIM_T("https://"))) {
		return SLIM_E_INVAL;
	}

	iself = TWidgetInstaller_Lock(self);
	if (iself->fDescriptorURL) {
		TURLString_Delete(iself->fDescriptorURL);
	}
	iself->fDescriptorURL = URLString_NewSS(in_url, in_url_len);
	if (iself->fDescriptorURL == slim_nil) {
		TWidgetInstaller_Unlock(self);
		return SLIM_E_NOMEM;
	}
	/*for app data*/
	if (iself->fNewAppData != slim_nil) {
		ret = TWMAppData_SetWDFURL(iself->fNewAppData, iself->fDescriptorURL);
	}
	TWidgetInstaller_Unlock(self);

	return ret;
}

/*
 * @brief Get URL of descriptor.
 *
 * @note Do not free object this function returned
 */
TURLString
TWidgetInstaller_DescriptorURL(TWidgetInstaller self)
{
	iTWidgetInstaller *iself;
	TURLString url;

	iself = TWidgetInstaller_Lock(self);
	url = iself->fDescriptorURL;
	TWidgetInstaller_Unlock(self);

	return url;
}

/*
 * @brief Set descriptor.
 *
 * @note in_desc can be freed after call of this function.
 */
slim_int
TWidgetInstaller_SetDescriptor(TWidgetInstaller self,
							   slim_byte *in_desc, slim_int in_desc_len)
{
	iTWidgetInstaller *iself;
	slim_int ret;

	if (in_desc_len <= 0 || in_desc == slim_nil) {
		return SLIM_E_INVAL;
	}

	iself = TWidgetInstaller_Lock(self);

	if (iself->fDescriptor != slim_nil) {
		ret = WIDGETINSTALL_E_ILLEGAL_STATE;
		goto bailout;
	}

	iself->fDescriptor = slim_memory_alloc(in_desc_len);
	if (iself->fDescriptor == slim_nil) {
		ret = SLIM_E_NOMEM;
		goto bailout;
	}
	slim_memcpy(iself->fDescriptor, in_desc, in_desc_len);
	iself->fDescriptorLen = in_desc_len;
	ret = SLIM_E_OK;

bailout:
	TWidgetInstaller_Unlock(self);

	return ret;
}

/*
 * @brief get descriptor.
 *
 * @note in_desc must not  be freed after call of this function.
 */
slim_int
TWidgetInstaller_Descriptor(TWidgetInstaller self,  slim_byte **in_desc)							 
{
	iTWidgetInstaller *iself;
	slim_int ret;

	iself = TWidgetInstaller_Lock(self);
	ret = iself->fDescriptorLen;
	if (in_desc != slim_nil) {
		*in_desc = iself->fDescriptor;
		if (*in_desc == slim_nil) {
			ret = -1;
		}
	}

	TWidgetInstaller_Unlock(self);
	return ret;
}
/*
 * @brief Check whether this installation is update.
 */
static slim_int
TWidgetInstaller_CheckUpdate(TWidgetInstaller self)
{
	iTWidgetInstaller *iself;
	TString name;
	TString old_version;
	slim_char *p_name;
	slim_char *p_old_version;
	TWMStorageNode node;
	TWMAppData old_appdata;
	slim_int ret;

	iself = TWidgetInstaller_Lock(self);

	if (iself->fState.fUpdateChecked) {
		ret = SLIM_E_OK;
		goto bailout;
	}

	/* Check whether it is update of installed widget */
	name = TWMAppData_IDName(iself->fNewAppData);
	if (name == slim_nil) {
		/* When abbreviating "id" attribute of "widget" element,
		   it is not necessary to check version */ 
		ret = SLIM_E_OK;
		iself->fState.fUpdateChecked = slim_true;
		goto bailout;
	}
	p_name = TString_Lock(name);
	node = TWMStorage_Find(iself->fParam.fStorage, p_name, slim_nil);
	TString_Unlock(name);

	if (iself->fUpdatingNode != WM_STORAGE_INVALID_NODE) {
		/* Update from submenu;
		   check NewAppData have same name with updating node */
		if (node != iself->fUpdatingNode) {
			ret = WIDGETINSTALL_E_INVALID_DESCRIPTOR;
			goto bailout;
		}
	} else {
		/* Install/Update from browser;
		   find updating node, otherwise normal install */
		if (node != WM_STORAGE_INVALID_NODE) {
			iself->fUpdatingNode = node;
		}
	}

	/* Compare version */
	if (iself->fUpdatingNode != WM_STORAGE_INVALID_NODE) {
		ret = TWMStorage_AppData(iself->fParam.fStorage, iself->fUpdatingNode, &old_appdata);
		if (ret != SLIM_E_OK) {
			goto bailout;
		}
		old_version = TWMAppData_Version(old_appdata);
		p_old_version = TString_Lock(old_version);
		ret = TWMAppData_CompareVersion(iself->fNewAppData, p_old_version);
		TString_Unlock(old_version);
		TWMStorage_DeleteAppData(iself->fParam.fStorage, old_appdata);
		switch (ret) {
		case WM_VERSION_NEW:
			/* ok */
			break;
		case WM_VERSION_SAME:
		case WM_VERSION_OLD:
			ret = WIDGETINSTALL_E_LATEST_VERSION;
			goto bailout;
		default:
			SLIM_ASSERT(slim_false);
		}
	}

	ret = SLIM_E_OK;
	iself->fState.fUpdateChecked = slim_true;

bailout:
	TWidgetInstaller_Unlock(self);
	return ret;
}

slim_int
TWidgetInstaller_Certify(TWidgetInstaller self)
{	
	iTWidgetInstaller *iself;
	TCertList cert_list;
	slim_time time;
	slim_bool ret_bool;
	slim_int ret;
	
	iself = TWidgetInstaller_Lock(self);

	ret = TWMAppData_Signature(iself->fNewAppData, slim_nil, 0);
	if (ret < 0){
		/*no need to certify*/
		goto bailout_0;
	}
	if (iself->fVerifier == slim_nil){
		ret = SLIM_WM_E_ILLEGAL_STATE;
		goto bailout_0;
	}
	ret = TWMAppData_CreateCertList(iself->fNewAppData, &cert_list);
	if (ret != SLIM_E_OK){
		goto bailout_0;
	}
	iself->fCertList = cert_list;
	
	ret = TWMVerifier_SetCertList(iself->fVerifier, cert_list);
	if (ret != SLIM_E_OK){
		goto bailout_0;
	}
	ret = TWMVerifier_EnableExpireCheck(iself->fVerifier, slim_true);
	if (ret != SLIM_E_OK){
		goto bailout_0;
	}
	ret_bool = slim_time_currenttime(&time);
	if (ret_bool == slim_false){
		ret = TWMVerifier_Certify(iself->fVerifier, slim_nil);
	}else{
		ret = TWMVerifier_Certify(iself->fVerifier, &time);
	}
	
bailout_0:
	TWidgetInstaller_Unlock(self);
	return ret;
}

/*
 * @brief Check descriptor.
 */
slim_int
TWidgetInstaller_CheckDescriptor(TWidgetInstaller self)
{
	iTWidgetInstaller *iself;
	slim_int ret;
	TURLString  package_url;
	slim_int predict_size;
	slim_int total_storage_size;
	slim_int app_num;

	iself = TWidgetInstaller_Lock(self);

	if (iself->fDescriptor == slim_nil) {
		ret = WIDGETINSTALL_E_ILLEGAL_STATE;
		goto bailout;
	}
	ret = TWMAppData_SetWDF(iself->fNewAppData, iself->fDescriptor, iself->fDescriptorLen, SLIM_CHARSET_UTF_8);
	if (ret != SLIM_E_OK) {
		ret = WidgetInstaller_ConvertErrorCodeFromWMLib(ret);
		goto bailout;
	}
	ret = TWMAppData_DefaultCheckWDF(iself->fNewAppData);
	if (ret != SLIM_E_OK) {
		ret = WidgetInstaller_ConvertErrorCodeFromWMLib(ret);
		goto bailout;
	}
	if (iself->fPackageURL) {
		TURLString_Delete(iself->fPackageURL);
	}
	
	package_url =  TWMAppData_PackageURL(iself->fNewAppData);
	if (package_url != slim_nil) {
		iself->fPackageURL = URLString_NewUS(package_url);
		if (iself->fPackageURL == slim_nil) {
			ret = SLIM_E_NOMEM;
			goto bailout;
		}
	}

	ret = TWidgetInstaller_Certify(self);
	if (ret == SLIM_E_NOTFOUND){
		ret = SLIM_E_OK;
	}
	if (ret != SLIM_E_OK ){
		ret = WidgetInstaller_ConvertErrorCodeFromWMLib(ret);
		goto bailout;
	}

	if (iself->fParam.fStorage == slim_nil) {
		goto bailout_1;
	}
	ret = TWidgetInstaller_CheckUpdate(self);
	if (ret != SLIM_E_OK) {
		goto bailout;
	}

	/* Get package size */
	TWMAppData_AttributeInteger(iself->fNewAppData, WM_TAG_WIDGET_PACKAGESIZE, &iself->fPackageSizeFromDesc);

	/*calculate size*/
	predict_size = TWidgetInstaller_PredictUsedSize(self);
	total_storage_size = iself->fParam.fStorageTotalSize;
	if (predict_size > total_storage_size) {
		ret = WIDGETINSTALL_E_NO_SPACE;
	}
	/*calculate widget number*/
	app_num = TWMStorage_NodeCount(iself->fParam.fStorage, WM_STORAGE_NODE_TYPE_APP);
	if (app_num >= WM_CONFIG_STORAGE_MAX_APP_COUNT) {
		ret = WIDGETINSTALL_E_TOOMANY;
	}
bailout_1:
	iself->fState.fDescriptorChecked = slim_true;

bailout:
	TWidgetInstaller_Unlock(self);
	return ret;
}

/*
 * @brief Set URL of package.
 */
slim_int
TWidgetInstaller_SetPackageURL(TWidgetInstaller self,
							   slim_char *in_url, slim_int in_url_len)
{
	iTWidgetInstaller *iself;
	slim_int ret;

	ret = SLIM_E_OK;
	if (in_url_len <= 0 || in_url == slim_nil) {
		return SLIM_E_INVAL;
	}
	if (!WidgetInstaller_CheckAllowedURLScheme(in_url, in_url_len, SLIM_T("http://"))
		&& !WidgetInstaller_CheckAllowedURLScheme(in_url, in_url_len, SLIM_T("https://"))) {
		return SLIM_E_INVAL;
	}

	iself = TWidgetInstaller_Lock(self);
	if (iself->fPackageURL) {
		TURLString_Delete(iself->fPackageURL);
	}
	iself->fPackageURL = URLString_NewSS(in_url, in_url_len);
	if (iself->fPackageURL == slim_nil) {
		TWidgetInstaller_Unlock(self);
		return SLIM_E_NOMEM;
	}
	/*for app data*/
	 if (iself->fNewAppData != slim_nil) {
		ret = TWMAppData_SetPackageURL(iself->fNewAppData, iself->fPackageURL);
	}
 
	TWidgetInstaller_Unlock(self);

	return ret;
}

/*
 * @brief Get URL of package.
 *
 * @note Do not free object this function returned
 */
TURLString
TWidgetInstaller_PackageURL(TWidgetInstaller self)
{
	iTWidgetInstaller *iself;
	TURLString url;

	iself = TWidgetInstaller_Lock(self);
	url = iself->fPackageURL;
	if (url == slim_nil) {
		if (iself->fDescriptorURL && iself->fState.fDescriptorChecked) {
			SLIM_ASSERT(iself->fNewAppData);
			url = TWMAppData_PackageURL(iself->fNewAppData);
			if (url) {
				url = URLString_NewUS(url);
				if (url) {
					iself->fPackageURL = url;
				}
			}
		}
	}
	TWidgetInstaller_Unlock(self);

	return url;
}

/*
 * @brief Set package.
 *
 * @note in_package can be freed after call of this function.
 */
slim_int
TWidgetInstaller_SetPackage(TWidgetInstaller self,
							slim_byte *in_package, slim_int in_package_len)
{
	iTWidgetInstaller *iself;
	slim_byte *buf;
	slim_int ret;

	if (in_package_len <= 0 || in_package == slim_nil) {
		return SLIM_E_INVAL;
	}

	iself = TWidgetInstaller_Lock(self);

	if (iself->fPackage != slim_nil) {
		ret = WIDGETINSTALL_E_ILLEGAL_STATE;
		goto bailout;
	}

	iself->fPackage = slim_vhandle_alloc(in_package_len);
	if (iself->fPackage == slim_nil) {
		ret = SLIM_E_NOMEM;
		goto bailout;
	}
	buf = (slim_byte *)slim_vhandle_lock(iself->fPackage);
	slim_memcpy(buf, in_package, in_package_len);
	slim_vhandle_unlock(iself->fPackage);
	iself->fPackageLen = in_package_len;

	ret = SLIM_E_OK;

bailout:
	TWidgetInstaller_Unlock(self);

	return ret;
}
/*
 * @brief get package.
 *
 * @note in_desc must not  be freed after call of this function.
 */
slim_int
TWidgetInstaller_Package(TWidgetInstaller self,  slim_vhandle *in_desc)							 
{
	iTWidgetInstaller *iself;
	slim_int ret;

	iself = TWidgetInstaller_Lock(self);
	ret = iself->fPackageLen;
	if (in_desc != slim_nil) {
		*in_desc = iself->fPackage;
		if (*in_desc == slim_nil) {
			ret = -1;
		}
	}

	TWidgetInstaller_Unlock(self);
	return ret;
}

static slim_int
TWidgetInstaller_Verify(TWidgetInstaller self)
{
	iTWidgetInstaller *iself;
	slim_byte *signature;
	slim_int signature_len;
	slim_vhandle package;
	slim_int package_size;

	slim_int ret;

	iself = TWidgetInstaller_Lock(self);
	
	ret = TWMAppData_Signature(iself->fNewAppData, slim_nil, 0);
	if (ret < 0){
		/*no need to verify signature*/
		goto bailout_0;
	}
	signature_len = ret;
	signature = (slim_byte *)slim_memory_alloc(signature_len);
	if (signature == slim_nil){
		ret = SLIM_E_NOMEM;
		goto bailout_0;
	}
	ret = TWMAppData_Signature(iself->fNewAppData, signature, signature_len);
	if (ret < 0){
		goto bailout_1;
	}
	if (iself->fVerifier == slim_nil){
		ret = SLIM_WM_E_ILLEGAL_STATE;
		goto bailout_1;
	}
	ret = TWMVerifier_SetSignature(iself->fVerifier, signature, ret);
	if (ret != SLIM_E_OK){
		goto bailout_1;
	}
	package_size = TWMAppData_Package(iself->fNewAppData, &package);
	if (package_size < 0){
		ret = SLIM_WM_E_ILLEGAL_STATE;
		goto bailout_1;
	}
	ret = TWMVerifier_SetPackage(iself->fVerifier, package, package_size);
	if (ret != SLIM_E_OK){
		goto bailout_1;
	}
	ret = TWMVerifier_Verify(iself->fVerifier);

bailout_1:
	slim_memory_free(signature);
bailout_0:	
	TWidgetInstaller_Unlock(self);
	return ret;
}

#ifdef SLIM_CONFIG_USE_WIDGET_XML_SIGNATURE
struct WidgetInstaller_CheckReferenceArg_ {
	slim_int fSigType;
	TWidgetSignatureXMLInfo *sigxml;
	slim_int fReferences;
};
typedef struct WidgetInstaller_CheckReferenceArg_ WidgetInstaller_CheckReferenceArg;

#ifdef SLIM_CONFIG_USE_BONDI_SECURITY
static slim_bool
WidgetInstaller_MatchDistributorSigFilename(slim_char *in_filename, slim_int in_filename_len)
{
	slim_int offset;
	slim_int prefix_len, postfix_len;

	prefix_len = slim_strlen(SLIM_T("signature"));
	postfix_len = slim_strlen(SLIM_T(".xml"));
	if (in_filename_len <= prefix_len + postfix_len) {
		return slim_false;
	}

	if (!slim_ss_prefix_cs(in_filename, in_filename_len, SLIM_T("signature"))) {
		return slim_false;
	}
	offset = prefix_len;
	if (in_filename_len <= offset) {
		return slim_false;
	}

	if (!slim_isdigit(*(in_filename + offset)) || *(in_filename + offset) == SLIM_C('0')) {
		return slim_false;
	}
	offset++;
	if (in_filename_len < offset + postfix_len) {
		return slim_false;
	}
	for (; offset < in_filename_len - postfix_len; offset++) {
		if (!slim_isdigit(*(in_filename + offset))) {
			return slim_false;
		}
	}

	if (!slim_ss_streq_cs(in_filename + offset, in_filename_len - offset, SLIM_T(".xml"))) {
		return slim_false;
	}
	return slim_true;
}
#endif /* SLIM_CONFIG_USE_BONDI_SECURITY */

static slim_int
WidgetInstaller_CheckReference(slim_opaque in_arg, STCentralRecord *in_record)
{
	slim_char *filename;
	WidgetInstaller_CheckReferenceArg *arg;
	slim_int ret;

	filename = wm_handle_lock(in_record->filename);

	/* check if the record is a directory */
	if (filename[in_record->filename_length - 1] == SLIM_C('/') &&
		in_record->uncompressed_size <= 0) {
		wm_handle_unlock(in_record->filename);
		return SLIM_POLL_CONTINUE;
	}

	arg = (WidgetInstaller_CheckReferenceArg *)in_arg;
	switch (arg->fSigType) {
	case WM_SIGNATURE_TYPE_SIGNATURE:
		/* There are neither author-signature.xml nor distributor-signature.xml. */
		if (slim_ss_istreq_cs(filename, in_record->filename_length, WIDGET_SIGNATURE_XML_FILENAME_OLD)) {
			ret = SLIM_POLL_CONTINUE;
			goto exit;
		}
		break;
#ifdef SLIM_CONFIG_USE_BONDI_SECURITY
	case WM_SIGNATURE_TYPE_AUTHORSIGNATURE:
		if (slim_ss_istreq_cs(filename, in_record->filename_length, WIDGET_SIGNATURE_XML_FILENAME_OLD) ||
			slim_ss_streq_cs(filename, in_record->filename_length, WIDGET_SIGNATURE_XML_FILENAME_AUTHOR) ||
			WidgetInstaller_MatchDistributorSigFilename(filename, in_record->filename_length)) {
			ret = SLIM_POLL_CONTINUE;
			goto exit;
		}
		break;
	case WM_SIGNATURE_TYPE_DISTRIBUTORSIGNATURE:
		if (slim_ss_istreq_cs(filename, in_record->filename_length, WIDGET_SIGNATURE_XML_FILENAME_OLD) ||
			WidgetInstaller_MatchDistributorSigFilename(filename, in_record->filename_length)) {
			ret = SLIM_POLL_CONTINUE;
			goto exit;
		}
		break;
#endif /* SLIM_CONFIG_USE_BONDI_SECURITY */
	default:
		SLIM_ASSERT(slim_false);
		break;
	}

	if (TWidgetSignatureXMLInfo_FindReferenceOf(arg->sigxml, filename, in_record->filename_length, slim_nil)) {
		arg->fReferences++;
		ret = SLIM_POLL_CONTINUE;
		goto exit;
	} else {
		ret = SLIM_WM_E_VERIFY_XML_SIGNATURE;
		goto exit;
	}
exit:
	wm_handle_unlock(in_record->filename);
	return ret;
}

static slim_int
TWidgetInstaller_SetAttributeStringCertificate(iTWidgetInstaller *iself, TWidgetSignatureXMLInfo *in_info)
{
	TCertListItem item;
	slim_int ret, i, length;

	ret = SLIM_E_OK;
	SLIM_ASSERT(in_info->fCertList != slim_nil);
	length = TCertList_Length(in_info->fCertList);
	for (i = 0; i < length; i++) {
		TCertList_GetItem(in_info->fCertList, i, &item);
		ret = TWMAppData_SetAttributeStringCertificate_M(iself->fNewAppData, i,
			slim_handle_lock(item.u.Hdl.fHdl), item.u.Hdl.fLen);
		slim_handle_unlock(item.u.Hdl.fHdl);
		if (ret != SLIM_E_OK) {
			break;
		}
	}

	return ret;
}

/**
 * Verify XML signature
 *
 * @param     self         TWidgetInstaller instance
 * @param[in] in_verifier  Verifier instance that has root certificates
 *                         information
 *
 * @retval  SLIM_WM_E_ILLEGAL_STATE         Invalid internal state
 * @retval  SLIM_E_NOTFOUND                 No 'signature.xml'
 * @retval  SLIM_E_NOMEM                    Memory shortage
 * @retval  SLIM_WM_E_FILEIO                File I/O error
 * @retval  SLIM_WM_E_INVALID_PACKAGE       Invalid package
 * @retval  SLIM_WM_E_PARSE_XML_SIGNATURE   Invalid 'signature.xml'
 * @retval SLIM_WM_E_VERIFY_XML_SIGNATURE   Verification of XML
 *                                          signature failed
 * @retval  SLIM_E_GENERIC                  Internal error
 *
 */
static slim_int
TWidgetInstaller_VerifyXMLSignature(TWidgetInstaller self, TWMVerifier in_verifier, slim_int in_sig_type)
{
	iTWidgetInstaller *iself;
	slim_int ret, result;
	TWidgetSignatureXMLInfo sigxml;
	slim_vhandle package;
	slim_int package_len;
	slim_handle unzip_h;
	WidgetInstaller_CheckReferenceArg arg;
	slim_time time;
	TCert *signer;
	slim_int i;	
	TWidgetSignatureReferenceXMLInfo ref;
	TWMPackage decomp_rep;
	slim_byte *d;
	slim_char *canonicalized_string;
	slim_int canonicalized_string_len;
	slim_int algo;
	slim_int fragment_count;
	slim_char *ref_name;

	SLIM_ASSERT(self != slim_nil);
	SLIM_ASSERT(0 <= in_sig_type);
	SLIM_ASSERT(in_sig_type < WM_SIGNATURE_TYPES);

	result = TWidgetSignatureXMLInfo_Initialize(&sigxml);
	if (result != SLIM_E_OK) {
		return result;
	}

	iself = TWidgetInstaller_Lock(self);
	ret = TWMAppData_SignatureXML(iself->fNewAppData, &sigxml, in_sig_type);
	if (ret != SLIM_E_OK) {
		TWidgetInstaller_Unlock(self);
		if (ret == SLIM_E_INVAL) {
			result = SLIM_WM_E_PARSE_XML_SIGNATURE;
		} else {
			result = ret;
		}
		goto exit0;
	}

	package_len = TWMAppData_Package(iself->fNewAppData, &package);
	TWidgetInstaller_Unlock(self);
	if (package_len <= 0) {
		result = SLIM_WM_E_ILLEGAL_STATE;
		goto exit0;
	}

	unzip_h = wmpackage_open(package, package_len, &ret);
	if (unzip_h == slim_nil) {
		result = ret;
		goto exit0;
	}

	/* Check 1 to 1 correspondence between file entries in the ZIP archive
	   and references in the XML signature. */
	arg.fSigType = in_sig_type;
	arg.sigxml = &sigxml;
	arg.fReferences = 0;
	ret = wmpackage_foreach_record(unzip_h, WidgetInstaller_CheckReference, (slim_opaque)&arg);
	if (ret != SLIM_E_OK) {
		result = ret;
		goto exit;
	}
	if (sigxml.fReferences < arg.fReferences) {
		result = SLIM_WM_E_VERIFY_XML_SIGNATURE;
		goto exit;
	}

	/* Signature validation #1 -- Verify certificate chain. */
	TWMVerifier_SetCertList(in_verifier, sigxml.fCertList);
	ret = TWMVerifier_Certify(in_verifier, slim_time_currenttime(&time) ? &time : slim_nil);
	if (ret != SLIM_E_OK) {
		result = SLIM_WM_E_VERIFY_XML_SIGNATURE;
		goto exit;
	}

	/* Signature validation #2 -- Verify signature. */
	ret = TCertList_BeginDecodeFirst(sigxml.fCertList, &signer);
	if (ret != SLIM_CERT_E_OK) {
		result = SLIM_WM_E_VERIFY_XML_SIGNATURE;
		goto exit;
	}

	switch (sigxml.fSignatureMethod) {
	case SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_SIGNATURE_RSA_SHA1:
		algo = SLIM_CRYPT_SIGN_ALGO_SHA1_RSA_SIGN;
		break;
	case SLIM_WIDGET_SIGNATURE_PARSER_ALGORITHM_SIGNATURE_RSA_SHA256:
		algo = (SLIM_CRYPT_MD_ALGO_SHA256 | SLIM_CRYPT_SIGN_ALGO_BASE_RSA_SIGN);
		break;
	default:
		SLIM_ASSERT(slim_false);
		/* for safety */
		algo = SLIM_CRYPT_SIGN_ALGO_SHA1_RSA_SIGN;
		break;
	}

	TXMLWStringOutput_LockString(sigxml.fCanonicalizedString, &canonicalized_string, &canonicalized_string_len);
	ret = TRSAPublicKey_Verify(&signer->fPublicKey, algo,
		(slim_byte *)canonicalized_string, canonicalized_string_len,
		(slim_byte *)sigxml.fSignatureValue, sigxml.fSignatureValueLen);
	TXMLWStringOutput_UnlockString(sigxml.fCanonicalizedString);

	TCertList_EndDecode(sigxml.fCertList, signer);
	if (ret != SLIM_E_OK) {
		result = SLIM_WM_E_VERIFY_XML_SIGNATURE;
		goto exit;
	}

	fragment_count = 0;
	/* Reference validation. */
	for (i = 0; i < sigxml.fReferences; i++) {
		TWidgetSignatureXMLInfo_GetReferenceXMLInfo(&sigxml, i, &ref);
		if (0 < TString_Length(ref.fURI)) {
			ref_name = TString_Locate(ref.fURI);
			if (ref_name[0] == SLIM_C('#')) {
				TString_Unlocate(ref.fURI);
				fragment_count++;
				continue;
			}
			TString_Unlocate(ref.fURI);
		}
		ret = wmpackage_extract(unzip_h, TString_Lock(ref.fURI), TString_Length(ref.fURI), &decomp_rep);
		TString_Unlock(ref.fURI);
		if (ret != SLIM_E_OK) {
			result = ret;
			goto exit;
		}
		d = decomp_rep.data_len > 0 ? wm_handle_lock(decomp_rep.data_h) : slim_nil;
		ret = TWidgetSignatureRefernceXMLInfo_CheckDigest(&ref, d, decomp_rep.data_len);
		if (decomp_rep.data_len > 0) {
			wm_handle_unlock(decomp_rep.data_h);
			wm_handle_free(decomp_rep.data_h);
		}
		if (ret != SLIM_E_OK) {
			if (ret == SLIM_E_INVAL) {
				result = SLIM_WM_E_VERIFY_XML_SIGNATURE;
			} else {
				result = ret;
			}
			goto exit;
		}
	}

	result = SLIM_E_OK;
	if (sigxml.fReferences - fragment_count != arg.fReferences) {
		result = SLIM_WM_E_VERIFY_XML_SIGNATURE;
	}
	if (result == SLIM_E_OK) {
		result = TWidgetInstaller_SetAttributeStringCertificate(iself, &sigxml);
	}

exit:
	wmpackage_close(unzip_h);
exit0:
	TWidgetSignatureXMLInfo_Finalize(&sigxml);
	return result;
}

#ifdef SLIM_CONFIG_USE_BONDI_SECURITY
static slim_int
TWidgetInstaller_CopyXMLSignatureCN(TWidgetInstaller self, slim_int in_sig_type)
{
	iTWidgetInstaller *iself;
	slim_int ret;
	TWidgetSignatureXMLInfo sigxmlinfo;
	TCert *subject;
	slim_int len;
	slim_char *substr;

	SLIM_ASSERT(self != slim_nil);
	SLIM_ASSERT(0 <= in_sig_type);
	SLIM_ASSERT(in_sig_type < WM_SIGNATURE_TYPES);

	ret = TWidgetSignatureXMLInfo_Initialize(&sigxmlinfo);
	if (ret != SLIM_E_OK) {
		return ret;
	}

	iself = TWidgetInstaller_Lock(self);
	ret = TWMAppData_SignatureXML(iself->fNewAppData, &sigxmlinfo, in_sig_type);
	TWidgetInstaller_Unlock(self);
	if (ret != SLIM_E_OK) {
		if (ret != SLIM_E_NOTFOUND) {
			ret = SLIM_E_GENERIC;
		}
		goto exit0;
	}

	ret = TCertList_BeginDecodeFirst(sigxmlinfo.fCertList, &subject);
	if (ret != SLIM_CERT_E_OK) {
		ret = SLIM_E_GENERIC;
		goto exit0;
	}
	if (TCert_BeginPeekSubjectRDN(subject, SLIM_CERT_NAME_CN)) {
		len = TCert_PeekSubjectRDN(subject, &substr);
		if (0 < len) {
			iself = TWidgetInstaller_Lock(self);
			switch (in_sig_type) {
			case WM_SIGNATURE_TYPE_SIGNATURE:
				iself->fSignatureCertInfo.fKeyCN = String_NewSS(substr, len);
				break;
			case WM_SIGNATURE_TYPE_AUTHORSIGNATURE:
				iself->fAuthorSignatureCertInfo.fKeyCN = String_NewSS(substr, len);
				break;
			case WM_SIGNATURE_TYPE_DISTRIBUTORSIGNATURE:
				iself->fDistributorSignatureCertInfo.fKeyCN = String_NewSS(substr, len);
				break;
			default:
				SLIM_ASSERT(slim_false);
				break;
			}
			TWidgetInstaller_Unlock(self);
		}
		TCert_EndPeekSubjectRDN(subject);
	} else {
		ret = SLIM_E_GENERIC;
	}
	TCertList_EndDecode(sigxmlinfo.fCertList, subject);
	if (ret != SLIM_E_OK) {
		ret = SLIM_E_GENERIC;
		goto exit0;
	}

	ret = SLIM_E_OK;

exit0:
	TWidgetSignatureXMLInfo_Finalize(&sigxmlinfo);
	return ret;
}

static slim_int
TWidgetInstaller_CopyXMLSignatureRootCN(TWidgetInstaller self, TWMVerifier in_verifier, slim_int in_sig_type)
{
	iTWidgetInstaller *iself;
	TWMCertListImportInfo wmcert;
	TCert *subject;
	slim_char *substr;
	slim_opaque security_manager;
	slim_int ret;
	slim_int root_domain_id;
	slim_int len;

	SLIM_ASSERT(self != slim_nil);
	SLIM_ASSERT(in_verifier != slim_nil);
	SLIM_ASSERT(0 <= in_sig_type);
	SLIM_ASSERT(in_sig_type < WM_SIGNATURE_TYPES);

	iself = TWidgetInstaller_Lock(self);
	security_manager = iself->fSecurityManager;
	TWidgetInstaller_Unlock(self);
	root_domain_id = TWMVerifier_DomainID(in_verifier);

	ret = widgetmgrGetWidgetCertPeer(&wmcert, root_domain_id, security_manager);
	if (ret != SLIM_E_OK) {
		return SLIM_E_GENERIC;
	}

	subject = Cert_New();
	if (subject == slim_nil) {
		widgetmgrFreeWidgetCertPeer(&wmcert, 0, slim_nil);
		return SLIM_E_NOMEM;
	}
	ret = TCert_Decode(subject, wmcert.fDERCert, wmcert.fDERCertLen);
	if (ret != SLIM_CERT_E_OK){
		widgetmgrFreeWidgetCertPeer(&wmcert, 0, slim_nil);
		TCert_Delete(subject);
		return SLIM_E_GENERIC;
	}
	if (TCert_BeginPeekSubjectRDN(subject, SLIM_CERT_NAME_CN)) {
		len = TCert_PeekSubjectRDN(subject, &substr);
		if (0 < len) {
			iself = TWidgetInstaller_Lock(self);
			switch (in_sig_type) {
			case WM_SIGNATURE_TYPE_SIGNATURE:
				iself->fSignatureCertInfo.fKeyRootCN = String_NewSS(substr, len);
				break;
			case WM_SIGNATURE_TYPE_AUTHORSIGNATURE:
				iself->fAuthorSignatureCertInfo.fKeyRootCN = String_NewSS(substr, len);
				break;
			case WM_SIGNATURE_TYPE_DISTRIBUTORSIGNATURE:
				iself->fDistributorSignatureCertInfo.fKeyRootCN = String_NewSS(substr, len);
				break;
			default:
				SLIM_ASSERT(slim_false);
				break;
			}
			TWidgetInstaller_Unlock(self);
		}
		TCert_EndPeekSubjectRDN(subject);
		ret = SLIM_E_OK;
	} else {
		ret = SLIM_E_GENERIC;
	}
	TCert_Delete(subject);

	widgetmgrFreeWidgetCertPeer(&wmcert, 0, slim_nil);

	return ret;
}

static slim_int
TWidgetInstaller_CopyDistributorFileIDList(TWidgetInstaller self, slim_int *in_file_id_list, slim_int in_list_len)
{
	iTWidgetInstaller *iself;
	slim_int i, j, max_index, max_val;

	SLIM_ASSERT(self != slim_nil);

	if (in_list_len <= 0) {
		return SLIM_E_OK;
	}

	iself = TWidgetInstaller_Lock(self);
	iself->fDistributorFileIDList = (slim_int*)slim_memory_alloc(in_list_len * sizeof(slim_int));
	if (iself->fDistributorFileIDList == slim_nil) {
		TWidgetInstaller_Unlock(self);
		return SLIM_E_NOMEM;
	}
	iself->fDistributorFileIDNums = in_list_len;

	for (i = 0; i < in_list_len; i++) {
		max_index = i;
		max_val = in_file_id_list[i];
		for (j = i + 1; j < in_list_len; j++) {
			if (max_val < in_file_id_list[j]) {
				max_val = in_file_id_list[j];
				max_index = j;
			}
		}
		in_file_id_list[max_index] = in_file_id_list[i];
		in_file_id_list[i] = max_val;
		iself->fDistributorFileIDList[i] = in_file_id_list[i];
	}
	TWidgetInstaller_Unlock(self);

	return SLIM_E_OK;
}
#endif /* SLIM_CONFIG_USE_BONDI_SECURITY */
#endif /* SLIM_CONFIG_USE_WIDGET_XML_SIGNATURE */

/*
 * @brief Check <feature> elements.
 */
static slim_int
iTWidgetInstaller_CheckFeature(iTWidgetInstaller *iself)
{
	slim_int ret, i;
	slim_char *feature;
	slim_bool required;
	slim_pix pix;
#ifdef SLIM_CONFIG_USE_BONDI_SECURITY
	slim_int policy;
#endif /* SLIM_CONFIG_USE_BONDI_SECURITY */

	for (i = 0;; i++) {
		ret = TWMAppData_AttributeBoolean_M(iself->fNewAppData, WM_TAG_WIDGET_FEATURE_REQUIRED, i, &required);
		if (ret == SLIM_E_NOTFOUND) {
			return SLIM_E_OK;
		}
		if (ret < 0) {
			ret = WidgetInstaller_ConvertErrorCodeFromWMLib(ret);
			return ret;
		}
		if (!required) {
			continue;
		}

		ret = TWMAppData_AttributeString_M(iself->fNewAppData, WM_TAG_WIDGET_FEATURE_NAME, i, &feature);
		if (ret < 0) {
			ret = WidgetInstaller_ConvertErrorCodeFromWMLib(ret);
			return ret;
		}
		ret = widgetmgrCheckFeaturePeer(iself->fParam.fWidgetClass, feature, &pix);
		switch (ret){
		case SLIM_E_OK:
#ifdef SLIM_CONFIG_USE_BONDI_SECURITY
			if (pix == slim_pix_nil) {
				/* declaration of current feature is optional */
				continue;
			}
			ret = widgetmgrCheckSecurityPolicyPeer(iself->fParam.fWidgetClass, iself->fSecurityExecution,
												  feature, pix, &policy);
			if (ret != SLIM_E_OK) {
				ret = WidgetInstaller_ConvertErrorCodeFromWMLib(ret);
				return ret;
			}
			if (policy != WIDGETMGR_SECURITYPOLICY_PERMIT) {
				return WIDGETINSTALL_E_SECURITY;
			}
#endif /* SLIM_CONFIG_USE_BONDI_SECURITY */
			continue;
		case SLIM_E_NOTFOUND:
			return WIDGETINSTALL_E_UNSUPPORTED_FEATURE;
		case SLIM_E_NOMEM:
		case SLIM_E_GENERIC:
			return ret;
		default:
			SLIM_ASSERT(slim_false);
			return SLIM_E_GENERIC;
		}
	}

	SLIM_ASSERT(slim_false);
	return SLIM_E_GENERIC;
}

static void
WidgetInstaller_GenerateRandomIDName(slim_char *inout_idname)
{
	slim_char *p, c;
	slim_int i;

	p = inout_idname;
	slim_memcpy(p, WIDGET_IDNAME_UNNAMED_PREFIX, WIDGET_IDNAME_UNNAMED_PREFIX_LEN);
	p += WIDGET_IDNAME_UNNAMED_PREFIX_LEN;
	
	slim_set_random_seed(slimGetTickCount());
	for (i = 0; i < WIDGET_IDNAME_UNNAMED_ID_LEN; i++) {
		c = (slim_char)(SLIM_C('a') + slim_random(25));
		*p = c;
		p++;
	}
}

/*
 * @brief Check id attribute of widget element.
 */
static slim_int
iTWidgetInstaller_CheckIDName(iTWidgetInstaller *iself)
{
	TString idname;
	int ret;
	slim_char s[WIDGET_IDNAME_UNNAMED_LEN];
	TWMStorageNode node;

	SLIM_ASSERT(iself->fNewAppData != slim_nil);
	idname = TWMAppData_IDInternalName(iself->fNewAppData);
	if (idname != slim_nil) {
		return SLIM_E_OK;
	}

	do {
		WidgetInstaller_GenerateRandomIDName(s);
		node = TWMStorage_Find(iself->fParam.fStorage, s, slim_nil);
	} while (node != slim_nil);

	ret = TWMAppData_SetIDName(iself->fNewAppData, s, WIDGET_IDNAME_UNNAMED_LEN);
	SLIM_ASSERT(ret == SLIM_E_OK);

	return SLIM_E_OK;
}

#ifdef SLIM_CONFIG_USE_WIDGET_XML_SIGNATURE
/*
 * @brief Check package.
 */
static slim_int
TWidgetInstaller_CheckSignature(TWidgetInstaller self, TWMVerifier in_verifier, slim_int in_sig_type)
{
	iTWidgetInstaller *iself;
	slim_int ret = SLIM_E_GENERIC;
#ifdef SLIM_CONFIG_USE_BONDI_SECURITY
	slim_int i;
#endif /* SLIM_CONFIG_USE_BONDI_SECURITY */

	SLIM_ASSERT(self != slim_nil);
	SLIM_ASSERT(0 <= in_sig_type);
	SLIM_ASSERT(in_sig_type < WM_SIGNATURE_TYPES);

	iself = TWidgetInstaller_Lock(self);
	switch (in_sig_type) {
	case WM_SIGNATURE_TYPE_SIGNATURE:
		ret = TWidgetInstaller_VerifyXMLSignature(self, in_verifier, in_sig_type);
		break;
#ifdef SLIM_CONFIG_USE_BONDI_SECURITY
	case WM_SIGNATURE_TYPE_AUTHORSIGNATURE:
		if (!iself->fAuthorFound) {
			ret = SLIM_E_NOTFOUND;
			break;
		}
		ret = TWidgetInstaller_VerifyXMLSignature(self, in_verifier, in_sig_type);
		break;
	case WM_SIGNATURE_TYPE_DISTRIBUTORSIGNATURE:
		if (iself->fDistributorFileIDNums == 0) {
			ret = SLIM_E_NOTFOUND;
			break;
		}
		for (i = 0; i < iself->fDistributorFileIDNums; i++) {
			ret = TWMAppData_SetDistributorFileID(iself->fNewAppData, iself->fDistributorFileIDList[i]);
			if (ret != SLIM_E_OK) {
				goto bailout;
			}
			ret = TWidgetInstaller_VerifyXMLSignature(self, in_verifier, in_sig_type);
			if (ret == SLIM_E_OK) {
				break;
			}
		}
		break;
#endif /* SLIM_CONFIG_USE_BONDI_SECURITY */
	default:
		SLIM_ASSERT(slim_false);
		break;
	}

	switch (ret) {
	case SLIM_E_NOTFOUND:
		/* No XML signature. */
		goto bailout;
	case SLIM_E_OK:
		if (!TWMAppData_IsTrusted(iself->fNewAppData, in_sig_type)) {
			/* No signature in the widget descriptor . */
			TWMAppData_SetTrusted(iself->fNewAppData, slim_true, in_sig_type);
			TWMAppData_SetDomainID(iself->fNewAppData, TWMVerifier_DomainID(in_verifier), in_sig_type);
		} else if (TWMAppData_DomainID(iself->fNewAppData, in_sig_type) != TWMVerifier_DomainID(in_verifier)) {
			TWMAppData_SetTrusted(iself->fNewAppData, slim_false, in_sig_type);
			TWMAppData_SetDomainID(iself->fNewAppData, WM_UNTRUSTED_DOMAIN_ID, in_sig_type);
		}
		break;
	case SLIM_WM_E_PARSE_XML_SIGNATURE:
	case SLIM_WM_E_VERIFY_XML_SIGNATURE:
		TWMAppData_SetTrusted(iself->fNewAppData, slim_false, in_sig_type);
		TWMAppData_SetDomainID(iself->fNewAppData, WM_UNTRUSTED_DOMAIN_ID, in_sig_type);
		break;
	default:
		TWMAppData_SetTrusted(iself->fNewAppData, slim_false, in_sig_type);
		TWMAppData_SetDomainID(iself->fNewAppData, WM_UNTRUSTED_DOMAIN_ID, in_sig_type);
		ret = WidgetInstaller_ConvertErrorCodeFromWMLib(ret);
		goto bailout;
	}

#ifdef SLIM_CONFIG_USE_BONDI_SECURITY
	if (ret != SLIM_E_OK) {
		goto bailout;
	}
	ret = TWidgetInstaller_CopyXMLSignatureCN(self, in_sig_type);
	if (ret == SLIM_E_OK && TWMAppData_IsTrusted(iself->fNewAppData, in_sig_type)) {
		ret = TWidgetInstaller_CopyXMLSignatureRootCN(self, in_verifier, in_sig_type);
		if (ret != SLIM_E_OK) {
			goto bailout;
		}
	}
#endif /* SLIM_CONFIG_USE_BONDI_SECURITY */
bailout:
	TWidgetInstaller_Unlock(self);

	return ret;
}
#endif /* SLIM_CONFIG_USE_WIDGET_XML_SIGNATURE */

#ifdef SLIM_CONFIG_USE_BONDI_SECURITY
struct WidgetInstaller_CheckSignatureExistanceArg_ {
	slim_int fSigFileIDNums;
	slim_int *fSigFileIDList;
	slim_int fAllocatedCount;
	slim_bool fOldSignatureFound;
	slim_bool fAuthorFound;
};
typedef struct WidgetInstaller_CheckSignatureExistanceArg_ WidgetInstaller_CheckSignatureExistanceArg;

#define SIGNATURE_FILEIDLIST_ALLOCATED_UNIT 10

static slim_int
TWidgetInstaller_CheckEachSignatureExistance(slim_opaque in_arg, STCentralRecord *in_record)
{
	slim_char *filename;
	WidgetInstaller_CheckSignatureExistanceArg *arg;
	slim_int ret;

	arg = (WidgetInstaller_CheckSignatureExistanceArg*)in_arg;
	filename = wm_handle_lock(in_record->filename);

	if (slim_ss_streq_cs(filename, in_record->filename_length, WIDGET_SIGNATURE_XML_FILENAME_OLD)) {
		ret = SLIM_POLL_CONTINUE;
		arg->fOldSignatureFound = slim_true;
		goto exit;
	}

	if (slim_ss_streq_cs(filename, in_record->filename_length, WIDGET_SIGNATURE_XML_FILENAME_AUTHOR)) {
		ret = SLIM_POLL_CONTINUE;
		arg->fAuthorFound = slim_true;
		goto exit;
	}

	if (!WidgetInstaller_MatchDistributorSigFilename(filename, in_record->filename_length)) {
		ret = SLIM_POLL_CONTINUE;
		goto exit;
	}

	if (arg->fSigFileIDList == slim_nil) {
		SLIM_ASSERT(arg->fSigFileIDNums == 0);
		arg->fSigFileIDList = (slim_int*)slim_memory_alloc(sizeof(slim_int) * SIGNATURE_FILEIDLIST_ALLOCATED_UNIT);
		arg->fAllocatedCount = SIGNATURE_FILEIDLIST_ALLOCATED_UNIT;
	} else if (arg->fAllocatedCount <= arg->fSigFileIDNums) {
		arg->fSigFileIDList = (slim_int*)slim_memory_realloc(arg->fSigFileIDList,
								(arg->fSigFileIDNums + SIGNATURE_FILEIDLIST_ALLOCATED_UNIT) * sizeof(slim_int));
		arg->fAllocatedCount += SIGNATURE_FILEIDLIST_ALLOCATED_UNIT;
	}
	if (arg->fSigFileIDList == slim_nil) {
		ret = SLIM_WM_E_VERIFY_XML_SIGNATURE;
		goto exit;
	}

	/* distributor signature format is "signature[1-9][0-9]*.xml" */
	if (in_record->filename_length <= 13) {
		ret = SLIM_WM_E_VERIFY_XML_SIGNATURE;
		goto exit;
	}
	arg->fSigFileIDList[arg->fSigFileIDNums++] = slim_ss_atoi(filename + 9,
													in_record->filename_length - 13, slim_nil, slim_nil);
	ret = SLIM_POLL_CONTINUE;

exit:
	wm_handle_unlock(in_record->filename);
	return ret;
}

static slim_int
TWidgetInstaller_CheckSignatureExistance(TWidgetInstaller self)
{
	iTWidgetInstaller *iself;
	slim_int ret;
	slim_vhandle package;
	slim_int package_len;
	slim_handle unzip_h;
	WidgetInstaller_CheckSignatureExistanceArg arg;

	slim_memset(&arg, 0, sizeof(WidgetInstaller_CheckSignatureExistanceArg));

	iself = TWidgetInstaller_Lock(self);
	package_len = TWMAppData_Package(iself->fNewAppData, &package);
	TWidgetInstaller_Unlock(self);
	if (package_len <= 0) {
		ret = SLIM_WM_E_ILLEGAL_STATE;
		goto exit;
	}

	unzip_h = wmpackage_open(package, package_len, &ret);
	if (unzip_h != slim_nil) {
		ret = wmpackage_foreach_record(unzip_h, TWidgetInstaller_CheckEachSignatureExistance, (slim_opaque)&arg);
	}
	wmpackage_close(unzip_h);
	if (ret != SLIM_E_OK) {
		goto exit;
	}

	if (arg.fOldSignatureFound) {
		iself->fOldSignatureFound = slim_true;
	}
	if (arg.fAuthorFound) {
		iself->fAuthorFound = slim_true;
	}
	ret = TWidgetInstaller_CopyDistributorFileIDList(self, arg.fSigFileIDList, arg.fSigFileIDNums);
exit:
	if (arg.fSigFileIDList != slim_nil) {
		slim_memory_free(arg.fSigFileIDList);
		arg.fSigFileIDList = slim_nil;
	}
	return ret;
}
#endif /* SLIM_CONFIG_USE_BONDI_SECURITY */

/*
 * @brief Check package.
 */
slim_int
TWidgetInstaller_CheckPackage(TWidgetInstaller self)
{
	iTWidgetInstaller *iself;
	slim_int ret;
	slim_int predict_size;
	slim_int total_storage_size;
	slim_int app_num, sig_type;
	slim_int engine_version;
#ifdef SLIM_CONFIG_USE_WIDGET_XML_SIGNATURE
	TWMVerifier verifier = slim_nil;
#endif /* SLIM_CONFIG_USE_WIDGET_XML_SIGNATURE */

	iself = TWidgetInstaller_Lock(self);

	if (iself->fPackage == slim_nil) {
		ret = WIDGETINSTALL_E_ILLEGAL_STATE;
		goto bailout;
	}
	ret = TWMAppData_SetPackage(iself->fNewAppData, iself->fPackage, iself->fPackageLen, SLIM_CHARSET_UTF_8);
	if (ret != SLIM_E_OK) {
		ret = WidgetInstaller_ConvertErrorCodeFromWMLib(ret);
		goto bailout;
	}
	ret = TWMAppData_DefaultCheckPackage(iself->fNewAppData);
	if (ret != SLIM_E_OK) {
		ret = WidgetInstaller_ConvertErrorCodeFromWMLib(ret);
		goto bailout;
	}

	ret = TWMAppData_AttributeInteger(iself->fNewAppData, WM_TAG_WIDGET_ENGINE_VERSION, &engine_version);
	if (ret != SLIM_E_OK) {
		SLIM_ASSERT(slim_false);
		/* for safety */
		engine_version = SLIM_WIDGET_CONTENT_ENGINE_VERSION_NFW30;
	}

	ret = iTWidgetInstaller_CheckIDName(iself);
	if (ret != SLIM_E_OK) {
		goto bailout;
	}

	ret = TWidgetInstaller_Verify(self);
	switch(ret){
	case SLIM_E_NOTFOUND:
		for (sig_type = 0; sig_type < WM_SIGNATURE_TYPES; sig_type++) {
			TWMAppData_SetTrusted(iself->fNewAppData, slim_false, sig_type);
			TWMAppData_SetDomainID(iself->fNewAppData, WM_UNTRUSTED_DOMAIN_ID, sig_type);
		}
		ret = SLIM_E_OK;
		break;
	case SLIM_E_OK:
		for (sig_type = 0; sig_type < WM_SIGNATURE_TYPES; sig_type++) {
			TWMAppData_SetTrusted(iself->fNewAppData, slim_true, WM_SIGNATURE_TYPE_SIGNATURE);
			TWMAppData_SetDomainID(iself->fNewAppData, TWMVerifier_DomainID(iself->fVerifier), WM_SIGNATURE_TYPE_SIGNATURE);
		}
		break;
	default:
		for (sig_type = 0; sig_type < WM_SIGNATURE_TYPES; sig_type++) {
			TWMAppData_SetTrusted(iself->fNewAppData, slim_false, WM_SIGNATURE_TYPE_SIGNATURE);
			TWMAppData_SetDomainID(iself->fNewAppData, WM_UNTRUSTED_DOMAIN_ID, WM_SIGNATURE_TYPE_SIGNATURE);
		}
		ret = WidgetInstaller_ConvertErrorCodeFromWMLib(ret);
		goto bailout;
		break;
	}

#ifdef SLIM_CONFIG_USE_WIDGET_XML_SIGNATURE
#ifdef SLIM_CONFIG_USE_BONDI_SECURITY
	ret = TWidgetInstaller_CheckSignatureExistance(self);
	if (ret != SLIM_E_OK) {
		ret = WidgetInstaller_ConvertErrorCodeFromWMLib(ret);
		goto bailout;
	}
	if (iself->fOldSignatureFound) {
		if (engine_version != SLIM_WIDGET_CONTENT_ENGINE_VERSION_NFW2X ||
			iself->fDistributorFileIDNums > 0 || iself->fAuthorFound) {
			ret = WIDGETINSTALL_E_INVALID_PACKAGE;
			goto bailout;
		}
#endif /* SLIM_CONFIG_USE_BONDI_SECURITY */
		verifier = WMVerifier_New(iself->fSecurity);
		if (verifier == slim_nil) {
			ret = SLIM_E_NOMEM;
			goto bailout;
		}

		ret = TWidgetInstaller_CheckSignature(self, verifier, WM_SIGNATURE_TYPE_SIGNATURE);
		TWMVerifier_Delete(verifier);
		if (ret != SLIM_E_OK && ret != SLIM_E_NOTFOUND
			&& ret != SLIM_WM_E_PARSE_XML_SIGNATURE && ret != SLIM_WM_E_VERIFY_XML_SIGNATURE) {
			ret = WidgetInstaller_ConvertErrorCodeFromWMLib(ret);
			goto bailout;
		}
#ifdef SLIM_CONFIG_USE_BONDI_SECURITY
	}

	if (0 < iself->fDistributorFileIDNums) {
		if (engine_version != SLIM_WIDGET_CONTENT_ENGINE_VERSION_NFW30 || iself->fOldSignatureFound) {
			ret = WIDGETINSTALL_E_INVALID_PACKAGE;
			goto bailout;
		}
		verifier = WMVerifier_New(iself->fSecurity);
		if (verifier == slim_nil) {
			ret = SLIM_E_NOMEM;
			goto bailout;
		}
		ret = TWidgetInstaller_CheckSignature(self, verifier, WM_SIGNATURE_TYPE_DISTRIBUTORSIGNATURE);
		TWMVerifier_Delete(verifier);
		if (ret != SLIM_E_OK && ret != SLIM_E_NOTFOUND
			&& ret != SLIM_WM_E_PARSE_XML_SIGNATURE && ret != SLIM_WM_E_VERIFY_XML_SIGNATURE) {
			ret = WidgetInstaller_ConvertErrorCodeFromWMLib(ret);
			goto bailout;
		}
	}
	if (iself->fAuthorFound) {
		if (engine_version != SLIM_WIDGET_CONTENT_ENGINE_VERSION_NFW30 || iself->fOldSignatureFound) {
			ret = WIDGETINSTALL_E_INVALID_PACKAGE;
			goto bailout;
		}
		SLIM_ASSERT(iself->fOldSignatureFound == slim_false);
		verifier = WMVerifier_New(iself->fSecurity);
		if (verifier == slim_nil) {
			ret = SLIM_E_NOMEM;
			goto bailout;
		}
		ret = TWidgetInstaller_CheckSignature(self, verifier, WM_SIGNATURE_TYPE_AUTHORSIGNATURE);
		TWMVerifier_Delete(verifier);
		if (ret != SLIM_E_OK && ret != SLIM_E_NOTFOUND
			&& ret != SLIM_WM_E_PARSE_XML_SIGNATURE && ret != SLIM_WM_E_VERIFY_XML_SIGNATURE) {
			ret = WidgetInstaller_ConvertErrorCodeFromWMLib(ret);
			goto bailout;
		}
	}
#endif /* SLIM_CONFIG_USE_BONDI_SECURITY */
#endif /* SLIM_CONFIG_USE_WIDGET_XML_SIGNATURE */

	if (engine_version == SLIM_WIDGET_CONTENT_ENGINE_VERSION_NFW30) {
		ret = iTWidgetInstaller_CheckFeature(iself);
		if (ret != SLIM_E_OK) {
			goto bailout;
		}
	}

	if (iself->fParam.fStorage == slim_nil) {
		goto bailout_1;
	}
	ret = TWidgetInstaller_CheckUpdate(self);
	if (ret != SLIM_E_OK) {
		if (ret == WIDGETINSTALL_E_INVALID_DESCRIPTOR) {
			ret = WIDGETINSTALL_E_INVALID_PACKAGE;
		}
		goto bailout;
	}

	if (iself->fDescriptor == slim_nil) {
		/*calculate size*/
		predict_size = TWidgetInstaller_PredictUsedSize(self);
		total_storage_size = iself->fParam.fStorageTotalSize;
		if (predict_size > total_storage_size) {
			ret = WIDGETINSTALL_E_NO_SPACE;
		}
		/*calculate widget number*/
		app_num = TWMStorage_NodeCount(iself->fParam.fStorage, WM_STORAGE_NODE_TYPE_APP);
		if (app_num >= WM_CONFIG_STORAGE_MAX_APP_COUNT) {
			ret = WIDGETINSTALL_E_TOOMANY;
		}
	}

bailout_1:
	iself->fState.fPackageChecked = slim_true;

bailout:
	TWidgetInstaller_Unlock(self);
	return ret;
}

/*
 * @brief Return new AppData maintained in Widget Installer.
 *
 * @return != slim_nil  If new AppData is available.
 *         == slim_nil  If new AppData is unavailable.
 *
 * New AppData is the AppData for newly installed or updated Widget.
 */
TWMAppData
TWidgetInstaller_NewAppData(TWidgetInstaller self)
{
	iTWidgetInstaller *iself;
	TWMAppData result;

	iself = TWidgetInstaller_Lock(self);
	/* TODO: return slim_nil when appdata is not valid? */
	result = iself->fNewAppData;
	TWidgetInstaller_Unlock(self);
	return result;
}

/*
 * @brief Get descriptor or package from downloader and set it in installer.
 */
static slim_int
TWidgetInstaller_SetDownloadedContent(TWidgetInstaller self)
{
	iTWidgetInstaller *iself;
	slim_int ret;
	slim_int size;
	slim_byte *buf;
	slim_vhandle buf_h;

	iself = TWidgetInstaller_Lock(self);

	size = TWidgetDownloader_DownloadedContent(iself->fDownloader, slim_nil, 0);
	SLIM_ASSERT(size != -1);
	if (iself->fDownloadingType == WIDGETDOWNLOAD_TYPE_WDF) {
		buf = slim_memory_alloc(size);
		if (buf == slim_nil) {
			ret = SLIM_E_NOMEM;
			goto bailout;
		}
		TWidgetDownloader_DownloadedContent(iself->fDownloader, buf, size);
		iself->fDescriptor = buf;
		iself->fDescriptorLen = size;
	} else {
		SLIM_ASSERT(WIDGETDOWNLOAD_TYPE_PACKAGE);
		buf_h = slim_vhandle_alloc(size);
		if (buf_h == slim_nil) {
			ret = SLIM_E_NOMEM;
			goto bailout;
		}
		buf = (slim_byte *)slim_vhandle_lock(buf_h);
		TWidgetDownloader_DownloadedContent(iself->fDownloader, buf, size);
		slim_vhandle_unlock(buf_h);
		iself->fPackage = buf_h;
		iself->fPackageLen = size;
	}
	ret = SLIM_E_OK;

bailout:
	TWidgetInstaller_Unlock(self);
	return ret;
}

/*
 * @brief Callback for download.
 */
static void
WidgetInstaller_NotifyDownloadStateCB(slim_opaque in_aux, slim_int in_result, slim_int in_result_detail)
{
	TWidgetInstaller self = (TWidgetInstaller)in_aux;
	iTWidgetInstaller *iself;
	slim_int ret;

	iself = TWidgetInstaller_Lock(self);

	if (iself->fDownloadErrorCode != SLIM_E_OK) {
		/* Take first error as the primary error */
		TWidgetInstaller_Unlock(self);
		return;
	}

	switch (in_result) {
	case WIDGET_DOWNLOADER_NOTIFY_RESULT_OK_HEADER:
		{
			slim_int status;
			slim_char *content_type;
			slim_int type_len;
			slim_split_ss ss[2];
			slim_int content_len;
		
			status = TWidgetDownloader_GetStatusCode(iself->fDownloader);
			if (status == SLIM_HTTP_CODE_OK){
				ret = TWidgetInstaller_CheckRedirction(self);
				if (ret == SLIM_E_NOMEM) {
					iself->fDownloadErrorCode = SLIM_E_NOMEM;
				} else if (ret != SLIM_E_OK) {
					iself->fDownloadErrorCode = WIDGETINSTALL_E_DOWNLOAD_GENERIC;
				}
			} else {
				iself->fDownloadErrorCode = WIDGETINSTALL_E_BAD_HTTP_STATUS_CODE;
				break;
			}
			type_len = TWidgetDownloader_ContentType(iself->fDownloader, slim_nil, 0);
			if (type_len < 0) {
				iself->fDownloadErrorCode = WIDGETINSTALL_E_BAD_CONTENT_TYPE;
				break;
			}
			content_type = slim_memory_alloc(type_len);
			if (content_type == slim_nil) {
				iself->fDownloadErrorCode = SLIM_E_NOMEM;
				break;	
			}
			ret =  TWidgetDownloader_ContentType(iself->fDownloader, content_type, type_len);

			SLIM_ASSERT(ret == type_len);

			/*If the Content-Type has  "application/x-widget-descriptor; charset=utf-8" "application/widget; charset=utf-8"*/
			SLIM_SPLIT_SS_SET(ss[0], content_type, type_len);		
			slim_splboth_char(ss, SLIM_C(';'));
			if (ss[1].len > 0){
				type_len = ss[1].len;
			}
			
			if (iself->fDownloadingType == WIDGETDOWNLOAD_TYPE_WDF) {
				if (slim_ss_streq_cs(content_type, type_len,WIDGET_HTTP_CONTENT_TYPE_WDF) == slim_false){
					iself->fDownloadErrorCode = WIDGETINSTALL_E_BAD_CONTENT_TYPE;
				}
			} else if (iself->fDownloadingType == WIDGETDOWNLOAD_TYPE_PACKAGE) {
				if (slim_ss_streq_cs(content_type, type_len, WIDGET_HTTP_CONTENT_TYPE_PACKAGE) == slim_false) {
					iself->fDownloadErrorCode = WIDGETINSTALL_E_BAD_CONTENT_TYPE;
				}
			} else {
				SLIM_ASSERT(slim_false);
			}
			if (content_type != slim_nil) {
				slim_memory_free(content_type);
				content_type = slim_nil;
			}	
			content_len = TWidgetDownloader_ContentLength(iself->fDownloader);
			ret = iself->fDownloadingType;  
			if (ret == WIDGETDOWNLOAD_TYPE_WDF && content_len > WM_MAX_WDFSIZE) {
				iself->fDownloadErrorCode = WIDGETINSTALL_E_DESCRIPTORSIZE_LARGE;
			} else if (ret == WIDGETDOWNLOAD_TYPE_PACKAGE && content_len > WM_MAX_PACKAGESIZE) {
				iself->fDownloadErrorCode = WIDGETINSTALL_E_PACKAGESIZE_LARGE;
			}			
		}
		break;
	case WIDGET_DOWNLOADER_NOTIFY_RESULT_OK_CONTENT:
		ret = TWidgetInstaller_SetDownloadedContent(self);
		if (ret != SLIM_E_OK) {
			iself->fDownloadErrorCode = ret;
		}
		break;
	case WIDGET_DOWNLOADER_NOTIFY_RESULT_DISCONNECTED_WITHOUT_CONTENT:
		/* Treat it as generic error, since it need not be distinguished */
		iself->fDownloadErrorCode = WIDGETINSTALL_E_DOWNLOAD_GENERIC;
		break;
	case WIDGET_DOWNLOADER_NOTIFY_RESULT_CLOSED:
		/* do nothing */
		break;
	case WIDGET_DOWNLOADER_NOTIFY_RESULT_ERROR:
		switch (in_result_detail) {
		case WMNET_RESULT_ERROR:
			iself->fDownloadErrorCode = WIDGETINSTALL_E_DOWNLOAD_GENERIC;
			break;
		case WMNET_RESULT_WHOLE_TIMEOUT:
		case WMNET_RESULT_AUTH_INCORRECT:
		case WMNET_RESULT_SSL_MT_COMPETITION:
			SLIM_ASSERT(slim_false);  /* not used */
			break;
		case WMNET_RESULT_AUTH_UNKNOWN:
			iself->fDownloadErrorCode = WIDGETINSTALL_E_DOWNLOAD_AUTH_UNKNOWN;
			break;
		case WMNET_RESULT_SSL_TERMINATED:
			/* if a user select "no" at SSL confirmation dialog */
			iself->fDownloadErrorCode = WIDGETINSTALL_E_DOWNLOAD_SSL_TERMINATED;
			break;
		case WMNET_RESULT_SSL_ERROR:
			/* other SSL errors */
			iself->fDownloadErrorCode = WIDGETINSTALL_E_DOWNLOAD_SSL_ERROR;
			break;
		case WMNET_RESULT_SIZE_OVER:
			iself->fDownloadErrorCode = WIDGETINSTALL_E_DOWNLOAD_SIZE_OVER;
			break;
		case WMNET_RESULT_REQUEST_TIMEOUT:
			iself->fDownloadErrorCode = WIDGETINSTALL_E_DOWNLOAD_REQUEST_TIMEOUT;
			break;
		default:
			SLIM_ASSERT(slim_false);
		}
		break;
	default:
		SLIM_ASSERT(slim_false);
	}

	TWidgetInstaller_Unlock(self);
}

static slim_int
WidgetInstaller_NotifySSLConfirmCB(slim_opaque in_aux, slim_int in_type)
{
	TWidgetInstaller self = (TWidgetInstaller)in_aux;
	iTWidgetInstaller *iself;
	slim_int ret = SLIM_E_GENERIC;

	iself = TWidgetInstaller_Lock(self);

	if (iself->fParam.fConfirmProc) {
		ret = (iself->fParam.fConfirmProc)(iself->fParam.fConfirmProcAux, in_type);
	}

	TWidgetInstaller_Unlock(self);
	return ret;
}


/*
 * @brief Set parameters to downloader.
 */
static slim_int
TWidgetInstaller_PrepareDownload(TWidgetInstaller self, slim_int in_type, TWidgetInstallerDownloadParam *in_param)
{
	iTWidgetInstaller *iself;
	TWidgetDownloaderParam dl_param;
	slim_int ret;
	TURLString url = slim_nil;

	iself = TWidgetInstaller_Lock(self);

	slim_memset(&dl_param, 0, sizeof(TWidgetDownloaderParam));

	/* Download URL */
	if (in_type == WIDGETDOWNLOAD_TYPE_WDF) {
		url = iself->fDescriptorURL;
		dl_param.fDownloadURL = TURLString_Lock(url);
		dl_param.fDownloadURLLen = TURLString_Length(iself->fDescriptorURL);
	} else {
		SLIM_ASSERT(in_type == WIDGETDOWNLOAD_TYPE_PACKAGE);
		url = iself->fPackageURL;
		dl_param.fDownloadURL = TURLString_Lock(url);
		dl_param.fDownloadURLLen = TURLString_Length(iself->fPackageURL);
	}

	/* Networking parameters */
	dl_param.fProxyHost = in_param->fProxyHost;
	dl_param.fProxyHostLen = in_param->fProxyHostLen;
	dl_param.fProxyHttpPort = in_param->fProxyHttpPort;
	dl_param.fProxyHttpsPort = in_param->fProxyHttpsPort;
	dl_param.fProxyUser = in_param->fProxyUser;
	dl_param.fProxyUserLen = in_param->fProxyUserLen;
	dl_param.fProxyPass = in_param->fProxyPass;
	dl_param.fProxyPassLen = in_param->fProxyPassLen;
	dl_param.fPrimaryDns = in_param->fPrimaryDns;
	dl_param.fPrimaryDnsLen = in_param->fPrimaryDnsLen;
	dl_param.fSecondDns = in_param->fSecondDns;
	dl_param.fSecondDnsLen = in_param->fSecondDnsLen;
	dl_param.fHttpConnectTimeout = in_param->fHttpConnectTimeout;
	dl_param.fHttpRequestTimeout = in_param->fHttpRequestTimeout;
	dl_param.fHttpResponseTimeout = in_param->fHttpResponseTimeout;

	slim_memcpy(&dl_param.fSession, &in_param->fSession, sizeof(TWidgetDownloaderSessionInheritanceInfo));

	/* UserAgent */
	if (in_param->fUserAgent != slim_nil && in_param->fUserAgentLen > 0) {
		ret = TWidgetDownloader_SetUserAgent(iself->fDownloader, in_param->fUserAgent, in_param->fUserAgentLen);
		if (ret != SLIM_E_OK) {
			goto bailout;
		}
	}

	ret = TWidgetDownloader_Prepare(iself->fDownloader, &dl_param);
	if (ret != SLIM_E_OK) {
		goto bailout;
	}
	ret = SLIM_E_OK;

bailout:
	if (url) {
		TURLString_Unlock(url);
	}
	TWidgetInstaller_Unlock(self);
	return ret;
}

/*
 * @brief Setup download.
 */
slim_int
TWidgetInstaller_BeginDownload(TWidgetInstaller self, slim_int in_type, TWidgetInstallerDownloadParam *in_param)
{
	iTWidgetInstaller *iself;
	slim_int ret;

	if ((in_type != WIDGETDOWNLOAD_TYPE_WDF && in_type != WIDGETDOWNLOAD_TYPE_PACKAGE) ||
		in_param == slim_nil) {
		return SLIM_E_INVAL;
	}

	iself = TWidgetInstaller_Lock(self);

	if ((in_type == WIDGETDOWNLOAD_TYPE_WDF && iself->fDescriptorURL == slim_nil) ||
		(in_type == WIDGETDOWNLOAD_TYPE_PACKAGE && iself->fPackageURL == slim_nil) ||
		(iself->fState.fDownloading != slim_false)) {
		ret = WIDGETINSTALL_E_ILLEGAL_STATE;
		goto bailout;
	}

	iself->fDownloader = WidgetDownloader_New(&in_param->fCustomizeInfo);
	if (iself->fDownloader == slim_nil) {
		ret = SLIM_E_NOMEM;
		goto bailout;
	}
	TWidgetDownloader_SetNotifyStateProc(iself->fDownloader, WidgetInstaller_NotifyDownloadStateCB, (slim_opaque)self);
	TWidgetDownloader_SetNotifySSLConfirmProc(iself->fDownloader, WidgetInstaller_NotifySSLConfirmCB, (slim_opaque)self);

	ret = TWidgetInstaller_PrepareDownload(self, in_type, in_param);
	if (ret != SLIM_E_OK) {
		goto bailout;
	}

	iself->fDownloadingType = in_type;
	iself->fState.fDownloading = slim_true;
	iself->fDownloadErrorCode = SLIM_E_OK;

	TWidgetInstaller_Unlock(self);
	return SLIM_E_OK;

bailout:
	if (iself->fDownloader != slim_nil) {
		TWidgetDownloader_Delete(iself->fDownloader);
		iself->fDownloader = slim_nil;
	}
	TWidgetInstaller_Unlock(self);
	return ret;
}

/*
 * @brief Progress download.
 */
slim_int
TWidgetInstaller_DownloadProgress(TWidgetInstaller self, slim_int *out_sleep)
{
	iTWidgetInstaller *iself;
	slim_int ret;

	iself = TWidgetInstaller_Lock(self);

	if (! iself->fState.fDownloading) {
		ret = WIDGETINSTALL_E_ILLEGAL_STATE;
		goto bailout;
	}

	ret = TWidgetDownloader_Download(iself->fDownloader, out_sleep);
	if (iself->fDownloadErrorCode != SLIM_E_OK) {
		ret = iself->fDownloadErrorCode;
	}

bailout:
	TWidgetInstaller_Unlock(self);
	if (ret != SLIM_E_WOULDBLOCK) {
		*out_sleep = 0;
	}
	return ret;
}

/*
 * @brief Get total size and current size saved.
 *
 * @param[out] out_total_size       Total size to be downloaded.
 *                                  If called when total size is
 *                                  not sure(descriptor is not given
 *                                  and header is not received),
 *                                  -1 is returned.
 * @param[out] out_downloaded_size  Current size downloaded.
 *                                  If called when header is not
 *                                  received yet, 0 is returned.
 * @return SLIM_E_OK  If succeeded.
 *         WIDGETINSTALL_E_ILLEGAL_STATE  If state is illegal.
 */
slim_int
TWidgetInstaller_DownloadedSize(TWidgetInstaller self, slim_int *out_total_size, slim_int *out_downloaded_size)
{
	iTWidgetInstaller *iself;
	slim_int ret;

	iself = TWidgetInstaller_Lock(self);
	if (! iself->fState.fDownloading) {
		ret = WIDGETINSTALL_E_ILLEGAL_STATE;
		goto bailout;
	}

	if (out_total_size) {
		if (iself->fDownloadingType == WIDGETDOWNLOAD_TYPE_PACKAGE &&
			iself->fPackageSizeFromDesc > 0) {
			*out_total_size = iself->fPackageSizeFromDesc;
		} else {
			*out_total_size = TWidgetDownloader_ContentLength(iself->fDownloader);
		}
	}
	if (out_downloaded_size) {
		*out_downloaded_size = TWidgetDownloader_DownloadedSize(iself->fDownloader);
		if (*out_downloaded_size < 0) {
			/* In case when header is not received yet */
			*out_downloaded_size = 0;
		}
	}
	ret = SLIM_E_OK;

bailout:
	TWidgetInstaller_Unlock(self);
	return ret;
}

/*
 * @brief End download.
 *
 * @note If download have not began, this function does nothing.
 * iself->fState.fDownloading is still slim_false
 */
void
TWidgetInstaller_EndDownload(TWidgetInstaller self)
{
	iTWidgetInstaller *iself;

	iself = TWidgetInstaller_Lock(self);
	if (iself->fState.fDownloading) {
		TWidgetDownloader_Delete(iself->fDownloader);
		iself->fDownloader = slim_nil;
		iself->fState.fDownloading = slim_false;
	}
	TWidgetInstaller_Unlock(self);
}

/*
 * @brief Abort download.
 */
void
TWidgetInstaller_AbortDownload(TWidgetInstaller self)
{
	iTWidgetInstaller *iself;

	iself = TWidgetInstaller_Lock(self);
	if (iself->fState.fDownloading) {
		TWidgetDownloader_AbortDownload(iself->fDownloader);
		TWidgetDownloader_Delete(iself->fDownloader);
		iself->fDownloader = slim_nil;
		iself->fState.fDownloading = slim_false;
	}
	TWidgetInstaller_Unlock(self);
}

/*
 * @brief Begin save.
 */
slim_int
TWidgetInstaller_BeginSave(TWidgetInstaller self)
{
	iTWidgetInstaller *iself;
	TWMStorageSaveParam param;
	slim_int ret;

	iself = TWidgetInstaller_Lock(self);
	if (iself->fParam.fStorage == slim_nil) {
		ret = WIDGETINSTALL_E_ILLEGAL_STATE;
		goto bailout;
	}

	if ( (iself->fState.fPackageChecked != slim_true)||
		(iself->fDescriptor && ( iself->fState.fDescriptorChecked != slim_true)) ||
		(iself->fState.fSaving != slim_false)) {
		ret = WIDGETINSTALL_E_ILLEGAL_STATE;
		SLIM_DP(("WIDGETINSTALL_E_ILLEGAL_STATE..."));
		goto bailout;
	}

	param.fAppData = iself->fNewAppData;
	param.fFolder = TWMStorage_RootDir(iself->fParam.fStorage);
	param.fPosition = WM_STORAGE_INVALID_NODE;
	param.fUpdatingNode = iself->fUpdatingNode;
	param.fInheritPref = (param.fUpdatingNode ? slim_true : slim_false);
	param.fOverwriteInstall = slim_false;
	
	ret = TWMStorage_PrepareSave(iself->fParam.fStorage, &param, &iself->fSaver);
	if (ret != SLIM_E_OK) {
		ret = WidgetInstaller_ConvertErrorCodeFromWMLib(ret);
		SLIM_DP(("WidgetInstaller_ConvertErrorCodeFromWMLib..."));
		goto bailout;
	}
	iself->fState.fSaving = slim_true;
	SLIM_ASSERT(iself->fSaver);
	ret = SLIM_E_OK;

bailout:
	TWidgetInstaller_Unlock(self);
	return ret;
}

/*
 * @brief Progress save.
 */
slim_int
TWidgetInstaller_SaveProgress(TWidgetInstaller self)
{
	iTWidgetInstaller *iself;
	slim_int ret;

	iself = TWidgetInstaller_Lock(self);

	if (! iself->fState.fSaving) {
		ret = WIDGETINSTALL_E_ILLEGAL_STATE;
		goto bailout;
	}

	ret = TWMSaver_Save(iself->fSaver);
	if (ret == SLIM_E_OK) {
		/* Save succeeded */
		iself->fSavedNode = TWMSaver_Node(iself->fSaver);
	}

	ret = WidgetInstaller_ConvertErrorCodeFromWMLib(ret);

bailout:
	TWidgetInstaller_Unlock(self);
	return ret;
}

/*
 * @brief End save.
 * @note If saver have not began, this function does nothing.
 * iself->fState.fSaving is still slim_false
 */
void
TWidgetInstaller_EndSave(TWidgetInstaller self)
{
	iTWidgetInstaller *iself;

	iself = TWidgetInstaller_Lock(self);
	if (iself->fState.fSaving) {
		TWMSaver_TidySave(iself->fSaver);
		iself->fSaver = slim_nil;
		iself->fState.fSaving = slim_false;
	}
	TWidgetInstaller_Unlock(self);
}

/*
 * @brief Abort save.
 */
slim_int
TWidgetInstaller_AbortSave(TWidgetInstaller self)
{
	iTWidgetInstaller *iself;
	slim_int ret = SLIM_E_OK;

	iself = TWidgetInstaller_Lock(self);
	if (iself->fState.fSaving) {
		do {
			ret = TWMSaver_AbortSave(iself->fSaver);
		} while (ret == SLIM_E_WOULDBLOCK);
		TWMSaver_TidySave(iself->fSaver);
		iself->fSaver = slim_nil;
		iself->fState.fSaving = slim_false;
	}
	TWidgetInstaller_Unlock(self);

	ret = WidgetInstaller_ConvertErrorCodeFromWMLib(ret);
	return ret;
}

/*
 * @brief Get total size and current size saved.
 */
slim_int
TWidgetInstaller_SavedSize(TWidgetInstaller self, slim_int *out_total_size, slim_int *out_saved_size)
{
	iTWidgetInstaller *iself;
	slim_int ret;

	iself = TWidgetInstaller_Lock(self);
	if (! iself->fState.fSaving) {
		ret = WIDGETINSTALL_E_ILLEGAL_STATE;
		goto bailout;
	}
	ret = TWMSaver_SavedSize(iself->fSaver, out_total_size, out_saved_size);
	ret = WidgetInstaller_ConvertErrorCodeFromWMLib(ret);

bailout:
	TWidgetInstaller_Unlock(self);
	return ret;
}

/*
 * @brief Check whether this installation is update or not.
 *
 * @note Update or not is determined when one of following functions
 *       are called:
 *       TWidgetInstaller_SetUpdatingNode()
 *       TWidgetInstaller_CheckDescriptor()
 *       TWidgetInstaller_CheckPackage()
 */
slim_bool
TWidgetInstaller_IsUpdate(TWidgetInstaller self)
{
	iTWidgetInstaller *iself;
	slim_bool ret;

	iself = TWidgetInstaller_Lock(self);
	ret = (iself->fUpdatingNode != WM_STORAGE_INVALID_NODE);
	TWidgetInstaller_Unlock(self);
	return ret;
}
/*
 * @brief Check whether this installation is downloading
 *
 * @note when resume application, this function is called
 *       
 */
slim_bool
TWidgetInstaller_IsDownloading(TWidgetInstaller self)
{
	iTWidgetInstaller *iself;
	slim_bool ret;

	iself = TWidgetInstaller_Lock(self);
	ret = iself->fState.fDownloading;  
	TWidgetInstaller_Unlock(self);
	return ret;
}

slim_bool
TWidgetInstaller_IsSaving(TWidgetInstaller self)
{
	iTWidgetInstaller *iself;
	slim_bool ret;

	SLIM_ASSERT(self != slim_nil);
	iself = TWidgetInstaller_Lock(self);
	ret = iself->fState.fSaving;
	TWidgetInstaller_Unlock(self);
	return ret;
}

/*
 * @brief Return the node ID updating.
 *
 * @return Node ID updating or,
 *         0  If this installation is not update.
 */
slim_int
TWidgetInstaller_UpdatingNodeID(TWidgetInstaller self)
{
	iTWidgetInstaller *iself;
	TWMStorage storage;
	slim_int node_id;

	iself = TWidgetInstaller_Lock(self);
	if (iself->fUpdatingNode != WM_STORAGE_INVALID_NODE) {
		storage = iself->fParam.fStorage;
		node_id = TWMStorage_NodeID(storage,iself->fUpdatingNode);
	} else {
		node_id = 0;
	}
	TWidgetInstaller_Unlock(self);
	return node_id;
}

/*
 * @brief Return the node ID saved.
 *
 * @return Node ID saved or,
 *         0  If save not completed or failed.
 */
slim_int
TWidgetInstaller_SavedNodeID(TWidgetInstaller self)
{
	iTWidgetInstaller *iself;
	TWMStorage storage;
	slim_int node_id;

	iself = TWidgetInstaller_Lock(self);
	storage = iself->fParam.fStorage;
	if (iself->fSavedNode != WM_STORAGE_INVALID_NODE) {
		node_id = TWMStorage_NodeID(storage, iself->fSavedNode);
	} else {
		node_id = 0;
	}
	TWidgetInstaller_Unlock(self);
	return node_id;
}

/*
 * @brief Set SSL Confirm Result
 *
 * @return None.
 */
void
TWidgetInstaller_ReplyHttpsConfirm(TWidgetInstaller self, slim_bool in_confirm)
{
	iTWidgetInstaller *iself;

	iself = TWidgetInstaller_Lock(self);
	TWidgetDownloader_ReplyHttpsConfirm(iself->fDownloader, in_confirm);
	TWidgetInstaller_Unlock(self);
}
/*
 * @brief get predict used size
 *
 *  notes: this api will not be used until TWidgetInstaller_Check*() is called
 * @return None.
 */
slim_int
TWidgetInstaller_PredictUsedSize(TWidgetInstaller self)
{
	iTWidgetInstaller *iself;
	TWMStorageNode update_node=slim_nil;
	slim_int  ret; 
	
	iself = TWidgetInstaller_Lock(self);

	if (iself->fUpdatingNode != slim_nil) {
		update_node = iself->fUpdatingNode;
	}
	ret = TWMStorage_PredictUsedSize(iself->fParam.fStorage, iself->fNewAppData, update_node, slim_false);
	if (ret < 0)
	{
		ret  = -1;
	}
	TWidgetInstaller_Unlock(self);

	return ret;
}

static slim_int
TWidgetInstaller_CheckRedirction(TWidgetInstaller self)
{
	slim_char *redir_url;
	slim_int orignal_status;
	slim_int url_len;
	slim_int download_type;	
	slim_int ret=SLIM_E_OK;
	iTWidgetInstaller *iself;
	

	iself = TWidgetInstaller_Lock(self);
	orignal_status = TWidgetDownloader_GetOriginalStatusCode(iself->fDownloader);
	if (orignal_status == SLIM_HTTP_CODE_Moved_Permanently) {
		url_len = TWidgetDownloader_GetURL(iself->fDownloader, slim_nil, 0);
		if (url_len > WM_MAX_PACKAGEURL_LENGTH) {
			ret = SLIM_E_INVAL;
			goto bailout_0;
		}
		redir_url = slim_memory_alloc(url_len);
		if (redir_url == slim_nil) {
			ret = SLIM_E_NOMEM;
			goto bailout_0;
		}
		ret = TWidgetDownloader_GetURL(iself->fDownloader, redir_url, url_len);
		SLIM_ASSERT(ret == url_len);
		download_type = iself->fDownloadingType;  
		if (download_type == WIDGETDOWNLOAD_TYPE_WDF ) {
			ret = TWidgetInstaller_SetDescriptorURL(self, redir_url, url_len);
		} else if (download_type == WIDGETDOWNLOAD_TYPE_PACKAGE) {
			ret = TWidgetInstaller_SetPackageURL(self, redir_url, url_len);
		} else {
			SLIM_ASSERT(slim_false);
		}
		
		slim_memory_free(redir_url);
	
	}
bailout_0:
	TWidgetInstaller_Unlock(self);
	return ret;
}

slim_int
TWidgetInstaller_SetDNSServer(TWidgetInstaller self, slim_ip_addr *in_prim, slim_ip_addr *in_sec)
{
	slim_int ret;
	iTWidgetInstaller *iself;

	SLIM_ASSERT(self != slim_nil);
	iself = TWidgetInstaller_Lock(self);
	if (iself->fDownloader == slim_nil) {
		ret = SLIM_E_GENERIC;
		goto bailout;
	}
	TWidgetDownloader_SetDNSServer(iself->fDownloader, in_prim, in_sec);
	ret = SLIM_E_OK;

bailout:
	TWidgetInstaller_Unlock(self);
	return ret;
}

#endif /* SLIM_CONFIG_USE_WIDGETMANAGER */

/* Use cases

1. Download descriptor from browser

TWidgetInstaller_SetDescriptorURL()
TWidgetInstaller_SetDescriptor()
TWidgetInstaller_CheckDescriptor()
(TWidgetInstaller_NewAppData())       // for show info
TWidgetInstaller_BeginDownload()
TWidgetInstaller_DownloadProgress()
(TWidgetInstaller_DownloadedSize())   // for show progress
(TWidgetInstaller_AbortDownload())    // for abort download
TWidgetInstaller_EndDownload()
TWidgetInstaller_CheckPackage()
TWidgetInstaller_BeginSave()
TWidgetInstaller_SaveProgress()
(TWidgetInstaller_SavedSize())        // for show progress
(TWidgetInstaller_AbortSave())        // for abort save
TWidgetInstaller_EndSave()

2. Update from browser

TWidgetInstaller_SetDescriptorURL()
TWidgetInstaller_SetDescriptor()
TWidgetInstaller_CheckDescriptor()
TWidgetInstaller_IsUpdate()
(TWidgetInstaller_NewAppData())       // for show info
TWidgetInstaller_BeginDownload()
TWidgetInstaller_DownloadProgress()
TWidgetInstaller_EndDownload()
TWidgetInstaller_CheckPackage()
TWidgetInstaller_BeginSave()
TWidgetInstaller_SaveProgress()
TWidgetInstaller_EndSave()

3. Update from submenu

TWidgetInstaller_SetUpdatingNode()
TWidgetInstaller_BeginDownload()
TWidgetInstaller_DownloadProgress()
TWidgetInstaller_EndDownload()
TWidgetInstaller_CheckDescriptor()
(TWidgetInstaller_NewAppData())       // for show info
TWidgetInstaller_BeginDownload()
TWidgetInstaller_DownloadProgress()
TWidgetInstaller_EndDownload()
TWidgetInstaller_CheckPackage()
TWidgetInstaller_BeginSave()
TWidgetInstaller_SaveProgress()
TWidgetInstaller_EndSave()

4. Batch install

TWidgetInstaller_SetDescriptorURL()
TWidgetInstaller_SetDescriptor()
TWidgetInstaller_CheckDescriptor()
TWidgetInstaller_SetPackage()
TWidgetInstaller_CheckPackage()
TWidgetInstaller_SaveProgress()

 */
