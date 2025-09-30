/*
	widgetinstall.h
	Copyright(c) 2007-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef WIDGETINSTALL_H
#define WIDGETINSTALL_H

#include <slim/libcore.h>
#include <slim/widget/widgetmanager/libwidgetmgr/wm_storage.h>
#include <slim/private/widget/widgetmanager/libwidgetmgr/widgetdownloader.h>

SLIM_BEGIN_C_LINKAGE

/* Error codes */
enum{
	WIDGETINSTALL_E_ILLEGAL_STATE			= SLIM_E_enum_tail - 1,
	WIDGETINSTALL_E_FILEIO					= SLIM_E_enum_tail - 2,
	WIDGETINSTALL_E_CERTIFY					= SLIM_E_enum_tail - 3,
	/* Too many applications tried to be installed */
	WIDGETINSTALL_E_TOOMANY					= SLIM_E_enum_tail - 4,
	WIDGETINSTALL_E_INVALID_DESCRIPTOR		= SLIM_E_enum_tail - 5,
	WIDGETINSTALL_E_INVALID_PACKAGE			= SLIM_E_enum_tail - 6,
	WIDGETINSTALL_E_PACKAGE_SIZE_MISMATCH	= SLIM_E_enum_tail - 7,
	WIDGETINSTALL_E_ATTRIBUTE_MISMATCH		= SLIM_E_enum_tail - 8,
	WIDGETINSTALL_E_PROFILE_UNSUPPORT		= SLIM_E_enum_tail - 9,
	WIDGETINSTALL_E_DESCRIPTORSIZE_LARGE	= SLIM_E_enum_tail - 10,
	WIDGETINSTALL_E_PACKAGESIZE_LARGE		= SLIM_E_enum_tail - 11,
	WIDGETINSTALL_E_DOWNLOAD_GENERIC		= SLIM_E_enum_tail - 12,
	WIDGETINSTALL_E_DOWNLOAD_AUTH_UNKNOWN	= SLIM_E_enum_tail - 13,
	WIDGETINSTALL_E_DOWNLOAD_SSL_TERMINATED	= SLIM_E_enum_tail - 14,
	WIDGETINSTALL_E_DOWNLOAD_SSL_ERROR		= SLIM_E_enum_tail - 15,
	WIDGETINSTALL_E_DOWNLOAD_SIZE_OVER		= SLIM_E_enum_tail - 16,
	WIDGETINSTALL_E_DOWNLOAD_REQUEST_TIMEOUT= SLIM_E_enum_tail - 17,
	WIDGETINSTALL_E_LATEST_VERSION			= SLIM_E_enum_tail - 18,
	WIDGETINSTALL_E_BAD_HTTP_STATUS_CODE	= SLIM_E_enum_tail - 19,
	WIDGETINSTALL_E_BAD_CONTENT_TYPE		= SLIM_E_enum_tail - 20,
	WIDGETINSTALL_E_NO_SPACE				= SLIM_E_enum_tail - 21,
	WIDGETINSTALL_E_UNSUPPORTED_FEATURE		= SLIM_E_enum_tail - 44
#ifdef SLIM_CONFIG_USE_BONDI_SECURITY
	, WIDGETINSTALL_E_SECURITY				= SLIM_E_enum_tail - 45
#endif /* SLIM_CONFIG_USE_BONDI_SECURITY */
};

enum {
  WIDGET_DOWNLOADER_HTTPS_CONFIRM_NONE,
  /* cf. DoJa2.5 ImD AppendixB 11, step3 imode ImD Part10 6.5.4 */
  /*
   * cf. DoJa2.5 ImD ANNEX 1 4.4.2 Network use of applications
   * However, when occur that match "expired certificate", 
   * "no certificate support" or "no match of server certificate CN"
   * described in the section AppendixB 6.2, the message defined in the
   * specification shall be displayed 
   * n.b. same description also in DoJa4.0 (2004/11/19 harasima)
   */
  /* handshake */
  WIDGET_DOWNLOADER_HTTPS_CONFIRM_CLIENT_REQUESTED,
  /* cf. DJ40LE ExceptionList: disconnect background SSL connection or not */
  WIDGET_DOWNLOADER_HTTPS_CONFIRM_DISCONNECT_BACKGROUND,
  /* server cert: warnings (can choose yes/no) */
  WIDGET_DOWNLOADER_HTTPS_CONFIRM_EXPIRED,
  WIDGET_DOWNLOADER_HTTPS_CONFIRM_ROOT_EXPIRED,
  WIDGET_DOWNLOADER_HTTPS_CONFIRM_NOISSUER,
  WIDGET_DOWNLOADER_HTTPS_CONFIRM_INVALID_CN,
  /* client cert: warnings (can choose yes/no) */
  WIDGET_DOWNLOADER_HTTPS_CONFIRM_CLIENT_NO_CERT,
  WIDGET_DOWNLOADER_HTTPS_CONFIRM_CLIENT_EXPIRED,
  WIDGET_DOWNLOADER_HTTPS_CONFIRM_CLIENT_ROOT_EXPIRED,
  /* server cert: fatal errors (only ok) */
  WIDGET_DOWNLOADER_HTTPS_CONFIRM_SESSION_FAILED,
  WIDGET_DOWNLOADER_HTTPS_CONFIRM_VERIFY_ERROR,
  WIDGET_DOWNLOADER_HTTPS_CONFIRM_CERT_INVALID,
  /* end */
  WIDGET_DOWNLOADER_HTTPS_CONFIRM_END_OF_ENUM
};

enum {
	WIDGETDOWNLOAD_TYPE_WDF,
	WIDGETDOWNLOAD_TYPE_PACKAGE
};

typedef slim_int (*WidgetInstaller_HttpsConfirmProc)(slim_opaque in_aux, slim_int in_verify_ret);

typedef struct iTWidgetInstaller_ **TWidgetInstaller;

struct TWidgetInstallerNewParam_ {
	TWMStorage fStorage;
	WidgetInstaller_HttpsConfirmProc fConfirmProc;
	slim_opaque fConfirmProcAux;
	slim_int fStorageTotalSize;
	slim_opaque fUserData;
	slim_opaque fWidgetClass;
#ifdef SLIM_CONFIG_USE_BONDI_SECURITY
	slim_opaque fBONDISecurityManager;
#endif /* SLIM_CONFIG_USE_BONDI_SECURITY */
};
typedef struct TWidgetInstallerNewParam_ TWidgetInstallerNewParam;

typedef TWidgetDownloaderSessionInheritanceInfo TWidgetInstallerSessionInheritanceInfo;

struct TWidgetInstallerDownloadParam_ {
	slim_char *fProxyHost;
	slim_int fProxyHostLen;
	slim_int fProxyHttpPort;
	slim_int fProxyHttpsPort;
	slim_char *fProxyUser;
	slim_int fProxyUserLen;
	slim_char *fProxyPass;
	slim_int fProxyPassLen;
	slim_char *fPrimaryDns;
	slim_int fPrimaryDnsLen;
	slim_char *fSecondDns;
	slim_int fSecondDnsLen;
	slim_int fHttpConnectTimeout;
	slim_int fHttpRequestTimeout;
	slim_int fHttpResponseTimeout;
	slim_char *fUserAgent;
	slim_int fUserAgentLen;
	TWidgetInstallerSessionInheritanceInfo fSession;
	TWidgetDownloaderCustomizeInfo fCustomizeInfo;
};
typedef struct TWidgetInstallerDownloadParam_ TWidgetInstallerDownloadParam;

TWidgetInstaller WidgetInstaller_New(TWidgetInstallerNewParam *in_param);
void TWidgetInstaller_Delete(TWidgetInstaller self);
slim_int TWidgetInstaller_SetUpdatingNodeID(TWidgetInstaller self, slim_int  in_node_id);
slim_int TWidgetInstaller_SetDescriptorURL(TWidgetInstaller self,
										   slim_char *in_url, slim_int in_url_len);
TURLString TWidgetInstaller_DescriptorURL(TWidgetInstaller self);
slim_int TWidgetInstaller_SetDescriptor(TWidgetInstaller self,
										slim_byte *in_desc, slim_int in_desc_len);
slim_int TWidgetInstaller_Descriptor(TWidgetInstaller self,  slim_byte **in_desc);
slim_int TWidgetInstaller_CheckDescriptor(TWidgetInstaller self);
slim_bool TWidgetInstaller_CheckDisplaySize(TWidgetInstaller self);
slim_int TWidgetInstaller_SetPackageURL(TWidgetInstaller self,
										slim_char *in_url, slim_int in_url_len);
TURLString TWidgetInstaller_PackageURL(TWidgetInstaller self);
slim_int TWidgetInstaller_SetPackage(TWidgetInstaller self,
									 slim_byte *in_package, slim_int in_package_len);
slim_int TWidgetInstaller_Package(TWidgetInstaller self,  slim_vhandle *in_desc);
slim_int TWidgetInstaller_CheckPackage(TWidgetInstaller self);
TWMAppData TWidgetInstaller_NewAppData(TWidgetInstaller self);
slim_int TWidgetInstaller_BeginDownload(TWidgetInstaller self, slim_int in_type, TWidgetInstallerDownloadParam *in_param);
slim_int TWidgetInstaller_DownloadProgress(TWidgetInstaller self, slim_int *out_sleep);
slim_int TWidgetInstaller_DownloadedSize(TWidgetInstaller self, slim_int *out_total_size, slim_int *out_downloaded_size);
void TWidgetInstaller_EndDownload(TWidgetInstaller self);
void TWidgetInstaller_AbortDownload(TWidgetInstaller self);
slim_int TWidgetInstaller_BeginSave(TWidgetInstaller self);
slim_int TWidgetInstaller_SaveProgress(TWidgetInstaller self);
void TWidgetInstaller_EndSave(TWidgetInstaller self);
slim_int TWidgetInstaller_AbortSave(TWidgetInstaller self);
slim_int TWidgetInstaller_SavedSize(TWidgetInstaller self, slim_int *out_total_size, slim_int *out_saved_size);
slim_bool TWidgetInstaller_IsUpdate(TWidgetInstaller self);
slim_int TWidgetInstaller_UpdatingNodeID(TWidgetInstaller self);
slim_int TWidgetInstaller_SavedNodeID(TWidgetInstaller self);
void TWidgetInstaller_ReplyHttpsConfirm(TWidgetInstaller self, slim_bool in_confirm);
slim_int TWidgetInstaller_PredictUsedSize(TWidgetInstaller self);
slim_bool TWidgetInstaller_IsDownloading(TWidgetInstaller self);
slim_bool TWidgetInstaller_IsSaving(TWidgetInstaller self);
slim_int TWidgetInstaller_SetDNSServer(TWidgetInstaller self, slim_ip_addr *in_prim, slim_ip_addr *in_sec);

SLIM_END_C_LINKAGE

#endif /* WIDGETINSTALL_H */
