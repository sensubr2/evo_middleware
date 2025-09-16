#include <stdio.h>
#include <string.h>
#include "xtvtypes.h"
#include "xdebug_ng.h"

/* project include files */
#include "xtv_stubs.h"
#include "xtvser_common.h"
#include "x37_ctlg.h"
#include "xinfo.h"
#include "meta_def.h"
#include "stubs_def.h"
#include "pscca.h"
#include "xtvfsapi.h"
#include "ctlg.h"
#include "pvr_type2str.h"

PUBFUNC char *TYPE2STR_RecordInternalState( _in_ /*E_INTERNAL_REC*/ int value ) /* as in E_XCATALOG_PROP_INTERNAL_RECORD_STATUS */
{
	return "TYPE2STR_RecordInternalState";
}

PUBFUNC char *TYPE2STR_XeventStatus( _in_ const XEVENT_STATUS event_stat )
{
	return "TYPE2STR_XeventStatus";
}
PUBFUNC char *TYPE2STR_XrecordReason( _in_ const XRECORD_REASON reason )
{
	return "TYPE2STR_XrecordReason";
}
PUBFUNC char *TYPE2STR_RecordState( _in_  int value )
{
	return "TYPE2STR_RecordState";
}