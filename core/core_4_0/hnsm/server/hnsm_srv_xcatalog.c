/*
    Copyright (c) NDS Limited 2014

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the license that you have entered into with NDS Limited.
    Use of this material without an express license from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/


#include "xtvtypes.h"
#include "type.h"

#include "xt_t048.h"
#include "xtv1_037.h"
#include "x37_pvr.h"

#include "hnsm_internal.h"

HNSM_INT_STATUS HNSMS_StoreToCatalog(ULONG prog_id, LONG play_pos)
{
    HNSM_INT_STATUS ret_status = HNSM_INT_STATUS_NOT_OK;
    XSTATUS stat = X_OK;

    stat = XPVR_StoreToCatalog(prog_id, play_pos);
    if(stat == X_OK)
    {
        ret_status = HNSM_INT_STATUS_OK;
    }

    return ret_status;

}

