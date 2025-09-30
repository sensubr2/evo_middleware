/*****************************************************************************
*  Copyright (c) 2010  : CISCO
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in CISCO without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name         :
*  Task/Module Name     :
*  File Name            : pvr_util.h
*  Author               :
*  Originated           :
*
*  Description          :
*
******************************************************************************/
#ifndef __INC_PVR_UTIL_H__
#define __INC_PVR_UTIL_H__

/* Made as configurable in Dp_common.cfg using DB_PRESIST_FOLDER_PATH macro the default "/mnt/lnxpart/" */
#define PVR_DB_EXT2_FOLDER_PATH         ((const char *)g_dp_configurations.presist_folder_path)

#define PVR_DB_EXT2_VFX_ID              ("posix")
#ifdef XTVSER_ENABLE_ANDROID_PLATFORM
#define PVR_DB_XTVFS_VFX_ID             ("unix")
#else
#define PVR_DB_XTVFS_VFX_ID             ("xfs://")
#endif
#define PVR_DB_STORAGE_TYPE_RAM                 ("ram")
#define PVR_DB_STORAGE_TYPE_PERSISTENT_EXT2     ("ext2")
#define PVR_DB_STORAGE_TYPE_PERSISTENT_XTVFS    ("xtvfs")
#define PVR_DB_DO_FORCEFUL_MIGRATION            ("true")
#define PVR_DB_NOT_DO_FORCEFUL_MIGRATION        ("false")

#define SIGNUP_DB_STORAGE_TYPE_RAM              ("ram")
#define SIGNUP_DB_STORAGE_TYPE_PERSISTENT_EXT2  ("ext2")
#define SIGNUP_DB_STORAGE_TYPE_PERSISTENT_XTVFS ("xtvfs")

#define UPDATE_XTV_NO                   (0X00000000)
#define UPDATE_XTV_YES                  (0X00000001)

#define PVRDB_CLIENT    "PVRDB"
#define SIGNUPDB_CLIENT "SIGNUPDB"

typedef struct _DBP_SQL_Property
{
    char * prop_str;
    char * format_specifier;
} DBP_SQL_Property;


void PVRUTIL_Init(void);
void PVRUTIL_SetLastProgId(_in_ XULONG program_id);
ULONG PlannerGetID(void);
#ifdef ENABLE_SYNC_AND_GO
void PVRUTIL_SetLastTransId(_in_ XULONG trans_id);
XSTATUS DBP_GetTranscodeTransID(_out_ XULONG *id);
#endif

char *PVRUTIL_GetDBDatatypeStr(PVRDB_SQL_DATATYPE type);
char *PVRUTIL_GetDBDatatypeFormatSpecifier(PVRDB_SQL_DATATYPE type);
extern DP_CONFIGURATIONS g_dp_configurations;
#endif /* __INC_PVR_UTIL_H__ */

