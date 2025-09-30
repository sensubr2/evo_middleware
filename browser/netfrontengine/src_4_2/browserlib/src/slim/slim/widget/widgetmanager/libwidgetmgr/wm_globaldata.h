/*
 * wm_globaldata.h
 * Copyright (C) 2006 ACCESS Co.,Ltd.
 * All rights are reserved by ACCESS CO.,LTD.,
 * whether the whole or part of the source code
 * including any modifications is concerned.
 *
 * This is an unpublished source code of Access Co., Ltd., and must be
 * treated as confidential material.  The above copyright notice does
 * not evidence any actual or intended publication of this source code.
 */

#if !defined WM_GLOBALDATA_H
#define WM_GLOBALDATA_H

#include <slim/widget/widgetmanager/libwidgetmgr/wm.h>

SLIM_BEGIN_C_LINKAGE

/* define  */
#define WM_DATEINFO_TYPES (3)

/* time type */
enum {
	WM_DATEINFO_TYPE_CREATE,
	WM_DATEINFO_TYPE_UPDATE,
	WM_DATEINFO_TYPE_EXEC
};

/* preference open type */
enum {
	WM_PREF_MODE_READ,
	WM_PREF_MODE_WRITE
};

/* call back */
typedef slim_int (*WMGlobalUserDataSerializeProc)(slim_opaque in_context, slim_opaque in_user_data, slim_byte *out_buf, slim_int in_buf_size);
typedef slim_int (*WMGlobalUserDataDeserializeProc)(slim_opaque in_context, slim_opaque *out_user_data, slim_byte *in_serial_data, slim_int in_serial_data_size);
typedef void (*WMGlobalUserDataDeleteProc)(slim_opaque in_context, slim_opaque in_user_data);


/* TWMGlobalUserDataProc class */
struct TWMGlobalUserDataProc_ {
	WMGlobalUserDataSerializeProc fSerializeProc;
	WMGlobalUserDataDeserializeProc fDeserializeProc;
	WMGlobalUserDataDeleteProc fDeleteProc;
};
typedef struct TWMGlobalUserDataProc_ TWMGlobalUserDataProc;

typedef struct iTWMPref_ iTWMPref;
typedef  iTWMPref **TWMPref;


/* class handles */
typedef struct iTWMGlobalData_ **TWMGlobalData;

/* APIs */
WM_API slim_int TWMGlobalData_CreatePreference(TWMGlobalData self, slim_int in_node_id, TWMPref *out_rms);
WM_API slim_int TWMPref_Size(TWMPref self);
WM_API slim_int TWMPref_Open(TWMPref self, slim_int in_type);
WM_API slim_int TWMPref_Read(TWMPref self, slim_byte *out_buff, slim_int in_buff_size);
WM_API slim_int TWMPref_Write(TWMPref self, slim_byte *in_data, slim_int in_data_size);
WM_API slim_int TWMPref_Close(TWMPref self);
WM_API slim_int TWMPref_Rollback(TWMPref self);
WM_API void TWMPref_Delete(TWMPref self);
WM_API void TWMGlobalData_Delete(TWMGlobalData self);

WM_API slim_int TWMGlobalData_DateInfo(TWMGlobalData self, slim_int in_node_id, slim_int in_type, slim_time *out_time);
WM_API slim_int TWMGlobalData_SetDateInfo(TWMGlobalData self, slim_int in_node_id, slim_int in_type, slim_time *in_time);
WM_API slim_int TWMGlobalData_SetUserDataProc(TWMGlobalData self, TWMGlobalUserDataProc *in_user_data_class, slim_opaque in_context);
WM_API slim_int TWMGlobalData_SetUserData(TWMGlobalData self, slim_opaque in_user_data);
WM_API slim_int TWMGlobalData_LoadUserData(TWMGlobalData self);
WM_API slim_opaque TWMGlobalData_UserData(TWMGlobalData self);

WM_API slim_int TWMGlobalData_Reload(TWMGlobalData self);

SLIM_END_C_LINKAGE

#endif /* !WM_GLOBALDATA_H */
