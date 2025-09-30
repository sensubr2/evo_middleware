/*
 * wm_globaldata_test.c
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

#include <slim/private/libwidgetmgr/wm_globaldata_p.h> 


#define STORAGE_MGBL_FILE_1_PATH LIBWM_WORK_DIR_PATH STORAGE_PREFIX "mgbl1.usr"
#define STORAGE_MGBL_FILE_2_PATH LIBWM_WORK_DIR_PATH STORAGE_PREFIX "mgbl2.usr"
#define STORAGE_PREF_FILE_2_PATH LIBWM_WORK_DIR_PATH STORAGE_PREFIX "00012.pre"

#define WM_USER_DATA SLIM_T("User Data")
#define WM_PREF_WRITE_DATA SLIM_T("Write Preference")
#define WM_PREF_WRITE_DATA_SIZE slim_strlen(WM_PREF_WRITE_DATA)
#define WM_PREF_WRITE_DATA2 SLIM_T("Write Preference 2")
#define WM_PREF_WRITE_DATA2_SIZE slim_strlen(WM_PREF_WRITE_DATA2)
#define WM_PREF_WRITE_DATA3 SLIM_T("Write Preference Write Preference 2")
#define WM_PREF_WRITE_DATA3_SIZE slim_strlen(WM_PREF_WRITE_DATA3)


enum {
	APP_USER_TYPE_NEWS,
	APP_USER_TYPE_MUSIC,
	APP_USER_TYPE_IMAGE
};


static void
JUTUtil_TWMGlobalData_SetCUSTOM(TWMGlobalData global_data)
{
	iTWMGlobalData *iGlobalData;
	TWMDateInfo *date_info;
	slim_pix pix;

	SLIM_ASSERT(global_data != slim_nil);

	iGlobalData = TWMGlobalData_Lock(global_data);

	date_info = (TWMDateInfo *)wm_memory_alloc(sizeof(TWMDateInfo));
	SLIM_ASSERT(date_info != slim_nil);

	date_info->fNodeID = 1;
	date_info->fTime[WM_DATEINFO_TYPE_CREATE].day = 0201; 
	date_info->fTime[WM_DATEINFO_TYPE_CREATE].msec =  1757;
	date_info->fTime[WM_DATEINFO_TYPE_UPDATE].day = 0220; 
	date_info->fTime[WM_DATEINFO_TYPE_UPDATE].msec =  1758;
	date_info->fTime[WM_DATEINFO_TYPE_EXEC].day = 0302; 
	date_info->fTime[WM_DATEINFO_TYPE_EXEC].msec =  1759;

	pix = TOpaqueList_Append(&iGlobalData->fDateInfoList, (slim_opaque)date_info);
	SLIM_ASSERT(pix != slim_pix_nil);
	TWMGlobalData_Unlock(global_data);
}

static slim_int
JUTUtil_WMGlobalUserDataSerializeProc(slim_opaque in_context, slim_opaque in_user_data, slim_byte *out_buf, slim_int in_buf_size)
{
	TString user_data;
	slim_int total_size;
	slim_int offset;
	slim_int len;
	slim_int ret;

	user_data = (TString)in_user_data;
	total_size = 0;
	offset = 0;

	if (out_buf == slim_nil) {
		total_size += WM_UTIL_32BIT_DATA_SIZE;
		total_size += TString_Length(user_data);
		ret = total_size;
	} else {
		len = TString_Length(user_data);
		wmutil_serialized_data(out_buf, &offset, len);
		wmutil_serialized_buffer(out_buf, &offset, (slim_byte *)TString_Lock(user_data), len);
		TString_Unlock(user_data);
		ret = offset;
	}

	return ret;
}

static slim_int
JUTUtil_WMGlobalUserDataDeserializeProc(slim_opaque in_context, slim_opaque *out_user_data, slim_byte *in_serial_data, slim_int in_serial_data_size)
{
	TString user_data;
	slim_int offset;
	slim_int read_size;
	slim_int len;

	len = 0;
	offset = 0;
	read_size = 0;

	len = WM_UTIL_READ_INT32(in_serial_data, read_size);
	offset += WM_UTIL_32BIT_DATA_SIZE;
	user_data = String_NewSS(in_serial_data+offset, len);
	SLIM_ASSERT(user_data);
	*out_user_data = (slim_opaque)user_data;

	return SLIM_E_OK;
}

static void
JUTUtil_WMGlobalUserDataDeleteDataProc(slim_opaque in_context, slim_opaque in_user_data)
{
	TString user_data;

	user_data = (TString)in_user_data;

	TString_Delete(user_data);
}

/*for TWMGlobalData_SetUserDataProc()*/
static void
JUTUtil_Initialize_GlobalUserDataProc(TWMGlobalUserDataProc *in_user_data_proc)
{
	SLIM_ASSERT(in_user_data_proc != slim_nil);

	in_user_data_proc->fSerializeProc = JUTUtil_WMGlobalUserDataSerializeProc;
	in_user_data_proc->fDeserializeProc = JUTUtil_WMGlobalUserDataDeserializeProc;
	in_user_data_proc->fDeleteProc = JUTUtil_WMGlobalUserDataDeleteDataProc;
}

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
		SLIM_T("http://www.example.com/testmidlet.jad"),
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

void
JUTCase_GlobalDataNew(TJltUnitTest *in_unittest)
{
	JLTUNIT_TESTCASE_START("U_GLOBALDATA_001");
		{
			TWMGlobalData global_data;
			TWMStorage storage;
			iTWMGlobalData *iGlobalData;

			/* WMGlobalData New */
			storage = WMStorage_New();
			SLIM_ASSERT(storage != slim_nil);
			global_data = WMGlobalData_New(storage);
			JLTUNIT_ASSERT(global_data != slim_nil);
			iGlobalData = TWMGlobalData_Lock(global_data);
			JLTUNIT_ASSERT(iGlobalData->fStorage == storage);
			JLTUNIT_ASSERT(iGlobalData->fUserDataClass != slim_nil);
			JLTUNIT_ASSERT(iGlobalData->fUserDataClass->fContext == slim_nil);
			JLTUNIT_ASSERT(iGlobalData->fUserDataClass->fProc.fSerializeProc == slim_nil);
			JLTUNIT_ASSERT(iGlobalData->fUserDataClass->fProc.fDeserializeProc == slim_nil);
			JLTUNIT_ASSERT(iGlobalData->fUserDataClass->fProc.fDeleteProc == slim_nil);
			JLTUNIT_ASSERT(iGlobalData->fUserData == slim_nil);
			JLTUNIT_ASSERT(TOpaqueList_Length(&iGlobalData->fDateInfoList) == 0);
			
			
			JLTUNIT_ASSERT(TOpaqueList_Length(&iGlobalData->fPrefList) == 0);
			TWMGlobalData_Unlock(global_data);

			/* Delete */
			TWMGlobalData_Delete(global_data);
			TWMStorage_Delete(storage);
		}
		JLTUNIT_TESTCASE_END;
}

void
JUTCase_DateInfo_Normal(TJltUnitTest *in_unittest)
{
	JLTUNIT_TESTCASE_START("U_GLOBALDATA_Normal");
	{
			TWMStorage storage;
			iTWMStorage *istorage;
			TWMStorageConfig config;
			TWMGlobalData global_data;
			slim_time time;
			slim_int ret;

			storage = WMStorage_New();
			SLIM_ASSERT(storage != slim_nil);

			JUTUtil_TWMStorageConfig_SetDefaultConfig(&config);
			
			ret = TWMStorage_SetupWithConfig(storage, &config);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TWMStorage_Load(storage);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			ret = TWMStorage_GlobalData(storage, &global_data);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			JLTUNIT_ASSERT(global_data != slim_nil);
			istorage = TWMStorage_Lock(storage);
			JLTUNIT_ASSERT(istorage->fGlobalData == global_data);
			TWMStorage_Unlock(storage);
			
			/*set dateinfo*/
			time.day = 123;
			time.msec = 321;
			ret = TWMGlobalData_SetDateInfo(global_data, 1, WM_DATEINFO_TYPE_CREATE, &time);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);

			time.day = 1230;
			time.msec = 3210;
			ret = TWMGlobalData_SetDateInfo(global_data, 2, WM_DATEINFO_TYPE_EXEC, &time);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);

			/*delete storage*/
			TWMStorage_Delete(storage);
			JUTUtil_TWMStorageConfig_ClearConfig(&config);

			/*check start*/
			storage = WMStorage_New();
			SLIM_ASSERT(storage != slim_nil);

			JUTUtil_TWMStorageConfig_SetDefaultConfig(&config);
			
			ret = TWMStorage_SetupWithConfig(storage, &config);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TWMStorage_Load(storage);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			ret = TWMStorage_GlobalData(storage, &global_data);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			JLTUNIT_ASSERT(global_data != slim_nil);
			istorage = TWMStorage_Lock(storage);
			JLTUNIT_ASSERT(istorage->fGlobalData == global_data);
			TWMStorage_Unlock(storage);

			/*check*/
			time.day = 0;
			time.msec = 0;
			ret = TWMGlobalData_DateInfo(global_data, 1, WM_DATEINFO_TYPE_CREATE, &time);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			JLTUNIT_ASSERT(time.day == 123);
			JLTUNIT_ASSERT(time.msec == 321);
			
			time.day = 0;
			time.msec = 0;
			ret = TWMGlobalData_DateInfo(global_data, 2, WM_DATEINFO_TYPE_EXEC, &time);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			JLTUNIT_ASSERT(time.day == 1230);
			JLTUNIT_ASSERT(time.msec == 3210);

			/*delete storage*/
			TWMStorage_Delete(storage);
			JUTUtil_TWMStorageConfig_ClearConfig(&config);

	}
	JLTUNIT_TESTCASE_END;
}
void
JUTCase_DateInfo_Install(TJltUnitTest *in_unittest)
{
	JLTUNIT_TESTCASE_START("U_GLOBALDATA_Install");
	{
			TWMStorage storage;
			iTWMStorage *istorage;
			TWMGlobalData global_data;
			TWMStorageSaveParam save_param;
			TWMSaver saver;
			
			TWMStorageConfig config;
			TWMStorageNode node, s_node;

			slim_time time;
			slim_int ret;
			
			/* Install an widget */
			storage = WMStorage_New();
			SLIM_ASSERT(storage != slim_nil);

			JUTUtil_TWMStorageConfig_SetDefaultConfig(&config);
			
			ret = TWMStorage_SetupWithConfig(storage, &config);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TWMStorage_Load(storage);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			ret = TWMStorage_GlobalData(storage, &global_data);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			JLTUNIT_ASSERT(global_data != slim_nil);
			istorage = TWMStorage_Lock(storage);
			JLTUNIT_ASSERT(istorage->fGlobalData == global_data);
			TWMStorage_Unlock(storage);

			JUTUtil_SetDefaultParam(&save_param, storage, SLIM_T("Sample"));
		
			ret = TWMStorage_PrepareSave(storage, &save_param, &saver);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			s_node = TWMSaver_Node(saver);
			JLTUNIT_ASSERT(s_node == WM_STORAGE_INVALID_NODE);
			
			do {
				ret = TWMSaver_Save(saver);
			} while (ret == SLIM_E_WOULDBLOCK);
			
			JLTUNIT_ASSERT(ret == SLIM_E_OK);

			TWMSaver_TidySave(saver);

			/*check whether dateinfo was set when installing widget*/
			time.day = 0;
			time.msec = 0;
			ret = TWMGlobalData_DateInfo(global_data, 1, WM_DATEINFO_TYPE_CREATE, &time);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			JLTUNIT_ASSERT(time.day != 0);
			JLTUNIT_ASSERT(time.msec != 0);
			
			/*finalize*/
			node = TWMStorage_Find(storage, SLIM_T("Sample"), SLIM_T("ACCESS"), SLIM_T("1.0"));
			JLTUNIT_ASSERT(node != WM_STORAGE_INVALID_NODE);
			do {
				ret = TWMStorage_DeleteNode(storage, node);
			} while (ret == SLIM_E_WOULDBLOCK);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);

			TWMStorage_Delete(storage);
			
			JUTUtil_TWMStorageConfig_ClearConfig(&config);
			JUTUtil_DeleteVolatileAppData(save_param.fAppData);
			
			JUTUtil_DeleteStorageFile();
	}
	JLTUNIT_TESTCASE_END;
}

void
JUTCase_Normal(TJltUnitTest *in_unittest)
{
	JLTUNIT_TESTCASE_START("U_GLOBALDATA_012");
		{
			TWMGlobalData global_data;
			TWMGlobalData GlobalDataWork;
			iTWMGlobalData *iGlobalData;
			iTWMGlobalData *iGlobalDataWork;
			TWMStorage storage;
			TWMStorageConfig config;

			TString strdata;
			TWMGlobalUserDataProc user_data_proc;
	
			TWMDateInfo *date_info_org;
			TWMDateInfo *date_info_cpy;

			TWMPrefInfo *pref_info_org;
			TWMPrefInfo *pref_info_cpy;
			slim_byte *buf;
			TString str1;
			TString str2;
			slim_char *work;
			slim_pix pix;
			slim_pix pixWork;
			slim_time time;
	
			slim_int ret;
			slim_int size;

			/* TWMGlobalData create */
			storage = WMStorage_New();
			SLIM_ASSERT(storage != slim_nil);

			JUTUtil_TWMStorageConfig_SetDefaultConfig(&config);
			ret = TWMStorage_SetupWithConfig(storage, &config);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			global_data = WMGlobalData_New(storage);
			JLTUNIT_ASSERT(global_data != slim_nil);

			/*set fUserDataClass*/
			JUTUtil_Initialize_GlobalUserDataProc(&user_data_proc);
			ret = TWMGlobalData_SetUserDataProc(global_data, &user_data_proc, slim_nil);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);

			/*set usedata*/
			strdata = String_NewCS(WM_USER_DATA);
			ret = TWMGlobalData_SetUserData(global_data,(slim_opaque)strdata);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);

			/*set data info*/
			JUTUtil_TWMGlobalData_SetCUSTOM(global_data);
			ret = TWMGlobalData_DateInfo(global_data, 1, WM_DATEINFO_TYPE_CREATE, &time);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			JLTUNIT_ASSERT(time.day == 0201);
			JLTUNIT_ASSERT(time.msec == 1757);

			time.day = 123;
			time.msec = 321;
			ret = TWMGlobalData_SetDateInfo(global_data, 1, WM_DATEINFO_TYPE_EXEC, &time);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			/*load global userdata*/
			GlobalDataWork = WMGlobalData_New(storage);
			SLIM_ASSERT(GlobalDataWork != slim_nil);

			JUTUtil_Initialize_GlobalUserDataProc(&user_data_proc);
			ret = TWMGlobalData_SetUserDataProc(GlobalDataWork, &user_data_proc, slim_nil);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			ret = TWMGlobalData_LoadUserData(GlobalDataWork);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);

			str1 = (TString)TWMGlobalData_UserData(global_data);
			str2 = (TString)TWMGlobalData_UserData(GlobalDataWork);
			JLTUNIT_ASSERT(TString_EqualTS(str1, str2) != slim_false);
		
			/* Delete */
			TWMGlobalData_Delete(GlobalDataWork);

			/* File type:Custom */
			size = TWMGlobalData_Serialize(global_data,WM_STORAGE_FILE_TYPE_CUSTOM, slim_nil, 0);
			JLTUNIT_ASSERT(size > 0);

			buf = wm_memory_alloc(size);
			SLIM_ASSERT(buf != slim_nil);

			ret = TWMGlobalData_Serialize(global_data,WM_STORAGE_FILE_TYPE_CUSTOM, buf, size);
			JLTUNIT_ASSERT(ret == size);

			GlobalDataWork = WMGlobalData_New(storage);
			SLIM_ASSERT(GlobalDataWork != slim_nil);

			ret = TWMGlobalData_Deserialize(GlobalDataWork,WM_STORAGE_FILE_TYPE_CUSTOM, buf, size);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);

			/* Check Coustom */
			iGlobalData = TWMGlobalData_Lock(global_data);
			iGlobalDataWork = TWMGlobalData_Lock(GlobalDataWork);
			pix = TOpaqueList_First(&iGlobalData->fDateInfoList);
			pixWork = TOpaqueList_First(&iGlobalDataWork->fDateInfoList);
			while (pix != slim_pix_nil) {
				date_info_org = (TWMDateInfo *)TOpaqueList_GetItem(&iGlobalData->fDateInfoList, pix);
				date_info_cpy = (TWMDateInfo *)TOpaqueList_GetItem(&iGlobalDataWork->fDateInfoList, pixWork);

				JLTUNIT_ASSERT(date_info_org->fNodeID == date_info_cpy->fNodeID);
				JLTUNIT_ASSERT(date_info_org->fTime[WM_DATEINFO_TYPE_CREATE].day ==
					date_info_cpy->fTime[WM_DATEINFO_TYPE_CREATE].day);
				JLTUNIT_ASSERT(date_info_org->fTime[WM_DATEINFO_TYPE_CREATE].msec ==
					date_info_cpy->fTime[WM_DATEINFO_TYPE_CREATE].msec);
				JLTUNIT_ASSERT(date_info_org->fTime[WM_DATEINFO_TYPE_UPDATE].day ==
					date_info_cpy->fTime[WM_DATEINFO_TYPE_UPDATE].day);
				JLTUNIT_ASSERT(date_info_org->fTime[WM_DATEINFO_TYPE_UPDATE].msec ==
					date_info_cpy->fTime[WM_DATEINFO_TYPE_UPDATE].msec);
				JLTUNIT_ASSERT(date_info_org->fTime[WM_DATEINFO_TYPE_EXEC].day ==
					date_info_cpy->fTime[WM_DATEINFO_TYPE_EXEC].day);
				JLTUNIT_ASSERT(date_info_org->fTime[WM_DATEINFO_TYPE_EXEC].msec ==
					date_info_cpy->fTime[WM_DATEINFO_TYPE_EXEC].msec);
				TWMGlobalData_Unlock(global_data);
				TWMGlobalData_Unlock(GlobalDataWork);

				pix = TOpaqueList_Next(&iGlobalData->fDateInfoList, pix);
				pixWork = TOpaqueList_Next(&iGlobalDataWork->fDateInfoList, pixWork);
			}

			/* Delete */
			wm_memory_free(buf);
			TWMGlobalData_Delete(GlobalDataWork);

			/* File type:Pref */
			ret = TWMGlobalData_AddPref(global_data, 1, 10);
			SLIM_ASSERT(ret == SLIM_E_OK);
			ret = TWMGlobalData_AddPref(global_data, 2, 100);
			SLIM_ASSERT(ret == SLIM_E_OK);

			size = TWMGlobalData_Serialize(global_data,WM_STORAGE_FILE_TYPE_PREF_INFO, slim_nil, 0);
			JLTUNIT_ASSERT(size > 0);

			buf = wm_memory_alloc(size);
			SLIM_ASSERT(buf != slim_nil);

			ret = TWMGlobalData_Serialize(global_data,WM_STORAGE_FILE_TYPE_PREF_INFO, buf, size);
			JLTUNIT_ASSERT(ret == size);

			GlobalDataWork = WMGlobalData_New(storage);
			SLIM_ASSERT(GlobalDataWork != slim_nil);

			ret = TWMGlobalData_Deserialize(GlobalDataWork,WM_STORAGE_FILE_TYPE_PREF_INFO, buf, size);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);

			/* Check Pref */
			iGlobalData = TWMGlobalData_Lock(global_data);
			iGlobalDataWork = TWMGlobalData_Lock(GlobalDataWork);
			pix = TOpaqueList_First(&iGlobalData->fPrefInfoList);
			pixWork = TOpaqueList_First(&iGlobalDataWork->fPrefInfoList);
			while (pix != slim_pix_nil) {
				pref_info_org = (TWMPrefInfo *)TOpaqueList_GetItem(&iGlobalData->fPrefInfoList, pix);
				pref_info_cpy = (TWMPrefInfo *)TOpaqueList_GetItem(&iGlobalDataWork->fPrefInfoList, pixWork);
				JLTUNIT_ASSERT(pref_info_org->fNodeID == pref_info_cpy->fNodeID);
				JLTUNIT_ASSERT(pref_info_org->fSize == pref_info_cpy->fSize);
				pix = TOpaqueList_Next(&iGlobalData->fPrefInfoList, pix);
				pixWork = TOpaqueList_Next(&iGlobalDataWork->fPrefInfoList, pixWork);
			}
			TWMGlobalData_Unlock(global_data);
			TWMGlobalData_Unlock(GlobalDataWork);

			/* Delete */
			wm_memory_free(buf);
			TWMGlobalData_Delete(GlobalDataWork);

			/* Size Error */
			work = wm_memory_alloc(4);
			SLIM_ASSERT(work != slim_nil);
		
			ret = TWMGlobalData_Serialize(global_data,WM_STORAGE_FILE_TYPE_CUSTOM, work, -1);
			JLTUNIT_ASSERT(ret == SLIM_E_INVAL);
			ret = TWMGlobalData_Serialize(global_data,WM_STORAGE_FILE_TYPE_PREF_INFO, work, -1);
			JLTUNIT_ASSERT(ret == SLIM_E_INVAL);
			wm_memory_free(work);

			/* Delete */
			TWMGlobalData_Delete(global_data);
			TWMStorage_Delete(storage);
			JUTUtil_TWMStorageConfig_ClearConfig(&config);

			JUTUtil_DeleteFile(STORAGE_SUM_FILE_A1_PATH);
			JUTUtil_DeleteFile(STORAGE_SUM_FILE_B1_PATH);
			JUTUtil_DeleteFile(STORAGE_MGBL_FILE_1_PATH);
			JUTUtil_DeleteFile(STORAGE_MGBL_FILE_2_PATH);
		}
		JLTUNIT_TESTCASE_END;
}

void
JUTCase_Pref_AddRemove(in_unittest)
{
	JLTUNIT_TESTCASE_START("U_GLOBALDATA_013");/*addpref, remove pref*/
		{
			TWMGlobalData global_data;
			iTWMGlobalData *iGlobalData;
			TWMStorage storage;
			TWMPrefInfo *pref_info;
			slim_pix pix;
			slim_int ret;

			/* WMGlobalData New */
			storage = WMStorage_New();
			SLIM_ASSERT(storage != slim_nil);
			global_data = WMGlobalData_New(storage);
			JLTUNIT_ASSERT(global_data != slim_nil);

			/* TWMGlobalData_AddPref Normal case */
			ret = TWMGlobalData_AddPref(global_data, 1, 10);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			iGlobalData = TWMGlobalData_Lock(global_data);
			JLTUNIT_ASSERT(TOpaqueList_Length(&iGlobalData->fPrefInfoList) == 1);
			pix = TOpaqueList_First(&iGlobalData->fPrefInfoList);
			pref_info = (TWMPrefInfo *)TOpaqueList_GetItem(&iGlobalData->fPrefInfoList, pix);
			JLTUNIT_ASSERT(pref_info->fNodeID == 1);
			JLTUNIT_ASSERT(pref_info->fSize == 10);
			TWMGlobalData_Unlock(global_data);

			/* Append Pref */
			ret = TWMGlobalData_AddPref(global_data, 2, 20);
			SLIM_ASSERT(ret == SLIM_E_OK);
			iGlobalData = TWMGlobalData_Lock(global_data);
			SLIM_ASSERT(TOpaqueList_Length(&iGlobalData->fPrefInfoList) == 2);
			TWMGlobalData_Unlock(global_data);

			/* TWMGlobalData_RemovePref Normal case */
			TWMGlobalData_RemovePref(global_data, 2);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			iGlobalData = TWMGlobalData_Lock(global_data);
			JLTUNIT_ASSERT(TOpaqueList_Length(&iGlobalData->fPrefInfoList) == 1);
			pix = TOpaqueList_First(&iGlobalData->fPrefInfoList);
			pref_info = (TWMPrefInfo *)TOpaqueList_GetItem(&iGlobalData->fPrefInfoList, pix);
			JLTUNIT_ASSERT(pref_info->fNodeID == 1);
			JLTUNIT_ASSERT(pref_info->fSize == 10);
			TWMGlobalData_Unlock(global_data);

			/* TWMGlobalData_AddPref Argument injustice Node ID error */
			ret = TWMGlobalData_AddPref(global_data, 0, 10);
			JLTUNIT_ASSERT(ret == SLIM_E_INVAL);

			/* TWMGlobalData_AddPref Argument injustice Node Size error */
			ret = TWMGlobalData_AddPref(global_data, 1, -1);
			JLTUNIT_ASSERT(ret == SLIM_E_INVAL);

			/* Delete */
			TWMGlobalData_Delete(global_data);
			TWMStorage_Delete(storage);
		}
		JLTUNIT_TESTCASE_END;
}

void
JUTCase_Pref_Create(TJltUnitTest *in_unittest)
{
	JLTUNIT_TESTCASE_START("U_GLOBALDATA_014");/**/
		{
			TWMGlobalData global_data;
			iTWMPref *ipref;
			TWMStorage storage;

			TWMPref pref1;
			TWMPref pref2;
			slim_int ret;

			/* WMGlobalData New */
			storage = WMStorage_New();
			SLIM_ASSERT(storage != slim_nil);
			global_data = WMGlobalData_New(storage);
			JLTUNIT_ASSERT(global_data != slim_nil);
			
			/*not found*/
			ret = TWMGlobalData_CreatePreference(global_data,  1, &pref1);
			JLTUNIT_ASSERT(ret == SLIM_E_NOTFOUND);

			/* Create Pref */
			ret = TWMGlobalData_AddPref(global_data, 1, 10);
			SLIM_ASSERT(ret == SLIM_E_OK);
			ret = TWMGlobalData_AddPref(global_data, 2, 0);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TWMGlobalData_CreatePreference(global_data, 1, &pref1);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			ipref = TWMPref_Lock(pref1);
			JLTUNIT_ASSERT(ipref->fStorage == storage);
			JLTUNIT_ASSERT(ipref->fPrefInfo->fNodeID == 1);
			JLTUNIT_ASSERT(ipref->fPrefInfo->fSize == 10);
			JLTUNIT_ASSERT(ipref->fCookie->fNodeID == ipref->fPrefInfo->fNodeID);
			JLTUNIT_ASSERT(ipref->fCookie->fStatus.fState == WM_STORAGE_STATE_NEUTRAL);
			TWMPref_Unlock(pref1);

			ret = TWMGlobalData_CreatePreference(global_data, 1, &pref1);
			JLTUNIT_ASSERT(ret == SLIM_WM_E_ILLEGAL_STATE);

			TWMGlobalData_RemovePref(global_data, 2);
			ret = TWMGlobalData_CreatePreference(global_data,  2, &pref2);
			JLTUNIT_ASSERT(ret == SLIM_E_NOTFOUND);
			
			/* Test Finalize */
			TWMPref_Delete(pref1);
	
			TWMGlobalData_Delete(global_data);
			TWMStorage_Delete(storage);
		}
		JLTUNIT_TESTCASE_END;
}

void
JUTCase_Pref_Operation(TJltUnitTest *in_unittest)
{
	JLTUNIT_TESTCASE_START("U_GLOBALDATA_015");
		{
			TWMGlobalData global_data;
			iTWMPref *ipref;
			TWMStorage storage;
			iTWMStorage *istorage;
			TWMStorageSaveParam save_param;
			TWMSaver saver;
			
			TWMStorageConfig config;
			TWMStorageNode node, s_node;
			slim_byte *read_data;
			TWMPref pref;
			slim_int ret;

			/* WMGlobalData New */
			storage = WMStorage_New();
			SLIM_ASSERT(storage != slim_nil);

			JUTUtil_TWMStorageConfig_SetDefaultConfig(&config);
			
			ret = TWMStorage_SetupWithConfig(storage, &config);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TWMStorage_Load(storage);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			/* Gets global data */
			ret = TWMStorage_GlobalData(storage, &global_data);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			JLTUNIT_ASSERT(global_data != slim_nil);
			istorage = TWMStorage_Lock(storage);
			JLTUNIT_ASSERT(istorage->fGlobalData == global_data);
			TWMStorage_Unlock(storage);

			JUTUtil_SetDefaultParam(&save_param, storage, SLIM_T("Sample"));
		
			ret = TWMStorage_PrepareSave(storage, &save_param, &saver);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			s_node = TWMSaver_Node(saver);
			JLTUNIT_ASSERT(s_node == WM_STORAGE_INVALID_NODE);
			
			do {
				ret = TWMSaver_Save(saver);
			} while (ret == SLIM_E_WOULDBLOCK);
			
			JLTUNIT_ASSERT(ret == SLIM_E_OK);

			TWMSaver_TidySave(saver);

			/*create preference*/
			ret = TWMGlobalData_CreatePreference(global_data,  1, &pref);
			SLIM_ASSERT(ret == SLIM_E_OK);
			ret = TWMGlobalData_PrefDataSize(global_data, 1);
			JLTUNIT_ASSERT(ret == 0);

			/* Open Pref file */
			ret = TWMPref_Open(pref, WM_PREF_MODE_WRITE);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			ipref = TWMPref_Lock(pref);
			JLTUNIT_ASSERT(ipref->fOpenType == WM_PREF_MODE_WRITE);
			TWMPref_Unlock(pref);
			
			/* Pref Write */
			ret = TWMPref_Write(pref, (slim_byte *)WM_PREF_WRITE_DATA, WM_PREF_WRITE_DATA_SIZE);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			/* Close Pref File */
			ret = TWMPref_Close(pref);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);

			JUTUtil_ReadFile(STORAGE_PREF_FILE_2_PATH, &read_data);
			JLTUNIT_ASSERT(slim_memcmp(WM_PREF_WRITE_DATA, read_data, WM_PREF_WRITE_DATA_SIZE)==0);
			ipref = TWMPref_Lock(pref);
			JLTUNIT_ASSERT(ipref->fPrefInfo->fSize == WM_PREF_WRITE_DATA_SIZE);
			TWMPref_Unlock(pref);
			ret = TWMGlobalData_PrefDataSize(global_data, 1);
			JLTUNIT_ASSERT(ret == WM_PREF_WRITE_DATA_SIZE);

			/* TWMGlobalData_PrefDataSize(Case:SLIM_E_INVAL) */
			ret = TWMGlobalData_PrefDataSize(global_data, 4);
			JLTUNIT_ASSERT(ret == SLIM_E_NOTFOUND);

			/* Test Finalize */
			wm_memory_free(read_data);
			
			node = TWMStorage_Find(storage, SLIM_T("Sample"), SLIM_T("ACCESS"), SLIM_T("1.0"));
			JLTUNIT_ASSERT(node != WM_STORAGE_INVALID_NODE);
			do {
				ret = TWMStorage_DeleteNode(storage, node);
			} while (ret == SLIM_E_WOULDBLOCK);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);

			/* Deletes an instance of TWMStorage */
			TWMStorage_Delete(storage);
			
			JUTUtil_TWMStorageConfig_ClearConfig(&config);
			JUTUtil_DeleteVolatileAppData(save_param.fAppData);

			JUTUtil_DeleteStorageFile();
		}
		JLTUNIT_TESTCASE_END;
}

/* Test Suite Functions */
void
JUTSuite_TWMGlobalData(TJltUnitTest *in_unittest)
{
	JLTUNIT_TESTSUITE_START;
	{
		JUTUtil_DeleteStorageFile();

		JUTCase_GlobalDataNew(in_unittest);

		JUTCase_Normal(in_unittest);
		
		JUTCase_Pref_AddRemove(in_unittest);
		
		JUTCase_Pref_Create(in_unittest);

		JUTCase_Pref_Operation(in_unittest);

		JUTCase_DateInfo_Normal(in_unittest);

		JUTCase_DateInfo_Install(in_unittest);	
	}
	JLTUNIT_TESTSUITE_END;
}

/* Test item registration of WMGlobalDate */
void
wmglobaldata_register_test_items(TJltUnitTest *in_unittest)
{
	slim_bool ret;
	
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "WMGlobalData", "JUTSuite_TWMGlobalData",
		JLTUNIT_TEST_EXECUTION_TYPE_MIN, JUTSuite_TWMGlobalData);
	SLIM_ASSERT(ret);
}

#endif /* FS_TEST */
