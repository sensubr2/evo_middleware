#ifndef _xutil_disk_config_h_
#define _xutil_disk_config_h_

#include "xutil_disk_tr_iface.h"

void XPSchedXUtilDisk_SetConfig(XUD_DISK* pDisk);

XUD_DISK* XPSchedXUtilDisk_GetConfig(char* pDriveLetter);

void XPSchedXUtilDisk_ClearTestConfig(void);



#endif /*_xutil_disk_config_h_*/
