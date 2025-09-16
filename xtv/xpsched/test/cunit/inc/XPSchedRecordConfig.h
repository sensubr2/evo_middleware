#ifndef _rec_config_h_
#define _rec_config_h_

#include "record_tr_iface.h"
#include "XPSchedXCatalogConfig.h"

int XPSchedRecord_AddTestConfig(XCATHANDLE hCatalog,
	XPROGHANDLE hProgram, REC_RES_INFO* pRecInfo);

int XPSchedRecord_RemoveTestConfig(int hRecord);

void XPSchedRecord_ClearTestConfig(void);

#endif //_rec_config_h_