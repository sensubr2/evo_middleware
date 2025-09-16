#ifndef _rb_config_h_
#define _rb_config_h_

#include "rb_tr_iface.h"

RB_HANDLE XPSchedRB_AddTestConfig(RB_RES_INFO* pInfo);

void XPSchedRB_SetTestConfig(RB_RES_INFO* pInfo);

RB_RES_INFO*  XPSchedRB_GetTestConfig(RB_HANDLE hRB);

void XPSchedRB_RemoveTestConfig(RB_HANDLE hRB);

void XPSchedRB_ClearTestConfig(void);

#endif //_rb_config_h_