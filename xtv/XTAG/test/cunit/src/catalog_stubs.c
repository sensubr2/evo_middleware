//#include "xinfo.h"
//#include "ctlg.h"
#include "x37_ctlg.h"
#include "x37_common.h"

PUBFUNC XSTATUS XCATALOG_FilterSortType(
            _in_ XCATHANDLE         cat_handle,
            _in_ XFILTER_FUNC_TYPE filter_type,
            _in_ XSORT_FUNC_TYPE   sort_type);

XSTATUS XCATALOG_SetClient(XCATHANDLE catHandle,XCLIENT_ID clientId);

PUBFUNC  XSTATUS CATALOG_IsReviewBufferItem (XCATHANDLE cat_handle,
										  XPROGHANDLE prog_handle,
										  XBOOL *b_ReviewBuffer);


//==============================================================
//XDEBUG_DEFINE_VAR(STUB)


PUBFUNC XSTATUS XCATALOG_FilterSortType(
            _in_ XCATHANDLE         cat_handle,
            _in_ XFILTER_FUNC_TYPE filter_type,
            _in_ XSORT_FUNC_TYPE   sort_type)
{

	return 0;
}




XSTATUS XCATALOG_SetClient(XCATHANDLE catHandle,XCLIENT_ID clientId) {
	return 0;
}

PUBFUNC XSTATUS XCATALOG_SetPropXI64(
									 _in_ XCATHANDLE     cat_handle,
									 _in_ XPROGHANDLE prog_handle,
									 _in_ XCATALOG_PROP  prop_num,
									 _in_ XI64* pVal	 /* \XRPC IN */) {

	return 0;
}


PUBFUNC XSTATUS XCATALOG_GetPropXI64 (
									  _in_ XCATHANDLE cat_handle,
									  _in_ XPROGHANDLE prog_handle,
									  _in_ XCATALOG_PROP prop_num,
									  _out_ XI64 *pVal		/* \XRPC OUT */) {


	return 0;
}


XSTATUS XCATALOG_GetItem(XCATHANDLE cat_handle,XPROGHANDLE* pProg_handle,XULONG index)
{
	return 0;
}

PUBFUNC XSTATUS XCATALOG_GetNumItems( _in_  XCATHANDLE cat_handle,
                                     _out_ XULONG     *pNumEntries                 /* \XRPC OUT */ ) {

	return 0;
}


PUBFUNC  XSTATUS CATALOG_IsReviewBufferItem (XCATHANDLE cat_handle,
										  XPROGHANDLE prog_handle,
										  XBOOL *b_ReviewBuffer) {

	return 0;
}



PUBFUNC XSTATUS XCATALOG_SetPropNumber(
        _in_ XCATHANDLE     cat_handle,
        _in_ XPROGHANDLE prog_handle,
        _in_ XCATALOG_PROP prop_num,
        _in_ XULONG         val) {

	return 0;
}


XSTATUS XCATALOG_Open (_in_out_ XCATHANDLE 	 *pCat_handle,
					   _in_     const XUCHAR *cat_name)
{
	return 0;
}



XSTATUS XCATALOG_Close ( _in_ XCATHANDLE cat_handle) {
	return 0;
}


XSTATUS XCATALOG_Lock ( _in_ XCATHANDLE cat_handle) {
	return 0;
}

XSTATUS XCATALOG_Unlock (_in_ XCATHANDLE cat_handle) {
	return 0;
}


XSTATUS XCATALOG_SetPropBool (_in_  XCATHANDLE     cat_handle,
							  _in_  XPROGHANDLE	   prog_handle,
                              _in_  XCATALOG_PROP  prop_num,
   			                  _in_  XBOOL          val)
{

	return 0;

}



XSTATUS XCATALOG_GetPropBool (_in_  XCATHANDLE     cat_handle,
			      _in_  XPROGHANDLE    prog_handle,
			      _in_  XCATALOG_PROP  prop_num,
			      _out_ XBOOL          *pVal)
{

	return 0;
}



XSTATUS XCATALOG_FindById ( _in_  XCATHANDLE     cat_handle,
                            _out_ XPROGHANDLE 	 *pProg_handle,
                            _in_  XPROGRAM_ID    id)
{

	return 0;
}

