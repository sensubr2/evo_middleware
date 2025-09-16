#ifndef __RCM_DB_PROVIDER_H__
#define __RCM_DB_PROVIDER_H__


#include "xtvtypes.h"
#include "x37_ctlg.h"
#include "x37_common.h"

PUBFUNC XSTATUS    RCM_DB_PROVIDER_GetEventHndlForEventId(_in_ XCATHANDLE dbHndl, _in_ XPROGRAM_ID id, _out_ XPROGHANDLE* pEventHndl);
PUBFUNC XSTATUS    RCM_DB_PROVIDER_GetPropertyInfo(_in_ XCATHANDLE dbHndl, _in_ XCATALOG_PROP prop_num, _out_ XUSHORT* pDataSize, _out_ XPROP_TYPE* pPropType);
PUBFUNC XSTATUS    RCM_DB_PROVIDER_SetBool(_in_ XCATHANDLE dbHndl, _in_ XPROGHANDLE eventHndl, _in_ XCATALOG_PROP prop_num, _in_ XBOOL val);
PUBFUNC XSTATUS    RCM_DB_PROVIDER_GetBool(_in_ XCATHANDLE dbHndl, _in_ XPROGHANDLE eventHndl, _in_ XCATALOG_PROP prop_num, _out_ XBOOL* pVal);
PUBFUNC XSTATUS    RCM_DB_PROVIDER_GetNumber(_in_ XCATHANDLE dbHndl, _in_ XPROGHANDLE eventHndl, _in_ XCATALOG_PROP prop_num, _out_ XULONG* pVal);
PUBFUNC XSTATUS    RCM_DB_PROVIDER_GetString(_in_ XCATHANDLE dbHndl, _in_ XPROGHANDLE eventHndl, _in_ XCATALOG_PROP prop_num, _out_ XUCHAR* pVal);
PUBFUNC XSTATUS    RCM_DB_PROVIDER_GetBlob(_in_ XCATHANDLE dbHndl, _in_ XPROGHANDLE eventHndl, _in_ XCATALOG_PROP prop_num, _out_ XDATA* pVal);
PUBFUNC XSTATUS	   RCM_DB_PROVIDER_GetApproxRemainingEventSize(_in_ XCATHANDLE dbHndl, _in_ XPROGHANDLE eventHndl, _out_ XULONG * size);

#endif/*__RCM_DB_PROVIDER_H__*/
