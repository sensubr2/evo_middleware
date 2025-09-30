/*
 * WM_appdata_p.h
 * Copyright (C) 2006-2009 ACCESS CO., LTD.
 * All rights are reserved by ACCESS CO., LTD.,
 * whether the whole or part of the source code
 * including any modifications is concerned.
 *
 * This is an unpublished source code of ACCESS CO., LTD., and must be
 * treated as confidential material.  The above copyright notice does
 * not evidence any actual or intended publication of this source code.
 */

#if !defined WM_APPDATA_P_H
#define WM_APPDATA_P_H

#include <slim/widget/widgetmanager/libwidgetmgr/wm_appdata.h>
#include <slim/widget/widgetmanager/libamsfs/fsfile.h>
#include <slim/widget/widgetmanager/libamsfs/fsstream.h>
#include <slim/private/widget/widgetutil/signature_xml/wsgtxml.h>

SLIM_BEGIN_C_LINKAGE

#define TWMAppData_Lock(h) ((iTWMAppData *)wm_handle_lock((slim_handle)(h)))
#define TWMAppData_Unlock(h) (wm_handle_unlock((slim_handle)(h)))
#define TWMAppData_Locate(h) ((iTWMAppData *)wm_handle_locate((slim_handle)(h)))
#define TWMAppData_Unlocate(h) (wm_handle_unlocate((slim_handle)(h)))
#define TWMAppData_Use(self) (TWMAppData_UseX(self, 1))
#define TWMAppData_Disuse(self) (TWMAppData_UseX(self, -1))

#define WIDGET_IDNAME_UNNAMED_PREFIX  (SLIM_T("unnamed-content:"))
#define WIDGET_IDNAME_UNNAMED_PREFIX_LEN  (16)
#define WIDGET_IDNAME_UNNAMED_ID_LEN  (15)
#define WIDGET_IDNAME_UNNAMED_LEN  (31)

/* Trusted application values */
enum {
	WM_UNCERTAIN = -1,
	WM_UNTRUSTED = 0,
	WM_TRUSTED
};

/* User data state values */
enum {
	WM_USER_DATA_STATE_UNSET,
	WM_USER_DATA_STATE_SET
};

/* Handling structure */
typedef struct TWMHandlingData_ {
	slim_vhandle fHandle;
	slim_int fSize;
} TWMHandlingData;


typedef struct TWMWdfAttribute_ {
	slim_int fTag;
	slim_int fIndex;
	slim_byte *fData;
	slim_int fDataLen;
} TWMWdfAttribute;


/* TWMAdf */
typedef struct TWMWdf_ {
	slim_byte *fBuffer;
	slim_int fContentLen;
	TSpecList fAttributeList;
} TWMWdf;

/* User data class */
typedef struct TWMUserDataClass_ {
	TWMUserDataProc fUserDataProc;
	slim_int fState;
	slim_opaque fUserData;
	slim_opaque fContext;
} TWMUserDataClass;

/* Application version structures */
typedef struct TWMVersion_ {
	slim_int fMajor;
	slim_int fMinor;
	slim_int fMicro;
} TWMVersion;

typedef struct TWMAppVersion_ {
	TWMVersion fVersionNum;
	TString fVersionStr;
} TWMAppVersion;

/* Hash function pointer */
typedef void (*TWMAppDataDeleteProc)(TWMAppData self);
typedef slim_int (*TWMAppDataSetNameProc)(TWMAppData self, slim_char *in_name, slim_int in_name_len);
typedef slim_int (*TWMAppDataSetAliasNameProc)(TWMAppData self, slim_char *in_name, slim_int in_name_len);
typedef slim_int (*TWMAppDataSetIDNameProc)(TWMAppData self, slim_char *in_name, slim_int in_name_len);
typedef slim_int (*TWMAppDataSetVersionProc)(TWMAppData self, slim_char *in_version, slim_int in_version_len);
typedef slim_int (*TWMAppDataSetUserTypeProc)(TWMAppData self, slim_int in_type);
typedef slim_int (*TWMAppDataSetWDFProc)(TWMAppData self, slim_byte *in_wdf, slim_int in_wdf_len, slim_int in_charset);
typedef slim_int (*TWMAppDataLoadWDFProc)(TWMAppData self);
typedef slim_int (*TWMAppDataSetWDFURLProc)(TWMAppData self, TURLString in_url);
typedef slim_int (*TWMAppDataSetPackageProc)(TWMAppData self, slim_vhandle in_package_h, slim_int in_package_len, slim_int in_charset);
typedef slim_int (*TWMAppDataLoadPackageProc)(TWMAppData self);
typedef void (*TWMAppDataTidyPackageProc)(TWMAppData selft);
typedef slim_int (*TWMAppDataSetPackageURLProc)(TWMAppData self, TURLString in_url);
typedef slim_int (*TWMAppDataSetTrustedProc)(TWMAppData self, slim_bool in_trusted, slim_int in_sig_type);
typedef slim_int (*TWMAppDataSetSubscriberIDProc)(TWMAppData self, const slim_char *in_id);
typedef slim_int (*TWMAppDataDefaultCheckPackageProc)(TWMAppData self);
typedef slim_char *(*TWMAppDataDefaultCheckPackageResultProc)(TWMAppData self);
typedef slim_int (*TWMAppDataDefaultCheckWDFProc)(TWMAppData self);
typedef slim_char *(*TWMAppDataDefaultCheckWDFResultProc)(TWMAppData self);
typedef slim_int (*TWMAppDataSetUserDataProc)(TWMAppData self, slim_opaque in_user_data);
typedef slim_int (*TWMAppDataLoadUserDataProc)(TWMAppData self);
typedef slim_int (*TWMAppDataNodeIDProc)(TWMAppData self);
typedef slim_int (*TWMAppDataCreatePrefProc)(TWMAppData self, TWMPref *out_pref);

/* TWMAppData behavior class */
typedef struct TWMAppDataClass_ {
	TWMAppDataDeleteProc fDelete;
	TWMAppDataSetNameProc fSetName;
	TWMAppDataSetAliasNameProc fSetAliasName;
	TWMAppDataSetIDNameProc fSetIDName;
	TWMAppDataSetVersionProc fSetVersion;
	TWMAppDataSetUserTypeProc fSetUserType;
	TWMAppDataSetWDFProc fSetWDF;
	TWMAppDataLoadWDFProc fLoadWDF;
	TWMAppDataSetWDFURLProc fSetWDFURL;
	TWMAppDataSetPackageProc fSetPackage;
	TWMAppDataLoadPackageProc fLoadPackage;
	TWMAppDataTidyPackageProc fTidyPackage;
	TWMAppDataSetPackageURLProc fSetPackageURL;
	TWMAppDataSetTrustedProc fSetTrusted;
	TWMAppDataSetSubscriberIDProc fSetSubscriberID;
	TWMAppDataDefaultCheckPackageProc fDefaultCheckPackage;
	TWMAppDataDefaultCheckPackageResultProc fDefaultCheckPackageResult;
	TWMAppDataDefaultCheckWDFProc fDefaultCheckWDF;
	TWMAppDataDefaultCheckWDFResultProc fDefaultCheckWDFResult;
	TWMAppDataSetUserDataProc fSetUserData;
	TWMAppDataLoadUserDataProc fLoadUserData;
	TWMAppDataNodeIDProc fNodeID;
	TWMAppDataCreatePrefProc fCreatePref;
} TWMAppDataClass;

/* TWMAppData class */
typedef struct iTWMAppData_ {
	TString fSuiteName;
	TString fAliasName;
	TString fIDName;
	TWMAppVersion fVersion;
	slim_int fUserType;
	TWMWdf fWDF;
	TURLString fWDFURL;
	TWMHandlingData fPackage;
	TURLString fPackageURL;
	TWMWdf fManifest;
	slim_int  fCharSet;
	slim_int fTrusted[WM_SIGNATURE_TYPES];
	TFixedString fSubScriberID;
	slim_int fDomainID[WM_SIGNATURE_TYPES];
	slim_int fSerialID;
	slim_int fNodeID;
	TWMAppDataClass fAppDataClass;
	TWMUserDataClass fUserDataClass;
	slim_int fRefCount; /* for added storage */
#ifdef SLIM_CONFIG_USE_BONDI_SECURITY
	slim_int fDistributorFileID;
#endif /* SLIM_CONFIG_USE_BONDI_SECURITY */
} iTWMAppData;

/*  Protected functions */
WM_PROTECTED slim_int TWMAppData_Initialize(TWMAppData self);
WM_PROTECTED void TWMAppData_Finalize(TWMAppData self);
WM_PROTECTED slim_int WMAppData_ConvertCharset(slim_int in_dst_charset, slim_byte *out_dst, slim_int in_dst_len,  slim_int in_src_charset, slim_byte *in_src, slim_int in_src_len);
WM_PROTECTED slim_int TWMAppData_CreateManifest(TWMAppData self);
WM_PROTECTED slim_int TWMAppData_Serialize(TWMAppData self, slim_int in_file_type, slim_byte *out_buff, slim_int in_buff_size);
WM_PROTECTED slim_int TWMAppData_SerializedCommonData(TWMAppData self, slim_byte *out_buff, slim_int in_buff_len, slim_int *inout_offset);
WM_PROTECTED slim_int TWMAppData_SerializedMadData(TWMAppData self, slim_byte *out_buff, slim_int in_buff_len, slim_int *inout_offset);
WM_PROTECTED slim_int TWMAppData_SerializedWDFData(TWMAppData self, slim_byte *out_buff, slim_int in_buff_len, slim_int *inout_offset, slim_bool in_size_disp);
WM_PROTECTED slim_int TWMAppData_SerializedPackageData(TWMAppData self, slim_byte *out_buff, slim_int in_buff_len, slim_int *inout_offset, slim_bool in_size_disp);
WM_PROTECTED slim_int TWMAppData_SerializedManifestData(TWMAppData self, slim_byte *out_buff, slim_int in_buff_len, slim_int *inout_offset);
WM_PROTECTED slim_int TWMAppData_SerializedCommonDataSize(TWMAppData self);
WM_PROTECTED slim_int TWMAppData_SerializedMadDataSize(TWMAppData self);
WM_PROTECTED slim_int TWMAppData_SerializedWDFDataSize(TWMAppData self, slim_bool in_size_disp);
WM_PROTECTED slim_int TWMAppData_SerializedPackageDataSize(TWMAppData self, slim_bool in_size_disp);
WM_PROTECTED slim_int TWMAppData_SerializedManifestDataSize(TWMAppData self);
WM_PROTECTED slim_int TWMAppData_Deserialize(TWMAppData self, slim_int in_file_type, slim_byte *in_data, slim_int in_data_len);
WM_PROTECTED slim_int TWMAppData_SetAppComInfo(TWMAppData self, slim_int in_serial_id, TString in_alias_name,TString in_id_name, TString in_version);
WM_PROTECTED TString TWMAppData_IDInternalName(TWMAppData self);
#ifdef SLIM_CONFIG_USE_WIDGET_XML_SIGNATURE
WM_PROTECTED slim_int TWMAppData_SignatureXML(TWMAppData self, TWidgetSignatureXMLInfo *out_info, slim_int in_sig_type);
#endif
WM_PROTECTED slim_int TWMVersion_SetVersion(TWMVersion *out_version, slim_char *in_version, slim_int in_version_len);
WM_PROTECTED void WMAppInfo_Delete(TSpecList *inout_app_info);
WM_PROTECTED slim_int TWMAppData_UseX(TWMAppData self, slim_int in_count);
#ifdef SLIM_CONFIG_USE_WIDGET_XML_SIGNATURE
WM_PROTECTED slim_int TWMAppData_SetAttributeStringCertificate_M(TWMAppData self, slim_int in_index, slim_char *in_attribute, slim_int in_attribute_len);
#endif /* SLIM_CONFIG_USE_WIDGET_XML_SIGNATURE */

SLIM_END_C_LINKAGE

#endif /* !WM_APPDATA_P_H */
