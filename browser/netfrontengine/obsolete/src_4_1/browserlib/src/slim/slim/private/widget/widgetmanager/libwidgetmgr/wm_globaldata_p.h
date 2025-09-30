/*
 * wm_globaldata_p.h
 * Copyright (C) 2006 ACCESS Co.,Ltd.
 * All rights are reserved by ACCESS CO.,LTD.,
 * whether the whole or part of the source code
 * including any modifications is concerned.
 *
 * This is an unpublished source code of Access Co., Ltd., and must be
 * treated as confidential material.  The above copyright notice does
 * not evidence any actual or intended publication of this source code.
 */

#if !defined WM_GLOBALDATA_P_H
#define WM_GLOBALDATA_P_H

#include <slim/widget/widgetmanager/libwidgetmgr/wm_globaldata.h>
#include <slim/private/widget/widgetmanager/libwidgetmgr/wm_storage_p.h>

SLIM_BEGIN_C_LINKAGE

#define TWMGlobalData_Lock(h) ((iTWMGlobalData *)wm_handle_lock((slim_handle)(h)))
#define TWMGlobalData_Unlock(h) (wm_handle_unlock((slim_handle)(h)))
#define TWMGlobalData_Locate(h) ((iTWMGlobalData *)wm_handle_locate((slim_handle)(h)))
#define TWMGlobalData_Unlocate(h) (wm_handle_unlocate((slim_handle)(h)))
#define TWMPref_Lock(h) ((iTWMPref *)wm_handle_lock((slim_handle)(h)))
#define TWMPref_Unlock(h) (wm_handle_unlock((slim_handle)(h)))
#define TWMPref_Locate(h) ((iTWMPref *)wm_handle_locate((slim_handle)(h)))
#define TWMPref_Unlocate(h) (wm_handle_unlocate((slim_handle)(h)))

/* User data state values */
enum {
	WM_GLOUSR_DATA_STATE_UNSET,
	WM_GLOUSR_DATA_STATE_SET
};

/* TWMGlobalUserDataClass class */
struct TWMGlobalUserDataClass_ {
	slim_opaque fContext;
	TWMGlobalUserDataProc fProc;
};
typedef struct TWMGlobalUserDataClass_ TWMGlobalUserDataClass;

/* TWMPrefInfo */
struct TWMPrefInfo_ {
	slim_int fNodeID;
	slim_int fSize;
};
typedef struct TWMPrefInfo_ TWMPrefInfo;

/* TWMPref class */
struct iTWMPref_ {
	TWMStorage fStorage;
	TWMGlobalData fGlobalData;
	TWMStoragePrefCookie *fCookie;
	TWMPrefInfo *fPrefInfo;
	slim_byte *fPrefData;
	slim_int fPrefDataSize;
	slim_int fPrefState;
	slim_int fOpenType;
	slim_int fPrefOldDataSize;
};


/* TWMDateInfo class */
struct TWMDateInfo_ {
	slim_int fNodeID;
	slim_time fTime[WM_DATEINFO_TYPES];
};
typedef struct TWMDateInfo_ TWMDateInfo;


/* TWMPrefOpen */
struct TWMPrefOpen_ {
	slim_int fNodeID;
	TWMPref fPref;
};
typedef struct TWMPrefOpen_ TWMPrefOpen;


/* TWMGlobalData class */
struct iTWMGlobalData_ {
	TWMStorage fStorage;
	TWMGlobalUserDataClass *fUserDataClass;
	slim_opaque fUserData;
	slim_int fUserDataState;
	TOpaqueList fDateInfoList;
	
	TOpaqueList fPrefList;
	TOpaqueList fPrefInfoList;
};
typedef struct iTWMGlobalData_ iTWMGlobalData;

/* Protected API */
WM_PROTECTED TWMGlobalData WMGlobalData_New(TWMStorage in_storage);
WM_PROTECTED void TWMGlobalData_Delete(TWMGlobalData self);

WM_PROTECTED slim_int TWMGlobalData_Serialize(TWMGlobalData self, slim_int in_file_type, slim_byte *out_buff, slim_int in_buff_len);
WM_PROTECTED slim_int TWMGlobalData_Deserialize(TWMGlobalData self, slim_int in_file_type, slim_byte *in_data, slim_int in_data_len);
WM_PROTECTED slim_int TWMGlobalData_AddPref(TWMGlobalData self, slim_int in_node_id, slim_int in_size);
WM_PROTECTED void TWMGlobalData_RemovePref(TWMGlobalData self, slim_int in_node_id);
WM_PROTECTED slim_int TWMGlobalData_PrefDataSize(TWMGlobalData self, slim_int in_node_id);

slim_int TWMGlobalData_DateInfoList_Set(TWMGlobalData self, slim_int in_node_id, slim_int in_type, slim_time *in_time);

SLIM_END_C_LINKAGE

#endif /* !WM_GLOBALDATA_P_H */
