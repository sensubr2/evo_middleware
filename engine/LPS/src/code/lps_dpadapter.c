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

#if 1
#include <string.h>

#include "type.h"
#include "device.h"
#include "time.h"

#include "xtv1_037.h"
#include "xsignup.h"

#include "apitype.h"
#include "apiinit.h"
#include "apigui.h"
#include "apisvm.h"
#include "apidbm.h"
#include "apisienq.h"
#include "apiofs.h"
#include "apiprov.h"
#include "api_ffs.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apirtc.h"
#include "apicontext.h"
#include "coredbg.h"
#include "apixdbg.h"
#include "locator.h"
#include "service_common.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

#include "system_common.h"
#include "db_client_api.h"
#include "dp_db_planner.h"

/* internal module headers */
#include "xwrap_ctlg.h"
#include "xwrap_setup.h"
#include "lpsapi_init.h"
#include "lpsapi_xsetup.h"
#include "lpsapi_common.h"
#include "lpsapi_book.h"
#include "lpsapi_signup.h"
#include "lpsapi_list.h"
#include "lpsapi_rcm.h"
#include "lpsapi_event.h"
#include "lpsapi_series.h"
#include "lpsapi_corestubs.h"
#include "lpsapi_util.h"

#include "lps_util.h"
#include "lps_init.h"
#include "lps_event.h"
#include "lps_manrec.h"
#include "lps_dp_xctlgser.h"
#include "lps_book.h"
#include "lps_service.h"
#include "lps_dvbeim.h"
#include "lps_config.h"
#include "lps_debug.h"
#include "lps_signup.h"

#include "dvr_ctlg.h"
#include "dvr_setup.h"

#ifdef FEATURE_BOOKED_PROGRAMS_IN_NVRAM
//#include "pscadapterinterface.h"
//#include "p37_ctlg.h"
#endif


#endif

/* cmcf includes */
#include "diag_log.h"
#include "system_common.h"
#include "systemstring.h"
#include "systemlocator.h"
#include "systemtime.h"
//#include "dp_mdm.h"
#include "lps_service.h"
#include "lps_list.h"

/* Internal Includes */
#include "dp_internal.h"
#include "dp_db_planner.h"
#include "dp_api.h"
#include "db_client_api.h"
#include "dp_db_planner.h"
#include "dp_xtvutil.h"
#include "pvr_internal.h"
#include "lps_dp.h"
#include "pvr_log.h"
#include "pvr_db.h"
#include "pvr_access.h"
#include "pvrqueryutil.h"
#include "pvrquery.h"
#include "pvrnvctlg.h"
#include "pvrxctlg.h"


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
static void DPAdapterGetPriceString(_in_ ULONG price_value, _in_ UBYTE currency_format_num,
    _out_ UBYTE *price_str);

static void DPAdapterGetPriceValue(_in_ UBYTE *price_str, _out_ ULONG *price_value,
    _out_ UBYTE *currency_format_num);

static SYSTEM_STATUS DPAdapterGetServTypeFromServRef( _in_ SERVICE_REF *serv_ref,
    _out_ UBYTE *serv_type);

static SYSTEM_STATUS DPAdapterGetStreamComponentType( _in_ SERVICE_REF *serv_ref,
    _out_ UBYTE *component_type);

static SYSTEM_STATUS DPAdapterGetStreamContentType( _in_ SERVICE_REF *serv_ref,
    _out_ UBYTE *stream_content);

static SYSTEM_STATUS NvramReadService(_in_ NVRAM_BOOKED_PROGRAM *booked,
    _in_ UBYTE type_of_nvram_data, _in_ USHORT nvram_index, _out_ void *data);
/* For fixing Warning Type - [-Wmissing-prototypes] */
#ifdef ENABLE_LP64_SUPPORT
XSTATUS DPAdapter_Init(void);
#endif
/*******************************************************************************
 *                        Public Function Definition                           *
 ******************************************************************************/
XSTATUS DPAdapter_Init(void)
{
    SYSTEM_STATUS sstatus = DP_API_STATUS_OK;
#if defined(FEATURE_USB_XTVLITE) || defined(STB_ZAPPER)
    sstatus |= DBP_RegisterNvramReadServices(NvramReadService);
    sstatus |= DBP_RegisterGetServTypeFromServRef(DPAdapterGetServTypeFromServRef);
    sstatus |= DBP_RegisterGetPriceString(DPAdapterGetPriceString);
    sstatus |= DBP_RegisterGetPriceValue(DPAdapterGetPriceValue);
    sstatus |= DBP_RegisterGetStreamComponentType(DPAdapterGetStreamComponentType);
    sstatus |= DBP_RegisterGetStreamContentType(DPAdapterGetStreamContentType);
#endif

    return SYSTEM_STATUS_TO_XSTATUS(sstatus);
}

static void DPAdapterGetPriceString(_in_ ULONG price_value, _in_ UBYTE currency_format_num,
    _out_ UBYTE *price_str)
{
    LPSLIST_FormStringFromPriceValue(price_value, currency_format_num, price_str);
}

static void DPAdapterGetPriceValue(_in_ UBYTE *price_str, _out_ ULONG *price_value,
    _out_ UBYTE *currency_format_num)
{
    LPSLIST_GetPriceValueFromString(price_str, price_value, currency_format_num);
}

static SYSTEM_STATUS DPAdapterGetStreamComponentType(_in_ SERVICE_REF *serv_ref,
    _out_ UBYTE *component_type)
{
    UBYTE stream_content = 0;
    LOCATOR serv_loc = {0};
    SYSTEM_STATUS sstatus = DP_API_STATUS_NOT_OK;

    serv_loc.loc_type = LOCATOR_TYPE_DVB_SERVICE;
    serv_loc.loc.srv_ref.service_id = serv_ref->service_id;
    serv_loc.loc.srv_ref.transport_stream_id = serv_ref->transport_stream_id;
    serv_loc.loc.srv_ref.original_network_id = serv_ref->original_network_id;

    if (OK == LPSSERVICE_GetStreamCompType(&serv_loc, &stream_content, component_type))
    {
        sstatus = DP_API_STATUS_OK;
    }

    return sstatus;
}

static SYSTEM_STATUS DPAdapterGetStreamContentType(_in_ SERVICE_REF *serv_ref,
    _out_ UBYTE *stream_content)
{
    UBYTE component_type = 0;
    LOCATOR serv_loc = {0};
    SYSTEM_STATUS sstatus = DP_API_STATUS_NOT_OK;

    serv_loc.loc_type = LOCATOR_TYPE_DVB_SERVICE;
    serv_loc.loc.srv_ref.service_id = serv_ref->service_id;
    serv_loc.loc.srv_ref.transport_stream_id = serv_ref->transport_stream_id;
    serv_loc.loc.srv_ref.original_network_id = serv_ref->original_network_id;

    if (OK == LPSSERVICE_GetStreamCompType(&serv_loc, stream_content, &component_type))
    {
        sstatus = DP_API_STATUS_OK;
    }

    return sstatus;
}

static SYSTEM_STATUS DPAdapterGetServTypeFromServRef( _in_ SERVICE_REF *serv_ref,
    _out_ UBYTE *serv_type)
{
    STATUS status = ERROR;
    LOCATOR serv_loc = {0};
    SYSTEM_STATUS sstatus = DP_API_STATUS_NOT_OK;
    EPG_SERVICE_INFO serv_info = {{0}};

    serv_loc.loc_type = LOCATOR_TYPE_DVB_SERVICE;
    serv_loc.loc.srv_ref.service_id = serv_ref->service_id;
    serv_loc.loc.srv_ref.transport_stream_id = serv_ref->transport_stream_id;
    serv_loc.loc.srv_ref.original_network_id = serv_ref->original_network_id;

    status = LPSSERVICE_GetEPGServiceInfoFromServiceLocator(&serv_loc, &serv_info);
    if (status == OK)
    {
        *serv_type = serv_info.serv_type;
        sstatus = DP_API_STATUS_OK;
    }

    return sstatus;
}

/*******************************************************************************
 *                        Static Function Definition                           *
 ******************************************************************************/
static SYSTEM_STATUS NvramReadService(NVRAM_BOOKED_PROGRAM *booked, UBYTE type_of_nvram_data ,USHORT nvram_index,void *data)
{
//    NVRAM_BOOKED_PROGRAM *booked_program = NULL;
    NVRAM_CARD_SLOT_PPVDATA ppv_data = {0};
    ULONG *expiration_date = NULL;
    UBYTE *ppv_card_slot_num = NULL;
    UBYTE *ppv_viewed_flag = NULL;
    XDATA *pData = NULL;
    XSTATUS xstatus = XSTATUS_OK;
    CA_IPPV_ACCOUNT_SLOT_DATA                   ippv_acc_data;
    CA_EXTRA_ACCOUNT_SLOT_DATA_WITH_SERIES_ID   purchase_id_extra_data;

    switch(type_of_nvram_data )
    {
#if 0
        case DBP_NV_DATA_ID_BOOKED_PROGRAM:
            booked_program = ((NVRAM_BOOKED_PROGRAM *)data);
            if(booked_program != NULL)
            {
                xstatus = STORAGE_API_GetBookedProgram(booked_program,nvram_index);
            }
            break;
#endif

        case DBP_NV_DATA_ID_PPV_CARD_SLOT_NUM:
            ppv_card_slot_num = ((UBYTE *)data);
            if(ppv_card_slot_num != NULL)
            {
                xstatus = STORAGE_API_GetCardPPVData(&ppv_data,nvram_index);
                *ppv_card_slot_num = ppv_data.card_slot_ref;
            }
            break;

        case DBP_NV_DATA_ID_PPV_VIEWED_FLAG:
            ppv_viewed_flag = ((UBYTE *)data);
            if(ppv_viewed_flag != NULL)
            {
                xstatus = STORAGE_API_GetCardPPVData(&ppv_data,nvram_index);
                *ppv_viewed_flag = ppv_data.viewed_flag;
            }
            break;

        case DBP_NV_DATA_ID_PPV_VIEWED_FLAG_TRY_STREAM:
            ppv_viewed_flag = ((UBYTE *)data);
            if (ppv_viewed_flag != NULL)
            {
                xstatus = STORAGE_API_GetCardPPVData(&ppv_data,nvram_index);
                if ((ppv_data.card_slot_ref != DBP_CARD_SLOT_INVALID)
                    && (ppv_data.card_slot_ref != DBP_ILLEGAL_PPV_SLOT)
                    && (xstatus == XSTATUS_OK))
                {
                    /*Get the viewed status from CA */
                    xstatus = APICaReadCardSlot(CA_ACCOUNT_SLOT_PPV,
                            (TAG)(ULONG)ppv_data.card_slot_ref,
                        (void *)(&ippv_acc_data),
                        TYPE_EXTRA_ACCOUNT_SLOT_DATA_WITH_SERIES_ID,
                        (void *)&(purchase_id_extra_data));
                    xstatus |= APICaEventReadAccountSlotByTag(CA_ACCOUNT_SLOT_PPV,
                        (TAG)(ULONG)booked->ppv_slot,
                        (void *)&ippv_acc_data,
                        (void *)&purchase_id_extra_data);

                    if (xstatus == XSTATUS_OK)
                    {
                        *ppv_viewed_flag = ippv_acc_data.viewed;
                    }
                }
            }
            break;

        case DBP_NV_DATA_ID_PPV_EXPIRATION_DATE:
            expiration_date = (ULONG *)data;
            if (NULL != data)
            {
                xstatus = STORAGE_API_GetCardPPVData(&ppv_data,nvram_index);
                *expiration_date = ppv_data.expiration_date;
            }
            break;

        case DBP_NV_DATA_ID_PPV_EXPIRATION_DATE_TRY_STREAM:
            expiration_date = (ULONG *)data;
            if (expiration_date != NULL)
            {
                xstatus = STORAGE_API_GetCardPPVData(&ppv_data,nvram_index);
                if((ppv_data.card_slot_ref != DBP_CARD_SLOT_INVALID )
                    && (ppv_data.card_slot_ref != DBP_ILLEGAL_PPV_SLOT)
                    && (xstatus == XSTATUS_OK))
                {
                    xstatus = APICaReadCardSlot(CA_ACCOUNT_SLOT_PPV,
                            (TAG)(ULONG)ppv_data.card_slot_ref,
                        (void *)(&ippv_acc_data),
                        TYPE_EXTRA_ACCOUNT_SLOT_DATA_WITH_SERIES_ID,
                        (void *)&(purchase_id_extra_data));
                    xstatus |= APICaEventReadAccountSlotByTag(CA_ACCOUNT_SLOT_PPV,
                        (TAG)(ULONG)booked->ppv_slot,
                        (void *)&ippv_acc_data,
                        (void *)&purchase_id_extra_data);

                    if(xstatus == OK)
                    {
                        *expiration_date = ippv_acc_data.expiration_date;
                    }
                    else if (xstatus == GCA_CARD_ERROR)
                    {
                        *expiration_date = ppv_data.expiration_date;
                    }
                }
                else
                {
                    *expiration_date = 0;
                    xstatus = XSTATUS_OK;
                }
            }
            break;

        case DBP_NV_DATA_ID_CA_SERV_DATA:
            pData = (XDATA *)data;
            if (pData != NULL)
            {
                xstatus = STORAGE_API_GetCardPPVData(&ppv_data,nvram_index);
                if((ppv_data.card_slot_ref != DBP_CARD_SLOT_INVALID)
                    && (ppv_data.card_slot_ref != DBP_ILLEGAL_PPV_SLOT)
                    && (xstatus == XSTATUS_OK))
                {
                    xstatus = APICaReadCardSlot(CA_ACCOUNT_SLOT_PPV,
                                                (TAG)(ULONG)ppv_data.card_slot_ref,
                                                (void *)(&ippv_acc_data),
                                                TYPE_EXTRA_ACCOUNT_SLOT_DATA_WITH_SERIES_ID,
                                                (void *)&(purchase_id_extra_data));

                    PVR_LOG_INFO1((" GetPropData: APICaReadCardSlot : "\
                        "ppv_data.card_slot_ref = %d, purchase_id_extra_data.ca_service_id = %d",
                        ppv_data.card_slot_ref,purchase_id_extra_data.ca_service_id));

                    if(xstatus == XSTATUS_OK)
                    {
                        pData->data[0] = IPPV_RECORD_HANDLE_DESCRIPTOR_TAG;
                        pData->data[1] = IPPV_RECORD_HANDLE_DESCRIPTOR_LENGTH;

                        pData->data[2] = 0;
                        pData->data[3] = ppv_data.card_slot_ref;
#ifndef CPU_BIG_ENDIAN
                        pData->data[4] = (purchase_id_extra_data.ca_service_id >> 24) & 0x000000FFUL;
                        pData->data[5] = (purchase_id_extra_data.ca_service_id >> 16) & 0x000000FFUL;
                        pData->data[6] = (purchase_id_extra_data.ca_service_id >> 8) & 0x000000FFUL;
                        pData->data[7] = (purchase_id_extra_data.ca_service_id) & 0x000000FFUL;
#else
                        memcpy(&(pData->data[4]),&(purchase_id_extra_data.ca_service_id),sizeof(ULONG));
#endif
                        pData->length = CA_SERV_DATA_LENGTH;
                    }
                }
            }
            break;

        default:
            break;
    }

    return XSTATUS_TO_SYSTEM_STATUS(xstatus);
}

