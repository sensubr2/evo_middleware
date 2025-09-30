/*****************************************************************************
*  Copyright (c) Synamedia Limited
*
*  P R O P R I E T A R Y    &     C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS . without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :
*  Task/Module Name    : Data Provider Packer Service
*  File Name           : dpp_service_api.c
*  Author              : Mazahir Andaleeb
*  Creation Date       : 04-Aug-2015
*
*  Description         : This module is resposible for exposing service db APIs to be used by other middleware components.
*
******************************************************************************/

/* ANSI Includes */
#include <stdio.h>

/* General includes */
#include "type.h"
#include "xtvtypes.h"

/* API includes */
#include "apitype.h"

/* CMCF Includes */
#include "system_common.h"

/* Intramodule includes */
#include "dp_api.h"
#include "dpp_service_api.h"

/*Stub function added in legacy*/
SYSTEM_STATUS DPPService_API_GetLCNListFromServiceTripletStringList(_in_ UBYTE **dvb_service_list,
                                                                    _in_ USHORT service_list_count,
                                                                    _out_ USHORT * lcn_list)
{
    return DP_API_STATUS_OK;
}

SYSTEM_STATUS DPPService_API_GetLCNByServiceID(_in_ char* service_id,
                                               _out_ USHORT *pseudo_ch)
{
    return DP_API_STATUS_OK;
}

SYSTEM_STATUS DPPService_API_GetServiceIDByLCN(_in_ USHORT pseudo_ch,
                                               _out_ char* service_id)
{
    return DP_API_STATUS_OK;
}

SYSTEM_STATUS DPPService_API_GetDVBRefBySerivceKey( ULONG service_key,
                                                    DVB_EVENT_REF *event_ref)
{
    return DP_API_STATUS_OK;
}

SYSTEM_STATUS DPPService_API_GetServiceKeyByLCN(_in_ USHORT pseudo_ch,
                                                _out_ char *service_key)
{
    return DP_API_STATUS_OK;
}

SYSTEM_STATUS DPPService_API_GetLCNByServiceKey(_in_ char* service_id,
                                               _out_ USHORT *pseudo_ch)
{
    return DP_API_STATUS_OK;
}

SYSTEM_STATUS DPPService_API_GetLCNCount(_out_ int32_t* count)
{
    return DP_API_STATUS_OK;
}

SYSTEM_STATUS DPPService_API_GetDVBRefByLCN(USHORT pseudo_ch,
                                               DVB_EVENT_REF *event_ref)
{
    return DP_API_STATUS_OK;
}

