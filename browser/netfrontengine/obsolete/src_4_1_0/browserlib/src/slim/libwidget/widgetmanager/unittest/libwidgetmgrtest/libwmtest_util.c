/*
 * libjamtest_util.c
 * Copyright (C) 2007 ACCESS CO.,LTD.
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
#include <slim/package/libwidgetmgr/wm_appdata.h>
#include <slim/package/libwidgetmgr/wm_globaldata.h>
#include <slim/package/libwidgetmgr/wm_storage.h>

#include "libwmtest_util.h"


/*
static const slim_int cTestDomain1Default[] = {WM_MIDP_IM_ONE_SHOT, WM_MIDP_IM_ONE_SHOT, WM_MIDP_IM_SESSION, WM_MIDP_IM_SESSION};
static const slim_int cTestDomain1Other[] = {WM_MIDP_IM_ONE_SHOT|WM_MIDP_IM_BLANKET|WM_MIDP_IM_SESSION|WM_MIDP_IM_NO, WM_MIDP_IM_ONE_SHOT|WM_MIDP_IM_BLANKET|WM_MIDP_IM_SESSION|WM_MIDP_IM_NO, WM_MIDP_IM_SESSION|WM_MIDP_IM_BLANKET|WM_MIDP_IM_ONE_SHOT|WM_MIDP_IM_NO, WM_MIDP_IM_SESSION|WM_MIDP_IM_BLANKET|WM_MIDP_IM_ONE_SHOT|WM_MIDP_IM_NO};
static const slim_int cTestDomain2Default[] = {WM_MIDP_IM_ONE_SHOT, WM_MIDP_IM_ONE_SHOT, WM_MIDP_IM_ONE_SHOT, WM_MIDP_IM_ONE_SHOT};
static const slim_int cTestDomain2Other[] = {WM_MIDP_IM_ONE_SHOT|WM_MIDP_IM_NO, WM_MIDP_IM_ONE_SHOT|WM_MIDP_IM_NO, WM_MIDP_IM_ONE_SHOT|WM_MIDP_IM_SESSION|WM_MIDP_IM_NO, WM_MIDP_IM_ONE_SHOT|WM_MIDP_IM_SESSION|WM_MIDP_IM_NO};

static const TWMProtectionDomainInfo cTestDomain[] = 
{
	{ (slim_int *)cTestDomain1Default, (slim_int *)cTestDomain1Other, sizeof(cTestDomain1Default) / sizeof(slim_int) },
	{ (slim_int *)cTestDomain2Default, (slim_int *)cTestDomain2Other, sizeof(cTestDomain2Default) / sizeof(slim_int) }
};
*/

/*
 * @brief Delete specified file.
 *
 * @param[in] in_filename  File name
 */
WM_PROTECTED void
JUTUtil_DeleteFile(slim_char *in_filename)
{
	(void)WM_slimFileDeletePeer(in_filename);
}

/*
 * @brief Read whole content of specified file.
 *
 * @param[in]  in_file_name  File name
 * @param[out] out_buf       Variable address malloc'd pointer
 *                           will be stored
 * @return Size of content in bytes
 */
WM_PROTECTED slim_int
JUTUtil_ReadFile(slim_char *in_file_name, slim_byte **out_buf)
{
	slim_int f_desc;
	slim_int f_size;
	slim_int ret;
	slim_int read_size;

	f_size = WM_slimFileExtGetSizePeer(in_file_name);
	*out_buf = wm_memory_alloc(f_size);
	SLIM_ASSERT(*out_buf != slim_nil);

	f_desc = WM_slimFileOpenPeer(in_file_name, SLIM_STREAM_READ);

	read_size = 0;
	do {
		ret = WM_slimFileReadPeer(f_desc, (*out_buf) + read_size, f_size);
		read_size += ret;
	} while (read_size < f_size);

	WM_slimFileClosePeer(f_desc);

	return read_size;
}

/*
 * @brief Delete all system files created by wm library.
 */
WM_PROTECTED void
JUTUtil_DeleteStorageFile(void)
{
	JUTUtil_DeleteFile(STORAGE_CAPI_FILE_A1_PATH);
	JUTUtil_DeleteFile(STORAGE_CAPI_FILE_B1_PATH);
	JUTUtil_DeleteFile(STORAGE_CAPI_FILE_A2_PATH);
	JUTUtil_DeleteFile(STORAGE_CAPI_FILE_B2_PATH);

	JUTUtil_DeleteFile(STORAGE_CCST_FILE_A1_PATH);
	JUTUtil_DeleteFile(STORAGE_CCST_FILE_B1_PATH);
	JUTUtil_DeleteFile(STORAGE_CCST_FILE_A2_PATH);
	JUTUtil_DeleteFile(STORAGE_CCST_FILE_B2_PATH);

	JUTUtil_DeleteFile(STORAGE_TREE_FILE_A1_PATH);
	JUTUtil_DeleteFile(STORAGE_TREE_FILE_B1_PATH);
	JUTUtil_DeleteFile(STORAGE_TREE_FILE_A2_PATH);
	JUTUtil_DeleteFile(STORAGE_TREE_FILE_B2_PATH);

	JUTUtil_DeleteFile(STORAGE_NAME_FILE_A1_PATH);
	JUTUtil_DeleteFile(STORAGE_NAME_FILE_B1_PATH);
	JUTUtil_DeleteFile(STORAGE_NAME_FILE_A2_PATH);
	JUTUtil_DeleteFile(STORAGE_NAME_FILE_B2_PATH);

	JUTUtil_DeleteFile(STORAGE_SUM_FILE_A1_PATH);
	JUTUtil_DeleteFile(STORAGE_SUM_FILE_B1_PATH);
	JUTUtil_DeleteFile(STORAGE_SUM_FILE_A2_PATH);
	JUTUtil_DeleteFile(STORAGE_SUM_FILE_B2_PATH);

	JUTUtil_DeleteFile(STORAGE_MPRE_FILE_A1_PATH);
	JUTUtil_DeleteFile(STORAGE_MPRE_FILE_B1_PATH);
	JUTUtil_DeleteFile(STORAGE_MPRE_FILE_A2_PATH);
	JUTUtil_DeleteFile(STORAGE_MPRE_FILE_B2_PATH);
}




/*
 * @brief Set default SaveParam.
 *
 * @param[out] out_param   Target SaveParam
 * @param[in]  in_storage  Storage
 * @param[in]  in_appdata  AppData to save
 *
 * @return Created AppData instance
 */
WM_PROTECTED void
JUTUtil_SetDefaultSaveParam(TWMStorageSaveParam *out_param,
							TWMStorage in_storage,
							TWMAppData in_appdata)
{
	out_param->fAppData = in_appdata;
	out_param->fFolder = TWMStorage_RootDir(in_storage);
	SLIM_ASSERT(out_param->fFolder != WM_STORAGE_INVALID_NODE);
	out_param->fPosition = WM_STORAGE_INVALID_NODE;
	out_param->fUpdatingNode = WM_STORAGE_INVALID_NODE;
	out_param->fInheritPref = slim_false;
	/*out_param->fInheritRMSSize = 0;
	out_param->fInheritInteractionMode = slim_false;*/
	out_param->fOverwriteInstall = slim_false;
}

/*
 * @brief Setup TWMStorageConfig with default value.
 */
WM_PROTECTED void
JUTUtil_TWMStorageConfig_SetDefaultConfig(TWMStorageConfig *inout_config)
{
	inout_config->fBaseDir = wm_memory_alloc(256);
	SLIM_ASSERT(inout_config->fBaseDir != slim_nil);
	inout_config->fBasePrefix = wm_memory_alloc(256);
	SLIM_ASSERT(inout_config->fBasePrefix != slim_nil);
	
	slim_strcpy(inout_config->fBaseDir, LIBWM_WORK_DIR_PATH);
	slim_strcpy(inout_config->fBasePrefix, STORAGE_PREFIX);
	
	inout_config->fMaxAppCount = 10;
	inout_config->fMaxFolderCount = 10;
	inout_config->fMaxFolderNameLen = 16;
	inout_config->fMaxAppNameLen = 16;
}

/*
 * @brief Finalize TWMStorageConfig.
 */
WM_PROTECTED void
JUTUtil_TWMStorageConfig_ClearConfig(TWMStorageConfig *inout_config)
{
	wm_memory_free(inout_config->fBaseDir);
	wm_memory_free(inout_config->fBasePrefix);
}

/*
 * @brief Read WDF/Package from file and create VolatileAppData with them.
 *
 * @param[in] in_url       WDF URL
 * @param[in] in_adf_file  WDF filename (does not contain directory)
 * @param[in] in_jar_file  Package filename (does not contain directory)
 *
 * @return Created AppData instance
 */
WM_PROTECTED TWMAppData
JUTUtil_CreateVolatileAppDataFromFile(slim_char *in_url,
									  slim_char *in_adf_file,
									  slim_char *in_jar_file)
{
	TWMAppData app_data;
	TURLString adf_url;
	slim_vhandle jar_h;
	slim_byte *buf, *jar_buf;
	slim_int ret, len;

	app_data = WMAppData_New();
	SLIM_ASSERT(app_data != slim_nil);

	adf_url = URLString_NewCS(in_url);
	ret = TWMAppData_SetWDFURL(app_data, adf_url);
	SLIM_ASSERT(ret == SLIM_E_OK);
	TURLString_Delete(adf_url);

	len = JUTUtil_ReadFile(in_adf_file, &buf);
	ret = TWMAppData_SetWDF(app_data, buf, len, SLIM_CHARSET_UTF_8);
	SLIM_ASSERT(ret == SLIM_E_OK);
	wm_memory_free(buf);

	len = JUTUtil_ReadFile(in_jar_file, &buf);
	jar_h = wm_vhandle_alloc(len);
	SLIM_ASSERT(jar_h != slim_nil);
	jar_buf = (slim_byte *)wm_vhandle_lock(jar_h);
	slim_memcpy(jar_buf, buf, len);
	wm_vhandle_unlock(jar_h);
	wm_memory_free(buf);
	ret = TWMAppData_SetPackage(app_data, jar_h, len, SLIM_CHARSET_UTF_8);
	SLIM_ASSERT(ret == SLIM_E_OK);

	return app_data;
}

/*
 * @brief Delete volatile appdata and its Package content.
 *
 * @param[in] in_appdata  VolatileAppData to be deleted
 */
WM_PROTECTED void
JUTUtil_DeleteVolatileAppData(TWMAppData in_appdata)
{
	slim_vhandle jar_h;
	slim_int ret;
	
	ret = TWMAppData_Package(in_appdata, &jar_h);
	if (ret >= 0) {
		wm_vhandle_free(jar_h);
	}
	TWMAppData_TidyPackage(in_appdata);
	TWMAppData_TidyWDF(in_appdata);
	TWMAppData_Delete(in_appdata);
}

#endif /* WM_TEST */
