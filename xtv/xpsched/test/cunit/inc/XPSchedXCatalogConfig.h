#ifndef _ctlg_config_h_
#define _ctlg_config_h_

#include "xtvser_common.h"
#include "x37_common.h"
#include "x37_ctlg.h"
#include "ctlg_tr_iface.h"
#include "TestResource_test_support.h"

typedef enum _XPSCHED_TEST_CATALOG_CONFIG
{
	XPSCHED_TEST_CATALOG_CONFIG_NONE,
	XPSCHED_TEST_CATALOG_CONFIG_TEST_ONE_DISK,
	XPSCHED_TEST_CATALOG_CONFIG_TEST_TWO_DISKS,

	XPSCHED_TEST_CATALOG_CONFIG_LAST
}XPSCHED_TEST_CATALOG_CONFIG;

void XPSchedCatalog_SetTestConfig(XPSCHED_TEST_CATALOG_CONFIG eConfig);

void XPSchedCatalog_AddItem(XCATHANDLE hCatalog, 
	XCATALOG_RECORD_RES* pRecord, XPROGHANDLE* phProgram);

XCATALOG_RECORD_RES* XPSchedCatalog_GetItem(XCATHANDLE hCatalog, XPROGHANDLE hProgram);

void XPSchedCatalog_ChangeItem(XCATHANDLE hCatalog, 
	XPROGHANDLE hProgram, XCATALOG_RECORD_RES* pRecord);

void XPSchedCatalog_ClearTestConfig(void);

#endif /*_ctlg_config_h_*/
