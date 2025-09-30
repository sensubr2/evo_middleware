/*
 * libjamtest_util.h
 * Copyright (C) 2007 ACCESS CO.,LTD.
 * All rights are reserved by ACCESS CO.,LTD.,
 * whether the whole or part of the source code
 * including any modifications is concerned.
 *
 * This is an unpublished source code of ACCESS CO.,LTD., and must be
 * treated as confidential material.  The above copyright notice does
 * not evidence any actual or intended publication of this source code.
 */

#ifndef LIBWMTEST_UTIL_H
#define LIBWMTEST_UTIL_H

#ifdef WM_TEST

#include <slim/libcore.h>
#include <slim/package/libwidgetmgr/wm_storage.h>
#include <slim/package/libwidgetmgr/wm_appdata.h>

SLIM_BEGIN_C_LINKAGE

#ifdef LINUX_JVLITE
#define PATHSEP "/"
#else /* LINUX_JVLITE */
#define PATHSEP "\\"
#endif /* LINUX_JVLITE */

#ifdef LINUX_JVLITE
#define LIBWM_DATA_DIR_PATH "/var/opt/alp/data/lib/jvlite/test_data/"
#define LIBWM_WORK_DIR_PATH "/var/opt/alp/data/lib/jvlite/test_work/"
#else /* !LINUX_JVLITE */
#ifdef 	WM_PROFILE
#define LIBWM_DATA_DIR_PATH "..\\..\\..\\..\\test\\jltunittest\\libjamtest\\data\\"
#define LIBWM_WORK_DIR_PATH "..\\..\\..\\..\\test\\jltunittest\\libjamtest\\work\\"
#else /* WM_PROFILE */
#define LIBWM_DATA_DIR_PATH "..\\..\\..\\library\\common\\ucm\\unittest\\libwidgetmgrtest\\data\\"
#define LIBWM_WORK_DIR_PATH "..\\..\\..\\library\\common\\ucm\\unittest\\libwidgetmgrtest\\work\\"
#endif /* WM_PROFILE */
#endif /* !LINUX_JVLITE */

#define LIBWM_DATA_DIR_PATH "..\\..\\..\\library\\common\\ucm\\unittest\\libwidgetmgrtest\\data\\"
#define LIBWM_WORK_DIR_PATH "..\\..\\..\\library\\common\\ucm\\unittest\\libwidgetmgrtest\\work\\"

#define STORAGE_PREFIX "WMTest"

#define STORAGE_NAME_FILE_A1_PATH LIBWM_WORK_DIR_PATH STORAGE_PREFIX "cnama1.uni"
#define STORAGE_NAME_FILE_B1_PATH LIBWM_WORK_DIR_PATH STORAGE_PREFIX "cnamb1.uni"
#define STORAGE_NAME_FILE_A2_PATH LIBWM_WORK_DIR_PATH STORAGE_PREFIX "cnama2.uni"
#define STORAGE_NAME_FILE_B2_PATH LIBWM_WORK_DIR_PATH STORAGE_PREFIX "cnamb2.uni"

#define STORAGE_TREE_FILE_A1_PATH LIBWM_WORK_DIR_PATH STORAGE_PREFIX "ctrea1.uni"
#define STORAGE_TREE_FILE_B1_PATH LIBWM_WORK_DIR_PATH STORAGE_PREFIX "ctreb1.uni"
#define STORAGE_TREE_FILE_A2_PATH LIBWM_WORK_DIR_PATH STORAGE_PREFIX "ctrea2.uni"
#define STORAGE_TREE_FILE_B2_PATH LIBWM_WORK_DIR_PATH STORAGE_PREFIX "ctreb2.uni"

#define STORAGE_CAPI_FILE_A1_PATH LIBWM_WORK_DIR_PATH STORAGE_PREFIX "capia1.uni"
#define STORAGE_CAPI_FILE_B1_PATH LIBWM_WORK_DIR_PATH STORAGE_PREFIX "capib1.uni"
#define STORAGE_CAPI_FILE_A2_PATH LIBWM_WORK_DIR_PATH STORAGE_PREFIX "capia2.uni"
#define STORAGE_CAPI_FILE_B2_PATH LIBWM_WORK_DIR_PATH STORAGE_PREFIX "capib2.uni"

#define STORAGE_CCST_FILE_A1_PATH LIBWM_WORK_DIR_PATH STORAGE_PREFIX "ccsta1.uni"
#define STORAGE_CCST_FILE_B1_PATH LIBWM_WORK_DIR_PATH STORAGE_PREFIX "ccstb1.uni"
#define STORAGE_CCST_FILE_A2_PATH LIBWM_WORK_DIR_PATH STORAGE_PREFIX "ccsta2.uni"
#define STORAGE_CCST_FILE_B2_PATH LIBWM_WORK_DIR_PATH STORAGE_PREFIX "ccstb2.uni"

#define STORAGE_SUM_FILE_A1_PATH LIBWM_WORK_DIR_PATH STORAGE_PREFIX "csuma1.uni"
#define STORAGE_SUM_FILE_B1_PATH LIBWM_WORK_DIR_PATH STORAGE_PREFIX "csumb1.uni"
#define STORAGE_SUM_FILE_A2_PATH LIBWM_WORK_DIR_PATH STORAGE_PREFIX "csuma2.uni"
#define STORAGE_SUM_FILE_B2_PATH LIBWM_WORK_DIR_PATH STORAGE_PREFIX "csumb2.uni"

#define STORAGE_MPRE_FILE_A1_PATH LIBWM_WORK_DIR_PATH STORAGE_PREFIX "mprea1.uni"
#define STORAGE_MPRE_FILE_B1_PATH LIBWM_WORK_DIR_PATH STORAGE_PREFIX "mpreb1.uni"
#define STORAGE_MPRE_FILE_A2_PATH LIBWM_WORK_DIR_PATH STORAGE_PREFIX "mprea2.uni"
#define STORAGE_MPRE_FILE_B2_PATH LIBWM_WORK_DIR_PATH STORAGE_PREFIX "mpreb2.uni"


WM_PROTECTED void JUTUtil_DeleteFile(slim_char *in_filename);
WM_PROTECTED slim_int JUTUtil_ReadFile(slim_char *in_file_name, slim_byte **out_buf);
WM_PROTECTED void JUTUtil_DeleteStorageFile(void);


WM_PROTECTED void JUTUtil_SetDefaultSaveParam(TWMStorageSaveParam *out_param, TWMStorage in_storage, TWMAppData in_appdata);
WM_PROTECTED void JUTUtil_TWMStorageConfig_SetDefaultConfig(TWMStorageConfig *inout_config);
WM_PROTECTED void JUTUtil_TWMStorageConfig_ClearConfig(TWMStorageConfig *inout_config);
WM_PROTECTED TWMAppData JUTUtil_CreateVolatileAppDataFromFile(slim_char *in_url, slim_char *in_adf_file, slim_char *in_jar_file);
WM_PROTECTED void JUTUtil_DeleteVolatileAppData(TWMAppData in_appdata);


/* Function Group IDs */
enum {
  WM_FG_PHONE_CALL = 0,
  WM_FG_CALL_CONTROL,
  WM_FG_NET_ACCESS,
  WM_FG_LOWLEVEL_NET_ACCESS,
  WM_FG_MESSAGING,
  WM_FG_RESTRICTED_MESSAGING,
  WM_FG_APPLICATION_AUTO_INVOCATION,
  WM_FG_LOCAL_CONNECTIVITY,
  WM_FG_AUTHENTICATION,
  WM_FG_MULTIMEDIA_RECORDING,
  WM_FG_READ_USER_DATA_ACCESS,
  WM_FG_WRITE_USER_DATA_ACCESS,
  WM_FG_SMART_CARD_COMMUNICATION,
  WM_FG_LOCATION,
  WM_FG_LANDMARK
};

SLIM_END_C_LINKAGE

#endif /* WM_TEST */

#endif /* LIBWMTEST_UTIL_H */
