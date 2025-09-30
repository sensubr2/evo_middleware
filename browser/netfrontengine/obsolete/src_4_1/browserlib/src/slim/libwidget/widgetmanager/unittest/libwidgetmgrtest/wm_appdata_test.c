/*
 * wm_appdata_test.c
 * Copyright (C) 2006-2008 ACCESS CO.,LTD.
 * All rights are reserved by ACCESS CO.,LTD.,
 * whether the whole or part of the source code
 * including any modifications is concerned.
 *
 * This is an unpublished source code of ACCESS CO.,LTD., and must be
 * treated as confidential material.  The above copyright notice does
 * not evidence any actual or intended publication of this source code.
 */

#ifdef WM_TEST

#include "jltunittest.h"
#include "libwidgetstoragetest.h"
#include "libwmtest_util.h"
#include <slim/package/libwidgetmgr/wm_storage.h>
#include <slim/private/libwidgetmgr/wm_storage_p.h>
#include <slim/package/libwidgetmgr/wm_appdata.h>
#include <slim/package/libwidgetmgr/wm_security.h>
#include <slim/package/libwidgetmgr/wm_globaldata.h>


#define TEST_ATTR_NAME_01 SLIM_T("Sample")
#define TEST_ATTR_NAME_01_LEN 6

#define WDF_ATTR_NAME_01 SLIM_T("Sample")
#define WDF_ATTR_NAME_01_LEN 6

#define WDF_ATTR_ID_NAME_01 SLIM_T("Sample01")
#define WDF_ATTR_ID_NAME_01_LEN 8


#define TEST_ATTR_VENDOR_01 SLIM_T("ACCESS")
#define TEST_ATTR_VENDOR_01_LEN 6



#define TEST_ATTR_VERSION_01 SLIM_T("1.00.01")
#define TEST_ATTR_VERSION_01_LEN 7
#define TEST_ATTR_VERSION_02 SLIM_T("1.00.00")
#define TEST_ATTR_VERSION_02_LEN 7
#define TEST_ATTR_VERSION_03 SLIM_T("0.99.99")
#define TEST_ATTR_VERSION_03_LEN 7

#define WDF_ATTR_VERSION_01 SLIM_T("1.0")
#define WDF_ATTR_VERSION_01_LEN 3

#define TEST_ATTR_WDFURL_01 SLIM_T("http://adam.access.co.jp/user/NFBW/Sample/")
#define TEST_ATTR_WDFURL_01_LEN 42

#define TEST_ATTR_PACKAGEURL_01 SLIM_T("http://adam.access.co.jp/user/NFBW/Sample/")
#define TEST_ATTR_PACKAGEURL_01_LEN 42

#define TEST_ATTR_PACKAGEURL_02 SLIM_T("http://adam.access.co.jp/user/NFBW/Sample/")
#define TEST_ATTR_PACKAGEURL_02_LEN 42

#define WDF_ATTR_PACKAGEURL_01 SLIM_T("http://adam.access.co.jp/user/NFBW/Sample/Sample.wgt")
#define WDF_ATTR_PACKAGEURL_01_LEN 52



#define STORAGE_LOCK_FILE_F_PATH LIBWM_WORK_DIR_PATH STORAGE_PREFIX "clcf.lck"
#define STORAGE_WAD_FILE_0004_1_PATH LIBWM_WORK_DIR_PATH STORAGE_PREFIX "00041.jad"
#define STORAGE_PACKAGE_FILE_0004_1_PATH LIBWM_WORK_DIR_PATH STORAGE_PREFIX "00041.jar"

#define WDF_ATTR_CERTIFICATE_N1_M1 SLIM_T("MIIDDTCCAnagAwIBAgIBAjANBgkqhkiG9w0BAQUFADCBoTELMAkGA1UEBhMCSlAxDjAMBgNVBAgTBVRva3lvMRMwEQYDVQQHEwpDaGl5b2RhLWt1MQ8wDQYDVQQKEwZBQ0NFU1MxGTAXBgNVBAsTEEphdmFUZWNoLWRlbW9DQTExGTAXBgNVBAMTEEQ5Q1ZWUTFYLWRlbW9DQTExJjAkBgkqhkiG9w0BCQEWF2FfamF2YXRlY2hAYWNjZXNzLmNvLmpwMB4XDTA1MTIxNjA2NTE0OFoXDTA2MTIxNjA2NTE0OFowZTELMAkGA1UEBhMCSlAxDjAMBgNVBAgTBXRva3lvMRAwDgYDVQQHEwdjaGl5b2RhMQswCQYDVQQKEwJqdjEWMBQGA1UECxMNTUlEUCB0ZXN0IDQtMTEPMA0GA1UEAxMGcHRuNC0xMIGfMA0GCSqGSIb3DQEBAQUAA4GNADCBiQKBgQDJ2stoqmhXZMd867CVb2roqbxvcDRwy9xLuiUh2qut+CYfK4SRQahDco7pk76mKzhXzhI5T27zMUwdSN2f/mjeRMRcJtrnBY5vk3aG/Li9TI4i0DTDJVSoHgmowJ4/UFQGsSZ6bNK3ZIYbO9cHTQLrYXZpROAy74oH/bebrpsX0QIDAQABo4GPMIGMMAkGA1UdEwQCMAAwEQYJYIZIAYb4QgEBBAQDAgWgMCwGCWCGSAGG+EIBDQQfFh1PcGVuU1NMIEdlbmVyYXRlZCBDZXJ0aWZpY2F0ZTAdBgNVHQ4EFgQUtwyOYFDIRVHQpx3Tt4ch8+fYICgwHwYDVR0jBBgwFoAU9wPa4Jzx87EvNYbT6h9nkD0V5LYwDQYJKoZIhvcNAQEFBQADgYEA1/fjVfoQvoFwKfpNKp+EAx1J/YLPVPBMOEfvu7/LS0f2DIEWCM9il7HAUNNQSbHZDomZiITXpNhoBzW3+vHhCO31Er0RKxvM5yYKVbM4aZEZBcwa30HcN8JY8syXKZO2WbgP7RrlKkWwqLVtTYGOOyGaubptdmWxOrYm9YRkcmM=")
#define WDF_ATTR_CERTIFICATE_N1_M1_LEN 1048
#define WDF_ATTR_CERTIFICATE_N1_M2 SLIM_T("MIIDNTCCAp6gAwIBAgIBATANBgkqhkiG9w0BAQUFADCBjDELMAkGA1UEBhMCSlAxDjAMBgNVBAgTBVRva3lvMQ8wDQYDVQQKEwZBQ0NFU1MxGTAXBgNVBAsTEEphdmFUZWNoLVJvb3RDQTExGTAXBgNVBAMTEEQ5Q1ZWUTFYLVJvb3RDQTExJjAkBgkqhkiG9w0BCQEWF2FfamF2YXRlY2hAYWNjZXNzLmNvLmpwMB4XDTA1MTIxNjA1MzYzOFoXDTA2MTIxNjA1MzYzOFowgaExCzAJBgNVBAYTAkpQMQ4wDAYDVQQIEwVUb2t5bzETMBEGA1UEBxMKQ2hpeW9kYS1rdTEPMA0GA1UEChMGQUNDRVNTMRkwFwYDVQQLExBKYXZhVGVjaC1kZW1vQ0ExMRkwFwYDVQQDExBEOUNWVlExWC1kZW1vQ0ExMSYwJAYJKoZIhvcNAQkBFhdhX2phdmF0ZWNoQGFjY2Vzcy5jby5qcDCBnzANBgkqhkiG9w0BAQEFAAOBjQAwgYkCgYEA5xie2zCjVW/QRFXPr9Au/CS3AnNfEIJ1lfq33vYqCbJHfgJlqnmRY9h5n7Pd04JpUXtQmLuXR6n2aenWGMZdTURHU5GpQ0ep+sWMEWBNoFp+9Qyco9lbRa8el8JY4L4boFpIb+ColFkafvo22g3e0fosHxaKgNggvvWh1iUi0bcCAwEAAaOBjzCBjDAJBgNVHRMEAjAAMBEGCWCGSAGG+EIBAQQEAwIFoDAsBglghkgBhvhCAQ0EHxYdT3BlblNTTCBHZW5lcmF0ZWQgQ2VydGlmaWNhdGUwHQYDVR0OBBYEFPcD2uCc8fOxLzWG0+ofZ5A9FeS2MB8GA1UdIwQYMBaAFF8Y8gWN9c1/LyvwGArCsmwO4LIiMA0GCSqGSIb3DQEBBQUAA4GBAEQ/0jY+hpcm0D9+b0c8Lf7ba/7CbzkvriJW7Jcm5dO8/DJ1ZrUAXcmXihXKwI+sGDybcnozRLiK7INIkYtzzvdBqV07S0JVQT9WgifWCCV7bHKhTCWucpbLxgEgviWzP3gHiDJkV/8ZG7WKkj6Z/u5V7XFKU1qlWp/tV6QhS6Xw")
#define WDF_ATTR_CERTIFICATE_N1_M2_LEN 1100
#define WDF_ATTR_CERTIFICATE_N1_M3 SLIM_T("MIIDIDCCAomgAwIBAgIBADANBgkqhkiG9w0BAQUFADCBjDELMAkGA1UEBhMCSlAxDjAMBgNVBAgTBVRva3lvMQ8wDQYDVQQKEwZBQ0NFU1MxGTAXBgNVBAsTEEphdmFUZWNoLVJvb3RDQTExGTAXBgNVBAMTEEQ5Q1ZWUTFYLVJvb3RDQTExJjAkBgkqhkiG9w0BCQEWF2FfamF2YXRlY2hAYWNjZXNzLmNvLmpwMB4XDTA1MTIxNjA1MzU1MloXDTA4MTIxNTA1MzU1MlowgYwxCzAJBgNVBAYTAkpQMQ4wDAYDVQQIEwVUb2t5bzEPMA0GA1UEChMGQUNDRVNTMRkwFwYDVQQLExBKYXZhVGVjaC1Sb290Q0ExMRkwFwYDVQQDExBEOUNWVlExWC1Sb290Q0ExMSYwJAYJKoZIhvcNAQkBFhdhX2phdmF0ZWNoQGFjY2Vzcy5jby5qcDCBnzANBgkqhkiG9w0BAQEFAAOBjQAwgYkCgYEA4VSb7WR5M9/eIkEgQg8PUoDjSBMre0q0h4yesmcAprijhzxOIL5YGreUbHwiNf4nw2nfoSCoddzOps2UFa8HSngdd6MqjoD9yqNxflrY8frYOc0F8SVa8rAL2vwQLysJDgoYwtsb69Pz8eY72q/c3/w7RhMoP8lNG1hnTHxLW2cCAwEAAaOBjzCBjDAJBgNVHRMEAjAAMBEGCWCGSAGG+EIBAQQEAwIFoDAsBglghkgBhvhCAQ0EHxYdT3BlblNTTCBHZW5lcmF0ZWQgQ2VydGlmaWNhdGUwHQYDVR0OBBYEFF8Y8gWN9c1/LyvwGArCsmwO4LIiMB8GA1UdIwQYMBaAFF8Y8gWN9c1/LyvwGArCsmwO4LIiMA0GCSqGSIb3DQEBBQUAA4GBAElrYGLXvT2CK9goLFfRalHHpodaOZYEi560eE71Q8+/mF0CpKH2ATvBU7YrDa1GG8ipZqxMZplME7rd72CnVmzfz3l7Dvswy1pA9ggx2BiVVhvEWiPn+l1XiP6ohzfO/ZJEXLZh8n7EK/WD8rziTpcASh7+KOxrF5mejw4/3z/9")
#define WDF_ATTR_CERTIFICATE_N1_M3_LEN 1072

#define WDF_ATTR_PACKAGE_RSA_SHA1 SLIM_T("TYlsA22z9laqfO9g8LQizWoDDU6xhETOMGEV0eJpv/BSVs3r3wE8XFip1z/nzBQWaMT0FBq1licZzQUezUCY8211E3D2hz7ZcOei1utTs0dDlRub+IO77QUg1yXTsjMTpWFw9X/90xxDN4Hfs4sgPKnyFafD3ya/mlWoyVy6yws=")
#define WDF_ATTR_PACKAGE_RSA_SHA1_LEN 172

#define APP_DATA_DOMAIN_ID_00 0
#define APP_DATA_DOMAIN_ID_01 1

#define APP_DATA_USO_ICON_SIZE 228

#define APP_DATA_TESTGETPROP_ICON_SIZE 239
#define WDF_ATTR_PROFILE_01 SLIM_T("1.0")
#define WDF_ATTR_PROFILE_01_LEN 3

enum {
	APP_USER_TYPE_NEWS,
	APP_USER_TYPE_MUSIC,
	APP_USER_TYPE_IMAGE
};

typedef struct AppDataUserData_ {
	slim_int fNum;
	TString fStr;
} AppDataUserData;


static const slim_char * const cSubscriberID = SLIM_T("350217004943442");

static void
JUTUtil_WMStorage_CreateFile(slim_char *in_filename, slim_char *in_content, slim_int in_content_len)
{
	slim_int file_desc;
	slim_int ret;
	
	file_desc = WM_slimFileOpenPeer(in_filename, SLIM_STREAM_WRITE | SLIM_STREAM_CREATE);
	SLIM_ASSERT(file_desc >= 0);
	ret = WM_slimFileWritePeer(file_desc, in_content, in_content_len);
	SLIM_ASSERT(ret == in_content_len);
	WM_slimFileClosePeer(file_desc);
}
static slim_vhandle
JUTUtil_CreatePackage(slim_byte *in_data, slim_int in_data_len)
{
	slim_vhandle package_h;
	slim_byte *package;
	
	package_h = wm_vhandle_alloc(in_data_len);
	if (package_h == slim_nil) {
		goto escape_0;
	}
	
	package = (slim_byte *)wm_vhandle_lock(package_h);
	slim_memcpy(package, in_data, in_data_len);
	wm_vhandle_unlock(package_h);
	
escape_0:
	return package_h;
}


static void
JUTUtil_CheckSetupedInfo(TWMStorage inout_storage)
{
	iTWMStorage *istorage;
	TWMAppCommonInfo app_cmn_inf;
	iTWMAppCommonInfo *iapp_cmn_inf;
	slim_pix pix;
	slim_int list_len;
	
	istorage = TWMStorage_Lock(inout_storage);
	
	SLIM_ASSERT(istorage->fNextSerialID == 8);
	
	list_len = TOpaqueList_Length(&istorage->fAppCommonInfo);
	SLIM_ASSERT(list_len == 7);
	
	pix = TOpaqueList_Nth(&istorage->fAppCommonInfo, 0);
	SLIM_ASSERT(pix != slim_nil);
	app_cmn_inf = (TWMAppCommonInfo)TOpaqueList_GetItem(&istorage->fAppCommonInfo, pix);
	
	iapp_cmn_inf = TWMAppCommonInfo_Lock(app_cmn_inf);
	SLIM_ASSERT(iapp_cmn_inf->fNodeID == -1);
	SLIM_ASSERT(iapp_cmn_inf->fSerialID == 1);
	SLIM_ASSERT(TString_EqualCS(iapp_cmn_inf->fAppName, SLIM_T("Folder_001")) == slim_true);
	SLIM_ASSERT(TString_EqualCS(iapp_cmn_inf->fVendor, SLIM_T("access")) == slim_true);
	SLIM_ASSERT(TString_EqualCS(iapp_cmn_inf->fVersion, SLIM_T("1.0")) == slim_true);
	TWMAppCommonInfo_Unlock(app_cmn_inf);
	
	pix = TOpaqueList_Nth(&istorage->fAppCommonInfo, 6);
	SLIM_ASSERT(pix != slim_nil);
	app_cmn_inf = (TWMAppCommonInfo)TOpaqueList_GetItem(&istorage->fAppCommonInfo, pix);
	
	iapp_cmn_inf = TWMAppCommonInfo_Lock(app_cmn_inf);
	SLIM_ASSERT(iapp_cmn_inf->fNodeID == 3);
	SLIM_ASSERT(iapp_cmn_inf->fSerialID == 7);
	SLIM_ASSERT(TString_EqualCS(iapp_cmn_inf->fAppName, SLIM_T("app_003")) == slim_true);
	SLIM_ASSERT(TString_EqualCS(iapp_cmn_inf->fVendor, SLIM_T("microsoft")) == slim_true);
	SLIM_ASSERT(TString_EqualCS(iapp_cmn_inf->fVersion, SLIM_T("1.0.1")) == slim_true);
	TWMAppCommonInfo_Unlock(app_cmn_inf);
	
	TWMStorage_Unlock(inout_storage);
}

static slim_int
JUTUtil_UserDataSerializeProc(slim_opaque in_context, slim_opaque in_user_data, slim_byte *out_buf, slim_int in_buf_size)
{
	AppDataUserData *data;
	slim_int offset;
	slim_int len;
	
	data = (AppDataUserData *)in_user_data;
	offset = 0;
	len = TString_Length(data->fStr);
	
	if (out_buf == slim_nil) {
		return 4 + 4 + len;
	}
	
	wmutil_serialized_data(out_buf, &offset, data->fNum);
	wmutil_serialized_data(out_buf, &offset, len);
	wmutil_serialized_buffer(out_buf, &offset, (slim_byte *)TString_Lock(data->fStr), len);
	TString_Unlock(data->fStr);
	
	return offset;
}

static slim_int
JUTUtil_UserDataDeserializeProc(slim_opaque in_context, slim_opaque *out_user_data, slim_byte *in_serial_data, slim_int in_serial_data_size)
{
	AppDataUserData *data;
	slim_int offset;
	slim_int len;
	
	data = wm_memory_alloc(sizeof(AppDataUserData));
	SLIM_ASSERT(data != slim_nil);
	
	offset = 0;
	
	data->fNum = WM_UTIL_READ_INT32(in_serial_data, offset);
	offset += WM_UTIL_32BIT_DATA_SIZE;
	len =  WM_UTIL_READ_INT32(in_serial_data, offset);
	offset += WM_UTIL_32BIT_DATA_SIZE;
	data->fStr = String_NewSS(in_serial_data + offset, len);
	SLIM_ASSERT(data->fStr != slim_nil);
	offset += len;
	SLIM_ASSERT(offset == in_serial_data_size);
	
	*out_user_data = (slim_opaque)data;
	
	return 0;
}

static void
JUTUtil_UserDataDeleteDataProc(slim_opaque in_context, slim_opaque in_user_data)
{
	AppDataUserData *data;
	
	data = (AppDataUserData *)in_user_data;
	
	TString_Delete(data->fStr);
	wm_memory_free(data);
}
static void
JUTUtil_DestroyUserData(AppDataUserData *inout_user_data)
{
	TString_Delete(inout_user_data->fStr);
	wm_memory_free(inout_user_data);
}

static void
JUTUtil_CreateUserData(AppDataUserData **out_user_data, TWMUserDataProc *inout_user_data_proc)
{
	AppDataUserData *user_data;
	
	user_data = wm_memory_alloc(sizeof(AppDataUserData));
	SLIM_ASSERT(user_data != slim_nil);
	user_data->fNum = 999;
	user_data->fStr = String_NewCS(SLIM_T("appdata test"));
	SLIM_ASSERT(user_data->fStr != slim_nil);
	*out_user_data = user_data;
	
	inout_user_data_proc->fSerializeProc = JUTUtil_UserDataSerializeProc;
	inout_user_data_proc->fDeserializeProc = JUTUtil_UserDataDeserializeProc;
	inout_user_data_proc->fDeleteProc = JUTUtil_UserDataDeleteDataProc;
}


static void
JUTUtil_SetDefaultAppParam(TWMStorageSaveParam *out_param, TWMStorage in_storage)
{
	TWMAppData appdata;
	TURLString work_url;
	slim_vhandle package_handle;
	slim_int ret;
	slim_int wdf_data_size;	
	slim_byte *wdfBuf;
	slim_byte *packageBuf;
	slim_int package_data_size;
	
	
	
	appdata = WMAppData_New();
	SLIM_ASSERT(appdata != slim_nil);
	
	ret = TWMAppData_SetUserType(appdata, APP_USER_TYPE_MUSIC);
	SLIM_ASSERT(ret == SLIM_E_OK);
	
	work_url = URLString_NewCS(SLIM_T("http://www.yahoo.co.jp/"));
	SLIM_ASSERT(work_url != slim_nil);
	ret = TWMAppData_SetWDFURL(appdata, work_url);
	SLIM_ASSERT(ret == SLIM_E_OK);
	TURLString_Delete(work_url);
	
	wdf_data_size = JUTUtil_ReadFile(SLIM_T(LIBWM_DATA_DIR_PATH "sample.wdf"), &wdfBuf);
	
	ret = TWMAppData_SetWDF(appdata, (slim_byte *)wdfBuf,
	                             wdf_data_size, SLIM_CHARSET_UTF_8);
	
	SLIM_ASSERT(ret == SLIM_E_OK);
	wm_memory_free(wdfBuf);

	package_data_size = JUTUtil_ReadFile(SLIM_T(LIBWM_DATA_DIR_PATH "sample.wgt"), &packageBuf);
	package_handle = JUTUtil_CreatePackage((slim_byte *)packageBuf, package_data_size);
	
	SLIM_ASSERT(package_handle != slim_nil);
	wm_memory_free(packageBuf);	
	ret = TWMAppData_SetPackage(appdata, package_handle, package_data_size, SLIM_CHARSET_UTF_8);
	SLIM_ASSERT(ret == SLIM_E_OK);
	
	
	ret = TWMAppData_SetTrusted(appdata, slim_true);
	SLIM_ASSERT(ret == SLIM_E_OK);
	
	ret = TWMAppData_SetSubscriberID(appdata, SLIM_T("9876543210"));
	SLIM_ASSERT(ret == SLIM_E_OK);
	TWMStorage_PredictUsedSize(in_storage, appdata, slim_nil, slim_true );
	JUTUtil_SetDefaultSaveParam(out_param, in_storage, appdata);
}



static TWMAppData
JLTUNIT_WMInstall(TWMStorage *storage, TWMStorageNode *node, TWMStorageConfig *config,
	AppDataUserData **user_data)
{
	TWMAppData app_data;
	TWMGlobalData global_data;
	TWMStorageNode root;
	TWMSaver saver;
	TWMStorageSaveParam save_param;
	TWMUserDataProc user_data_proc;
	slim_int ret;
	slim_int  lockfilesize =0;
	TString 	node_name;	 
	TString 	rename_name;	 
	/* Test Initalize */
	JUTUtil_WMStorage_CreateFile(STORAGE_LOCK_FILE_F_PATH, SLIM_T("i am lock"), 9);
	JUTUtil_CreateUserData(user_data, &user_data_proc);
			
	/* Creates an instance of TWMStorage */
	*storage = WMStorage_New();
	SLIM_ASSERT(*storage != slim_nil);
			
	/* Setup & Recover */
	JUTUtil_TWMStorageConfig_SetDefaultConfig(config);
			
	ret = TWMStorage_SetupWithConfig(*storage, config);
	SLIM_ASSERT(ret == SLIM_WM_E_NEED_RECOVER);

	
	ret = TWMStorage_Recover(*storage);
	SLIM_ASSERT(ret == SLIM_E_OK);
	lockfilesize = WM_GetPeerFuncTbl()->fFileExtGetSizePeer(STORAGE_LOCK_FILE_F_PATH);
	SLIM_ASSERT( lockfilesize < 0);
			
/* 	JUTUtil_CheckSetupedInfo(*storage); */	/* test of Setup & Recover */
			
	ret = TWMStorage_GlobalData(*storage, &global_data);
	SLIM_ASSERT(ret == SLIM_E_OK);
	SLIM_ASSERT(global_data != slim_nil);
			
	root = TWMStorage_RootDir(*storage);
	SLIM_ASSERT(root != WM_STORAGE_INVALID_NODE);
			
	/* save */
	JUTUtil_SetDefaultAppParam(&save_param, *storage);
	ret = TWMAppData_SetUserDataProc(save_param.fAppData, &user_data_proc, slim_nil);
	SLIM_ASSERT(ret == SLIM_E_OK);
	ret = TWMAppData_SetUserData(save_param.fAppData, (slim_opaque)*user_data);
	SLIM_ASSERT(ret == SLIM_E_OK);
			
	ret = TWMStorage_PrepareSave(*storage, &save_param, &saver);
	SLIM_ASSERT(ret == SLIM_E_OK);
			
	do {
		ret = TWMSaver_Save(saver);
	} while (ret == SLIM_E_WOULDBLOCK);
	
			
	/* Deletes an instance of TWMSaver */
	TWMSaver_TidySave(saver);

	/*release resource about app data*/
	JUTUtil_DeleteVolatileAppData(save_param.fAppData);			

	/*rename one node */
	*node = TWMStorage_Find(*storage, SLIM_T("Sample01"), SLIM_T("ACCESS"), SLIM_T("1.0"));
	SLIM_ASSERT(*node != WM_STORAGE_INVALID_NODE);
	node_name = TWMStorage_NodeName(*storage, *node);
	TWMStorage_Rename(*storage, *node, SLIM_T("rename"),6);
	
	*node = TWMStorage_Find(*storage, SLIM_T("Sample01"), SLIM_T("ACCESS"), SLIM_T("1.0"));
	rename_name = TWMStorage_NodeName(*storage, *node);
	JLTUNIT_ASSERT(TString_EqualCS(rename_name, SLIM_T("rename")) != slim_false);
	/*delete storage instance, and create new instance, read appcom file, check result of rename*/	

	JUTUtil_TWMStorageConfig_ClearConfig(config);
	JUTUtil_DestroyUserData(*user_data);
	TWMStorage_Delete(*storage);

	/*initilize data again */
/* Test Initalize */
	JUTUtil_WMStorage_CreateFile(STORAGE_LOCK_FILE_F_PATH, SLIM_T("i am lock"), 9);
	JUTUtil_CreateUserData(user_data, &user_data_proc);
			
	/* Creates an instance of TWMStorage */
	*storage = WMStorage_New();
	SLIM_ASSERT(*storage != slim_nil);
			
	/* Setup & Recover */
	JUTUtil_TWMStorageConfig_SetDefaultConfig(config);
			
	ret = TWMStorage_SetupWithConfig(*storage, config);
	SLIM_ASSERT(ret == SLIM_WM_E_NEED_RECOVER);

	
	ret = TWMStorage_Recover(*storage);
	SLIM_ASSERT(ret == SLIM_E_OK);
	lockfilesize = WM_GetPeerFuncTbl()->fFileExtGetSizePeer(STORAGE_LOCK_FILE_F_PATH);
	SLIM_ASSERT( lockfilesize < 0);
			
			
	ret = TWMStorage_GlobalData(*storage, &global_data);
	SLIM_ASSERT(ret == SLIM_E_OK);
	SLIM_ASSERT(global_data != slim_nil);


	*node = TWMStorage_Find(*storage, SLIM_T("Sample01"), SLIM_T("ACCESS"), SLIM_T("1.0"));
	SLIM_ASSERT(*node != WM_STORAGE_INVALID_NODE);
	node_name = TWMStorage_NodeName(*storage, *node);
	JLTUNIT_ASSERT(TString_EqualCS(node_name, SLIM_T("rename")) != slim_false);
	
	ret = TWMStorage_AppData(*storage, *node, &app_data);
	SLIM_ASSERT(ret == SLIM_E_OK);

	return app_data;
}



static void
JLTUNIT_DeleteStrage(TWMStorage storage, TWMStorageNode node)
{
	slim_int ret;

	do {
		ret = TWMStorage_DeleteNode(storage, node);
	} while (ret == SLIM_E_WOULDBLOCK);
	SLIM_ASSERT(ret == SLIM_E_OK);
	
	node = TWMStorage_Find(storage, SLIM_T("TestGetProp"), SLIM_T("ACCESS CO.,LTD."), SLIM_T("1.0"));
	SLIM_ASSERT(node == WM_STORAGE_INVALID_NODE);
			
	/* Deletes an instance of TWMStorage */
	TWMStorage_Delete(storage);
	
	JUTUtil_DeleteStorageFile();
}

void
JUTSuite_TWMAppData_DefaultCheck(TJltUnitTest *in_unittest)
{
	JLTUNIT_TESTCASE_START("U_APPDATA_001");
	{
		TWMAppData app_data;
		slim_int wdf_data_size;
		slim_int ret;
		slim_vhandle package_handle;
		slim_byte *wdfBuf;
		slim_byte *packageBuf;
		slim_int package_data_size;
		slim_char * checkResult;
		TURLString work_url;
		slim_int noidname_wdf_size;
		slim_byte * noidname_wdf_buf;
		slim_int diffidname_wdf_size;
		slim_byte * diffidname_wdf_buf;
		slim_int profile_wdf_size;
		slim_byte * profile_wdf_buf;


		
		wdf_data_size = JUTUtil_ReadFile(SLIM_T(LIBWM_DATA_DIR_PATH "sample.wdf"), &wdfBuf);
		noidname_wdf_size = JUTUtil_ReadFile(SLIM_T(LIBWM_DATA_DIR_PATH "samplenoname.wdf"), &noidname_wdf_buf);
		diffidname_wdf_size = JUTUtil_ReadFile(SLIM_T(LIBWM_DATA_DIR_PATH "samplediffname.wdf"), &diffidname_wdf_buf);
		profile_wdf_size = JUTUtil_ReadFile(SLIM_T(LIBWM_DATA_DIR_PATH "sampleprofile.wdf"), &profile_wdf_buf);
		
		package_data_size = JUTUtil_ReadFile(SLIM_T(LIBWM_DATA_DIR_PATH "sample.wgt"), &packageBuf);
		/* Prepare for tests */
		package_handle = JUTUtil_CreatePackage((slim_byte *)packageBuf, package_data_size);
		SLIM_ASSERT(package_handle != slim_nil);
		
		/* Creates an instance of TWMAppData */
		app_data = WMAppData_New();
		JLTUNIT_ASSERT(app_data != slim_nil);


		/* Sets WDF URL */
		work_url = URLString_NewCS(TEST_ATTR_WDFURL_01);
		SLIM_ASSERT(work_url != slim_nil);
		ret = TWMAppData_SetWDFURL(app_data, work_url);
		JLTUNIT_ASSERT(ret == SLIM_E_OK);
		TURLString_Delete(work_url);
		/* Set WDF data */  
		ret = TWMAppData_SetWDF(app_data, (slim_byte *)wdfBuf, wdf_data_size,
			SLIM_CHARSET_UTF_8);
		JLTUNIT_ASSERT(ret == SLIM_E_OK);

		
		/* Set Package data */
		ret = TWMAppData_SetPackage(app_data, package_handle, package_data_size,
			SLIM_CHARSET_UTF_8);
		JLTUNIT_ASSERT(ret == SLIM_E_OK);

		/*normal check wdf package */
		ret = TWMAppData_DefaultCheckWDF(app_data);
		checkResult = TWMAppData_DefaultCheckWDFResult(app_data);
		JLTUNIT_ASSERT(checkResult != slim_nil);
		JLTUNIT_ASSERT(slim_strcmp(checkResult, SLIM_T("Success")) == 0);
		JLTUNIT_ASSERT(ret == SLIM_E_OK);

		
		ret = TWMAppData_DefaultCheckPackage(app_data);
		checkResult = TWMAppData_DefaultCheckPackageResult(app_data);
		JLTUNIT_ASSERT(checkResult != slim_nil);
		JLTUNIT_ASSERT(slim_strcmp(checkResult, SLIM_T("Success")) == 0);
		JLTUNIT_ASSERT(ret == SLIM_E_OK);

		TWMAppData_TidyWDF(app_data);
		
		/*default check package without wdf*/
		ret = TWMAppData_DefaultCheckPackage(app_data);
		checkResult = TWMAppData_DefaultCheckPackageResult(app_data);
		JLTUNIT_ASSERT(checkResult != slim_nil);
		JLTUNIT_ASSERT(slim_strcmp(checkResult, SLIM_T("Success")) == 0);
		JLTUNIT_ASSERT(ret == SLIM_E_OK);

		JLTUNIT_ASSERT(ret == SLIM_E_OK);
		/* Tidy data about Package */
		TWMAppData_TidyPackage(app_data);		
		/* Tidy data about WDF */
		TWMAppData_TidyWDF(app_data);
		TWMAppData_Delete(app_data);

		app_data = WMAppData_New();
		JLTUNIT_ASSERT(app_data != slim_nil);
		
		/* Sets WDF URL */
		work_url = URLString_NewCS(TEST_ATTR_WDFURL_01);
		SLIM_ASSERT(work_url != slim_nil);
		ret = TWMAppData_SetWDFURL(app_data, work_url);
		JLTUNIT_ASSERT(ret == SLIM_E_OK);
		TURLString_Delete(work_url);
		/* Set WDF data */  
		ret = TWMAppData_SetWDF(app_data, (slim_byte *)noidname_wdf_buf, noidname_wdf_size,
			SLIM_CHARSET_UTF_8);
		JLTUNIT_ASSERT(ret == SLIM_E_OK);
		/*check wdf without id name*/
		ret = TWMAppData_DefaultCheckWDF(app_data);
		checkResult = TWMAppData_DefaultCheckWDFResult(app_data);
		JLTUNIT_ASSERT(checkResult != slim_nil);
		JLTUNIT_ASSERT(slim_strcmp(checkResult, SLIM_T("Not ID-Name in wdf")) == 0);
		JLTUNIT_ASSERT(ret == SLIM_WM_E_INVALID_DESCRIPTOR);

		/*tidy wdf package , release appdata instance*/
		TWMAppData_TidyWDF(app_data);
		TWMAppData_TidyPackage(app_data);		
		TWMAppData_Delete(app_data);

		
		app_data = WMAppData_New();
		JLTUNIT_ASSERT(app_data != slim_nil);
		/* Sets WDF URL */
		work_url = URLString_NewCS(TEST_ATTR_WDFURL_01);
		SLIM_ASSERT(work_url != slim_nil);
		ret = TWMAppData_SetWDFURL(app_data, work_url);
		JLTUNIT_ASSERT(ret == SLIM_E_OK);
		TURLString_Delete(work_url);
		/* Set WDF data */  
		ret = TWMAppData_SetWDF(app_data, (slim_byte *)diffidname_wdf_buf, diffidname_wdf_size,
			SLIM_CHARSET_UTF_8);
		JLTUNIT_ASSERT(ret == SLIM_E_OK);
		/* Set Package data */
		ret = TWMAppData_SetPackage(app_data, package_handle, package_data_size,
			SLIM_CHARSET_UTF_8);
		JLTUNIT_ASSERT(ret == SLIM_E_OK);
		/*mandatory attribute is complete*/
		ret = TWMAppData_DefaultCheckWDF(app_data);
		checkResult = TWMAppData_DefaultCheckWDFResult(app_data);
		JLTUNIT_ASSERT(checkResult != slim_nil);
		JLTUNIT_ASSERT(slim_strcmp(checkResult, SLIM_T("Success")) == 0);
		JLTUNIT_ASSERT(ret == SLIM_E_OK);
		
		/*check package whose id name is different from id name of wdf*/
		ret = TWMAppData_DefaultCheckPackage(app_data);
		checkResult = TWMAppData_DefaultCheckPackageResult(app_data);
		JLTUNIT_ASSERT(checkResult != slim_nil);
		JLTUNIT_ASSERT(slim_strcmp(checkResult, SLIM_T("ID-Name Comparison Error")) == 0);
		JLTUNIT_ASSERT(ret == SLIM_WM_E_ATTRIBUTE_MISMATCH);
		
		
		TWMAppData_TidyWDF(app_data);
		TWMAppData_TidyPackage(app_data);		
		/* Deletes an instance of TWMAppData */
		TWMAppData_Delete(app_data);


		app_data = WMAppData_New();
		JLTUNIT_ASSERT(app_data != slim_nil);
		/* Sets WDF URL */
		work_url = URLString_NewCS(TEST_ATTR_WDFURL_01);
		SLIM_ASSERT(work_url != slim_nil);
		ret = TWMAppData_SetWDFURL(app_data, work_url);
		JLTUNIT_ASSERT(ret == SLIM_E_OK);
		TURLString_Delete(work_url);
		/* Set WDF data */  
		ret = TWMAppData_SetWDF(app_data, (slim_byte *)profile_wdf_buf, profile_wdf_size,
			SLIM_CHARSET_UTF_8);
		JLTUNIT_ASSERT(ret == SLIM_E_OK);
		/*attribute widget profile version is 1.2 not 1.0 */
		ret = TWMAppData_DefaultCheckWDF(app_data);
		checkResult = TWMAppData_DefaultCheckWDFResult(app_data);
		JLTUNIT_ASSERT(checkResult != slim_nil);
		JLTUNIT_ASSERT(slim_strcmp(checkResult, SLIM_T("Profile is not 1.0 in wdf")) == 0);
		JLTUNIT_ASSERT(ret == SLIM_WM_E_PROFILE_UNSUPPORT);
		TWMAppData_TidyWDF(app_data);
		/* Deletes an instance of TWMAppData */
		TWMAppData_Delete(app_data);

	
		/* Test data finalize*/
		wm_vhandle_free(package_handle);
		wm_memory_free(wdfBuf);
		wm_memory_free(noidname_wdf_buf);
		wm_memory_free(diffidname_wdf_buf);
		wm_memory_free(profile_wdf_buf);
		wm_memory_free(packageBuf);
	}
	JLTUNIT_TESTCASE_END;

}

void
JUTSuite_TWMAppData_GetCertificateList(TJltUnitTest *in_unittest)
{
	JLTUNIT_TESTCASE_START("U_APPDATA_002");
	{
		TWMAppData app_data;
		slim_int wdf_data_size;
		slim_int attribute_size;
		slim_int subscriber_id_size;
		slim_int serial_id;
		slim_int signature_size;
		slim_int cmp_signature_size;
		slim_int ret;
		slim_byte *signature;
		slim_byte *cmp_signature;
		slim_char *attribute;
		TFixedString subscriber_id;
		TCertList cert_list;
		slim_byte *wdfBuf;
		TURLString work_url;
		
		wdf_data_size = JUTUtil_ReadFile(SLIM_T(LIBWM_DATA_DIR_PATH "sample.wdf"), &wdfBuf);
	
		
		/* Creates an instance of TWMAppData */
		app_data = WMAppData_New();
		JLTUNIT_ASSERT(app_data != slim_nil);

		/* Set WDF data */  
		work_url = URLString_NewCS(TEST_ATTR_WDFURL_01);
		SLIM_ASSERT(work_url != slim_nil);
		ret = TWMAppData_SetWDFURL(app_data, work_url);
		JLTUNIT_ASSERT(ret == SLIM_E_OK);
		
		ret = TWMAppData_SetWDF(app_data, (slim_byte *)wdfBuf, wdf_data_size,
			SLIM_CHARSET_UTF_8);
		JLTUNIT_ASSERT(ret == SLIM_E_OK);
		TURLString_Delete(work_url);
		
		
		/* Gets attribute */
		attribute_size =TWMAppData_AttributeString(app_data,
			WM_TAG_WIDGET_PROFILE, &attribute);
		JLTUNIT_ASSERT(attribute_size == WDF_ATTR_PROFILE_01_LEN);
		JLTUNIT_ASSERT(attribute != slim_nil);
		JLTUNIT_ASSERT(slim_ss_streq_cs(attribute, attribute_size,
			WDF_ATTR_PROFILE_01) != slim_false);
		
		/* Gets MIDlet-Certificate-<n>-<m> Attribute */
		attribute_size = TWMAppData_AttributeStringCertificate_M(app_data, 1,
			&attribute);
		JLTUNIT_ASSERT(attribute_size == WDF_ATTR_CERTIFICATE_N1_M1_LEN);
		JLTUNIT_ASSERT(attribute != slim_nil);
		JLTUNIT_ASSERT(slim_ss_streq_cs(attribute, attribute_size,
			WDF_ATTR_CERTIFICATE_N1_M1) != slim_false);
		
		attribute_size = TWMAppData_AttributeStringCertificate_M(app_data, 2,
			&attribute);
		JLTUNIT_ASSERT(attribute_size == WDF_ATTR_CERTIFICATE_N1_M2_LEN);
		JLTUNIT_ASSERT(attribute != slim_nil);
		JLTUNIT_ASSERT(slim_ss_streq_cs(attribute, attribute_size,
			WDF_ATTR_CERTIFICATE_N1_M2) != slim_false);
		
		attribute_size = TWMAppData_AttributeStringCertificate_M(app_data, 3,
			&attribute);
		JLTUNIT_ASSERT(attribute_size == WDF_ATTR_CERTIFICATE_N1_M3_LEN);
		JLTUNIT_ASSERT(attribute != slim_nil);
		JLTUNIT_ASSERT(slim_ss_streq_cs(attribute, attribute_size,
			WDF_ATTR_CERTIFICATE_N1_M3) != slim_false);
		
		
		/* Gets chain certificate */
		cert_list = slim_nil;
		ret = TWMAppData_CreateCertList(app_data, &cert_list);
		JLTUNIT_ASSERT(ret == SLIM_E_OK);
		JLTUNIT_ASSERT(cert_list != slim_nil);
		TCertList_Delete(cert_list);
		
		/* Gets signature */
		signature_size = TWMAppData_Signature(app_data, slim_nil, 0);
		JLTUNIT_ASSERT(signature_size > 0);
		signature = (slim_byte *)wm_memory_alloc(signature_size);
		SLIM_ASSERT(signature != slim_nil);
		ret = TWMAppData_Signature(app_data, signature, signature_size);
		JLTUNIT_ASSERT(ret == signature_size);
		cmp_signature_size = slim_base64_decode(WDF_ATTR_PACKAGE_RSA_SHA1,
			WDF_ATTR_PACKAGE_RSA_SHA1_LEN, slim_nil, 0, SLIM_T(""), slim_nil);
		SLIM_ASSERT(cmp_signature_size > 0);
		cmp_signature = (slim_byte *)wm_memory_alloc(cmp_signature_size);
		SLIM_ASSERT(cmp_signature != slim_nil);
		cmp_signature_size = slim_base64_decode(WDF_ATTR_PACKAGE_RSA_SHA1,
			WDF_ATTR_PACKAGE_RSA_SHA1_LEN, cmp_signature, cmp_signature_size, SLIM_T(""),
				slim_nil);
		SLIM_ASSERT(cmp_signature_size > 0);
		JLTUNIT_ASSERT(slim_ss_streq_ss(signature, signature_size, cmp_signature,
			cmp_signature_size) != slim_false);
		wm_memory_free(cmp_signature);
		wm_memory_free(signature);
		
		/* Sets trusted info */
		ret = TWMAppData_SetTrusted(app_data, slim_true);
		JLTUNIT_ASSERT(ret == SLIM_E_OK);
		
		/* Check it whether application is trasted */
		ret = TWMAppData_IsTrusted(app_data);
		JLTUNIT_ASSERT(ret == 1);
		
		/* Sets subscriber ID */
		ret = TWMAppData_SetSubscriberID(app_data, cSubscriberID);
		JLTUNIT_ASSERT(ret == SLIM_E_OK);
		
		/* Gets subscriber ID */
		subscriber_id_size = TWMAppData_SubscriberID(app_data, &subscriber_id);
		JLTUNIT_ASSERT(subscriber_id_size == slim_strlen((slim_char *)cSubscriberID));
		JLTUNIT_ASSERT(TFixedString_EqualCS(subscriber_id, (slim_char *)cSubscriberID) ==
			slim_true);
		
		/* Gets serial ID */
		serial_id = TWMAppData_SerialID(app_data);
		JLTUNIT_ASSERT(serial_id == 0);
		
		/* Tidy data about Package */
		TWMAppData_TidyPackage(app_data);
		
		/* Tidy data about WDF */
		TWMAppData_TidyWDF(app_data);
		
		/* Deletes an instance of TWMAppData */
		TWMAppData_Delete(app_data);
		
	
		/* Test data finalize*/
		wm_memory_free(wdfBuf);
		
	}
	JLTUNIT_TESTCASE_END;

}

void
JUTSuite_TWMAppData_GetAllPropertyTest(TJltUnitTest *in_unittest)
{
	JLTUNIT_TESTCASE_START("U_APPDATA_003");
		{

			TWMUserDataProc user_data_proc;
			TWMAppData app_data;
			TWMStorage storage;
			TWMStorageNode node;
			TWMStorageConfig config;
			AppDataUserData *user_data;		
			slim_int ret;			
			TWMGlobalData global_data;
			TWMStorageNode root;
			TWMSaver saver;
			TWMStorageSaveParam save_param;
			slim_int  lockfilesize =0;
			slim_int  i,j;
			slim_char *  buf;	 	 
			/* Test Initalize */
			JUTUtil_CreateUserData(&user_data, &user_data_proc);
					
			/* Creates an instance of TWMStorage */
			storage = WMStorage_New();
			SLIM_ASSERT(storage != slim_nil);
					
			/* Setup & Recover */
			JUTUtil_TWMStorageConfig_SetDefaultConfig(&config);
					
			ret = TWMStorage_SetupWithConfig(storage, &config);
			TWMStorage_Load(storage);

										
			ret = TWMStorage_GlobalData(storage, &global_data);
			SLIM_ASSERT(ret == SLIM_E_OK);
			SLIM_ASSERT(global_data != slim_nil);
					
			root = TWMStorage_RootDir(storage);
			SLIM_ASSERT(root != WM_STORAGE_INVALID_NODE);
					
			/* save */
			JUTUtil_SetDefaultAppParam(&save_param, storage);
			ret = TWMAppData_SetUserDataProc(save_param.fAppData, &user_data_proc, slim_nil);
			SLIM_ASSERT(ret == SLIM_E_OK);
			ret = TWMAppData_SetUserData(save_param.fAppData, (slim_opaque)user_data);
			SLIM_ASSERT(ret == SLIM_E_OK);
					
			ret = TWMStorage_PrepareSave(storage, &save_param, &saver);
			SLIM_ASSERT(ret == SLIM_E_OK);
					
			do {
				ret = TWMSaver_Save(saver);
				TWMSaver_SavedSize(saver, &i, &j);
			} while (ret == SLIM_E_WOULDBLOCK);

					
			/* Deletes an instance of TWMSaver */
			TWMSaver_TidySave(saver);
			
			JUTUtil_DeleteVolatileAppData(save_param.fAppData);	
			
			node = TWMStorage_Find(storage, SLIM_T("Sample01"), SLIM_T("ACCESS"), SLIM_T("1.0"));
			SLIM_ASSERT(node != WM_STORAGE_INVALID_NODE);


			ret = TWMStorage_AppData(storage, node, &app_data);
			
			TWMAppData_LoadWDF(app_data);
			/*check whether there is memory leakage*/
			for (i=0; i<10; i++) {
				for (j=1; j<WM_TAGS; j++) {
					
					ret = TWMAppData_AttributeString(app_data, j, &buf);
				}
			}

			TWMAppData_TidyWDF(app_data);
			
			/* Test Finalize */
			JUTUtil_TWMStorageConfig_ClearConfig(&config);

			JUTUtil_DestroyUserData(user_data);

			JLTUNIT_DeleteStrage(storage, node);

			/* Deletes an instance of TWMAppData */
		}
	JLTUNIT_TESTCASE_END;
}

void
JUTSuite_TWMAppData_SavePackageTest(TJltUnitTest *in_unittest)
{
	JLTUNIT_TESTCASE_START("U_APPDATA_004");
		{

			TWMUserDataProc user_data_proc;
			TWMStorage storage;
			TWMStorageNode node;
			TWMStorageConfig config;
			AppDataUserData *user_data;		
			slim_int ret;			
			TWMGlobalData global_data;
			TWMStorageNode root;
			TWMSaver saver;
			TWMStorageSaveParam save_param;
			slim_int  lockfilesize =0;	 	 
			slim_int total_size=0;
			/* Test Initalize */
			JUTUtil_CreateUserData(&user_data, &user_data_proc);
					
			/* Creates an instance of TWMStorage */
			storage = WMStorage_New();
			SLIM_ASSERT(storage != slim_nil);
					
			/* Setup & Recover */
			JUTUtil_TWMStorageConfig_SetDefaultConfig(&config);
					
			ret = TWMStorage_SetupWithConfig(storage, &config);
			TWMStorage_Load(storage);

										
			ret = TWMStorage_GlobalData(storage, &global_data);
			SLIM_ASSERT(ret == SLIM_E_OK);
			SLIM_ASSERT(global_data != slim_nil);
					
			root = TWMStorage_RootDir(storage);
			SLIM_ASSERT(root != WM_STORAGE_INVALID_NODE);
					
			/* save */
			JUTUtil_SetDefaultAppParam(&save_param, storage);
			ret = TWMAppData_SetUserDataProc(save_param.fAppData, &user_data_proc, slim_nil);
			SLIM_ASSERT(ret == SLIM_E_OK);
			ret = TWMAppData_SetUserData(save_param.fAppData, (slim_opaque)user_data);
			SLIM_ASSERT(ret == SLIM_E_OK);
					
			ret = TWMStorage_PrepareSave(storage, &save_param, &saver);
			SLIM_ASSERT(ret == SLIM_E_OK);
					
			do {
				ret = TWMSaver_Save(saver);
			} while (ret == SLIM_E_WOULDBLOCK);

					
			/* Deletes an instance of TWMSaver */
			TWMSaver_TidySave(saver);
			
			JUTUtil_DeleteVolatileAppData(save_param.fAppData);	
			
			node = TWMStorage_Find(storage, SLIM_T("Sample01"), SLIM_T("ACCESS"), SLIM_T("1.0"));
			SLIM_ASSERT(node != WM_STORAGE_INVALID_NODE);

			total_size = TWMStorage_UsedSize(storage);
			/* Test Finalize */
			JUTUtil_TWMStorageConfig_ClearConfig(&config);

			JUTUtil_DestroyUserData(user_data);

			JLTUNIT_DeleteStrage(storage, node);

			/* Deletes an instance of TWMAppData */
		}
	JLTUNIT_TESTCASE_END;
}

void
JUTSuite_TWMAppData_SavePackageRenameTest(TJltUnitTest *in_unittest)
{
	JLTUNIT_TESTCASE_START("U_APPDATA_005");
		{

			TWMAppData app_data;
			TWMStorage storage;
			TWMStorageNode node;
			TWMStorageConfig config;
			AppDataUserData *user_data;		

			app_data = JLTUNIT_WMInstall(&storage, &node, &config, &user_data);
			
		
			TWMAppData_LoadWDF(app_data);
			TWMAppData_LoadPackage(app_data);
			/* Tidy data about ADF */
			TWMAppData_TidyWDF(app_data);

			/* Tidy data about Package */
			TWMAppData_TidyPackage(app_data);
			/* Test Finalize */
			JUTUtil_TWMStorageConfig_ClearConfig(&config);

			JUTUtil_DestroyUserData(user_data);

			JLTUNIT_DeleteStrage(storage, node);

			/* Deletes an instance of TWMAppData */
		}
	JLTUNIT_TESTCASE_END;
}
void
JUTSuite_TWMAppData_SetProperty(TJltUnitTest *in_unittest)
{
	JLTUNIT_TESTCASE_START("U_APPDATA_006");
	{
		TWMAppData app_data;
		TString app_name;
		TString vendor_name;
		TString version;
		slim_int wdf_data_size;
		slim_int package_data_size;
		slim_int attribute_size;
		slim_int subscriber_id_size;
		slim_int serial_id;
		slim_int signature_size;
		slim_int cmp_signature_size;
		slim_int ret;
		slim_byte *wdf_data;
		slim_byte *package_data;
		slim_byte *work_package_data;
		slim_byte *signature;
		slim_byte *cmp_signature;
		slim_vhandle package_handle;
		slim_vhandle work_package_handle;
		slim_char *attribute;
		TFixedString subscriber_id;
		TURLString work_url;
		TURLString wdf_url;
		TURLString package_url;
		TCertList cert_list;
		slim_int user_type;
		slim_byte *wdfBuf;
		slim_byte *packageBuf;
		slim_byte *packageIconBuf;
		slim_int package_icon_size;
		
		wdf_data_size = JUTUtil_ReadFile(SLIM_T(LIBWM_DATA_DIR_PATH "sample.wdf"), &wdfBuf);
		package_data_size = JUTUtil_ReadFile(SLIM_T(LIBWM_DATA_DIR_PATH "sample.wgt"), &packageBuf);
		package_icon_size = JUTUtil_ReadFile(SLIM_T(LIBWM_DATA_DIR_PATH "sample.png"), &packageIconBuf);
		/* Prepare for tests */
		package_handle = JUTUtil_CreatePackage((slim_byte *)packageBuf, package_data_size);
		SLIM_ASSERT(package_handle != slim_nil);
		
		/* Creates an instance of TWMAppData */
		app_data = WMAppData_New();
		JLTUNIT_ASSERT(app_data != slim_nil);

	   
		/* Sets name of widget */
		ret = TWMAppData_SetName(app_data, TEST_ATTR_NAME_01, TEST_ATTR_NAME_01_LEN);
		JLTUNIT_ASSERT(ret == SLIM_E_OK);
		
		/* Gets name of widget */
		app_name = TWMAppData_Name(app_data);
		JLTUNIT_ASSERT(app_name != slim_nil);
		JLTUNIT_ASSERT(TString_EqualCS(app_name, TEST_ATTR_NAME_01) != slim_false);

		/* Sets name of ID  */
		ret = TWMAppData_SetIDName(app_data, TEST_ATTR_NAME_01, TEST_ATTR_NAME_01_LEN);
		JLTUNIT_ASSERT(ret == SLIM_E_OK);
		
		/* Gets name of ID  */
		app_name = TWMAppData_IDName(app_data);
		JLTUNIT_ASSERT(app_name != slim_nil);
		JLTUNIT_ASSERT(TString_EqualCS(app_name, TEST_ATTR_NAME_01) != slim_false);
		
		/* Sets name of vendor */
		ret = TWMAppData_SetVendor(app_data, TEST_ATTR_VENDOR_01, TEST_ATTR_VENDOR_01_LEN);
		JLTUNIT_ASSERT(ret == SLIM_E_OK);
		
		/* Gets name of vendor */
		vendor_name = TWMAppData_Vendor(app_data);
		JLTUNIT_ASSERT(vendor_name != slim_nil);
		JLTUNIT_ASSERT(TString_EqualCS(vendor_name, TEST_ATTR_VENDOR_01) != slim_false);
		
		/* Sets version */
		ret = TWMAppData_SetVersion(app_data, TEST_ATTR_VERSION_01,
			TEST_ATTR_VERSION_01_LEN);
		JLTUNIT_ASSERT(ret == SLIM_E_OK);
		
		/* Gets version */
		version = TWMAppData_Version(app_data);
		JLTUNIT_ASSERT(version != slim_nil);
		JLTUNIT_ASSERT(TString_EqualCS(version, TEST_ATTR_VERSION_01) != slim_false);
		
		/* Sets type of user */
		ret = TWMAppData_SetUserType(app_data, APP_USER_TYPE_MUSIC);
		JLTUNIT_ASSERT(ret == SLIM_E_OK);
		
		/* Gets type of user */
		user_type = TWMAppData_UserType(app_data);
		JLTUNIT_ASSERT(user_type == APP_USER_TYPE_MUSIC);
		
		/* Sets WDF URL */
		work_url = URLString_NewCS(TEST_ATTR_WDFURL_01);
		SLIM_ASSERT(work_url != slim_nil);
		ret = TWMAppData_SetWDFURL(app_data, work_url);
		JLTUNIT_ASSERT(ret == SLIM_E_OK);
		TURLString_Delete(work_url);
		
		/* Gets WDF URL */
		wdf_url = TWMAppData_WDFURL(app_data);
		JLTUNIT_ASSERT(wdf_url != slim_nil);
		JLTUNIT_ASSERT(TURLString_CompareSS(wdf_url, TEST_ATTR_WDFURL_01,
			TEST_ATTR_WDFURL_01_LEN, SLIM_URLSS_CMP_ALL) != slim_false);
		
		/* Sets Package URL */
		work_url = URLString_NewCS(TEST_ATTR_PACKAGEURL_01);
		SLIM_ASSERT(work_url != slim_nil);
		ret = TWMAppData_SetPackageURL(app_data, work_url);
		JLTUNIT_ASSERT(ret == SLIM_E_OK);
		TURLString_Delete(work_url);
		
		/* Gets Package URL */
		package_url = TWMAppData_PackageURL(app_data);
		JLTUNIT_ASSERT(package_url != slim_nil);
		JLTUNIT_ASSERT(TURLString_CompareSS(package_url, TEST_ATTR_PACKAGEURL_01,
			TEST_ATTR_PACKAGEURL_01_LEN, SLIM_URLSS_CMP_ALL) != slim_false);
		
		/* Tidy data about Package */
	
		TWMAppData_Delete(app_data);
	
		/* second set waf, package, and get property after parse wdf */
		app_data = WMAppData_New();
		JLTUNIT_ASSERT(app_data != slim_nil);

		/* Sets WDF URL */
		work_url = URLString_NewCS(TEST_ATTR_WDFURL_01);
		SLIM_ASSERT(work_url != slim_nil);
		ret = TWMAppData_SetWDFURL(app_data, work_url);
		JLTUNIT_ASSERT(ret == SLIM_E_OK);
		TURLString_Delete(work_url);
		
		/* Set WDF data */  
		ret = TWMAppData_SetWDF(app_data, (slim_byte *)wdfBuf, wdf_data_size,
			SLIM_CHARSET_UTF_8);
		JLTUNIT_ASSERT(ret == SLIM_E_OK);
		
		/* Set Package data */
		ret = TWMAppData_SetPackage(app_data, package_handle, package_data_size,
			SLIM_CHARSET_UTF_8);
		JLTUNIT_ASSERT(ret == SLIM_E_OK);
		
		
		/*  Gets WDF data */
		wdf_data = slim_nil;
		ret = TWMAppData_WDF(app_data, &wdf_data);
		JLTUNIT_ASSERT(ret == wdf_data_size);
		JLTUNIT_ASSERT(wdf_data != slim_nil);
		JLTUNIT_ASSERT(slim_memcmp(wdf_data, (slim_byte *)wdfBuf, wdf_data_size) == 0);
		
		/* Gets name of widget */
		app_name = TWMAppData_Name(app_data);
		JLTUNIT_ASSERT(app_name != slim_nil);
		JLTUNIT_ASSERT(TString_EqualCS(app_name, WDF_ATTR_NAME_01) != slim_false);

		/* Gets id name of widget */
		app_name = TWMAppData_IDName(app_data);
		JLTUNIT_ASSERT(app_name != slim_nil);
		JLTUNIT_ASSERT(TString_EqualCS(app_name, WDF_ATTR_ID_NAME_01) != slim_false);
		
		/* Gets name of vendor */
		vendor_name = TWMAppData_Vendor(app_data);
		JLTUNIT_ASSERT(vendor_name != slim_nil);
		JLTUNIT_ASSERT(TString_EqualCS(vendor_name, TEST_ATTR_VENDOR_01) != slim_false);
		
		/* Gets version */
		version = TWMAppData_Version(app_data);
		JLTUNIT_ASSERT(version != slim_nil);
		JLTUNIT_ASSERT(TString_EqualCS(version, WDF_ATTR_VERSION_01) != slim_false);
		
		/* Gets Package URL */
		package_url = TWMAppData_PackageURL(app_data);
		JLTUNIT_ASSERT(package_url != slim_nil);
		JLTUNIT_ASSERT(TURLString_CompareSS(package_url, WDF_ATTR_PACKAGEURL_01,
			WDF_ATTR_PACKAGEURL_01_LEN, SLIM_URLSS_CMP_ALL) != slim_false);
		
		
		
		/*  Gets Package data */
		ret = TWMAppData_Package(app_data, &work_package_handle);
		JLTUNIT_ASSERT(ret == package_data_size);
		JLTUNIT_ASSERT(work_package_handle != slim_nil);
		package_data = wm_vhandle_lock(package_handle);
		work_package_data = wm_vhandle_lock(work_package_handle);
		JLTUNIT_ASSERT(slim_memcmp(package_data, work_package_data, package_data_size) == 0);
		wm_vhandle_unlock(work_package_handle);
		wm_vhandle_unlock(package_handle);
		
		/* Gets attribute */
		attribute_size =TWMAppData_AttributeString(app_data,
			WM_TAG_WIDGET_PROFILE, &attribute);
		JLTUNIT_ASSERT(attribute_size == WDF_ATTR_PROFILE_01_LEN);
		JLTUNIT_ASSERT(attribute != slim_nil);
		JLTUNIT_ASSERT(slim_ss_streq_cs(attribute, attribute_size,
			WDF_ATTR_PROFILE_01) != slim_false);
		
		/* Gets MIDlet-Certificate-<n>-<m> Attribute */
		attribute_size = TWMAppData_AttributeStringCertificate_M(app_data,  1,
			&attribute);
		JLTUNIT_ASSERT(attribute_size == WDF_ATTR_CERTIFICATE_N1_M1_LEN);
		JLTUNIT_ASSERT(attribute != slim_nil);
		JLTUNIT_ASSERT(slim_ss_streq_cs(attribute, attribute_size,
			WDF_ATTR_CERTIFICATE_N1_M1) != slim_false);
		
		attribute_size = TWMAppData_AttributeStringCertificate_M(app_data, 2,
			&attribute);
		JLTUNIT_ASSERT(attribute_size == WDF_ATTR_CERTIFICATE_N1_M2_LEN);
		JLTUNIT_ASSERT(attribute != slim_nil);
		JLTUNIT_ASSERT(slim_ss_streq_cs(attribute, attribute_size,
			WDF_ATTR_CERTIFICATE_N1_M2) != slim_false);
		
		attribute_size = TWMAppData_AttributeStringCertificate_M(app_data, 3,
			&attribute);
		JLTUNIT_ASSERT(attribute_size == WDF_ATTR_CERTIFICATE_N1_M3_LEN);
		JLTUNIT_ASSERT(attribute != slim_nil);
		JLTUNIT_ASSERT(slim_ss_streq_cs(attribute, attribute_size,
			WDF_ATTR_CERTIFICATE_N1_M3) != slim_false);
		
		
		/* Gets chain certificate */
		cert_list = slim_nil;
		ret = TWMAppData_CreateCertList(app_data,  &cert_list);
		JLTUNIT_ASSERT(ret == SLIM_E_OK);
		JLTUNIT_ASSERT(cert_list != slim_nil);
		TCertList_Delete(cert_list);
		
		/* Gets signature */
		signature_size = TWMAppData_Signature(app_data, slim_nil, 0);
		JLTUNIT_ASSERT(signature_size > 0);
		signature = (slim_byte *)wm_memory_alloc(signature_size);
		SLIM_ASSERT(signature != slim_nil);
		ret = TWMAppData_Signature(app_data, signature, signature_size);
		JLTUNIT_ASSERT(ret == signature_size);
		cmp_signature_size = slim_base64_decode(WDF_ATTR_PACKAGE_RSA_SHA1,
			WDF_ATTR_PACKAGE_RSA_SHA1_LEN, slim_nil, 0, SLIM_T(""), slim_nil);
		SLIM_ASSERT(cmp_signature_size > 0);
		cmp_signature = (slim_byte *)wm_memory_alloc(cmp_signature_size);
		SLIM_ASSERT(cmp_signature != slim_nil);
		cmp_signature_size = slim_base64_decode(WDF_ATTR_PACKAGE_RSA_SHA1,
			WDF_ATTR_PACKAGE_RSA_SHA1_LEN, cmp_signature, cmp_signature_size, SLIM_T(""),
				slim_nil);
		SLIM_ASSERT(cmp_signature_size > 0);
		JLTUNIT_ASSERT(slim_ss_streq_ss(signature, signature_size, cmp_signature,
			cmp_signature_size) != slim_false);
		wm_memory_free(cmp_signature);
		wm_memory_free(signature);
		
		/* Sets trusted info */
		ret = TWMAppData_SetTrusted(app_data, slim_true);
		JLTUNIT_ASSERT(ret == SLIM_E_OK);
		
		/* Check it whether application is trasted */
		ret = TWMAppData_IsTrusted(app_data);
		JLTUNIT_ASSERT(ret == 1);
		
		/* Sets subscriber ID */
		ret = TWMAppData_SetSubscriberID(app_data, cSubscriberID);
		JLTUNIT_ASSERT(ret == SLIM_E_OK);
		
		/* Gets subscriber ID */
		subscriber_id_size = TWMAppData_SubscriberID(app_data, &subscriber_id);
		JLTUNIT_ASSERT(subscriber_id_size == slim_strlen((slim_char *)cSubscriberID));
		JLTUNIT_ASSERT(TFixedString_EqualCS(subscriber_id, (slim_char *)cSubscriberID) ==
			slim_true);
		
		/* Compare MIDP application version */
		ret = TWMAppData_CompareVersion(app_data, TEST_ATTR_VERSION_01);
		JLTUNIT_ASSERT(ret == WM_VERSION_OLD);
		
		ret = TWMAppData_CompareVersion(app_data, TEST_ATTR_VERSION_02);
		JLTUNIT_ASSERT(ret == WM_VERSION_SAME);
		
		ret = TWMAppData_CompareVersion(app_data, TEST_ATTR_VERSION_03);
		JLTUNIT_ASSERT(ret == WM_VERSION_NEW);
		
		/* Gets serial ID */
		serial_id = TWMAppData_SerialID(app_data);
		JLTUNIT_ASSERT(serial_id == 0);
		
		
		/* Tidy data about Package */
		TWMAppData_TidyPackage(app_data);
		
		/* Tidy data about WDF */
		TWMAppData_TidyWDF(app_data);
		
		/* Deletes an instance of TWMAppData */
		TWMAppData_Delete(app_data);
		
	
		/* Test data finalize*/
		wm_vhandle_free(package_handle);
		wm_memory_free(wdfBuf);
		wm_memory_free(packageBuf);
		wm_memory_free(packageIconBuf);
	}
	JLTUNIT_TESTCASE_END;

}
void
JUTSuite_TWMAppData_VersionCheck(TJltUnitTest *in_unittest)
{
	JLTUNIT_TESTCASE_START("U_APPDATA_007");
	{
		TWMVersion set_version;
		slim_int ret;

		ret = TWMVersion_SetVersion(&set_version,   SLIM_T(" 1.0"), 4);
		JLTUNIT_ASSERT(ret == SLIM_E_OK);
		ret = TWMVersion_SetVersion(&set_version,  SLIM_T("1.0 "), 4);
		JLTUNIT_ASSERT(ret == SLIM_E_OK);
		
		ret = TWMVersion_SetVersion(&set_version,  SLIM_T("\n1.0"), 4);
		JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
		ret = TWMVersion_SetVersion(&set_version,  SLIM_T("1.0\n"), 4);
		JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
		ret = TWMVersion_SetVersion(&set_version,  SLIM_T("+1.0\n"), 5);
		JLTUNIT_ASSERT(ret == SLIM_E_INVAL);
			
		ret = TWMVersion_SetVersion(&set_version,  SLIM_T("\t1.0"), 4);
		JLTUNIT_ASSERT(ret == SLIM_E_OK);
	
		ret = TWMVersion_SetVersion(&set_version,  SLIM_T("1.0\t"), 4);
		JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
		ret = TWMVersion_SetVersion(&set_version,  SLIM_T("1. 0"), 4);
		JLTUNIT_ASSERT(ret == SLIM_E_INVAL);
		
		ret = TWMVersion_SetVersion(&set_version,  SLIM_T("1.\t0"), 4);
		JLTUNIT_ASSERT(ret == SLIM_E_INVAL);
	
		ret = TWMVersion_SetVersion(&set_version,  SLIM_T("1.\n0"), 4);
		JLTUNIT_ASSERT(ret == SLIM_E_INVAL);
			
		ret = TWMVersion_SetVersion(&set_version,  SLIM_T("1.0.0.0"), 7);
		JLTUNIT_ASSERT(ret == SLIM_E_INVAL);
		
		ret = TWMVersion_SetVersion(&set_version,  SLIM_T("1"), 1);
		JLTUNIT_ASSERT(ret == SLIM_E_INVAL);

		ret = TWMVersion_SetVersion(&set_version,  SLIM_T(".1.0"), 4);
		JLTUNIT_ASSERT(ret == SLIM_E_INVAL);

		ret = TWMVersion_SetVersion(&set_version,  SLIM_T("1..0"), 4);
		JLTUNIT_ASSERT(ret == SLIM_E_INVAL);
		
		ret = TWMVersion_SetVersion(&set_version,  SLIM_T("1.0."), 4);
		JLTUNIT_ASSERT(ret == SLIM_E_INVAL);
		

		
	}
	JLTUNIT_TESTCASE_END;
}
void
JUTUnit_TWMAppDataTest(TJltUnitTest *in_unittest)
{
	JLTUNIT_TESTSUITE_START;
	{
		JUTSuite_TWMAppData_DefaultCheck(in_unittest);
		JUTSuite_TWMAppData_GetCertificateList(in_unittest);
		JUTSuite_TWMAppData_GetAllPropertyTest(in_unittest);
		JUTSuite_TWMAppData_SavePackageTest(in_unittest);
		JUTSuite_TWMAppData_SavePackageRenameTest(in_unittest);
		JUTSuite_TWMAppData_SetProperty(in_unittest);
		JUTSuite_TWMAppData_VersionCheck(in_unittest);
	}
	JLTUNIT_TESTSUITE_END;
}
void wmappdata_register_test_items(TJltUnitTest *in_unittest)
{
	slim_bool ret;

	ret = TJltUnitTest_RegisterTestItem(in_unittest, "WMAppData", "JUTSuite_AppData",
		JLTUNIT_TEST_EXECUTION_TYPE_MIN, JUTUnit_TWMAppDataTest);
	
	SLIM_ASSERT(ret);
}
#endif
