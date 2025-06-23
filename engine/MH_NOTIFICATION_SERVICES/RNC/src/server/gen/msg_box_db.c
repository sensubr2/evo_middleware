/*
Copyright (c) NDS Limited 2006

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/

#include "msg_box_db.h"
#include "rnc_utils.h"
#include "rnc_err.h"

static const RNC_MSGBOX_DB_Imp* imp = NULL;

RNC_MSG_STAT RNC_MSGBOX_DB_Init(void)
{
    SYSTEM_STATUS stat = RNC_MSG_STATUS_OK;
    const char *impStr = RNC_UTILS_GetMsgboxImp();

    DIAG_DECLARE_FUNCTION("RNC_MSGBOX_DB_Init");
    
    imp = NULL;

    DIAG_LOG_INFO(g_rnc_diag_handle, ("MsgBoxImp: %s", impStr));
    DIAG_LOG_MIL(g_rnc_diag_handle, ("Message Box Implementation: %s", impStr));
    if(0 == strcmp("RAM",impStr))
    {
        imp = _RNC_MSGBOX_DB_GetRAMImp();
    }
    else if(0 == strcmp("DBE",impStr))
    {
        imp = _RNC_MSGBOX_DB_GetDBEImp();
    }
    else
    {
        stat = RNC_MSG_STATUS_FAILURE;
        DIAG_LOG_FATAL(g_rnc_diag_handle, ("unknown MsgBoxImp: %s, only \"RAM\" or \"DBE\" supported!", impStr));
        E_GO;
    }

    stat = imp->_init();

E_EXIT:
    
    return stat;
}

RNC_MSG_STAT RNC_MSGBOX_DB_Term(void)
{
    SYSTEM_STATUS stat = RNC_MSG_STATUS_OK;
    if(NULL != imp)
    {
        stat = imp->_term();
    }
    return stat;
}

const RNC_MSGBOX_DB_Imp* RNC_MSGBOX_DB_GetImp(void)
{
    DIAG_DECLARE_FUNCTION("RNC_MSGBOX_DB_GetImp");
    RNC_DIAG_ASSERT(NULL != imp);
    return imp;
}

