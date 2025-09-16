#ifndef EXPANSION_H
#define EXPANSION_H

#include "droid_xtv_interface.h"
#include "x37_init.h"
#include "time.h"
#include "xtvfsapi.h"
#include "xdebug_ng.h"
#include "xdevman_int.h"
#include "xporting.h"
#include "x37_client.h"
#include "x37_deviceman.h"
#include "xdevman_xtv.h"
#include "x37_xdevman.h"
#include "xt_t048.h"
#include "xtvtypes.h"
extern XDEVMAN_LOGICAL_DEVICE_HANDLE ihdd_devhandle;
extern XDEVMAN_LOGICAL_DEVICE_HANDLE ehdd_devhandle;

extern XCHAR ehdddriveLetter_bind[XDEVMAN_MAX_DRIVE_LETTER_LENGTH];
extern XCHAR ihdddriveLetter_bind[XDEVMAN_MAX_DRIVE_LETTER_LENGTH];


XSTATUS TestSuite_ExpansionDisk(unsigned long testcase_id);
XDEVMAN_PHYSICAL_DEVICE_INFO_EX  pDeviceInfoEx;
XDEVMAN_PHYSICAL_DEVICE_UNION  Droid_pPDeviceInfo;





#define CLIENT_NAME         "DROID_CLIENT"
#define CATALOG_NAME         "DROID_CATALOG"

#define XDEVMAN_INTERNAL_DISK_LABEL     "NDSHDD_000"
#define XDEVMAN_EXTERNAL_DISK_LABEL     "NDSHDD_001"






#endif

