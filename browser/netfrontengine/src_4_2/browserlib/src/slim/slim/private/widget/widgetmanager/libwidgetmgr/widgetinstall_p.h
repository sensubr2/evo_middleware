/*
	widgetinstall_p.h
	Copyright(c) 2007-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifdef SLIM_CONFIG_USE_BONDI_SECURITY
#include <slim/private/widget/bondisecuritymgr/bondisecuritymgr.h>
#endif /* SLIM_CONFIG_USE_BONDI_SECURITY */

#ifndef WIDGETINSTALL_P_H
#define WIDGETINSTALL_P_H

SLIM_BEGIN_C_LINKAGE

struct iTWidgetInstaller_ {
	struct {
		slim_bool fUpdateChecked;
		slim_bool fDescriptorChecked;
		slim_bool fPackageChecked;
		slim_bool fDownloading;
		slim_bool fSaving;
	} fState;
	TWidgetInstallerNewParam fParam;
	TURLString fDescriptorURL;
	TURLString fPackageURL;
	slim_byte *fDescriptor;
	slim_int fDescriptorLen;
	slim_vhandle fPackage;
	slim_int fPackageLen;
	slim_int fPackageSizeFromDesc;
	TWMAppData fNewAppData;
	TWMStorageNode fUpdatingNode;
	TWMStorageNode fSavedNode;
	slim_int fDownloadErrorCode;
	slim_int fDownloadingType;
	TWidgetDownloader fDownloader;
	TWMSaver fSaver;
	TWMSecurity fSecurity;
	TWMVerifier fVerifier;
	TCertList fCertList;
#ifdef SLIM_CONFIG_USE_BONDI_SECURITY
	slim_opaque fSecurityExecution;
	TBONDICertificateInfo fSignatureCertInfo;
	TBONDICertificateInfo fAuthorSignatureCertInfo;
	TBONDICertificateInfo fDistributorSignatureCertInfo;
	slim_bool fOldSignatureFound;
	slim_bool fAuthorFound;
	slim_int *fDistributorFileIDList;
	slim_int fDistributorFileIDNums;
	slim_opaque fSecurityManager;
#endif /* SLIM_CONFIG_USE_BONDI_SECURITY */
};
typedef struct iTWidgetInstaller_ iTWidgetInstaller;

#define TWidgetInstaller_Lock(self) ((iTWidgetInstaller *)slim_handle_lock((slim_handle)(self)))
#define TWidgetInstaller_Unlock(self) (slim_handle_unlock((slim_handle)(self)))
#define TWidgetInstaller_Locate(self) ((iTWidgetInstaller *)slim_handle_locate((slim_handle)(self)))
#define TWidgetInstaller_Unlocate(self) (slim_handle_unlocate((slim_handle)(self)))

#define  WIDGET_HTTP_CONTENT_TYPE_WDF  (SLIM_T("application/x-widget-descriptor"))
#define  WIDGET_HTTP_CONTENT_TYPE_PACKAGE (SLIM_T("application/widget"))

#define WIDGET_SIGNATURE_XML_FILENAME_OLD SLIM_T("signature.xml")
#ifdef SLIM_CONFIG_USE_BONDI_SECURITY
#define WIDGET_SIGNATURE_XML_FILENAME_AUTHOR SLIM_T("author-signature.xml")
#endif /* SLIM_CONFIG_USE_BONDI_SECURITY */


SLIM_END_C_LINKAGE

#endif /* WIDGETINSTALL_P_H */
