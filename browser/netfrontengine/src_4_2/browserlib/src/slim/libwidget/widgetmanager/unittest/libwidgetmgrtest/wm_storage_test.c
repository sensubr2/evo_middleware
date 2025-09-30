/*
 * wm_storage_test.c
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

#include <jltunittest.h>
#include <libwmtest_util.h>

#include <slim/private/libamsfs/fsextchecksummedfile_p.h>

typedef struct StorageUserData_ {
	slim_int fNum;
	TString fStr;
} StorageUserData;

const slim_byte cPreferenceData[] = {
	"0123456789ABCDEFGHIJabcdefghij" \
	"0123456789ABCDEFGHIJabcdefghij" \
	"0123456789ABCDEFGHIJabcdefghij" \
	"0123456789ABCDEFGHIJabcdefghij" \
	"0123456789ABCDEFGHIJabcdefghij"
};
enum {
	APP_USER_TYPE_NEWS,
	APP_USER_TYPE_MUSIC,
	APP_USER_TYPE_IMAGE
};


static void
JUTUtil_TestMIDlet_CreateFilePath(slim_char *in_appname, slim_char *in_ext, slim_char *out_path)
{
	slim_strcpy(out_path, LIBWM_DATA_DIR_PATH);
	slim_strcat(out_path, in_appname);
#ifdef LINUX_JVLITE
	slim_strcat(out_path, "/bin/");
#else
	slim_strcat(out_path, "\\bin\\");
#endif
	slim_strcat(out_path, in_appname);
	slim_strcat(out_path, in_ext);
}

static TFSFile
JUTUtil_CreateFileInstance(slim_int in_type, slim_char *in_file_name, TFSExtChecksum in_sum)
{
	TFSFile tmpf;
	TFSFile file;
	slim_int ret;
	
	
	tmpf = (TFSFile)FSSLIMFile_New(SLIM_T(LIBWM_WORK_DIR_PATH), SLIM_T(STORAGE_PREFIX));
	SLIM_ASSERT(tmpf != slim_nil);
	file = tmpf;
	tmpf = (TFSFile)FSTransactedFile_New(file, slim_nil);
	SLIM_ASSERT(tmpf != slim_nil);
	file = tmpf;
	
	if (in_type & WM_STORAGE_ITYPE_EXTSUM) {
		if (in_sum != slim_nil) {
			tmpf = (TFSFile)FSExtChecksummedFile_New(file, in_sum);
			SLIM_ASSERT(tmpf != slim_nil);
			file = tmpf;
		}
	}
	
	if (in_type & WM_STORAGE_ITYPE_MIRROR) {
		tmpf = (TFSFile)FSMirroredFile_New(file);
		SLIM_ASSERT(tmpf != slim_nil);
		file = tmpf;
	}
	
	ret = TFSFile_SetFileName(file, in_file_name);
	SLIM_ASSERT(ret == SLIM_E_OK);
	return file;
}

static slim_int
JUTUtil_FileSize(slim_int in_node_id, slim_int in_file_type)
{
	slim_int ins_type;
	slim_int ret;
	slim_char *file_name;
	slim_char dummy[WM_STORAGE_FNAME_SIZE];
	TFSFile file;
	
	switch (in_file_type) {
	case WM_STORAGE_FILE_TYPE_PACKAGE:
		ins_type = WM_STORAGE_ITYPE_FILE_PACKAGE;
		file_name = NodeFS_ID2Name(dummy, in_node_id, WM_STORAGE_EXTENSION_PACKAGE);
		break;
	case WM_STORAGE_FILE_TYPE_WDF:
		ins_type = WM_STORAGE_ITYPE_FILE_WDF;
		file_name = NodeFS_ID2Name(dummy, in_node_id, WM_STORAGE_EXTENSION_WDF);
		break;
	case WM_STORAGE_FILE_TYPE_PREF_INFO:
		ins_type = WM_STORAGE_ITYPE_FILE_PREF_INFO;
		file_name = WM_STORAGE_FNAME_PREF_INFO;
		break;
	case WM_STORAGE_FILE_TYPE_PREF_DATA:
		ins_type = WM_STORAGE_ITYPE_FILE_PREF_DATA;
		file_name = NodeFS_ID2Name(dummy, in_node_id, WM_STORAGE_EXTENSION_PREF_DATA);
		break;
	case WM_STORAGE_FILE_TYPE_TREE:
		ins_type = WM_STORAGE_ITYPE_FILE_TREE;
		file_name = WM_STORAGE_FNAME_TREE;
		break;
	case WM_STORAGE_FILE_TYPE_FOLDER:
		ins_type = WM_STORAGE_ITYPE_FILE_FOLDER;
		file_name = WM_STORAGE_FNAME_NAME;
		break;
	case WM_STORAGE_FILE_TYPE_APPCOM:
		ins_type = WM_STORAGE_ITYPE_FILE_APPCOM;
		file_name = WM_STORAGE_FNAME_APPCOM;
		break;
	case WM_STORAGE_FILE_TYPE_APPMAD:
		ins_type = WM_STORAGE_ITYPE_FILE_APPMAD;
		file_name = NodeFS_ID2Name(dummy, in_node_id, WM_STORAGE_EXTENSION_APPMAD);
		break;
	case WM_STORAGE_FILE_TYPE_APPUSR:
		ins_type = WM_STORAGE_ITYPE_FILE_APPUSR;
		file_name = NodeFS_ID2Name(dummy, in_node_id, WM_STORAGE_EXTENSION_APPUSR);
		break;
	case WM_STORAGE_FILE_TYPE_GLOUSR:
		ins_type = WM_STORAGE_ITYPE_FILE_GLOUSR;
		file_name = WM_STORAGE_FNAME_GLOUSR;
		break;

	case WM_STORAGE_FILE_TYPE_CUSTOM:
		ins_type = WM_STORAGE_ITYPE_FILE_CUSTOM;
		file_name = WM_STORAGE_FNAME_CUSTOM;
		break;
	case WM_STORAGE_FILE_TYPE_CHKSUM:
		ins_type = WM_STORAGE_ITYPE_FILE_CHKSUM;
		file_name = WM_STORAGE_FNAME_CSUM;
		break;
	default:
		SLIM_ASSERT(0);
	}
	file = JUTUtil_CreateFileInstance(ins_type, file_name, slim_nil);
	ret = TFSFile_Size(file);
	TFSFile_Delete(file);
	return ret;
}

static void
JUTUtil_FileDelete(slim_int in_node_id, slim_int in_file_type)
{
	slim_int ins_type;
	slim_int ret;
	slim_char *file_name;
	slim_char dummy[WM_STORAGE_FNAME_SIZE];
	TFSFile file;
	
	switch (in_file_type) {
	case WM_STORAGE_FILE_TYPE_PACKAGE:
		ins_type = WM_STORAGE_ITYPE_FILE_PACKAGE;
		file_name = NodeFS_ID2Name(dummy, in_node_id, WM_STORAGE_EXTENSION_PACKAGE);
		break;
	case WM_STORAGE_FILE_TYPE_WDF:
		ins_type = WM_STORAGE_ITYPE_FILE_WDF;
		file_name = NodeFS_ID2Name(dummy, in_node_id, WM_STORAGE_EXTENSION_WDF);
		break;
	case WM_STORAGE_FILE_TYPE_PREF_INFO:
		ins_type = WM_STORAGE_ITYPE_FILE_PREF_INFO;
		file_name = WM_STORAGE_FNAME_PREF_INFO;
		break;
	case WM_STORAGE_FILE_TYPE_PREF_DATA:
		ins_type = WM_STORAGE_ITYPE_FILE_PREF_DATA;
		file_name = NodeFS_ID2Name(dummy, in_node_id, WM_STORAGE_EXTENSION_PREF_DATA);
		break;
	case WM_STORAGE_FILE_TYPE_TREE:
		ins_type = WM_STORAGE_ITYPE_FILE_TREE;
		file_name = WM_STORAGE_FNAME_TREE;
		break;
	case WM_STORAGE_FILE_TYPE_FOLDER:
		ins_type = WM_STORAGE_ITYPE_FILE_FOLDER;
		file_name = WM_STORAGE_FNAME_NAME;
		break;
	case WM_STORAGE_FILE_TYPE_APPCOM:
		ins_type = WM_STORAGE_ITYPE_FILE_APPCOM;
		file_name = WM_STORAGE_FNAME_APPCOM;
		break;
	case WM_STORAGE_FILE_TYPE_APPMAD:
		ins_type = WM_STORAGE_ITYPE_FILE_APPMAD;
		file_name = NodeFS_ID2Name(dummy, in_node_id, WM_STORAGE_EXTENSION_APPMAD);
		break;
	case WM_STORAGE_FILE_TYPE_APPUSR:
		ins_type = WM_STORAGE_ITYPE_FILE_APPUSR;
		file_name = NodeFS_ID2Name(dummy, in_node_id, WM_STORAGE_EXTENSION_APPUSR);
		break;
	case WM_STORAGE_FILE_TYPE_GLOUSR:
		ins_type = WM_STORAGE_ITYPE_FILE_GLOUSR;
		file_name = WM_STORAGE_FNAME_GLOUSR;
		break;

	case WM_STORAGE_FILE_TYPE_CUSTOM:
		ins_type = WM_STORAGE_ITYPE_FILE_CUSTOM;
		file_name = WM_STORAGE_FNAME_CUSTOM;
		break;
	case WM_STORAGE_FILE_TYPE_CHKSUM:
		ins_type = WM_STORAGE_ITYPE_FILE_CHKSUM;
		file_name = WM_STORAGE_FNAME_CSUM;
		break;
	default:
		SLIM_ASSERT(0);
	}
	file = JUTUtil_CreateFileInstance(ins_type, file_name, slim_nil);
	ret = TFSFile_DeleteFile(file);
	SLIM_ASSERT(ret == SLIM_E_OK);
	TFSFile_Delete(file);
	return;
}

	
static slim_int
JUTUtil_UserDataSerializeProc(slim_opaque in_context, slim_opaque in_user_data, slim_byte *out_buf, slim_int in_buf_size)
{
	StorageUserData *data;
	slim_int offset;
	slim_int len;
	
	data = (StorageUserData *)in_user_data;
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
	StorageUserData *data;
	slim_int offset;
	slim_int len;
	
	data = wm_memory_alloc(sizeof(StorageUserData));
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
	StorageUserData *data;
	
	data = (StorageUserData *)in_user_data;
	
	TString_Delete(data->fStr);
	wm_memory_free(data);
}

static void
JUTUtil_CreateUserData(StorageUserData **out_user_data, TWMUserDataProc *inout_user_data_proc)
{
	StorageUserData *user_data;
	
	if (out_user_data != slim_nil) {
		user_data = wm_memory_alloc(sizeof(StorageUserData));
		SLIM_ASSERT(user_data != slim_nil);
		user_data->fNum = 999;
		user_data->fStr = String_NewCS(SLIM_T("storage test"));
		SLIM_ASSERT(user_data->fStr != slim_nil);
		*out_user_data = user_data;
	}
	
	inout_user_data_proc->fSerializeProc = JUTUtil_UserDataSerializeProc;
	inout_user_data_proc->fDeserializeProc = JUTUtil_UserDataDeserializeProc;
	inout_user_data_proc->fDeleteProc = JUTUtil_UserDataDeleteDataProc;
}

static void
JUTUtil_DestroyUserData(StorageUserData *inout_user_data)
{
	TString_Delete(inout_user_data->fStr);
	wm_memory_free(inout_user_data);
}

static void
JUTUtil_TestMIDlet_CreatevolatileAppData(slim_char *in_appname, TWMAppData *out_appdata)
{
	slim_char jar_path[256];
	slim_char adf_path[256];
	slim_int ret;
	TWMAppData appdata;
	
	
	SLIM_ASSERT(in_appname != slim_nil);
	SLIM_ASSERT(out_appdata != slim_nil);
	
	JUTUtil_TestMIDlet_CreateFilePath(in_appname, SLIM_T(".wdf"), adf_path);
	JUTUtil_TestMIDlet_CreateFilePath(in_appname, SLIM_T(".wgt"), jar_path);
	
	appdata = JUTUtil_CreateVolatileAppDataFromFile(
		SLIM_T("http://www.example.com/testwidget.wdf"),
		adf_path, jar_path);
	SLIM_ASSERT(appdata != slim_nil);

	ret = TWMAppData_SetUserType(appdata, APP_USER_TYPE_MUSIC);
	SLIM_ASSERT(ret == SLIM_E_OK);
	
	/* Sets domain ID */
	//ret = TWMAppData_SetDomainID(appdata, permission_db,  0);
	//JLTUNIT_ASSERT(ret == SLIM_E_OK);
	
	ret = TWMAppData_SetTrusted(appdata, slim_true);
	JLTUNIT_ASSERT(ret == SLIM_E_OK);
	
	ret = TWMAppData_SetSubscriberID(appdata, SLIM_T("9876543210"));
	SLIM_ASSERT(ret == SLIM_E_OK);
	
	*out_appdata = appdata;
}

static void
JUTUtil_SetDefaultParam(TWMStorageSaveParam *inout_param, TWMStorage in_storage, slim_char *in_appname)
{
	TWMAppData app_data;

	JUTUtil_TestMIDlet_CreatevolatileAppData(in_appname, &app_data);
	JUTUtil_SetDefaultSaveParam(inout_param, in_storage, app_data);
}

static slim_bool
JUTUtil_ExistExtChecksum(TWMStorage in_storage, slim_int in_node_id, slim_int in_file_type)
{
	slim_int ins_type;
	slim_int ret;
	slim_char *file_name;
	slim_char dummy[WM_STORAGE_FNAME_SIZE];
	TFSFile file;
	TFSExtChecksum sum;
	iTFSExtChecksummedFile *ifile;
	slim_bool bool_ret;
	
	file = JUTUtil_CreateFileInstance(WM_STORAGE_ITYPE_FILE_CHKSUM, WM_STORAGE_FNAME_CSUM, slim_nil);
	SLIM_ASSERT(file);
	sum = FSExtChecksum_New(file);
	SLIM_ASSERT(sum);
	
	switch (in_file_type) {
	case WM_STORAGE_FILE_TYPE_PACKAGE:
		ins_type = WM_STORAGE_ITYPE_FILE_PACKAGE;
		file_name = NodeFS_ID2Name(dummy, in_node_id, WM_STORAGE_EXTENSION_PACKAGE);
		break;
	case WM_STORAGE_FILE_TYPE_WDF:
		ins_type = WM_STORAGE_ITYPE_FILE_WDF;
		file_name = NodeFS_ID2Name(dummy, in_node_id, WM_STORAGE_EXTENSION_WDF);
		break;
	case WM_STORAGE_FILE_TYPE_PREF_DATA:
		ins_type = WM_STORAGE_ITYPE_FILE_PREF_DATA;
		file_name = NodeFS_ID2Name(dummy, in_node_id, WM_STORAGE_EXTENSION_PREF_DATA);
		break;
	case WM_STORAGE_FILE_TYPE_APPUSR:
		ins_type = WM_STORAGE_ITYPE_FILE_APPUSR;
		file_name = NodeFS_ID2Name(dummy, in_node_id, WM_STORAGE_EXTENSION_APPUSR);
		break;
	case WM_STORAGE_FILE_TYPE_GLOUSR:
		ins_type = WM_STORAGE_ITYPE_FILE_GLOUSR;
		file_name = WM_STORAGE_FNAME_GLOUSR;
		break;
	
	default:
		SLIM_ASSERT(0);
	}
	file = JUTUtil_CreateFileInstance(ins_type, file_name, sum);
	SLIM_ASSERT(file);
	
	ifile = TFSExtChecksummedFile_Lock(file);
	ret = TFSExtChecksum_FindChecksum(ifile->fChecksum, ifile->fFileName, slim_nil, slim_nil);
	TFSExtChecksummedFile_Unlock(file);
	if (ret == SLIM_E_OK) {
		bool_ret = slim_true;
	} else {
		SLIM_ASSERT(ret == SLIM_E_NOTFOUND);
		bool_ret = slim_false;
	}
	TFSFile_Delete(file);
	TFSExtChecksum_Delete(sum);
	return bool_ret;
}
static void
JUTUtil_SaveApplication(slim_char *app_name)
{
	TWMStorage storage;
	TWMStorageConfig config;

	TWMGlobalData global_data;
	TWMStorageNode root;
	TWMSaver saver;
	TWMStorageSaveParam save_param;
	StorageUserData *user_data;
	TWMUserDataProc user_data_proc;
	slim_int ret;
	
	/* Test Initalize */
	JUTUtil_CreateUserData(&user_data, &user_data_proc);
	
	/* Creates an instance of TWMStorage */
	storage = WMStorage_New();
	JLTUNIT_ASSERT(storage != slim_nil);
	
	/* Setup */
	JUTUtil_TWMStorageConfig_SetDefaultConfig(&config);
	
	
	ret = TWMStorage_SetupWithConfig(storage, &config);
	JLTUNIT_ASSERT(ret == SLIM_E_OK);

	ret = TWMStorage_Load(storage);
	JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
	/* Gets global data */
	ret = TWMStorage_GlobalData(storage, &global_data);
	JLTUNIT_ASSERT(ret == SLIM_E_OK);
	
	/* Gets root directry */
	root = TWMStorage_RootDir(storage);
	JLTUNIT_ASSERT(root != WM_STORAGE_INVALID_NODE);
	
	/* save */
	JUTUtil_SetDefaultParam(&save_param, storage, app_name);
	ret = TWMAppData_SetUserDataProc(save_param.fAppData, &user_data_proc, slim_nil);
	SLIM_ASSERT(ret == SLIM_E_OK);
	ret = TWMAppData_SetUserData(save_param.fAppData, (slim_opaque)user_data);
	SLIM_ASSERT(ret == SLIM_E_OK);
	
	ret = TWMStorage_PrepareSave(storage, &save_param, &saver);
	JLTUNIT_ASSERT(ret == SLIM_E_OK);
	
	do {
		ret = TWMSaver_Save(saver);
	} while (ret == SLIM_E_WOULDBLOCK);
	
	JLTUNIT_ASSERT(ret == SLIM_E_OK);
	
	/* Deletes an instance of TWMSaver */
	TWMSaver_TidySave(saver);
	
	TWMStorage_Delete(storage);
	JUTUtil_TWMStorageConfig_ClearConfig(&config);
	JUTUtil_DeleteVolatileAppData(save_param.fAppData);
	JUTUtil_DestroyUserData(user_data);

	
	return;
}

static void
JUTUtil_CheckSaveMIDlet_U_STORAGE_001(TWMStorage storage)
{
	iTWMStorage *istorage;
	TWMAppCommonInfo appcom;
	iTWMAppCommonInfo *iappcom;
	TWMAppData app_data, app_data1;
	
	TWMStorageNode root;
	TWMStorageNode node;
	TNodeFSFolderVisit visit;
	slim_bool bool_ret;
	TString node_name;
	slim_int node_type;
	TString work_str;
	TURLString work_url_str;
	TFixedString work_fixed_str;
	slim_int len;

	StorageUserData *user_data;
	TWMUserDataProc user_data_proc;

	slim_pix pix;
	slim_int ret;
	slim_char adf_path[256];
	slim_char jar_path[256];
	slim_int test_len;
	slim_byte *buf;
	slim_byte *wdf;
	slim_byte *package;
	slim_vhandle package_h;
	TWMPref rms;
	
	istorage = TWMStorage_Lock(storage);
	
	/* Check storage */
	JLTUNIT_ASSERT(istorage->fNextSerialID == 2);
	
	/* Check node */
	root = (TWMStorageNode)TNodeFS_RootFolder(istorage->fNodeFS);
	SLIM_ASSERT(root != WM_STORAGE_INVALID_NODE);
	ret = TNodeFSFolder_ChildrenCount((TNodeFSFolder)root);
	JLTUNIT_ASSERT(ret == 1);
	bool_ret = TNodeFSFolder_BeginVisit((TNodeFSFolder)root, &visit);
	SLIM_ASSERT(bool_ret != slim_false);
	node = (TWMStorageNode)TNodeFSFolder_VisitFirst((TNodeFSFolder)root, &visit);
	SLIM_ASSERT(node != WM_STORAGE_INVALID_NODE);
	TNodeFSFolder_EndVisit((TNodeFSFolder)root, &visit);
	
	JLTUNIT_ASSERT(TNodeFSNode_ID((TNodeFSNode)node) == 1);
	JLTUNIT_ASSERT(TNodeFSNode_IsApp((TNodeFSNode)node) != slim_false);
	JLTUNIT_ASSERT(TNodeFSNode_UserType((TNodeFSNode)node) == WM_STORAGE_NODE_TYPE_APP);
	node_name = TWMStorage_NodeName(storage, node);
	JLTUNIT_ASSERT(TString_EqualCS(node_name, SLIM_T("Sample01")));
	node_type = TWMStorage_NodeType(storage, node);
	JLTUNIT_ASSERT(node_type == WM_STORAGE_NODE_TYPE_APP);
	
	/* Check TWMAppCommonInfo */
	JLTUNIT_ASSERT(TOpaqueList_Length(&istorage->fAppCommonInfo) == 1);
	pix = TOpaqueList_First(&istorage->fAppCommonInfo);
	JLTUNIT_ASSERT(pix != slim_pix_nil);
	appcom = (TWMAppCommonInfo)TOpaqueList_GetItem(&istorage->fAppCommonInfo, pix);
	iappcom = TWMAppCommonInfo_Lock(appcom);
	JLTUNIT_ASSERT(iappcom->fNodeID == 1);
	JLTUNIT_ASSERT(iappcom->fSerialID == 1);
	JLTUNIT_ASSERT(TString_EqualCS(iappcom->fAppName, SLIM_T("Sample")) != slim_false);
	JLTUNIT_ASSERT(TString_EqualCS(iappcom->fVendor, SLIM_T("ACCESS")) != slim_false);
	JLTUNIT_ASSERT(TString_EqualCS(iappcom->fVersion, SLIM_T("1.0")) != slim_false);
	TWMAppCommonInfo_Unlock(appcom);
	
	node = TWMStorage_Find(storage, SLIM_T("Sample"), SLIM_T("ACCESS"), SLIM_T("1.0"));
	JLTUNIT_ASSERT(node != WM_STORAGE_INVALID_NODE);
	
	/* Check TWMAppData */
	ret = TWMStorage_AppData(storage, node, &app_data);
	JLTUNIT_ASSERT(ret == SLIM_E_OK);
	JLTUNIT_ASSERT(app_data != slim_nil);
	JLTUNIT_ASSERT(TWMAppData_UserType(app_data) == APP_USER_TYPE_MUSIC);
	work_str = TWMAppData_IDName(app_data);
	JLTUNIT_ASSERT(TString_EqualCS(work_str, SLIM_T("Sample")) != slim_false);
	work_str = TWMAppData_Vendor(app_data);
	JLTUNIT_ASSERT(TString_EqualCS(work_str, SLIM_T("ACCESS")) != slim_false);
	work_str = TWMAppData_Version(app_data);
	JLTUNIT_ASSERT(TString_EqualCS(work_str, SLIM_T("1.0")) != slim_false);
	work_url_str = TWMAppData_WDFURL(app_data);
	len = TURLString_Length(work_url_str);
	JLTUNIT_ASSERT(TURLString_CompareSS(work_url_str, SLIM_T("http://www.example.com/testwidget.wdf"), len, SLIM_URLSS_CMP_ALL) == slim_true);
	work_url_str = TWMAppData_PackageURL(app_data);
	len = TURLString_Length(work_url_str);
	JLTUNIT_ASSERT(TURLString_CompareSS(work_url_str, SLIM_T("http://www.example.com/Sample.wgt"), len, SLIM_URLSS_CMP_ALL) == slim_true);

	//JLTUNIT_ASSERT(TWMAppData_DomainID(app_data) == 0);
	JLTUNIT_ASSERT(TWMAppData_IsTrusted(app_data) == 1);
	len = TWMAppData_SubscriberID(app_data, &work_fixed_str);
	JLTUNIT_ASSERT(TFixedString_EqualCS(work_fixed_str, SLIM_T("9876543210")) == slim_true);
	
	/* wdf check */
	JUTUtil_TestMIDlet_CreateFilePath(SLIM_T("Sample"), SLIM_T(".wdf"), adf_path);
	test_len = JUTUtil_ReadFile(adf_path, &buf);
	ret = TWMAppData_LoadWDF(app_data);
	SLIM_ASSERT(ret == SLIM_E_OK);
	len = TWMAppData_WDF(app_data, &wdf);
	JLTUNIT_ASSERT(len == test_len);
	JLTUNIT_ASSERT(slim_memcmp(buf, wdf, test_len) == 0);
	wm_memory_free(buf);
	
	/* package check */
	JUTUtil_TestMIDlet_CreateFilePath(SLIM_T("Sample"), SLIM_T(".wgt"), jar_path);
	test_len = JUTUtil_ReadFile(jar_path, &buf);
	ret = TWMAppData_LoadPackage(app_data);
	SLIM_ASSERT(ret == SLIM_E_OK);
	len = TWMAppData_Package(app_data, &package_h);
	JLTUNIT_ASSERT(len == test_len);
	package = wm_vhandle_lock(package_h);
	JLTUNIT_ASSERT(slim_memcmp(buf, package, test_len) == 0);
	wm_vhandle_unlock(package_h);
	wm_memory_free(buf);
	
	/* Pref Info Check */
	ret = TWMGlobalData_CreatePreference(istorage->fGlobalData, 1, &rms);

	JLTUNIT_ASSERT(ret == SLIM_E_OK);
	JLTUNIT_ASSERT(TWMPref_Size(rms) == 0);
	TWMPref_Delete(rms);

	/*user data*/
	JUTUtil_CreateUserData(slim_nil, &user_data_proc);
	ret = TWMAppData_SetUserDataProc(app_data, &user_data_proc, slim_nil);
	SLIM_ASSERT(ret == SLIM_E_OK);
	ret = TWMAppData_LoadUserData(app_data);
	SLIM_ASSERT(ret == SLIM_E_OK);
	ret = TWMAppData_UserData(app_data, (slim_opaque *)&user_data);
	SLIM_ASSERT(ret == SLIM_E_OK);
	JLTUNIT_ASSERT(user_data->fNum == 999);
	JLTUNIT_ASSERT(TString_EqualCS(user_data->fStr, SLIM_T("storage test")));

	/*check TWMStorage_AppDataByNodeID(), from node*/
	ret = TWMStorage_AppDataFromNodeID(storage, 1, &app_data1);
	JLTUNIT_ASSERT(ret == SLIM_E_OK);

	//JLTUNIT_ASSERT(TWMAppData_DomainID(app_data1) == 0);
	JLTUNIT_ASSERT(TWMAppData_UserType(app_data1) == APP_USER_TYPE_MUSIC);
	work_url_str = TWMAppData_WDFURL(app_data1);
	len = TURLString_Length(work_url_str);
	JLTUNIT_ASSERT(TURLString_CompareSS(work_url_str, SLIM_T("http://www.example.com/testwidget.wdf"), len, SLIM_URLSS_CMP_ALL) == slim_true);
	work_url_str = TWMAppData_PackageURL(app_data1);
	len = TURLString_Length(work_url_str);
	JLTUNIT_ASSERT(TURLString_CompareSS(work_url_str, SLIM_T("http://www.example.com/Sample.wgt"), len, SLIM_URLSS_CMP_ALL) == slim_true);
	JLTUNIT_ASSERT(TWMAppData_IsTrusted(app_data1) == 1);
	ret = TWMAppData_SubscriberID(app_data1, &work_fixed_str);
	JLTUNIT_ASSERT(TFixedString_EqualCS(work_fixed_str, SLIM_T("9876543210")) == slim_true);

	//TWMAppData_Delete(app_data1);
	
	TWMStorage_Unlock(storage);
}

static void
JUTUtil_CheckSaveMIDlet_U_STORAGE_002(TWMStorage storage)
{
	iTWMStorage *istorage;
	TWMStorageNode root;
	TWMStorageNode node;
	slim_int ret;
	
	istorage = TWMStorage_Lock(storage);
	
	/* Check storage */
	JLTUNIT_ASSERT(istorage->fNextSerialID == 1);
	
	/* Check node */
	root = (TWMStorageNode)TNodeFS_RootFolder(istorage->fNodeFS);
	SLIM_ASSERT(root != WM_STORAGE_INVALID_NODE);
	ret = TNodeFSFolder_ChildrenCount((TNodeFSFolder)root);
	JLTUNIT_ASSERT(ret == 0);
	
	/* Check TWMAppCommonInfo */
	JLTUNIT_ASSERT(TOpaqueList_Length(&istorage->fAppCommonInfo) == 0);
	
	node = TWMStorage_Find(storage, SLIM_T("Sample"), SLIM_T("ACCESS"), SLIM_T("1.0"));
	JLTUNIT_ASSERT(node == WM_STORAGE_INVALID_NODE);
	
	TWMStorage_Unlock(storage);
}

static void
JUTUtil_CheckSaveMIDlet_U_STORAGE_003(TWMStorage storage)
{
	iTWMStorage *istorage;
	TWMAppCommonInfo appcom;
	iTWMAppCommonInfo *iappcom;
	TWMAppData app_data;
	TWMStorageNode root;
	TWMStorageNode node;
	TNodeFSFolderVisit visit;
	slim_bool bool_ret;
	TString node_name;
	slim_int node_type;
	TString work_str;
	TURLString work_url_str;
	TFixedString work_fixed_str;
	slim_int len;

	StorageUserData *user_data;
	TWMUserDataProc user_data_proc;
	slim_pix pix;
	slim_int ret;
	slim_char adf_path[256];
	slim_char jar_path[256];
	slim_int test_len;
	slim_byte *buf;
	slim_byte *wdf;
	slim_byte *package;
	slim_vhandle package_h;
	TWMPref rms;
	
	istorage = TWMStorage_Lock(storage);
	
	/* Check storage */
	JLTUNIT_ASSERT(istorage->fNextSerialID == 2);
	
	/* Check node */
	root = (TWMStorageNode)TNodeFS_RootFolder(istorage->fNodeFS);
	SLIM_ASSERT(root != WM_STORAGE_INVALID_NODE);
	ret = TNodeFSFolder_ChildrenCount((TNodeFSFolder)root);
	JLTUNIT_ASSERT(ret == 1);
	bool_ret = TNodeFSFolder_BeginVisit((TNodeFSFolder)root, &visit);
	SLIM_ASSERT(bool_ret != slim_false);
	node = (TWMStorageNode)TNodeFSFolder_VisitFirst((TNodeFSFolder)root, &visit);
	SLIM_ASSERT(node != WM_STORAGE_INVALID_NODE);
	TNodeFSFolder_EndVisit((TNodeFSFolder)root, &visit);
	
	JLTUNIT_ASSERT(TNodeFSNode_ID((TNodeFSNode)node) == 1);
	JLTUNIT_ASSERT(TNodeFSNode_IsApp((TNodeFSNode)node) != slim_false);
	JLTUNIT_ASSERT(TNodeFSNode_UserType((TNodeFSNode)node) == WM_STORAGE_NODE_TYPE_APP);
	node_name = TWMStorage_NodeName(storage, node);
	JLTUNIT_ASSERT(TString_EqualCS(node_name, SLIM_T("Sample02")));
	node_type = TWMStorage_NodeType(storage, node);
	JLTUNIT_ASSERT(node_type == WM_STORAGE_NODE_TYPE_APP);
	
	/* Check TWMAppCommonInfo */
	JLTUNIT_ASSERT(TOpaqueList_Length(&istorage->fAppCommonInfo) == 1);
	pix = TOpaqueList_First(&istorage->fAppCommonInfo);
	JLTUNIT_ASSERT(pix != slim_pix_nil);
	appcom = (TWMAppCommonInfo)TOpaqueList_GetItem(&istorage->fAppCommonInfo, pix);
	iappcom = TWMAppCommonInfo_Lock(appcom);
	JLTUNIT_ASSERT(iappcom->fNodeID == 1);
	JLTUNIT_ASSERT(iappcom->fSerialID == 1);
	JLTUNIT_ASSERT(TString_EqualCS(iappcom->fAppName, SLIM_T("Sample")) != slim_false);
	JLTUNIT_ASSERT(TString_EqualCS(iappcom->fVendor, SLIM_T("ACCESS")) != slim_false);
	JLTUNIT_ASSERT(TString_EqualCS(iappcom->fVersion, SLIM_T("2.0")) != slim_false);
	TWMAppCommonInfo_Unlock(appcom);
	
	node = TWMStorage_Find(storage, SLIM_T("Sample"), SLIM_T("ACCESS"), SLIM_T("2.0"));
	JLTUNIT_ASSERT(node != WM_STORAGE_INVALID_NODE);
	
	/* Check TWMAppData */
	ret = TWMStorage_AppData(storage, node, &app_data);
	JLTUNIT_ASSERT(ret == SLIM_E_OK);
	JLTUNIT_ASSERT(app_data != slim_nil);
	JLTUNIT_ASSERT(TWMAppData_UserType(app_data) == APP_USER_TYPE_MUSIC);
	work_str = TWMAppData_IDName(app_data);
	JLTUNIT_ASSERT(TString_EqualCS(work_str, SLIM_T("Sample")) != slim_false);
	work_str = TWMAppData_Vendor(app_data);
	JLTUNIT_ASSERT(TString_EqualCS(work_str, SLIM_T("ACCESS")) != slim_false);
	work_str = TWMAppData_Version(app_data);
	JLTUNIT_ASSERT(TString_EqualCS(work_str, SLIM_T("2.0")) != slim_false);
	work_url_str = TWMAppData_WDFURL(app_data);
	len = TURLString_Length(work_url_str);
	JLTUNIT_ASSERT(TURLString_CompareSS(work_url_str, SLIM_T("http://www.example.com/testwidget.wdf"), len, SLIM_URLSS_CMP_ALL) == slim_true);
	work_url_str = TWMAppData_PackageURL(app_data);
	len = TURLString_Length(work_url_str);
	JLTUNIT_ASSERT(TURLString_CompareSS(work_url_str, SLIM_T("http://www.example.com/Sample2.wgt"), len, SLIM_URLSS_CMP_ALL) == slim_true);

//	JLTUNIT_ASSERT(TWMAppData_DomainID(app_data) == 0);
	JLTUNIT_ASSERT(TWMAppData_IsTrusted(app_data) == 1);
	len = TWMAppData_SubscriberID(app_data, &work_fixed_str);
	JLTUNIT_ASSERT(TFixedString_EqualCS(work_fixed_str, SLIM_T("9876543210")) == slim_true);
	

	
	/* wdf check */
	JUTUtil_TestMIDlet_CreateFilePath(SLIM_T("Sample2"), SLIM_T(".wdf"), adf_path);
	test_len = JUTUtil_ReadFile(adf_path, &buf);
	ret = TWMAppData_LoadWDF(app_data);
	SLIM_ASSERT(ret == SLIM_E_OK);
	len = TWMAppData_WDF(app_data, &wdf);
	JLTUNIT_ASSERT(len == test_len);
	JLTUNIT_ASSERT(slim_memcmp(buf, wdf, test_len) == 0);
	wm_memory_free(buf);
	
	/* package check */
	JUTUtil_TestMIDlet_CreateFilePath(SLIM_T("Sample2"), SLIM_T(".wgt"), jar_path);
	test_len = JUTUtil_ReadFile(jar_path, &buf);
	ret = TWMAppData_LoadPackage(app_data);
	SLIM_ASSERT(ret == SLIM_E_OK);
	len = TWMAppData_Package(app_data, &package_h);
	JLTUNIT_ASSERT(len == test_len);
	package = wm_vhandle_lock(package_h);
	JLTUNIT_ASSERT(slim_memcmp(buf, package, test_len) == 0);
	wm_vhandle_unlock(package_h);
	wm_memory_free(buf);
	
	/* Pref Info Check */

	ret = TWMGlobalData_CreatePreference(istorage->fGlobalData, 1, &rms);

	JLTUNIT_ASSERT(ret == SLIM_E_OK);
	JLTUNIT_ASSERT(TWMPref_Size(rms) == 0);
	TWMPref_Delete(rms);
	
	JUTUtil_CreateUserData(slim_nil, &user_data_proc);
	ret = TWMAppData_SetUserDataProc(app_data, &user_data_proc, slim_nil);
	SLIM_ASSERT(ret == SLIM_E_OK);
	ret = TWMAppData_LoadUserData(app_data);
	SLIM_ASSERT(ret == SLIM_E_OK);
	ret = TWMAppData_UserData(app_data, (slim_opaque *)&user_data);
	SLIM_ASSERT(ret == SLIM_E_OK);
	JLTUNIT_ASSERT(user_data->fNum == 999);
	JLTUNIT_ASSERT(TString_EqualCS(user_data->fStr, SLIM_T("storage test")));
	
	TWMStorage_Unlock(storage);
}

static void
JUTUtil_CheckSaveMIDlet_U_STORAGE_004(TWMStorage storage)
{
	iTWMStorage *istorage;
	TWMAppCommonInfo appcom;
	iTWMAppCommonInfo *iappcom;
	TWMAppData app_data;
	TWMStorageNode root;
	TWMStorageNode node;
	TNodeFSFolderVisit visit;
	slim_bool bool_ret;
	TString node_name;
	slim_int node_type;
	TString work_str;
	TURLString work_url_str;
	TFixedString work_fixed_str;
	slim_int len;

	StorageUserData *user_data;
	TWMUserDataProc user_data_proc;
	slim_pix pix;
	slim_int ret;
	slim_char adf_path[256];
	slim_char jar_path[256];
	slim_int test_len;
	slim_byte *buf;
	slim_byte *wdf;
	slim_byte *package;
	slim_vhandle package_h;
	TWMPref rms;
	slim_byte rms_data[256];
	
	istorage = TWMStorage_Lock(storage);
	
	/* Check storage */
	JLTUNIT_ASSERT(istorage->fNextSerialID == 2);
	
	/* Check node */
	root = (TWMStorageNode)TNodeFS_RootFolder(istorage->fNodeFS);
	SLIM_ASSERT(root != WM_STORAGE_INVALID_NODE);
	ret = TNodeFSFolder_ChildrenCount((TNodeFSFolder)root);
	JLTUNIT_ASSERT(ret == 1);
	bool_ret = TNodeFSFolder_BeginVisit((TNodeFSFolder)root, &visit);
	SLIM_ASSERT(bool_ret != slim_false);
	node = (TWMStorageNode)TNodeFSFolder_VisitFirst((TNodeFSFolder)root, &visit);
	SLIM_ASSERT(node != WM_STORAGE_INVALID_NODE);
	TNodeFSFolder_EndVisit((TNodeFSFolder)root, &visit);
	
	JLTUNIT_ASSERT(TNodeFSNode_ID((TNodeFSNode)node) == 1);
	JLTUNIT_ASSERT(TNodeFSNode_IsApp((TNodeFSNode)node) != slim_false);
	JLTUNIT_ASSERT(TNodeFSNode_UserType((TNodeFSNode)node) == WM_STORAGE_NODE_TYPE_APP);
	node_name = TWMStorage_NodeName(storage, node);
	JLTUNIT_ASSERT(TString_EqualCS(node_name, SLIM_T("Sample02")));
	node_type = TWMStorage_NodeType(storage, node);
	JLTUNIT_ASSERT(node_type == WM_STORAGE_NODE_TYPE_APP);
	
	/* Check TWMAppCommonInfo */
	JLTUNIT_ASSERT(TOpaqueList_Length(&istorage->fAppCommonInfo) == 1);
	pix = TOpaqueList_First(&istorage->fAppCommonInfo);
	JLTUNIT_ASSERT(pix != slim_pix_nil);
	appcom = (TWMAppCommonInfo)TOpaqueList_GetItem(&istorage->fAppCommonInfo, pix);
	iappcom = TWMAppCommonInfo_Lock(appcom);
	JLTUNIT_ASSERT(iappcom->fNodeID == 1);
	JLTUNIT_ASSERT(iappcom->fSerialID == 1);
	JLTUNIT_ASSERT(TString_EqualCS(iappcom->fAppName, SLIM_T("Sample")) != slim_false);
	JLTUNIT_ASSERT(TString_EqualCS(iappcom->fVendor, SLIM_T("ACCESS")) != slim_false);
	JLTUNIT_ASSERT(TString_EqualCS(iappcom->fVersion, SLIM_T("2.0")) != slim_false);
	TWMAppCommonInfo_Unlock(appcom);
	
	node = TWMStorage_Find(storage, SLIM_T("Sample"), SLIM_T("ACCESS"), SLIM_T("2.0"));
	JLTUNIT_ASSERT(node != WM_STORAGE_INVALID_NODE);
	
	/* Check TWMAppData */
	ret = TWMStorage_AppData(storage, node, &app_data);
	JLTUNIT_ASSERT(ret == SLIM_E_OK);
	JLTUNIT_ASSERT(app_data != slim_nil);
	JLTUNIT_ASSERT(TWMAppData_UserType(app_data) == APP_USER_TYPE_MUSIC);
	work_str = TWMAppData_IDName(app_data);
	JLTUNIT_ASSERT(TString_EqualCS(work_str, SLIM_T("Sample")) != slim_false);
	work_str = TWMAppData_Vendor(app_data);
	JLTUNIT_ASSERT(TString_EqualCS(work_str, SLIM_T("ACCESS")) != slim_false);
	work_str = TWMAppData_Version(app_data);
	JLTUNIT_ASSERT(TString_EqualCS(work_str, SLIM_T("2.0")) != slim_false);
	work_url_str = TWMAppData_WDFURL(app_data);
	len = TURLString_Length(work_url_str);
	JLTUNIT_ASSERT(TURLString_CompareSS(work_url_str, SLIM_T("http://www.example.com/testwidget.wdf"), len, SLIM_URLSS_CMP_ALL) == slim_true);
	work_url_str = TWMAppData_PackageURL(app_data);
	len = TURLString_Length(work_url_str);
	JLTUNIT_ASSERT(TURLString_CompareSS(work_url_str, SLIM_T("http://www.example.com/Sample2.wgt"), len, SLIM_URLSS_CMP_ALL) == slim_true);

//	JLTUNIT_ASSERT(TWMAppData_DomainID(app_data) == 0);
	JLTUNIT_ASSERT(TWMAppData_IsTrusted(app_data) == 1);
	len = TWMAppData_SubscriberID(app_data, &work_fixed_str);
	JLTUNIT_ASSERT(TFixedString_EqualCS(work_fixed_str, SLIM_T("9876543210")) == slim_true);
	
	
	/* wdf check */
	JUTUtil_TestMIDlet_CreateFilePath(SLIM_T("Sample2"), SLIM_T(".wdf"), adf_path);
	test_len = JUTUtil_ReadFile(adf_path, &buf);
	ret = TWMAppData_LoadWDF(app_data);
	SLIM_ASSERT(ret == SLIM_E_OK);
	len = TWMAppData_WDF(app_data, &wdf);
	JLTUNIT_ASSERT(len == test_len);
	JLTUNIT_ASSERT(slim_memcmp(buf, wdf, test_len) == 0);
	TWMAppData_TidyWDF(app_data);
	wm_memory_free(buf);
	
	/* wgt check */
	JUTUtil_TestMIDlet_CreateFilePath(SLIM_T("Sample2"), SLIM_T(".wgt"), jar_path);
	test_len = JUTUtil_ReadFile(jar_path, &buf);
	ret = TWMAppData_LoadPackage(app_data);
	SLIM_ASSERT(ret == SLIM_E_OK);
	len = TWMAppData_Package(app_data, &package_h);
	JLTUNIT_ASSERT(len == test_len);
	package = wm_vhandle_lock(package_h);
	JLTUNIT_ASSERT(slim_memcmp(buf, package, test_len) == 0);
	wm_vhandle_unlock(package_h);
	wm_memory_free(buf);
	
	/* Pref Info Check */

	ret = TWMGlobalData_CreatePreference(istorage->fGlobalData, 1, &rms);

	JLTUNIT_ASSERT(ret == SLIM_E_OK);
	ret = TWMPref_Size(rms);
	JLTUNIT_ASSERT(ret == 151);
	
	{	
		slim_int size;
		size = ret;
		ret = TWMPref_Open(rms, WM_PREF_MODE_READ);
		JLTUNIT_ASSERT(ret == SLIM_E_OK);	
		ret = TWMPref_Read(rms, &rms_data[0], size);
		JLTUNIT_ASSERT(ret == 151);
		ret = TWMPref_Close(rms);
	}

	JLTUNIT_ASSERT(ret == SLIM_E_OK);
	JLTUNIT_ASSERT(slim_memcmp(&rms_data[0], (slim_byte *)&cPreferenceData[0], 151) == 0);
	TWMPref_Delete(rms);
	
	JUTUtil_CreateUserData(slim_nil, &user_data_proc);
	ret = TWMAppData_SetUserDataProc(app_data, &user_data_proc, slim_nil);
	SLIM_ASSERT(ret == SLIM_E_OK);
	ret = TWMAppData_LoadUserData(app_data);
	SLIM_ASSERT(ret == SLIM_E_OK);
	ret = TWMAppData_UserData(app_data, (slim_opaque *)&user_data);
	SLIM_ASSERT(ret == SLIM_E_OK);
	JLTUNIT_ASSERT(user_data->fNum == 999);
	JLTUNIT_ASSERT(TString_EqualCS(user_data->fStr, SLIM_T("storage test")));
	
	TWMStorage_Unlock(storage);
}

static void
JUTUtil_CheckSaveMIDlet_U_STORAGE_010(TWMStorage storage)
{
	iTWMStorage *istorage;
	TWMAppCommonInfo appcom;
	iTWMAppCommonInfo *iappcom;
	TWMAppData app_data;
	TWMStorageNode root;
	TWMStorageNode node;
	TNodeFSFolderVisit visit;
	slim_bool bool_ret;
	TString node_name;
	slim_int node_type;
	TString work_str;
	TURLString work_url_str;
	TFixedString work_fixed_str;
	slim_int len;

	StorageUserData *user_data;
	TWMUserDataProc user_data_proc;
	slim_pix pix;
	slim_int ret;
	TWMPref rms;
	
	istorage = TWMStorage_Lock(storage);
	
	/* Check storage */
	JLTUNIT_ASSERT(istorage->fNextSerialID == 2);
	
	/* Check node */
	root = (TWMStorageNode)TNodeFS_RootFolder(istorage->fNodeFS);
	SLIM_ASSERT(root != WM_STORAGE_INVALID_NODE);
	ret = TNodeFSFolder_ChildrenCount((TNodeFSFolder)root);
	JLTUNIT_ASSERT(ret == 1);
	bool_ret = TNodeFSFolder_BeginVisit((TNodeFSFolder)root, &visit);
	SLIM_ASSERT(bool_ret != slim_false);
	node = (TWMStorageNode)TNodeFSFolder_VisitFirst((TNodeFSFolder)root, &visit);
	SLIM_ASSERT(node != WM_STORAGE_INVALID_NODE);
	TNodeFSFolder_EndVisit((TNodeFSFolder)root, &visit);
	
	JLTUNIT_ASSERT(TNodeFSNode_ID((TNodeFSNode)node) == 1);
	JLTUNIT_ASSERT(TNodeFSNode_IsApp((TNodeFSNode)node) != slim_false);
	JLTUNIT_ASSERT(TNodeFSNode_UserType((TNodeFSNode)node) == WM_STORAGE_NODE_TYPE_APP);
	node_name = TWMStorage_NodeName(storage, node);
	JLTUNIT_ASSERT(TString_EqualCS(node_name, SLIM_T("Sample01")));
	node_type = TWMStorage_NodeType(storage, node);
	JLTUNIT_ASSERT(node_type == WM_STORAGE_NODE_TYPE_APP);
	
	/* Check TWMAppCommonInfo */
	JLTUNIT_ASSERT(TOpaqueList_Length(&istorage->fAppCommonInfo) == 1);
	pix = TOpaqueList_First(&istorage->fAppCommonInfo);
	JLTUNIT_ASSERT(pix != slim_pix_nil);
	appcom = (TWMAppCommonInfo)TOpaqueList_GetItem(&istorage->fAppCommonInfo, pix);
	iappcom = TWMAppCommonInfo_Lock(appcom);
	JLTUNIT_ASSERT(iappcom->fNodeID == 1);
	JLTUNIT_ASSERT(iappcom->fSerialID == 1);
	JLTUNIT_ASSERT(TString_EqualCS(iappcom->fAppName, SLIM_T("Sample")) != slim_false);
	JLTUNIT_ASSERT(TString_EqualCS(iappcom->fVendor, SLIM_T("ACCESS")) != slim_false);
	JLTUNIT_ASSERT(TString_EqualCS(iappcom->fVersion, SLIM_T("1.0")) != slim_false);
	TWMAppCommonInfo_Unlock(appcom);
	
	node = TWMStorage_Find(storage, SLIM_T("Sample"), SLIM_T("ACCESS"), SLIM_T("1.0"));
	JLTUNIT_ASSERT(node != WM_STORAGE_INVALID_NODE);
	
	/* Check TWMAppData */
	ret = TWMStorage_AppData(storage, node, &app_data);
	JLTUNIT_ASSERT(ret == SLIM_E_OK);
	JLTUNIT_ASSERT(app_data != slim_nil);
	JLTUNIT_ASSERT(TWMAppData_UserType(app_data) == APP_USER_TYPE_MUSIC);
	work_str = TWMAppData_IDName(app_data);
	JLTUNIT_ASSERT(TString_EqualCS(work_str, SLIM_T("Sample")) != slim_false);
	work_str = TWMAppData_Vendor(app_data);
	JLTUNIT_ASSERT(TString_EqualCS(work_str, SLIM_T("ACCESS")) != slim_false);
	work_str = TWMAppData_Version(app_data);
	JLTUNIT_ASSERT(TString_EqualCS(work_str, SLIM_T("1.0")) != slim_false);
	work_url_str = TWMAppData_WDFURL(app_data);
	len = TURLString_Length(work_url_str);
	JLTUNIT_ASSERT(TURLString_CompareSS(work_url_str, SLIM_T("http://www.example.com/testwidget.wdf"), len, SLIM_URLSS_CMP_ALL) == slim_true);
	work_url_str = TWMAppData_PackageURL(app_data);
	len = TURLString_Length(work_url_str);
	JLTUNIT_ASSERT(TURLString_CompareSS(work_url_str, SLIM_T("http://www.example.com/Sample.wgt"), len, SLIM_URLSS_CMP_ALL) == slim_true);

	//JLTUNIT_ASSERT(TWMAppData_DomainID(app_data) == 0);
	JLTUNIT_ASSERT(TWMAppData_IsTrusted(app_data) == 1);
	len = TWMAppData_SubscriberID(app_data, &work_fixed_str);
	JLTUNIT_ASSERT(TFixedString_EqualCS(work_fixed_str, SLIM_T("9876543210")) == slim_true);
	

	/* wdf check */
	ret = TWMAppData_LoadWDF(app_data);
	SLIM_ASSERT(ret == SLIM_E_NOTFOUND);
	
	/* package check */
	ret = TWMAppData_LoadPackage(app_data);
	SLIM_ASSERT(ret == SLIM_E_NOTFOUND);
	
	/* Pref Info Check */

	ret = TWMGlobalData_CreatePreference(istorage->fGlobalData, 1, &rms);

	JLTUNIT_ASSERT(ret == SLIM_E_OK);
	JLTUNIT_ASSERT(TWMPref_Size(rms) == 0);
	TWMPref_Delete(rms);
	
	JUTUtil_CreateUserData(slim_nil, &user_data_proc);
	ret = TWMAppData_SetUserDataProc(app_data, &user_data_proc, slim_nil);
	SLIM_ASSERT(ret == SLIM_E_OK);
	ret = TWMAppData_LoadUserData(app_data);
	SLIM_ASSERT(ret == SLIM_E_OK);
	ret = TWMAppData_UserData(app_data, (slim_opaque *)&user_data);
	SLIM_ASSERT(ret == SLIM_E_OK);
	JLTUNIT_ASSERT(user_data->fNum == 999);
	JLTUNIT_ASSERT(TString_EqualCS(user_data->fStr, SLIM_T("storage test")));
	
	TWMStorage_Unlock(storage);
}

void 
JUTCase_Save_Normal(TJltUnitTest *in_unittest)
{
	JLTUNIT_TESTCASE_START("U_STORAGE_001");/*normal*/
		{
			TWMStorage storage;
			iTWMStorage *istorage;
			TWMStorageConfig config;
			
			TWMGlobalData global_data;
			TWMStorageNode node;
			TWMStorageNode s_node;
			TWMStorageNode root;
			TWMSaver saver;
			TWMStorageSaveParam save_param;
			StorageUserData *user_data;
			TWMUserDataProc user_data_proc;
			slim_int ret;
			
			
			/* Test Initalize */
			JUTUtil_CreateUserData(&user_data, &user_data_proc);
			
			/* Creates an instance of TWMStorage */
			storage = WMStorage_New();
			JLTUNIT_ASSERT(storage != slim_nil);
			
			/* Setup */
			JUTUtil_TWMStorageConfig_SetDefaultConfig(&config);
			
			ret = TWMStorage_SetupWithConfig(storage, &config);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);

			ret = TWMStorage_Load(storage);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
	
			/* test Setup */
			istorage = TWMStorage_Lock(storage);
			JLTUNIT_ASSERT(istorage->fNodeFS != slim_nil);
			JLTUNIT_ASSERT(slim_memcmp(istorage->fBaseDir,config.fBaseDir,slim_strlen(config.fBaseDir)) == 0);
			JLTUNIT_ASSERT(slim_memcmp(istorage->fBasePrefix,config.fBasePrefix,slim_strlen(config.fBasePrefix)) == 0);
			JLTUNIT_ASSERT(istorage->fMaxAppCount == config.fMaxAppCount);
			JLTUNIT_ASSERT(TOpaqueList_Length(&istorage->fAppCommonInfo) == 0);
			JLTUNIT_ASSERT(istorage->fNextSerialID == 1);
			JLTUNIT_ASSERT(TOpaqueList_Length(&istorage->fAppData) == 0);
			JLTUNIT_ASSERT(istorage->fGlobalData == slim_nil);
			TWMStorage_Unlock(storage);
			
			/* Gets global data */
			ret = TWMStorage_GlobalData(storage, &global_data);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			JLTUNIT_ASSERT(global_data != slim_nil);
			istorage = TWMStorage_Lock(storage);
			JLTUNIT_ASSERT(istorage->fGlobalData == global_data);
			TWMStorage_Unlock(storage);
			
			/* Gets root directry */
			root = TWMStorage_RootDir(storage);
			JLTUNIT_ASSERT(root != WM_STORAGE_INVALID_NODE);
			
			/* save */
			JUTUtil_SetDefaultParam(&save_param, storage, SLIM_T("Sample"));

			ret = TWMAppData_SetUserDataProc(save_param.fAppData, &user_data_proc, slim_nil);
			SLIM_ASSERT(ret == SLIM_E_OK);
			ret = TWMAppData_SetUserData(save_param.fAppData, (slim_opaque)user_data);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TWMStorage_PrepareSave(storage, &save_param, &saver);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			s_node = TWMSaver_Node(saver);
			JLTUNIT_ASSERT(s_node == WM_STORAGE_INVALID_NODE);
			
			do {
				ret = TWMSaver_Save(saver);
			} while (ret == SLIM_E_WOULDBLOCK);
			
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			istorage = TWMStorage_Lock(storage);
			JLTUNIT_ASSERT(istorage->fEditParam.fProgressState == WM_STORAGE_STATE_SAVE_END);
			TWMStorage_Unlock(storage);
			
			s_node = TWMSaver_Node(saver);
			JLTUNIT_ASSERT(s_node != WM_STORAGE_INVALID_NODE);
			
			/* Deletes an instance of TWMSaver */
			TWMSaver_TidySave(saver);
			istorage = TWMStorage_Lock(storage);
			JLTUNIT_ASSERT(istorage->fEditParam.fProgressState == WM_STORAGE_STATE_NEUTRAL);
			TWMStorage_Unlock(storage);
			
			JUTUtil_CheckSaveMIDlet_U_STORAGE_001(storage);
			
			/* delete node */
			SLIM_ASSERT(JUTUtil_FileSize(1, WM_STORAGE_FILE_TYPE_WDF) >= 0);
			SLIM_ASSERT(JUTUtil_FileSize(1, WM_STORAGE_FILE_TYPE_PACKAGE) >= 0);
			SLIM_ASSERT(JUTUtil_FileSize(1, WM_STORAGE_FILE_TYPE_APPUSR) >= 0);
			SLIM_ASSERT(JUTUtil_FileSize(1, WM_STORAGE_FILE_TYPE_APPMAD) >= 0);
			SLIM_ASSERT(JUTUtil_FileSize(1, WM_STORAGE_FILE_TYPE_PREF_DATA) >= 0);
			
			node = TWMStorage_Find(storage, SLIM_T("Sample"), SLIM_T("ACCESS"), SLIM_T("1.0"));
			JLTUNIT_ASSERT(node != WM_STORAGE_INVALID_NODE);
			do {
				ret = TWMStorage_DeleteNode(storage, node);
			} while (ret == SLIM_E_WOULDBLOCK);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			JLTUNIT_ASSERT(JUTUtil_ExistExtChecksum(storage, 1, WM_STORAGE_FILE_TYPE_WDF) == slim_false);
			JLTUNIT_ASSERT(JUTUtil_ExistExtChecksum(storage, 1, WM_STORAGE_FILE_TYPE_PACKAGE) == slim_false);
			JLTUNIT_ASSERT(JUTUtil_ExistExtChecksum(storage, 1, WM_STORAGE_FILE_TYPE_APPUSR) == slim_false);
			JLTUNIT_ASSERT(JUTUtil_ExistExtChecksum(storage, 1, WM_STORAGE_FILE_TYPE_PREF_DATA) == slim_false);
			
			SLIM_ASSERT(JUTUtil_FileSize(1, WM_STORAGE_FILE_TYPE_WDF) == SLIM_E_NOTFOUND);
			SLIM_ASSERT(JUTUtil_FileSize(1, WM_STORAGE_FILE_TYPE_PACKAGE) == SLIM_E_NOTFOUND);
			SLIM_ASSERT(JUTUtil_FileSize(1, WM_STORAGE_FILE_TYPE_APPUSR) == SLIM_E_NOTFOUND);
			SLIM_ASSERT(JUTUtil_FileSize(1, WM_STORAGE_FILE_TYPE_APPMAD) == SLIM_E_NOTFOUND);
			SLIM_ASSERT(JUTUtil_FileSize(1, WM_STORAGE_FILE_TYPE_PREF_DATA) == SLIM_E_NOTFOUND);
			
			node = TWMStorage_Find(storage, SLIM_T("Sample"), SLIM_T("ACCESS"), SLIM_T("1.0"));
			JLTUNIT_ASSERT(node == WM_STORAGE_INVALID_NODE);

			/* Deletes an instance of TWMStorage */
			TWMStorage_Delete(storage);
			
			/* Test Finalize */
			JUTUtil_TWMStorageConfig_ClearConfig(&config);
			JUTUtil_DeleteVolatileAppData(save_param.fAppData);
			JUTUtil_DestroyUserData(user_data);
			
			
			JUTUtil_FileDelete(1, WM_STORAGE_FILE_TYPE_APPCOM);
			JUTUtil_FileDelete(1, WM_STORAGE_FILE_TYPE_TREE);
			JUTUtil_FileDelete(1, WM_STORAGE_FILE_TYPE_FOLDER);
			JUTUtil_FileDelete(1, WM_STORAGE_FILE_TYPE_CHKSUM);
	
		}
		JLTUNIT_TESTCASE_END;
}

void
JUTCase_Update_Normal(TJltUnitTest *in_unittest)
{
	JLTUNIT_TESTCASE_START("U_STORAGE_003");/*update */
		{
			TWMStorage storage;
			iTWMStorage *istorage;
			TWMStorageConfig config;
			
			TWMGlobalData global_data;
			TWMStorageNode node;
			TWMStorageNode s_node;
			TWMStorageNode root;
			TWMSaver saver;
			TWMStorageSaveParam save_param;
			StorageUserData *user_data;
			TWMUserDataProc user_data_proc;
			slim_int ret;
			
			/* Save Application */
			JUTUtil_SaveApplication(SLIM_T("Sample"));
			
			/* Test Initalize */
			JUTUtil_CreateUserData(&user_data, &user_data_proc);
			
			/* Creates an instance of TWMStorage */
			storage = WMStorage_New();
			JLTUNIT_ASSERT(storage != slim_nil);
			
			/* Setup */
			JUTUtil_TWMStorageConfig_SetDefaultConfig(&config);
			
			ret = TWMStorage_SetupWithConfig(storage, &config);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);

			ret = TWMStorage_Load(storage);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);

			ret = TWMStorage_NodeCount(storage, WM_STORAGE_NODE_TYPE_APP);
			JLTUNIT_ASSERT(ret == 1);
			
			/* Gets global data */
			ret = TWMStorage_GlobalData(storage, &global_data);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			/* Gets root directry */
			root = TWMStorage_RootDir(storage);
			JLTUNIT_ASSERT(root != WM_STORAGE_INVALID_NODE);
			
			/* save */
			JUTUtil_SetDefaultParam(&save_param, storage, SLIM_T("Sample2"));
			save_param.fUpdatingNode = TWMStorage_Find(storage, SLIM_T("Sample"), SLIM_T("ACCESS"), SLIM_T("1.0"));
			ret = TWMAppData_SetUserDataProc(save_param.fAppData, &user_data_proc, slim_nil);
			SLIM_ASSERT(ret == SLIM_E_OK);
			ret = TWMAppData_SetUserData(save_param.fAppData, (slim_opaque)user_data);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TWMStorage_PrepareSave(storage, &save_param, &saver);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			s_node = TWMSaver_Node(saver);
			JLTUNIT_ASSERT(s_node == WM_STORAGE_INVALID_NODE);
			
			do {
				ret = TWMSaver_Save(saver);
			} while (ret == SLIM_E_WOULDBLOCK);
			
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			istorage = TWMStorage_Lock(storage);
			JLTUNIT_ASSERT(istorage->fEditParam.fProgressState == WM_STORAGE_STATE_SAVE_END);
			TWMStorage_Unlock(storage);
			
			s_node = TWMSaver_Node(saver);
			JLTUNIT_ASSERT(s_node != WM_STORAGE_INVALID_NODE);
			
			/* Deletes an instance of TWMSaver */
			TWMSaver_TidySave(saver);
			istorage = TWMStorage_Lock(storage);
			JLTUNIT_ASSERT(istorage->fEditParam.fProgressState == WM_STORAGE_STATE_NEUTRAL);
			TWMStorage_Unlock(storage);
			
			JUTUtil_CheckSaveMIDlet_U_STORAGE_003(storage);
			
			/* delete node */
			SLIM_ASSERT(JUTUtil_FileSize(1, WM_STORAGE_FILE_TYPE_WDF) >= 0);
			SLIM_ASSERT(JUTUtil_FileSize(1, WM_STORAGE_FILE_TYPE_PACKAGE) >= 0);
			SLIM_ASSERT(JUTUtil_FileSize(1, WM_STORAGE_FILE_TYPE_APPUSR) >= 0);
			SLIM_ASSERT(JUTUtil_FileSize(1, WM_STORAGE_FILE_TYPE_APPMAD) >= 0);
			SLIM_ASSERT(JUTUtil_FileSize(1, WM_STORAGE_FILE_TYPE_PREF_DATA) >= 0);/* ==500 ?*/
			
			node = TWMStorage_Find(storage, SLIM_T("Sample"), SLIM_T("ACCESS"), SLIM_T("2.0"));
			JLTUNIT_ASSERT(node != WM_STORAGE_INVALID_NODE);
			do {
				ret = TWMStorage_DeleteNode(storage, node);
			} while (ret == SLIM_E_WOULDBLOCK);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			SLIM_ASSERT(JUTUtil_FileSize(1, WM_STORAGE_FILE_TYPE_WDF) == SLIM_E_NOTFOUND);
			SLIM_ASSERT(JUTUtil_FileSize(1, WM_STORAGE_FILE_TYPE_PACKAGE) == SLIM_E_NOTFOUND);
			SLIM_ASSERT(JUTUtil_FileSize(1, WM_STORAGE_FILE_TYPE_APPUSR) == SLIM_E_NOTFOUND);
			SLIM_ASSERT(JUTUtil_FileSize(1, WM_STORAGE_FILE_TYPE_APPMAD) == SLIM_E_NOTFOUND);
			SLIM_ASSERT(JUTUtil_FileSize(1, WM_STORAGE_FILE_TYPE_PREF_DATA) == SLIM_E_NOTFOUND);
			
			node = TWMStorage_Find(storage, SLIM_T("Sample"), SLIM_T("ACCESS"), SLIM_T("2.0"));
			JLTUNIT_ASSERT(node == WM_STORAGE_INVALID_NODE);
			
			/* Deletes an instance of TWMStorage */
			TWMStorage_Delete(storage);
			
			/* Test Finalize */
			JUTUtil_TWMStorageConfig_ClearConfig(&config);
			JUTUtil_DeleteVolatileAppData(save_param.fAppData);
			JUTUtil_DestroyUserData(user_data);
			
			
			JUTUtil_FileDelete(1, WM_STORAGE_FILE_TYPE_APPCOM);
			JUTUtil_FileDelete(1, WM_STORAGE_FILE_TYPE_TREE);
			JUTUtil_FileDelete(1, WM_STORAGE_FILE_TYPE_FOLDER);
			JUTUtil_FileDelete(1, WM_STORAGE_FILE_TYPE_CHKSUM);
		}
		JLTUNIT_TESTCASE_END;
}

void
JUTCase_AppDataFromNodeID(TJltUnitTest *in_unittest)
{
	JLTUNIT_TESTCASE_START("TWMStorage_AppDataFromNodeID(),from storage");
	{

		TWMStorage storage;
		TWMStorageConfig config;

		TWMAppData	appdata;
		TFixedString work_fixed_str;
		slim_int ret;
		
		/* Creates an instance of TWMStorage */
		storage = WMStorage_New();
		JLTUNIT_ASSERT(storage != slim_nil);
			
		/* Setup */
		JUTUtil_TWMStorageConfig_SetDefaultConfig(&config);
			
		ret = TWMStorage_SetupWithConfig(storage, &config);
		JLTUNIT_ASSERT(ret == SLIM_E_OK);

		/*AppDataByNodeID*/

		ret = TWMStorage_AppDataFromNodeID(storage, 9, &appdata);
		JLTUNIT_ASSERT(ret == SLIM_E_OK);

		ret = TWMAppData_SubscriberID(appdata, &work_fixed_str);
		JLTUNIT_ASSERT(TFixedString_EqualCS(work_fixed_str, SLIM_T("9876543210")) == slim_true);

		JUTUtil_TWMStorageConfig_ClearConfig(&config);
		TWMStorage_Delete(storage);
	}
	JLTUNIT_TESTCASE_END;
}

void
JUTCase_Update_NewWidgetUseInheritPreference(TJltUnitTest *in_unittest)
{
	JLTUNIT_TESTCASE_START("U_STORAGE_004");/*use preference*/
		{
			TWMStorage storage;
			iTWMStorage *istorage;
			TWMStorageConfig config;
			
			TWMGlobalData global_data;
			TWMStorageNode node;
			TWMStorageNode root;
			TWMSaver saver;
			TWMStorageSaveParam save_param;
			StorageUserData *user_data;
			TWMUserDataProc user_data_proc;
			slim_int ret;
			TWMPref rms;
			
			/* Save Application */
			JUTUtil_SaveApplication(SLIM_T("Sample"));
			
			/* Test Initalize */
			JUTUtil_CreateUserData(&user_data, &user_data_proc);
			
			/* Creates an instance of TWMStorage */
			storage = WMStorage_New();
			JLTUNIT_ASSERT(storage != slim_nil);
			
			/* Setup */
			JUTUtil_TWMStorageConfig_SetDefaultConfig(&config);
			
			ret = TWMStorage_SetupWithConfig(storage, &config);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);

			ret = TWMStorage_Load(storage);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			/* Gets global data */
			ret = TWMStorage_GlobalData(storage, &global_data);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			/* Gets root directry */
			root = TWMStorage_RootDir(storage);
			JLTUNIT_ASSERT(root != WM_STORAGE_INVALID_NODE);
			
			/* Set Pref Data */
			istorage = TWMStorage_Lock(storage);

			ret = TWMGlobalData_CreatePreference(istorage->fGlobalData,1, &rms);

			JLTUNIT_ASSERT(ret == SLIM_E_OK);

			ret = TWMPref_Open(rms, WM_PREF_MODE_WRITE);
			ret = TWMPref_Write(rms, (slim_byte *)&cPreferenceData[0], sizeof(cPreferenceData));
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			ret = TWMPref_Close(rms);

			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			TWMPref_Delete(rms);
			TWMStorage_Unlock(storage);
			
			/* save (inherit Pref) */
			JUTUtil_SetDefaultParam(&save_param, storage, SLIM_T("Sample2"));
			save_param.fInheritPref = slim_true;
			save_param.fUpdatingNode = TWMStorage_Find(storage, SLIM_T("Sample"), SLIM_T("ACCESS"), SLIM_T("1.0"));
			ret = TWMAppData_SetUserDataProc(save_param.fAppData, &user_data_proc, slim_nil);
			SLIM_ASSERT(ret == SLIM_E_OK);
			ret = TWMAppData_SetUserData(save_param.fAppData, (slim_opaque)user_data);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TWMStorage_PrepareSave(storage, &save_param, &saver);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			do {
				ret = TWMSaver_Save(saver);
			} while (ret == SLIM_E_WOULDBLOCK);
			
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			/* Deletes an instance of TWMSaver */
			TWMSaver_TidySave(saver);
			istorage = TWMStorage_Lock(storage);
			JLTUNIT_ASSERT(istorage->fEditParam.fProgressState == WM_STORAGE_STATE_NEUTRAL);
			TWMStorage_Unlock(storage);
			
			JUTUtil_CheckSaveMIDlet_U_STORAGE_004(storage);
			
			/* delete node */
			SLIM_ASSERT(JUTUtil_FileSize(1, WM_STORAGE_FILE_TYPE_WDF) >= 0);
			SLIM_ASSERT(JUTUtil_FileSize(1, WM_STORAGE_FILE_TYPE_PACKAGE) >= 0);
			SLIM_ASSERT(JUTUtil_FileSize(1, WM_STORAGE_FILE_TYPE_APPUSR) >= 0);
			SLIM_ASSERT(JUTUtil_FileSize(1, WM_STORAGE_FILE_TYPE_APPMAD) >= 0);
			SLIM_ASSERT(JUTUtil_FileSize(1, WM_STORAGE_FILE_TYPE_PREF_DATA) == WM_STORAGE_PREFERENCE_SIZE);
			
			node = TWMStorage_Find(storage, SLIM_T("Sample"), SLIM_T("ACCESS"), SLIM_T("2.0"));
			JLTUNIT_ASSERT(node != WM_STORAGE_INVALID_NODE);
			do {
				ret = TWMStorage_DeleteNode(storage, node);
			} while (ret == SLIM_E_WOULDBLOCK);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			SLIM_ASSERT(JUTUtil_FileSize(1, WM_STORAGE_FILE_TYPE_WDF) == SLIM_E_NOTFOUND);
			SLIM_ASSERT(JUTUtil_FileSize(1, WM_STORAGE_FILE_TYPE_PACKAGE) == SLIM_E_NOTFOUND);
			SLIM_ASSERT(JUTUtil_FileSize(1, WM_STORAGE_FILE_TYPE_APPUSR) == SLIM_E_NOTFOUND);
			SLIM_ASSERT(JUTUtil_FileSize(1, WM_STORAGE_FILE_TYPE_APPMAD) == SLIM_E_NOTFOUND);
			SLIM_ASSERT(JUTUtil_FileSize(1, WM_STORAGE_FILE_TYPE_PREF_DATA) == SLIM_E_NOTFOUND);
			
			node = TWMStorage_Find(storage, SLIM_T("Sample"), SLIM_T("ACCESS"), SLIM_T("2.0"));
			JLTUNIT_ASSERT(node == WM_STORAGE_INVALID_NODE);
			
			/* Deletes an instance of TWMStorage */
			TWMStorage_Delete(storage);
			
			/* Test Finalize */
			JUTUtil_TWMStorageConfig_ClearConfig(&config);
			JUTUtil_DeleteVolatileAppData(save_param.fAppData);
			JUTUtil_DestroyUserData(user_data);
			
			
			JUTUtil_FileDelete(1, WM_STORAGE_FILE_TYPE_APPCOM);
			JUTUtil_FileDelete(1, WM_STORAGE_FILE_TYPE_TREE);
			JUTUtil_FileDelete(1, WM_STORAGE_FILE_TYPE_FOLDER);
			JUTUtil_FileDelete(1, WM_STORAGE_FILE_TYPE_CHKSUM);
		}
		JLTUNIT_TESTCASE_END;
}

void
JUTCase_Update_FailRecover(TJltUnitTest *in_unittest)
{
	JLTUNIT_TESTCASE_START("U_STORAGE_008");/*use  recover*/
		{
			TWMStorage storage;
			iTWMStorage *istorage;
			TWMStorageConfig config;
			
			TWMGlobalData global_data;
			TWMStorageNode node;
			TWMStorageNode s_node;
			TWMStorageNode root;
			TWMSaver saver;
			TWMStorageSaveParam save_param;
			StorageUserData *user_data;
			TWMUserDataProc user_data_proc;
			slim_int ret;
			slim_int i;
			
			/* Save Application */
			JUTUtil_SaveApplication(SLIM_T("Sample"));
			
			/* Test Initalize */
			JUTUtil_CreateUserData(&user_data, &user_data_proc);
			
			/* Creates an instance of TWMStorage */
			storage = WMStorage_New();
			JLTUNIT_ASSERT(storage != slim_nil);
			
			/* Setup */
			JUTUtil_TWMStorageConfig_SetDefaultConfig(&config);
			
			
			ret = TWMStorage_SetupWithConfig(storage, &config);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);

			ret = TWMStorage_Load(storage);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			/* Gets global data */
			ret = TWMStorage_GlobalData(storage, &global_data);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			/* Gets root directry */
			root = TWMStorage_RootDir(storage);
			JLTUNIT_ASSERT(root != WM_STORAGE_INVALID_NODE);
			
			/* save */
			JUTUtil_SetDefaultParam(&save_param, storage, SLIM_T("Sample2"));
			save_param.fUpdatingNode = TWMStorage_Find(storage, SLIM_T("Sample"), SLIM_T("ACCESS"), SLIM_T("1.0"));
			ret = TWMAppData_SetUserDataProc(save_param.fAppData, &user_data_proc, slim_nil);
			SLIM_ASSERT(ret == SLIM_E_OK);
			ret = TWMAppData_SetUserData(save_param.fAppData, (slim_opaque)user_data);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TWMStorage_PrepareSave(storage, &save_param, &saver);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			s_node = TWMSaver_Node(saver);
			JLTUNIT_ASSERT(s_node == WM_STORAGE_INVALID_NODE);
			
			for (i = 0; i < 4; i++) {
				ret = TWMSaver_Save(saver);
			}
			JLTUNIT_ASSERT(ret == SLIM_E_WOULDBLOCK);
			
			/* Deletes an instance of TWMSaver */
			TWMSaver_TidySave(saver);
			
			/* Deletes an instance of TWMStorage */
			TWMStorage_Delete(storage);
			
			/* Creates an instance of TWMStorage */
			storage = WMStorage_New();
			JLTUNIT_ASSERT(storage != slim_nil);
			
			/* Setup */
			ret = TWMStorage_SetupWithConfig(storage, &config);
			JLTUNIT_ASSERT(ret == SLIM_WM_E_NEED_RECOVER);
			
			/* Recover */
			ret = TWMStorage_Recover(storage);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			/* test Setup */
			istorage = TWMStorage_Lock(storage);
			JLTUNIT_ASSERT(istorage->fNodeFS != slim_nil);
			JLTUNIT_ASSERT(slim_memcmp(istorage->fBaseDir,config.fBaseDir,slim_strlen(config.fBaseDir)) == 0);
			JLTUNIT_ASSERT(slim_memcmp(istorage->fBasePrefix,config.fBasePrefix,slim_strlen(config.fBasePrefix)) == 0);
			JLTUNIT_ASSERT(istorage->fMaxAppCount == config.fMaxAppCount);
			JLTUNIT_ASSERT(TOpaqueList_Length(&istorage->fAppCommonInfo) == 1);
			JLTUNIT_ASSERT(istorage->fNextSerialID == 2);
			JLTUNIT_ASSERT(TOpaqueList_Length(&istorage->fAppData) == 0);
			JLTUNIT_ASSERT(istorage->fGlobalData == slim_nil);
			TWMStorage_Unlock(storage);
			
			/* Gets global data */
			ret = TWMStorage_GlobalData(storage, &global_data);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			JUTUtil_CheckSaveMIDlet_U_STORAGE_001(storage);
			
			node = TWMStorage_Find(storage, SLIM_T("Sample"), SLIM_T("ACCESS "), SLIM_T("2.0"));
			JLTUNIT_ASSERT(node == WM_STORAGE_INVALID_NODE);
			
			/* delete node */
			node = TWMStorage_Find(storage, SLIM_T("Sample"), SLIM_T("ACCESS"), SLIM_T("1.0"));
			JLTUNIT_ASSERT(node != WM_STORAGE_INVALID_NODE);
			do {
				ret = TWMStorage_DeleteNode(storage, node);
			} while (ret == SLIM_E_WOULDBLOCK);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			/* Deletes an instance of TWMStorage */
			TWMStorage_Delete(storage);
			
			/* Test Finalize */
			JUTUtil_TWMStorageConfig_ClearConfig(&config);
			JUTUtil_DeleteVolatileAppData(save_param.fAppData);
			JUTUtil_DestroyUserData(user_data);
			
			JUTUtil_FileDelete(1, WM_STORAGE_FILE_TYPE_APPCOM);
			JUTUtil_FileDelete(1, WM_STORAGE_FILE_TYPE_TREE);
			JUTUtil_FileDelete(1, WM_STORAGE_FILE_TYPE_FOLDER);
			JUTUtil_FileDelete(1, WM_STORAGE_FILE_TYPE_CHKSUM);
		}
		JLTUNIT_TESTCASE_END;
}

void
JUTCase_Save_WithoutPackage(TJltUnitTest *in_unittest)
{
	JLTUNIT_TESTCASE_START("U_STORAGE_010");/*use appdata_jar, appdata_tidyjar*/
		{
			TWMStorage storage;
			iTWMStorage *istorage;
			TWMStorageConfig config;
		
			TWMGlobalData global_data;
			TWMStorageNode node;
			TWMStorageNode s_node;
			TWMStorageNode root;
			TWMSaver saver;
			TWMStorageSaveParam save_param;
			StorageUserData *user_data;
			TWMUserDataProc user_data_proc;
			slim_int ret;
			slim_vhandle package_h;
			
			/* Test Initalize */
			JUTUtil_CreateUserData(&user_data, &user_data_proc);
			
			/* Creates an instance of TWMStorage */
			storage = WMStorage_New();
			JLTUNIT_ASSERT(storage != slim_nil);
			
			/* Setup */
			JUTUtil_TWMStorageConfig_SetDefaultConfig(&config);
			
			
			ret = TWMStorage_SetupWithConfig(storage, &config);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);

			ret = TWMStorage_Load(storage);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			/* Gets global data */
			ret = TWMStorage_GlobalData(storage, &global_data);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			/* Gets root directry */
			root = TWMStorage_RootDir(storage);
			JLTUNIT_ASSERT(root != WM_STORAGE_INVALID_NODE);
			
			/* save */
			JUTUtil_SetDefaultParam(&save_param, storage, SLIM_T("Sample"));
			ret = TWMAppData_Package(save_param.fAppData, &package_h);
			SLIM_ASSERT(ret >= 0);
			wm_vhandle_free(package_h);
			TWMAppData_TidyPackage(save_param.fAppData);
			ret = TWMAppData_SetUserDataProc(save_param.fAppData, &user_data_proc, slim_nil);
			SLIM_ASSERT(ret == SLIM_E_OK);
			ret = TWMAppData_SetUserData(save_param.fAppData, (slim_opaque)user_data);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TWMStorage_PrepareSave(storage, &save_param, &saver);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			s_node = TWMSaver_Node(saver);
			JLTUNIT_ASSERT(s_node == WM_STORAGE_INVALID_NODE);
			
			do {
				ret = TWMSaver_Save(saver);
			} while (ret == SLIM_E_WOULDBLOCK);
			
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			istorage = TWMStorage_Lock(storage);
			JLTUNIT_ASSERT(istorage->fEditParam.fProgressState == WM_STORAGE_STATE_SAVE_END);
			TWMStorage_Unlock(storage);
			
			s_node = TWMSaver_Node(saver);
			JLTUNIT_ASSERT(s_node != WM_STORAGE_INVALID_NODE);
			
			/* Deletes an instance of TWMSaver */
			TWMSaver_TidySave(saver);
			istorage = TWMStorage_Lock(storage);
			JLTUNIT_ASSERT(istorage->fEditParam.fProgressState == WM_STORAGE_STATE_NEUTRAL);
			TWMStorage_Unlock(storage);
			
			JUTUtil_CheckSaveMIDlet_U_STORAGE_010(storage);
			
			/* delete node */
			SLIM_ASSERT(JUTUtil_FileSize(1, WM_STORAGE_FILE_TYPE_WDF) >= 0);
			SLIM_ASSERT(JUTUtil_FileSize(1, WM_STORAGE_FILE_TYPE_PACKAGE) == SLIM_E_NOTFOUND);
			SLIM_ASSERT(JUTUtil_FileSize(1, WM_STORAGE_FILE_TYPE_APPUSR) >= 0);
			SLIM_ASSERT(JUTUtil_FileSize(1, WM_STORAGE_FILE_TYPE_APPMAD) >= 0);
			SLIM_ASSERT(JUTUtil_FileSize(1, WM_STORAGE_FILE_TYPE_PREF_DATA) >= 0);
			
			node = TWMStorage_Find(storage, SLIM_T("Sample"), SLIM_T("ACCESS"), SLIM_T("1.0"));
			JLTUNIT_ASSERT(node != WM_STORAGE_INVALID_NODE);
			do {
				ret = TWMStorage_DeleteNode(storage, node);
			} while (ret == SLIM_E_WOULDBLOCK);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			SLIM_ASSERT(JUTUtil_FileSize(1, WM_STORAGE_FILE_TYPE_WDF) == SLIM_E_NOTFOUND);
			SLIM_ASSERT(JUTUtil_FileSize(1, WM_STORAGE_FILE_TYPE_PACKAGE) == SLIM_E_NOTFOUND);
			SLIM_ASSERT(JUTUtil_FileSize(1, WM_STORAGE_FILE_TYPE_APPUSR) == SLIM_E_NOTFOUND);
			SLIM_ASSERT(JUTUtil_FileSize(1, WM_STORAGE_FILE_TYPE_APPMAD) == SLIM_E_NOTFOUND);
			SLIM_ASSERT(JUTUtil_FileSize(1, WM_STORAGE_FILE_TYPE_PREF_DATA) == SLIM_E_NOTFOUND);
			
			node = TWMStorage_Find(storage, SLIM_T("Sample"), SLIM_T("ACCESS"), SLIM_T("1.0"));
			JLTUNIT_ASSERT(node == WM_STORAGE_INVALID_NODE);
			
			/* Deletes an instance of TWMStorage */
			TWMStorage_Delete(storage);
			
			/* Test Finalize */
			JUTUtil_TWMStorageConfig_ClearConfig(&config);
			JUTUtil_DeleteVolatileAppData(save_param.fAppData);
			JUTUtil_DestroyUserData(user_data);
			
			JUTUtil_FileDelete(1, WM_STORAGE_FILE_TYPE_APPCOM);
			JUTUtil_FileDelete(1, WM_STORAGE_FILE_TYPE_TREE);
			JUTUtil_FileDelete(1, WM_STORAGE_FILE_TYPE_FOLDER);
			JUTUtil_FileDelete(1, WM_STORAGE_FILE_TYPE_CHKSUM);
		}
		JLTUNIT_TESTCASE_END;
}

void
JUTCase_Update_OldWidgetHasNoWDF(TJltUnitTest *in_unittest)
{
	JLTUNIT_TESTCASE_START("U_STORAGE_011");/*update (old widget has no wdf) */
		{
			TWMStorage storage;
			TWMStorageConfig config;
			
			TWMGlobalData global_data;
			TWMStorageNode node;
			TWMStorageNode root;
			TWMSaver saver;
			TWMStorageSaveParam save_param;
			StorageUserData *user_data;
			TWMUserDataProc user_data_proc;
			slim_int ret;
			
			/* Test Initalize */
			JUTUtil_CreateUserData(&user_data, &user_data_proc);
			
			/* Creates an instance of TWMStorage */
			storage = WMStorage_New();
			JLTUNIT_ASSERT(storage != slim_nil);
			
			/* Setup */
			JUTUtil_TWMStorageConfig_SetDefaultConfig(&config);
			
			ret = TWMStorage_SetupWithConfig(storage, &config);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);

			ret = TWMStorage_Load(storage);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			/* Gets global data */
			ret = TWMStorage_GlobalData(storage, &global_data);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			/* Gets root directry */
			root = TWMStorage_RootDir(storage);
			JLTUNIT_ASSERT(root != WM_STORAGE_INVALID_NODE);
			
			/* save(JAR only) */
			JUTUtil_SetDefaultParam(&save_param, storage, SLIM_T("Sample"));
			TWMAppData_TidyWDF(save_param.fAppData);
			ret = TWMAppData_SetUserDataProc(save_param.fAppData, &user_data_proc, slim_nil);
			SLIM_ASSERT(ret == SLIM_E_OK);
			ret = TWMAppData_SetUserData(save_param.fAppData, (slim_opaque)user_data);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TWMStorage_PrepareSave(storage, &save_param, &saver);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			do {
				ret = TWMSaver_Save(saver);
			} while (ret == SLIM_E_WOULDBLOCK);
			
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			/* Deletes an instance of TWMSaver */
			TWMSaver_TidySave(saver);
			
			/* save */
			JUTUtil_DeleteVolatileAppData(save_param.fAppData);
			JUTUtil_SetDefaultParam(&save_param, storage, SLIM_T("Sample"));
			save_param.fUpdatingNode = TWMStorage_Find(storage, SLIM_T("Sample"), SLIM_T("ACCESS"), SLIM_T("1.0"));
			ret = TWMAppData_SetUserDataProc(save_param.fAppData, &user_data_proc, slim_nil);
			SLIM_ASSERT(ret == SLIM_E_OK);
			ret = TWMAppData_SetUserData(save_param.fAppData, (slim_opaque)user_data);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TWMStorage_PrepareSave(storage, &save_param, &saver);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			do {
				ret = TWMSaver_Save(saver);
			} while (ret == SLIM_E_WOULDBLOCK);
			
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			/* Deletes an instance of TWMSaver */
			TWMSaver_TidySave(saver);
			
			JUTUtil_CheckSaveMIDlet_U_STORAGE_001(storage);
			
			/* delete node */
			SLIM_ASSERT(JUTUtil_FileSize(1, WM_STORAGE_FILE_TYPE_WDF) >= 0);
			SLIM_ASSERT(JUTUtil_FileSize(1, WM_STORAGE_FILE_TYPE_PACKAGE) >= 0);
			SLIM_ASSERT(JUTUtil_FileSize(1, WM_STORAGE_FILE_TYPE_APPUSR) >= 0);
			SLIM_ASSERT(JUTUtil_FileSize(1, WM_STORAGE_FILE_TYPE_APPMAD) >= 0);
			SLIM_ASSERT(JUTUtil_FileSize(1, WM_STORAGE_FILE_TYPE_PREF_DATA) >= 0);
			
			node = TWMStorage_Find(storage, SLIM_T("Sample"), SLIM_T("ACCESS"), SLIM_T("1.0"));
			JLTUNIT_ASSERT(node != WM_STORAGE_INVALID_NODE);
			do {
				ret = TWMStorage_DeleteNode(storage, node);
			} while (ret == SLIM_E_WOULDBLOCK);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			SLIM_ASSERT(JUTUtil_FileSize(1, WM_STORAGE_FILE_TYPE_WDF) == SLIM_E_NOTFOUND);
			SLIM_ASSERT(JUTUtil_FileSize(1, WM_STORAGE_FILE_TYPE_PACKAGE) == SLIM_E_NOTFOUND);
			SLIM_ASSERT(JUTUtil_FileSize(1, WM_STORAGE_FILE_TYPE_APPUSR) == SLIM_E_NOTFOUND);
			SLIM_ASSERT(JUTUtil_FileSize(1, WM_STORAGE_FILE_TYPE_APPMAD) == SLIM_E_NOTFOUND);
			SLIM_ASSERT(JUTUtil_FileSize(1, WM_STORAGE_FILE_TYPE_PREF_DATA) == SLIM_E_NOTFOUND);
			
			node = TWMStorage_Find(storage, SLIM_T("Sample"), SLIM_T("ACCESS"), SLIM_T("1.0"));
			JLTUNIT_ASSERT(node == WM_STORAGE_INVALID_NODE);
			
			/* Deletes an instance of TWMStorage */
			TWMStorage_Delete(storage);
			
			/* Test Finalize */
			JUTUtil_TWMStorageConfig_ClearConfig(&config);
			JUTUtil_DeleteVolatileAppData(save_param.fAppData);
			JUTUtil_DestroyUserData(user_data);
			
			JUTUtil_FileDelete(1, WM_STORAGE_FILE_TYPE_APPCOM);
			JUTUtil_FileDelete(1, WM_STORAGE_FILE_TYPE_TREE);
			JUTUtil_FileDelete(1, WM_STORAGE_FILE_TYPE_FOLDER);
			JUTUtil_FileDelete(1, WM_STORAGE_FILE_TYPE_CHKSUM);
		}
		JLTUNIT_TESTCASE_END;
}

void
JUTCase_Update_OldWidgetHasNoPackage(TJltUnitTest *in_unittest)
{
	JLTUNIT_TESTCASE_START("U_STORAGE_012");/*save(ADF only) */
		{
			TWMStorage storage;
			TWMStorageConfig config;
		
			TWMGlobalData global_data;
			TWMStorageNode node;
			TWMStorageNode root;
			TWMSaver saver;
			TWMStorageSaveParam save_param;
			StorageUserData *user_data;
			TWMUserDataProc user_data_proc;
			slim_int ret;
			slim_vhandle package_h;
			
			/* Test Initalize */
			JUTUtil_CreateUserData(&user_data, &user_data_proc);
			
			/* Creates an instance of TWMStorage */
			storage = WMStorage_New();
			JLTUNIT_ASSERT(storage != slim_nil);
			
			/* Setup */
			JUTUtil_TWMStorageConfig_SetDefaultConfig(&config);
			
			ret = TWMStorage_SetupWithConfig(storage, &config);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);

			ret = TWMStorage_Load(storage);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			/* Gets global data */
			ret = TWMStorage_GlobalData(storage, &global_data);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			/* Gets root directry */
			root = TWMStorage_RootDir(storage);
			JLTUNIT_ASSERT(root != WM_STORAGE_INVALID_NODE);
			
			/* save(WDF only) */
			JUTUtil_SetDefaultParam(&save_param, storage, SLIM_T("Sample"));
			ret = TWMAppData_Package(save_param.fAppData, &package_h);
			SLIM_ASSERT(ret >= 0);
			wm_vhandle_free(package_h);
			TWMAppData_TidyPackage(save_param.fAppData);
			ret = TWMAppData_SetUserDataProc(save_param.fAppData, &user_data_proc, slim_nil);
			SLIM_ASSERT(ret == SLIM_E_OK);
			ret = TWMAppData_SetUserData(save_param.fAppData, (slim_opaque)user_data);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TWMStorage_PrepareSave(storage, &save_param, &saver);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			do {
				ret = TWMSaver_Save(saver);
			} while (ret == SLIM_E_WOULDBLOCK);
			
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			/* Deletes an instance of TWMSaver */
			TWMSaver_TidySave(saver);
			
			/* save */
			JUTUtil_DeleteVolatileAppData(save_param.fAppData);
			JUTUtil_SetDefaultParam(&save_param, storage, SLIM_T("Sample"));
			save_param.fUpdatingNode = TWMStorage_Find(storage, SLIM_T("Sample"), SLIM_T("ACCESS"), SLIM_T("1.0"));
			ret = TWMAppData_SetUserDataProc(save_param.fAppData, &user_data_proc, slim_nil);
			SLIM_ASSERT(ret == SLIM_E_OK);
			ret = TWMAppData_SetUserData(save_param.fAppData, (slim_opaque)user_data);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TWMStorage_PrepareSave(storage, &save_param, &saver);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			do {
				ret = TWMSaver_Save(saver);
			} while (ret == SLIM_E_WOULDBLOCK);
			
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			/* Deletes an instance of TWMSaver */
			TWMSaver_TidySave(saver);
			
			JUTUtil_CheckSaveMIDlet_U_STORAGE_001(storage);
			
			/* delete node */
			SLIM_ASSERT(JUTUtil_FileSize(1, WM_STORAGE_FILE_TYPE_WDF) >= 0);
			SLIM_ASSERT(JUTUtil_FileSize(1, WM_STORAGE_FILE_TYPE_PACKAGE) >= 0);
			SLIM_ASSERT(JUTUtil_FileSize(1, WM_STORAGE_FILE_TYPE_APPUSR) >= 0);
			SLIM_ASSERT(JUTUtil_FileSize(1, WM_STORAGE_FILE_TYPE_APPMAD) >= 0);
			SLIM_ASSERT(JUTUtil_FileSize(1, WM_STORAGE_FILE_TYPE_PREF_DATA) >= 0);
			
			node = TWMStorage_Find(storage, SLIM_T("Sample"), SLIM_T("ACCESS"), SLIM_T("1.0"));
			JLTUNIT_ASSERT(node != WM_STORAGE_INVALID_NODE);
			do {
				ret = TWMStorage_DeleteNode(storage, node);
			} while (ret == SLIM_E_WOULDBLOCK);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			SLIM_ASSERT(JUTUtil_FileSize(1, WM_STORAGE_FILE_TYPE_WDF) == SLIM_E_NOTFOUND);
			SLIM_ASSERT(JUTUtil_FileSize(1, WM_STORAGE_FILE_TYPE_PACKAGE) == SLIM_E_NOTFOUND);
			SLIM_ASSERT(JUTUtil_FileSize(1, WM_STORAGE_FILE_TYPE_APPUSR) == SLIM_E_NOTFOUND);
			SLIM_ASSERT(JUTUtil_FileSize(1, WM_STORAGE_FILE_TYPE_APPMAD) == SLIM_E_NOTFOUND);
			SLIM_ASSERT(JUTUtil_FileSize(1, WM_STORAGE_FILE_TYPE_PREF_DATA) == SLIM_E_NOTFOUND);
			
			node = TWMStorage_Find(storage, SLIM_T("Sample"), SLIM_T("ACCESS"), SLIM_T("1.0"));
			JLTUNIT_ASSERT(node == WM_STORAGE_INVALID_NODE);
			
			/* Deletes an instance of TWMStorage */
			TWMStorage_Delete(storage);
			
			/* Test Finalize */
			JUTUtil_TWMStorageConfig_ClearConfig(&config);
			JUTUtil_DeleteVolatileAppData(save_param.fAppData);
			JUTUtil_DestroyUserData(user_data);
			
			JUTUtil_FileDelete(1, WM_STORAGE_FILE_TYPE_APPCOM);
			JUTUtil_FileDelete(1, WM_STORAGE_FILE_TYPE_TREE);
			JUTUtil_FileDelete(1, WM_STORAGE_FILE_TYPE_FOLDER);
			JUTUtil_FileDelete(1, WM_STORAGE_FILE_TYPE_CHKSUM);
		}
		JLTUNIT_TESTCASE_END;
}

void
JUTCase_AbortSave(TJltUnitTest *in_unittest)
{
		JLTUNIT_TESTCASE_START("U_STORAGE_002");/*Abort save*/
		{
			TWMStorage storage;
			iTWMStorage *istorage;
			TWMStorageConfig config;
			TWMGlobalData global_data;
			TWMStorageNode s_node;
			TWMStorageNode root;
			TWMSaver saver;
			TWMStorageSaveParam save_param;
			StorageUserData *user_data;
			TWMUserDataProc user_data_proc;
			slim_int ret;
			
			/* Test Initalize */
			JUTUtil_CreateUserData(&user_data, &user_data_proc);
			
			/* Creates an instance of TWMStorage */
			storage = WMStorage_New();
			JLTUNIT_ASSERT(storage != slim_nil);
			
			/* Setup */
			JUTUtil_TWMStorageConfig_SetDefaultConfig(&config);
	
			ret = TWMStorage_SetupWithConfig(storage, &config);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);

			ret = TWMStorage_Load(storage);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			/* Gets global data */
			ret = TWMStorage_GlobalData(storage, &global_data);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			/* Gets root directry */
			root = TWMStorage_RootDir(storage);
			JLTUNIT_ASSERT(root != WM_STORAGE_INVALID_NODE);
			
			/* save */
			JUTUtil_SetDefaultParam(&save_param, storage, SLIM_T("Sample"));
			ret = TWMAppData_SetUserDataProc(save_param.fAppData, &user_data_proc, slim_nil);
			SLIM_ASSERT(ret == SLIM_E_OK);
			ret = TWMAppData_SetUserData(save_param.fAppData, (slim_opaque)user_data);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TWMStorage_PrepareSave(storage, &save_param, &saver);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			s_node = TWMSaver_Node(saver);
			JLTUNIT_ASSERT(s_node == WM_STORAGE_INVALID_NODE);
			
			ret = TWMSaver_Save(saver);
			JLTUNIT_ASSERT(ret == SLIM_E_WOULDBLOCK);
			
			s_node = TWMSaver_Node(saver);
			JLTUNIT_ASSERT(s_node == WM_STORAGE_INVALID_NODE);
			
			/* Deletes an instance of TWMSaver */
			TWMSaver_AbortSave(saver);
			
			s_node = TWMSaver_Node(saver);
			JLTUNIT_ASSERT(s_node == WM_STORAGE_INVALID_NODE);
			
			TWMSaver_TidySave(saver);
			istorage = TWMStorage_Lock(storage);
			JLTUNIT_ASSERT(istorage->fEditParam.fProgressState == WM_STORAGE_STATE_NEUTRAL);
			TWMStorage_Unlock(storage);
			
			JUTUtil_CheckSaveMIDlet_U_STORAGE_002(storage);
			
			SLIM_ASSERT(JUTUtil_FileSize(1, WM_STORAGE_FILE_TYPE_WDF) == SLIM_E_NOTFOUND);
			SLIM_ASSERT(JUTUtil_FileSize(1, WM_STORAGE_FILE_TYPE_PACKAGE) == SLIM_E_NOTFOUND);
			SLIM_ASSERT(JUTUtil_FileSize(1, WM_STORAGE_FILE_TYPE_APPUSR) == SLIM_E_NOTFOUND);
			SLIM_ASSERT(JUTUtil_FileSize(1, WM_STORAGE_FILE_TYPE_APPMAD) == SLIM_E_NOTFOUND);
			SLIM_ASSERT(JUTUtil_FileSize(1, WM_STORAGE_FILE_TYPE_PREF_DATA) == SLIM_E_NOTFOUND);
			
			/* Deletes an instance of TWMStorage */
			TWMStorage_Delete(storage);
			
			/* Test Finalize */
			JUTUtil_TWMStorageConfig_ClearConfig(&config);
			JUTUtil_DeleteVolatileAppData(save_param.fAppData);
			JUTUtil_DestroyUserData(user_data);
			
			JUTUtil_FileDelete(1, WM_STORAGE_FILE_TYPE_TREE);
			JUTUtil_FileDelete(1, WM_STORAGE_FILE_TYPE_FOLDER);
		}
		JLTUNIT_TESTCASE_END;
}

/* Test Suite Functions */
void
JUTSuite_TWMStorage(TJltUnitTest *in_unittest)
{
	JLTUNIT_TESTSUITE_START;
	{
		JUTUtil_DeleteStorageFile();
		
		JUTCase_AppDataFromNodeID(in_unittest);
		
		JUTCase_Save_Normal(in_unittest);

		JUTCase_Save_WithoutPackage(in_unittest);

		JUTCase_AbortSave(in_unittest);
		
		JUTCase_Update_Normal(in_unittest);

		JUTCase_Update_NewWidgetUseInheritPreference(in_unittest);

		JUTCase_Update_FailRecover(in_unittest);

		JUTCase_Update_OldWidgetHasNoWDF(in_unittest);
		
		JUTCase_Update_OldWidgetHasNoPackage(in_unittest);	

	}

	JLTUNIT_TESTSUITE_END;
}
			

/* Test item registration of WMStorage */
void
wmstorage_register_test_items(TJltUnitTest *in_unittest)
{
	slim_bool ret;
	
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "WMStorage", "JUTSuite_TWMStorage",
		JLTUNIT_TEST_EXECUTION_TYPE_MIN, JUTSuite_TWMStorage);
	SLIM_ASSERT(ret);
}

#endif /* FS_TEST */
