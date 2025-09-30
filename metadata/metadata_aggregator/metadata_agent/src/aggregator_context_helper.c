/*
   Copyright (c) NDS Limited Now part of Cisco: 2013

   P R O P R I E T A R Y & C O N F I D E N T I A L

   The copyright of this code and related documentation together with
   any other associated intellectual property rights are vested in
   NDS Limited and may not be used except in accordance with the terms
   of the licence that you have entered into with NDS Limited.
   Use of this material without an express licence from NDS Limited
   shall be an infringement of copyright and any other intellectual
   property rights that may be incorporated with this material.
 */
#include "aggregator_context_helper.h"
#include "aggregator_memory_helper.h"
#include "aggregator_log_print.h"

static SYSTEMUTIL_CTX_Context f_aggregator_helper_context;


SYSTEMUTIL_CTX_Context * GetAggregatorHelperContextPTR(void)
{
    return &f_aggregator_helper_context;
}

SYSTEMUTIL_CTX_Context GetAggregatorHelperContext(void)
{
    return f_aggregator_helper_context;
}

MAG_STATUS initAggregatorContextHelper(void)
{
    MAG_STATUS ret_status = MAG_STATUS_OK;
    SYSTEM_STATUS sys_status = SYSTEM_STATUS_NOT_OK;

    sys_status  = SYSTEMUTIL_CTX_ContextCreate(GetAggregatorHelperContextPTR(),
                                               AggregatorMgrAllocMemory,
                                               AggregatorMgrFreeMemory,
                                               aggregatorMgrPrintMsg,
                                               aggregatorMgrPrintError);
    if(SYSTEMUTIL_STATUS_OK != sys_status)
    {
        ret_status = MAG_STATUS_ERR;
    }

    return ret_status;
}

MAG_STATUS termAggregatorContextHelper(void)
{
    MAG_STATUS ret_status = MAG_STATUS_OK;
    SYSTEM_STATUS sys_status;

    sys_status = SYSTEMUTIL_CTX_ContextDestroy(GetAggregatorHelperContext());

    if(SYSTEMUTIL_STATUS_OK != sys_status)
    {
        ret_status = MAG_STATUS_ERR;
    }

    return ret_status;
}

