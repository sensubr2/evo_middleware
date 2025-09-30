#ifndef XSI_WL_H
#define XSI_WL_H

#define _XSI_WL_MODULE  48

#define CSTATUS_XSI_CORE_ERROR 101

#define E_XSI_CORE_ERROR X_ERR_CREATE(_XSI_WL_MODULE,CSTATUS_XSI_CORE_ERROR,"XSI_WL core error")

typedef XSTATUS (XSI_WL_NotifyFunc) (XMSG);

XSTATUS XSI_WL_Init(void);
XSTATUS XSI_WL_Term(void);
XSTATUS XSI_WL_SetChangeNotify (XSI_WL_NotifyFunc *func _in_);
XSTATUS XSI_WL_GetSkyEventInfo(	o_handle	svl_handle,
								int			service_index,
								XUSHORT		event_id,
								XUSHORT		channel_key,
								XTIME*		start_time,
								ext_event_info* ExEventInfo);

#endif

