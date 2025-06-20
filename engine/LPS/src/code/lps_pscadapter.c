/*******************************************************************************
 *            Copyright (c) 2013       : NDS - NDS is now CISCO                *
 *                                                                             *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              *
 *******************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       *
 * without whose prior written permission its contents must not be published,  *
 * adapted or reproduced in any form or disclosed or issued to any third party.*
 ******************************************************************************/

/*! \file lps_pscadapter.c
 *  \brief LPS Manual recording.
 *
 *  This module is responsible for Psc Adapter interfaces
 *
 *  \see lps_pscadapter.h
 *
 *  $$Author: Pranay Jain $
 */

/*******************************************************************************
 *                            File Header includes                             *
 ******************************************************************************/
/* Core includes */
#include "type.h"
#include "device.h"

#include "xtv1_037.h"

#include "apitype.h"
#include "apigui.h"
#include "apicagen.h"
#include "apiinit.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apinvram.h"
#include "apimodem.h"
#include "apicaprv.h"
#include "apidbm.h"
#include "apiprov.h"
#include "api_ffs.h"
#include "locator.h"
#include "service_common.h"

/* Nvram Includes */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"

#ifdef FEATURE_PPVR_SUPPORT
/* cmcf includes */
#include "system_common.h"
#include "lpsapi_common.h"
#include "lpsapi_list.h"
#endif

#include "lps_pscadapter.h"
#include "lps_service.h"
#include "lps_list.h"
#include "pscadapterinterface.h"


/*******************************************************************************
 *                               Defines                                       *
 ******************************************************************************/

/*******************************************************************************
*                            Strutures Definiions                              *
********************************************************************************/

/*******************************************************************************
 *                            Static Variables                                 *
 ******************************************************************************/


/*******************************************************************************
*                        Local Function Prototypes                             *
*******************************************************************************/
static XSTATUS NvramReadService(UBYTE type_of_nvram_data ,USHORT nvram_index,void *data);
static XSTATUS NvramWriteService(UBYTE type_of_nvram_data ,USHORT nvram_index,void *data);

static XSTATUS PSCAdapterGetServiceNameFromPseudoChannelNumber(_in_ SERVICE_CHANNEL_NUM chan_num,
    _out_ UBYTE *serv_name,_in_out_ USHORT *size);

static XSTATUS PSCAdapterGetServTypeFromServRef( _in_ SERVICE_REF *serv_ref,
    _out_ UBYTE *serv_type);

static void PSCAdapterGetPriceString(_in_ ULONG price_value, _in_ UBYTE currency_format_num,
    _out_ UBYTE *price_str);

/*******************************************************************************
 *                        Public Function Definition                           *
 ******************************************************************************/
XSTATUS PSCAdapter_SecondHandler(void)
{
    XSTATUS xstatus = XSTATUS_OK;

    xstatus = PSCLITE_SecondHandler();

    return xstatus;
}

XSTATUS PSCAdapter_Init(void)
{
    XSTATUS xstatus = XSTATUS_OK;

    xstatus |= PSCLITE_RegisterNvramReadServices(NvramReadService);
    xstatus |= PSCLITE_RegisterNvramWriteServices(NvramWriteService);
    xstatus |= PSCLITE_RegisterGetServiceNameFromPseudoChannelNumber(
                                    PSCAdapterGetServiceNameFromPseudoChannelNumber);

    xstatus |= PSCLITE_RegisterGetServTypeFromServRef(PSCAdapterGetServTypeFromServRef);
    xstatus |= PSCLITE_RegisterGetPriceString(PSCAdapterGetPriceString);
	
#ifdef FEATURE_UNIFIED_CONFLICT_HANDLING
	xstatus |= PSCLITE_InitLock(); /* Lock is required as pcatalog APIs are called from both LPS and URCM*/
#endif

    return xstatus;
}

XSTATUS PSCAdapter_TableUpdateHandler(_in_ ULONG event, _in_ void *payload)
{
    XSTATUS xstatus = XSTATUS_OK;

    xstatus = PSCLITE_TableUpdateHandler(event, payload);

    return xstatus;
}

/*******************************************************************************
 *                        Static Function Definition                           *
 ******************************************************************************/
static XSTATUS NvramReadService(UBYTE type_of_nvram_data ,USHORT nvram_index,void *data)
{
    NVRAM_BOOKED_PROGRAM *booked_program = NULL;
    NVRAM_CARD_SLOT_PPVDATA ppv_data = {0};
    ULONG *expiration_date = NULL;
    UBYTE *ppv_card_slot_num = NULL;
    UBYTE *ppv_viewed_flag = NULL;
    XSTATUS xstatus = XSTATUS_OK;

    switch(type_of_nvram_data )
    {
        case BOOKED_PROGRAM:
            booked_program = ((NVRAM_BOOKED_PROGRAM *)data);
            if(booked_program != NULL)
            {
                xstatus = STORAGE_API_GetBookedProgram(booked_program,nvram_index);
            }
            break;

        case PPV_CARD_SLOT_NUM:
            ppv_card_slot_num = ((UBYTE *)data);
            if(ppv_card_slot_num != NULL)
            {
                xstatus = STORAGE_API_GetCardPPVData(&ppv_data,nvram_index);
                *ppv_card_slot_num = ppv_data.card_slot_ref;
            }
            break;

        case PPV_VIEWED_FLAG:
            ppv_viewed_flag = ((UBYTE *)data);
            if(ppv_viewed_flag != NULL)
            {
                xstatus = STORAGE_API_GetCardPPVData(&ppv_data,nvram_index);
                *ppv_viewed_flag = ppv_data.viewed_flag;
            }
            break;

        case PPV_EXPIRATION_DATE:
            expiration_date = (ULONG *)data;
            if (NULL != data)
            {
                xstatus = STORAGE_API_GetCardPPVData(&ppv_data,nvram_index);
                *expiration_date = ppv_data.expiration_date;
            }
            break;

        default:
            break;
    }

    return xstatus;
}

static XSTATUS NvramWriteService(UBYTE type_of_nvram_data ,USHORT nvram_index,void *data)
{
    NVRAM_BOOKED_PROGRAM *booked_program = NULL;

    XSTATUS xstatus = XSTATUS_OK;

    switch(type_of_nvram_data )
    {
        case BOOKED_PROGRAM:
            booked_program = ((NVRAM_BOOKED_PROGRAM *)data);
            if(booked_program != NULL)
            {
                xstatus = STORAGE_API_PutBookedProgram(booked_program,nvram_index);
            }
            break;
        default:
            break;
    }

    return xstatus;
}

static XSTATUS PSCAdapterGetServiceNameFromPseudoChannelNumber(_in_ SERVICE_CHANNEL_NUM chan_num,
    _out_ UBYTE *serv_name,_in_out_ USHORT *size)
{
    STATUS xstatus = XSTATUS_ERROR;
    LOCATOR ser_loc = {0};

    xstatus = LPSSERVICE_GetServiceLocatorFromActualChannelNumber(chan_num, &ser_loc, FALSE);

    if(xstatus == XSTATUS_OK)
    {
        xstatus = LPSSERVICE_GetServiceName(&ser_loc, serv_name, size);
    }

    return xstatus;
}

static XSTATUS PSCAdapterGetServTypeFromServRef( _in_ SERVICE_REF *serv_ref,
    _out_ UBYTE *serv_type)
{
    STATUS status = ERROR;
    LOCATOR serv_loc = {0};
    XSTATUS xstatus = XSTATUS_ERROR;
    EPG_SERVICE_INFO serv_info = {{0}};

    serv_loc.loc_type = LOCATOR_TYPE_DVB_SERVICE;
    serv_loc.loc.srv_ref.service_id = serv_ref->service_id;
    serv_loc.loc.srv_ref.transport_stream_id = serv_ref->transport_stream_id;
    serv_loc.loc.srv_ref.original_network_id = serv_ref->original_network_id;

    status = LPSSERVICE_GetEPGServiceInfoFromServiceLocator(&serv_loc, &serv_info);
    if (status == OK)
    {
        *serv_type = serv_info.serv_type;
        xstatus = XSTATUS_OK;
    }
    return xstatus;

}

static void PSCAdapterGetPriceString(_in_ ULONG price_value, _in_ UBYTE currency_format_num,
    _out_ UBYTE *price_str)
{
    LPSLIST_FormStringFromPriceValue(price_value, currency_format_num, price_str);
}

