#include "CppUTestExt/MockSupport.h"
extern "C"
{
    #include "x37_common.h"
    #include "mor/x37_ctlg_proj.h"
    #include "uplayer.h"

    #include "cmediasessionmgr.hpp"

    #include "x37_ctlg.h"

    XSTATUS XCATALOG_Lock(XCATHANDLE cat_handle)
    {
        /*
        return mock().actualCall("XCATALOG_Lock")
            .withParameter("cat_handle", cat_handle)
            .returnIntValueOrDefault(X_OK);
        */
    }

    XSTATUS XCATALOG_Unlock(XCATHANDLE cat_handle)
    {
        return X_OK;
    }

    XSTATUS XCATALOG_Open(XCATHANDLE *pCat_handle, const XUCHAR *cat_name)
    {
        return X_OK;
    }

    XSTATUS XCATALOG_SetClient(_in_ XCATHANDLE catHandle, _in_ XCLIENT_ID clientId)
    {
        return X_OK;
    }

    XSTATUS XCATALOG_FilterSortType(XCATHANDLE cat_handle, XFILTER_FUNC_TYPE filter_type, XSORT_FUNC_TYPE sort_type)
    {
        return X_OK;
    }

    XSTATUS XCATALOG_RegisterConfirmDeletion(XCATALOG_CONFIRM_DELETION_FUNCTION  callback, const XUCHAR * cb_name, DELETE_CONFIRMATION_CB_HANDLE * cb_handle)
    {
        return X_OK;
    }

    XSTATUS XCATALOG_FindById(XCATHANDLE cat_handle, XPROGHANDLE *pProg_handle, XPROGRAM_ID id)
    {
        return X_OK;
    }

    XSTATUS XCATALOG_SetPropNumber(XCATHANDLE cat_handle, XPROGHANDLE prog_handle, XCATALOG_PROP prop_num, XULONG val)
    {
        return mock().actualCall("XCATALOG_SetPropNumber")
            .withParameter("cat_handle", cat_handle)
            .withParameter("prog_handle", prog_handle)
            .withParameter("prop_num", prop_num)
            .withParameter("val", val)
            .returnIntValueOrDefault(X_OK);
    }

    XSTATUS XCATALOG_GetPropNumber(XCATHANDLE cat_handle, XPROGHANDLE prog_handle, XCATALOG_PROP prop_num, XULONG *pVal)
    {
        return mock().actualCall("XCATALOG_GetPropNumber")
            .withParameter("cat_handle", cat_handle)
            .withParameter("prog_handle", prog_handle)
            .withParameter("prop_num", prop_num)
            .returnIntValueOrDefault(X_OK);
    }

    XSTATUS XCATALOG_GetPropBool(XCATHANDLE cat_handle, XPROGHANDLE prog_handle, XCATALOG_PROP prop_num, XBOOL *pVal)
    {
        return mock().actualCall("XCATALOG_GetPropBool")
            .withParameter("cat_handle", cat_handle)
            .withParameter("prog_handle", prog_handle)
            .withParameter("prop_num", prop_num)
            .returnIntValueOrDefault(X_OK);
    }

    XSTATUS XCATALOG_GetPropString(XCATHANDLE cat_handle, XPROGHANDLE prog_handle, XCATALOG_PROP prop_num, XUCHAR *str)
    {
        return mock().actualCall("XCATALOG_GetPropString")
            .withParameter("cat_handle", cat_handle)
            .withParameter("prog_handle", prog_handle)
            .withParameter("prop_num", prop_num)
            .returnIntValueOrDefault(X_OK);
    }

    XSTATUS XCATALOG_SetPropBool(XCATHANDLE cat_handle, XPROGHANDLE prog_handle, XCATALOG_PROP prop_num, XBOOL val)
    {
        return mock().actualCall("XCATALOG_SetPropBool")
            .withParameter("cat_handle", cat_handle)
            .withParameter("prog_handle", prog_handle)
            .withParameter("prop_num", prop_num)
            .returnIntValueOrDefault(X_OK);
    }

    XSTATUS XCATALOG_SetPropString(XCATHANDLE cat_handle, XPROGHANDLE prog_handle, XCATALOG_PROP prop_num, XUCHAR *str)
    {
        return mock().actualCall("XCATALOG_SetPropString")
            .withParameter("cat_handle", cat_handle)
            .withParameter("prog_handle", prog_handle)
            .withParameter("prop_num", prop_num)
            .returnIntValueOrDefault(X_OK);
    }
}
