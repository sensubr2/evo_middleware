#ifndef __RCM_INTERNAL_DB_H__
#define __RCM_INTERNAL_DB_H__

#include "rcm.h"
#include "x37_common.h"
#include "x37_ctlg.h"
#include "xinfo.h"
#include "ctlg.h"

#define RCM_INTERNAL_DB_HANDLE_ILLEGAL 0x0
#define RCM_INTERNAL_DB_HANDLE  0xFFFE

PUBFUNC XSTATUS    RCM_INTERNAL_DB_Open(_out_ XCATHANDLE* db_handle);

PUBFUNC XSTATUS    RCM_INTERNAL_DB_GetEventHndlForEventId(_in_ XCATHANDLE          dbHndl,
                                                           _in_ XPROGRAM_ID         id,
                                                           _out_ XPROGHANDLE*     pEventHndl);
PUBFUNC XSTATUS    RCM_INTERNAL_DB_GetPropertyInfo(_in_ XCATHANDLE      dbHndl,
                                                    _in_ XCATALOG_PROP prop_num,
                                                    _out_ XUSHORT*          pDataSize,
                                                    _out_ XPROP_TYPE*          pPropType);
PUBFUNC XSTATUS    RCM_INTERNAL_DB_SetBool(_in_ XCATHANDLE      dbHndl,
                                            _in_ XPROGHANDLE   eventHndl,
                                            _in_ XCATALOG_PROP prop_num,
                                            _in_ XBOOL              val);
PUBFUNC XSTATUS    RCM_INTERNAL_DB_GetBool(_in_ XCATHANDLE      dbHndl,
                                            _in_ XPROGHANDLE   eventHndl,
                                            _in_ XCATALOG_PROP prop_num,
                                            _out_ XBOOL*            pVal);
PUBFUNC XSTATUS    RCM_INTERNAL_DB_GetNumber(_in_ XCATHANDLE      dbHndl,
                                              _in_ XPROGHANDLE   eventHndl,
                                              _in_ XCATALOG_PROP prop_num,
                                              _out_ XULONG*          pVal);
PUBFUNC XSTATUS    RCM_INTERNAL_DB_GetString(_in_ XCATHANDLE      dbHndl,
                                              _in_ XPROGHANDLE   eventHndl,
                                              _in_ XCATALOG_PROP prop_num,
                                              _out_ XUCHAR*           pVal);
PUBFUNC XSTATUS    RCM_INTERNAL_DB_GetBlob(_in_ XCATHANDLE      dbHndl,
                                            _in_ XPROGHANDLE   eventHndl,
                                            _in_ XCATALOG_PROP prop_num,
                                            _out_ XDATA*            pVal);
PUBFUNC XSTATUS    RCM_INTERNAL_DB_SetNumber(_in_ XCATHANDLE      dbHndl,
                                              _in_ XPROGHANDLE   eventHndl,
                                              _in_ XCATALOG_PROP prop_num,
                                              _in_ XULONG            val);
PUBFUNC XSTATUS    RCM_INTERNAL_DB_SetBlob(_in_ XCATHANDLE      dbHndl,
                                         _in_ XPROGHANDLE   eventHndl,
                                         _in_ XCATALOG_PROP prop_num,
                                         _in_ XDATA*            pVal);
PUBFUNC XSTATUS    RCM_INTERNAL_UTIL_GetApproxRemainingEventSize(
											_in_ XCATHANDLE dbHndl,
											_in_ XPROGHANDLE eventHndl,
											_out_ XULONG * size);

#endif /*__RCM_INTERNAL_DB_H__*/
