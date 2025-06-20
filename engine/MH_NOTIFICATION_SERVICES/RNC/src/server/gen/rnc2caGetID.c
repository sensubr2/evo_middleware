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

/*System include files*/

/*Local include files*/
#include "rnc_mt.h"
#include "rnc_err.h"
#include "rnc_utils.h"

#include "rnc2caGetID.h"

static const RNC_2_CA_GET_ID_Imp* g_implementation = NULL;

RNC_MSG_STAT RNC_2_CA_GET_ID_Init(MSGSRC_CONTEXT *context)
{
    SYSTEM_STATUS   stat = RNC_MSG_STATUS_OK;
    DIAG_DECLARE_FUNCTION("RNC_2_CA_GET_ID_Init");

    g_implementation = NULL;
#ifdef RNC_WITH_CA_VIDEOGUARD
    switch( RNC_UTILS_GetUniqueAddressingType() )
    {
    case 3: /* SUBSCRIBER_ID */
        DIAG_LOG_INFO(g_rnc_diag_handle, ("RNC_2_CA_GET_ID_Imp: SUBSCRIBER_ID"));
        g_implementation = _RNC_2_VGC_GET_SUBSCRIBER_ID_Imp();
        break;
    /*case2: Subscriber_id added as unique addressing type, so stub API/file added for _RNC_2_VGC_GET_SCMS_ID_Imp*/
    case 2: /* SCMS_ID */
        DIAG_LOG_INFO(g_rnc_diag_handle, ("RNC_2_CA_GET_ID_Imp: SCMS_ID"));
        g_implementation = _RNC_2_VGC_GET_SCMS_ID_Imp();
        break;
    /*case1: Subscriber_id added as unique addressing type, so stub API/file added for _RNC_2_VGC_GET_VIEWING_CARD_ID_Imp*/
    case 1: /* VIEWING_CARD_ID */
        DIAG_LOG_INFO(g_rnc_diag_handle, ("RNC_2_CA_GET_ID_Imp: VIEWING_CARD_ID"));
        g_implementation = _RNC_2_VGC_GET_VIEWING_CARD_ID_Imp();
        break;
    case 0: /* STB_ID */
    default:
        DIAG_LOG_INFO(g_rnc_diag_handle, ("RNC_2_CA_GET_ID_Imp: STB_ID -> stub"));
        g_implementation = _RNC_2_CA_GET_STUB_Imp();
        break;
    }
#else /* RNC_WITH_CA_VIDEOGUARD */
    DIAG_LOG_INFO(g_rnc_diag_handle, ("RNC_2_CA_GET_ID_Imp: STUB!!!"));
    g_implementation = _RNC_2_CA_GET_STUB_Imp();
#endif /* RNC_WITH_CA_VIDEOGUARD */
    stat = g_implementation->_init( context );E(stat);

E_EXIT:
    return stat;
}

RNC_MSG_STAT RNC_2_CA_GET_ID_Term(void)
{
    SYSTEM_STATUS   stat = RNC_MSG_STATUS_OK;
    if( NULL != g_implementation )
    {
        stat = g_implementation->_term();
        g_implementation = NULL;
    }

    return stat;
}
