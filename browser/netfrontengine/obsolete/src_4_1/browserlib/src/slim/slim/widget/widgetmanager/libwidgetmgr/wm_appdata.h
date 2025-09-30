/*
 * wm_appdata.h
 * Copyright (C) 2006-2010 ACCESS Co.,Ltd.
 * All rights are reserved by ACCESS CO.,LTD.,
 * whether the whole or part of the source code
 * including any modifications is concerned.
 *
 * This is an unpublished source code of Access Co., Ltd., and must be
 * treated as confidential material.  The above copyright notice does
 * not evidence any actual or intended publication of this source code.
 */

#if !defined WM_APPDATA_H
#define WM_APPDATA_H

#include <slim/widget/widgetmanager/libwidgetmgr/wm.h>
#include <slim/widget/widgetmanager/libwidgetmgr/wm_globaldata.h>

SLIM_BEGIN_C_LINKAGE

/* for debug */
#ifdef SLIM_CONFIG_DEBUG
/* #define SLIM_CONFIG_DEBUG_WM_WDF_TEST */
#endif

#define  WM_MAX_PACKAGESIZE   10000000
#define  WM_MAX_WDFSIZE        30000
#define  WM_MAX_PACKAGEURL_LENGTH  256

/* Attribute tag ID values */

enum {
	WM_TAG_UNKNOWN = 0,
	WM_TAG_WIDGET_ID,
	WM_TAG_WIDGET_VERSION,
	WM_TAG_WIDGET_WIDTH,
	WM_TAG_WIDGET_HEIGHT,
	WM_TAG_WIDGET_START,
	WM_TAG_WIDGET_TITLE,
	WM_TAG_WIDGET_SHORT,
#ifdef SLIM_CONFIG_USE_JIL_SILVER
	WM_TAG_WIDGET_NOCURSOR,
#endif /* SLIM_CONFIG_USE_JIL_SILVER */
	WM_TAG_WIDGET_VIEWMODES,
	WM_TAG_WIDGET_PREFERENCE_NAME,
	WM_TAG_WIDGET_PREFERENCE_VALUE,
	WM_TAG_WIDGET_PREFERENCE_READONLY,
	WM_TAG_WIDGET_AUTHOR,
	WM_TAG_WIDGET_AUTHOR_URL,
	WM_TAG_WIDGET_AUTHOR_EMAIL,
	WM_TAG_WIDGET_ICON_SRC,
	WM_TAG_WIDGET_DESCRIPTION,
	WM_TAG_WIDGET_LICENSE,
	WM_TAG_WIDGET_LICENSE_HREF,
	WM_TAG_WIDGET_FEATURE_NAME,
	WM_TAG_WIDGET_FEATURE_REQUIRED,
	WM_TAG_WIDGET_ACCESS_NETWORK,
	WM_TAG_WIDGET_ACCESS_PLUGIN,
	WM_TAG_WIDGET_CONTENT_SRC,
	WM_TAG_WIDGET_CONTENT_TYPE,
	WM_TAG_WIDGET_CONTENT_ENCODING,
	WM_TAG_WIDGET_XWIDGET_MAXIMIZEDWIDTH,
	WM_TAG_WIDGET_XWIDGET_MAXIMIZEDHEIGHT,
	WM_TAG_WIDGET_XWIDGET_PROFILE,
	WM_TAG_WIDGET_XWIDGET_DISTRIBUTEURL,
	WM_TAG_WIDGET_XWIDGET_ACCESSCONTROL_NETACCESS_HOST,
	WM_TAG_WIDGET_XWIDGET_ACCESSCONTROL_NETACCESS_PORT,
	WM_TAG_WIDGET_XWIDGET_DISPLAY_TYPE,
	WM_TAG_WIDGET_XWIDGET_DISPLAY_WIDTH,
	WM_TAG_WIDGET_XWIDGET_DISPLAY_HEIGHT,
	WM_TAG_WIDGET_XWIDGET_DISPLAY_MAXIMIZEDWIDTH,
	WM_TAG_WIDGET_XWIDGET_DISPLAY_MAXIMIZEDHEIGHT,
	WM_TAG_WIDGET_XWIDGET_PACKAGE_URL,
	WM_TAG_WIDGET_XWIDGET_PACKAGE_SIZE,
	WM_TAG_WIDGET_XWIDGET_SECURITY_SIGNATURE,
	WM_TAG_WIDGET_XWIDGET_SECURITY_CERTIFICATE,
#ifdef SLIM_CONFIG_USE_BONDI
	WM_TAG_WIDGET_BONDI_NETWORKACCESS_URI,
	WM_TAG_WIDGET_BONDI_NETWORKACCESS_SUBDOMAINS,
#endif
	WM_TAG_WIDGET_ENGINE_VERSION,
#ifdef SLIM_CONFIG_USE_JIL_SILVER
	WM_TAG_WIDGET_JIL_MAXIMUM_WIDTH,
	WM_TAG_WIDGET_JIL_MAXIMUM_HEIGHT,
#endif /* SLIM_CONFIG_USE_JIL_SILVER */
	WM_TAGS,

	/* for backword compatibility */
	WM_TAG_WIDGET_WIDGETNAME = WM_TAG_WIDGET_TITLE,
	WM_TAG_WIDGET_ICON = WM_TAG_WIDGET_ICON_SRC,
	WM_TAG_WIDGET_PROFILE = WM_TAG_WIDGET_XWIDGET_PROFILE,
	WM_TAG_WIDGET_PACKAGESIZE = WM_TAG_WIDGET_XWIDGET_PACKAGE_SIZE,
	WM_TAG_WIDGET_PACKAGEURL = WM_TAG_WIDGET_XWIDGET_PACKAGE_URL,
	WM_TAG_WIDGET_DISTRIBUTEURL = WM_TAG_WIDGET_XWIDGET_DISTRIBUTEURL,
	WM_TAG_WIDGET_AUTHOR_NAME = WM_TAG_WIDGET_AUTHOR,
	WM_TAG_WIDGET_AUTHOR_LINK = WM_TAG_WIDGET_AUTHOR_URL,
	WM_TAG_WIDGET_ID_NAME = WM_TAG_WIDGET_ID,
	WM_TAG_WIDGET_ID_VERSION = WM_TAG_WIDGET_VERSION,
	WM_TAG_WIDGET_SECURITY_SIGNATURE = WM_TAG_WIDGET_XWIDGET_SECURITY_SIGNATURE,
	WM_TAG_WIDGET_SECURITY_CERTIFICATE = WM_TAG_WIDGET_XWIDGET_SECURITY_CERTIFICATE,
	WM_TAG_WIDGET_SECURITY_ACCESS_HOST = WM_TAG_WIDGET_XWIDGET_ACCESSCONTROL_NETACCESS_HOST,
	WM_TAG_WIDGET_SECURITY_ACCESS_PORT = WM_TAG_WIDGET_XWIDGET_ACCESSCONTROL_NETACCESS_PORT
};

/* Version return values */
enum {
	WM_VERSION_NEW = 0,
	WM_VERSION_SAME,
	WM_VERSION_OLD
};

enum {
	WM_SIGNATURE_TYPE_SIGNATURE = 0,
#ifdef SLIM_CONFIG_USE_BONDI_SECURITY
#ifdef SLIM_CONFIG_USE_WIDGET_XML_SIGNATURE
	WM_SIGNATURE_TYPE_DISTRIBUTORSIGNATURE,
	WM_SIGNATURE_TYPE_AUTHORSIGNATURE,
#endif /* SLIM_CONFIG_USE_WIDGET_XML_SIGNATURE */
#endif /* SLIM_CONFIG_USE_BONDI_SECURITY */
	WM_SIGNATURE_TYPES
};

/* Untrusted domain ID */
#define WM_UNTRUSTED_DOMAIN_ID  0

/* User data control function pointers */
typedef slim_int (*WMUserDataSerializeProc)(slim_opaque in_context, slim_opaque in_user_data, slim_byte *out_buf, slim_int in_buf_size);
typedef slim_int (*WMUserDataDeserializeProc)(slim_opaque in_context, slim_opaque *out_user_data, slim_byte *in_serial_data, slim_int in_serial_data_size);
typedef void (*WMUserDataDeleteDataProc)(slim_opaque in_context, slim_opaque in_user_data);

/* User data control structure */
typedef struct TWMUserDataProc_ {
	WMUserDataSerializeProc fSerializeProc;
	WMUserDataDeserializeProc fDeserializeProc;
	WMUserDataDeleteDataProc fDeleteProc;
} TWMUserDataProc;

/* TWMAppData class handle */
typedef struct iTWMAppData_ **TWMAppData;

/* APIs */
WM_API TWMAppData WMAppData_New(void);
WM_API void TWMAppData_Delete(TWMAppData self);
WM_API slim_int TWMAppData_SetName(TWMAppData self, slim_char *in_name, slim_int in_name_len);
WM_API TString TWMAppData_Name(TWMAppData self);
WM_API slim_int TWMAppData_SetAliasName(TWMAppData self, slim_char *in_name, slim_int in_name_len);
WM_API TString TWMAppData_AliasName(TWMAppData self);
WM_API slim_int TWMAppData_SetIDName(TWMAppData self, slim_char *in_name, slim_int in_name_len);
WM_API TString TWMAppData_IDName(TWMAppData self);
WM_API slim_int TWMAppData_SetVersion(TWMAppData self, slim_char *in_version, slim_int in_version_len);
WM_API TString TWMAppData_Version(TWMAppData self);
WM_API slim_int TWMAppData_SetUserType(TWMAppData self, slim_int in_type);
WM_API slim_int TWMAppData_UserType(TWMAppData self);
WM_API slim_int TWMAppData_SetWDF(TWMAppData self, slim_byte *in_wdf, slim_int in_wdf_len, slim_int in_charset);
WM_API slim_int TWMAppData_LoadWDF(TWMAppData self);
WM_API slim_int TWMAppData_WDF(TWMAppData self, slim_byte **out_wdf);
WM_API void TWMAppData_TidyWDF(TWMAppData self);
WM_API slim_int TWMAppData_SetWDFURL(TWMAppData self, TURLString in_url);
WM_API TURLString TWMAppData_WDFURL(TWMAppData self);
WM_API slim_int TWMAppData_SetPackage(TWMAppData self, slim_vhandle in_jar_h, slim_int in_jar_len, slim_int in_charset);
WM_API slim_int TWMAppData_LoadPackage(TWMAppData self);
WM_API slim_int TWMAppData_Package(TWMAppData self, slim_vhandle *out_jar);
WM_API void TWMAppData_TidyPackage(TWMAppData self);
WM_API slim_int TWMAppData_SetPackageURL(TWMAppData self, TURLString in_url);
WM_API TURLString TWMAppData_PackageURL(TWMAppData self);
WM_API slim_int TWMAppData_AttributeString(TWMAppData self, slim_int in_tag, slim_char **out_attribute);
WM_API slim_int TWMAppData_AttributeInteger(TWMAppData self, slim_int in_tag, slim_int *out_integer);
WM_API slim_int TWMAppData_AttributeBoolean(TWMAppData self, slim_int in_tag, slim_bool *out_boolean);
WM_API slim_int TWMAppData_AttributeString_M(TWMAppData self, slim_int in_tag, slim_int in_index, slim_char **out_attribute);
WM_API slim_int TWMAppData_AttributeInteger_M(TWMAppData self, slim_int in_tag, slim_int in_index, slim_int *out_integer);
WM_API slim_int TWMAppData_AttributeBoolean_M(TWMAppData self, slim_int in_tag, slim_int in_index, slim_bool *out_boolean);
WM_API slim_int TWMAppData_AttributeStringCertificate_M(TWMAppData self , slim_int in_index, slim_char **out_attribute);
WM_API slim_int TWMAppData_CreateCertList(TWMAppData self , TCertList *out_cert_list);
WM_API slim_int TWMAppData_Signature(TWMAppData self, slim_byte *out_signature, slim_int in_signature_len);
WM_API slim_int TWMAppData_SetTrusted(TWMAppData self, slim_bool in_trusted, slim_int in_sig_type);
WM_API slim_int TWMAppData_IsTrusted(TWMAppData self, slim_int in_sig_type);
WM_API slim_int TWMAppData_SetSubscriberID(TWMAppData self, const slim_char *in_id);
WM_API slim_int TWMAppData_SubscriberID(TWMAppData self, TFixedString *out_id);
WM_API slim_int TWMAppData_DefaultCheckPackage(TWMAppData self);
WM_API slim_char * TWMAppData_DefaultCheckPackageResult(TWMAppData self);
WM_API slim_int TWMAppData_DefaultCheckWDF(TWMAppData self);
WM_API slim_char * TWMAppData_DefaultCheckWDFResult(TWMAppData self);
WM_API slim_int TWMAppData_CompareVersion(TWMAppData self, slim_char *in_org_version);
WM_API slim_int TWMAppData_DomainID(TWMAppData self, slim_int in_sig_type);
WM_API slim_int TWMAppData_SetDomainID(TWMAppData self, slim_int in_domain_id, slim_int in_sig_type);
WM_API slim_int TWMAppData_SerialID(TWMAppData self);
WM_API slim_int TWMAppData_SetUserDataProc(TWMAppData self, TWMUserDataProc *in_user_data_class, slim_opaque in_context);
WM_API slim_int TWMAppData_SetUserData(TWMAppData self, slim_opaque in_user_data);
WM_API slim_int TWMAppData_LoadUserData(TWMAppData self);
WM_API slim_int TWMAppData_UserData(TWMAppData self, slim_opaque *out_user_data);
WM_API slim_int TWMAppData_Icon(TWMAppData self,slim_handle *out_icon);
WM_API slim_int TWMAppData_CheckFileExists(TWMAppData self, slim_char *in_filename, slim_int in_filename_len);
WM_API slim_int TWMAppData_NodeID(TWMAppData self);
#ifdef SLIM_CONFIG_USE_BONDI_SECURITY
WM_API slim_int TWMAppData_DistributorFileID(TWMAppData self);
WM_API slim_int TWMAppData_SetDistributorFileID(TWMAppData self, slim_int in_file_id);
#endif /* SLIM_CONFIG_USE_BONDI_SECURITY */

#ifdef SLIM_CONFIG_DEBUG
#ifdef SLIM_CONFIG_DEBUG_WM_WDF_TEST
WM_API void WMWdf_TEST(void);
#endif
#endif

SLIM_END_C_LINKAGE

#endif /* !WM_APPDATA_H */
