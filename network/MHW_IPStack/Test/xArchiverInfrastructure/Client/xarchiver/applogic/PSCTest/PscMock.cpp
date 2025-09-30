#include "stdafx.h"


//PUBFUNC XSTATUS XCATALOG_GetPropNumber(
//            _in_  XCATHANDLE     cat_handle,
//            _in_  XPROGHANDLE prog_handle,
//            _in_  XCATALOG_PROP prop_num,
//			_out_ XULONG         *pVal);

BMOCK_FUNCTION(XSTATUS, XCATALOG_GetPropNumber, 4, 
			   (IN_PTR(XCATHANDLE, cat_handle), 
			   IN(XPROGHANDLE, prog_handle), 
			   IN(XCATALOG_PROP, prop_num),
			   OUT(XULONG*, pVal)));

//PUBFUNC XSTATUS XCATALOG_GetPropString(
//            _in_  XCATHANDLE     cat_handle,
//            _in_  XPROGHANDLE prog_handle,
//            _in_  XCATALOG_PROP prop_num,
//			_out_ XUCHAR         *pVal);

BMOCK_FUNCTION(XSTATUS, XCATALOG_GetPropString, 4, 
			   (IN_PTR(XCATHANDLE, cat_handle), 
			   IN(XPROGHANDLE, prog_handle), 
			   IN(XCATALOG_PROP, prop_num),
			   RAW_MEM(OUT,XUCHAR*, pVal, 41)));

//PUBFUNC XSTATUS XCATALOG_SetPropNumber(
//        _in_ XCATHANDLE     cat_handle,
//        _in_ XPROGHANDLE prog_handle,
//        _in_ XCATALOG_PROP prop_num,
//        _in_ XULONG         val);

BMOCK_FUNCTION(PUBFUNC XSTATUS, XCATALOG_SetPropNumber, 4,
        (IN_PTR(XCATHANDLE, cat_handle),
         IN(XPROGHANDLE, prog_handle),
         IN(XCATALOG_PROP, prop_num),
         IN(XULONG, val)));
