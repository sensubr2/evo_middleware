/*****************************************************************************
*  Copyright (c) 2014  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name      : Evolution Metadata (EMD)
*  Task/Module Name  : Service
*  File Name         : service_util.h
*  Author            : Shruthi M
*  Originated        : 15/2/2015
*
*  Description       : This file contains declaration of functions to parse Service
*                      related objects.
******************************************************************************
*  Last Modification  (Ref. ClearCase for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/

/* ANSI Includes */
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <nds/xstd.h>

/* General includes */
#include "type.h"
#include "ucos.h"
#include "xtvtypes.h"
#include "device.h"

/*API Includes*/
#include "apitype.h"
#include "api_cmm.h"
#include "apixdbg.h"
#include "apisienq.h"
#include "apisvm.h"
#include "apirtc.h"

/*Intermodule Includes*/
#include "cmi_cmm.h"
#include "coredbg.h"
#include "database.h"
#include "systemlocator.h"
#include "systemstring.h"
#include "systemutil_thread.h"
#include "cmdc_property.h"
#include "cmdc_api.h"
#include "cmdc_api_pb.h"
#include "system_common.h"
#include "cmdc_api_common.h"
#include "cmdc_filter_sort.h"
#include "rtc.h"
#include "sienq.h"
#include "si_nq.h"
#include "oob.h"
#include "coretask.h"
#include "ca_core.h"
#include "mhcmwif.h"
#include "dbmevent.h"
#include "mem_obj.h"
#include "dp_common.h"
#include "service_cfg.h"
#include "coresock.h"

#ifdef IP_REF_SI_CLIENT
#include "diag_log.h"
#include "ref_client_api.h"
#include "ral.h"
#else
#include "cal_sienq.h"
#include "cal_cmdc_common_pb.h"
#include "cal.h"
#endif

/*JSON parser includes*/
#include "json_parser_util_api.h"
#include "json_parser_util_int.h"

#include "service_log.h"
#include "service_util.h"

/*SafeC Includes*/
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"


/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72 +e607*/

/* This should be in sync with ENUM MULTICAST_ADDR_TYPE */
/* TODO: This is using Cal Enum values. Need to sync it with CMDC value */
static char *multicast_addr_type_str[] =
{
    "ipv4asm",
    "ipv4ssm",
    "ipv6asm",
    "ipv6ssm"
};

/* This should be in sync with ENUM ABR_MODE */
/* TODO: This is using Cal Enum values. Need to sync it with CMDC value */
static char *abr_mode_str[] =
{
    "hlsabr",
    "ndsabr",
    "smoothabr",
    "mpegdashabr",
};

#define ABR_DELIVERY_JSON_FORMAT        "{\"type\":\"abr\",\"uri\":\"%s\",\"mode\":\"%s\",\"restartType\":\"%s\"," \
                            "\"restartWindow\":%lu,\"externalServiceId\":\"%s\"}"

#define MULTICAST_DELIVERY_JSON_FORMAT  "{\"type\":\"multicast\",\"groupAddr\":%s,\"addrType\":\"%s\"," \
                            "\"port\":%d,\"externalServiceId\":\"%s\"}"

#define SAT_DELIVERY_JSON_FORMAT        "{\"type\":\"satellite\",\"fec\":%d,\"frequency\":%lu," \
                            "\"modulation\":%d,\"orbitalPosition\":%d,\"polarisation\":%d,\"symbolRate\":%lu,\"westEastFlag\":%d}"

#define PRICE_INFO_FREE     "FREE"

/* Static Functions */
static SYSTEM_STATUS FillServiceDeliveryDetails(
                        uint8_t *           json,
                        uint32_t            json_length,
                        uint32_t *          ui_index,
                        void *              base_object,
                        uint32_t            object_index,
                        uint8_t *           key,
                        JSON_VALUE_TYPE     value_type,
                        void **             value,
                        bool *              skip_value);

static char *getAbrModeStr(ABR_MODE abr_mode);

static char *getMcAddrTypeStr(MULTICAST_ADDR_TYPE addr_type);

/******************************************************************************/
/* Local funcitons starts from here */

static SYSTEM_STATUS FillServiceDeliveryDetails(
                        uint8_t *           json,
                        uint32_t            json_length,
                        uint32_t *          ui_index,
                        void *              base_object,
                        uint32_t            object_index,
                        uint8_t *           key,
                        JSON_VALUE_TYPE     value_type,
                        void **             value,
                        bool *              skip_value)
{
    /* There are no failures, in future it might happen
       when we add mandatory parameter check */
    SYSTEM_STATUS          status = SYSTEM_STATUS_OK;
    JSON_SERVICE_DELIVERY* json_service_delivery = (((JSON_SERVICE_DELIVERY *)base_object) + object_index);

    *skip_value = FALSE;

    switch (value_type)
    {
    case JVT_STRING:
        if (!STRING_COMPARE(key, "type"))
        {
            *value = &(json_service_delivery->type);
        }
        else if (!STRING_COMPARE(key, "uri"))
        {
            *value = &(json_service_delivery->json_delivery_info.abr_delivery.uri);
        }
        else if (!STRING_COMPARE(key, "mode"))
        {
            *value = &(json_service_delivery->json_delivery_info.abr_delivery.abr_mode);
        }
        else if (!STRING_COMPARE(key, "restartType"))
        {
            *value = &(json_service_delivery->json_delivery_info.abr_delivery.restart_type);
        }
        else if (!STRING_COMPARE(key, "groupAddr"))
        {
            *value = &(json_service_delivery->json_delivery_info.multicast_delivery.group_addr);
        }
        else if (!STRING_COMPARE(key, "addrType"))
        {
            *value = &(json_service_delivery->json_delivery_info.multicast_delivery.multicast_addr_type);
        }
        else
        {
            *value = NULL;
            *skip_value = TRUE;
        }
        break;

    case JVT_NUMBER:
        if (!STRING_COMPARE(key, "restartWindow"))
        {
            *value = &(json_service_delivery->json_delivery_info.abr_delivery.restart_window);
        }
        else if (!STRING_COMPARE(key, "port"))
        {
            *value = &(json_service_delivery->json_delivery_info.multicast_delivery.port);
        }
        else
        {
            *value = NULL;
            *skip_value = TRUE;
        }
        break;

    default:
        {
            *value = NULL;
            *skip_value = TRUE;
        }
        break;
    }

    return status;
}

static char *getAbrModeStr(ABR_MODE abr_mode)
{
    char *abrmode_str = "";

    switch(abr_mode)
    {
        case HLSABR:
            abrmode_str = "hlsabr";
            break;
        case NDSABR:
            abrmode_str = "ndsabr";
            break;
        case SMOOTHABR:
            abrmode_str = "smoothabr";
            break;
        case MPEGDAHABR:
            abrmode_str = "mpegdashabr";
            break;
        default:
            break;
    }

    return abrmode_str;
}

static char *getMcAddrTypeStr(MULTICAST_ADDR_TYPE addr_type)
{
    char *addr_type_str = "";

    switch(addr_type)
    {
        case IPV4ASM:
            addr_type_str = "ipv4asm";
            break;
        case IPV4SSM:
            addr_type_str = "ipv4ssm";
            break;
        case IPV6ASM:
            addr_type_str = "ipv6asm";
            break;
        case IPV6SSM:
            addr_type_str = "ipv6ssm";
            break;
        default:
            break;
    }

    return addr_type_str;
}

/* Local funcitons ends here */
/******************************************************************************/


/******************************************************************************
*  Function Name : DBS_UTIL_ParseServiceDelivery
******************************************************************************/
/*!
*  \brief         This function will parse Service Delivery passed in JSON format
*                 and populate JSON_SERVICE_DELIVERY structure.
*  \param         [in]json - Service Delivery in JSON format.
*                 [in]json_length - length of Servcie Delivery JSON.
*                 [out]serv_delivery - The delivery Structure to be filled.
*
*  \return        SYSTEM_STATUS_NOT_OK  - Failed to process
*                 SYSTEM_STATUS_OK      - Processed successfully.
******************************************************************************/
SYSTEM_STATUS DBS_UTIL_ParseServiceDelivery(_in_ const char *json, _in_ uint32_t  length,
    _out_ JSON_SERVICE_DELIVERY *json_serv_delivery)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;
    uint32_t    ui_index = 0;

    DBS_DECLARE_FUNCTION("DBS_UTIL_ParseServiceDelivery");
    DBS_LOG_FN_ENTRY();

    if (!json || !json_serv_delivery || !length)
    {
        DBS_LOG_ERROR(("Input Parameter is NULL!!!"));
    }
    else if (!SYSTEM_STATUS_IS_OK(status =  JSON_PARSER_UTIL_API_ReadObject(
        (uint8_t *)json, length, &ui_index, json_serv_delivery, FillServiceDeliveryDetails)))
    {
        DBS_LOG_ERROR(("Parsing Service Delivery failed with 0x%08X", status));
    }
    else
    {
        DBS_LOG_INFO1(("Parsing Service Delivery Succeeded"));
    }

    DBS_LOG_FN_EXIT(status);
    return status;
}

#ifdef IP_CMDC_SI_CLIENT
SYSTEM_STATUS DBS_UTIL_CalCreateDeliveryJson(_in_ SERVICE_DELIVERY  *service_delivery,
                                                     _in_ SERVICE_REF       serv_ref,
                                                     _out_ char             *service_delivery_json)
{
    SYSTEM_STATUS   status = SYSTEM_STATUS_NOT_OK;
    char            dvb_uri[MAX_TEMP_STRING_LENGTH] = {0};
    char            restart_type[MAX_TEMP_STRING_LENGTH] = {0};

    DBS_DECLARE_FUNCTION("DBS_UTIL_CalCreateDeliveryJson");
    DBS_LOG_FN_ENTRY();

    if ((service_delivery_json!=NULL) && (service_delivery!=NULL))
    {
        sprintf(dvb_uri, "dvb://%x.%x.%x", serv_ref.original_network_id,
            serv_ref.transport_stream_id,serv_ref.service_id);

        switch(service_delivery->del_type)
        {
            case CMDC_API_PB_SERVICE_DELIVERY_TYPE_ABR:
            {
                if ( CMDC_API_PB_SERVICE_DELIVERY_RESTART_TYPE_EVENT == service_delivery->delivery_info.abr_delivery.restart_type )
                {
                    strcpy(restart_type, CMDC_SERVICE_DELIVERY_RESTART_TYPE_EVENT_STR);
                }
                else if ( CMDC_API_PB_SERVICE_DELIVERY_RESTART_TYPE_WINDOW == service_delivery->delivery_info.abr_delivery.restart_type )
                {
                    strcpy(restart_type, CMDC_SERVICE_DELIVERY_RESTART_TYPE_WINDOW_STR);
                }
                else
                {
                    DBS_LOG_ERROR(("Error: Service Delivery Restart Type is undefined!"));
                }

                sprintf(service_delivery_json,ABR_DELIVERY_JSON_FORMAT,
                            service_delivery->delivery_info.abr_delivery.uri,
                            getAbrModeStr(service_delivery->delivery_info.abr_delivery.abr_mode),
                            restart_type,
                            service_delivery->delivery_info.abr_delivery.restart_window,
                            dvb_uri);
            }
            status = SYSTEM_STATUS_OK;
            break;

            case CMDC_API_PB_SERVICE_DELIVERY_TYPE_MULTICAST:
            {
                sprintf(service_delivery_json,MULTICAST_DELIVERY_JSON_FORMAT,
                            service_delivery->delivery_info.multicast_delivery.group_addr,
                            getMcAddrTypeStr(service_delivery->delivery_info.multicast_delivery.multicast_addr_type),
                            service_delivery->delivery_info.multicast_delivery.port,
                            dvb_uri);
            }
            status = SYSTEM_STATUS_OK;
            break;

            default:
                status = SYSTEM_STATUS_NOT_OK;
                break;
        }
    }

    DBS_LOG_FN_EXIT(status);
    return status;
}
#endif

SYSTEM_STATUS DBS_UTIL_BatCreateDeliveryJson(_in_ DELIVERY_DESC    *delivery_desc,
                                                     _in_ SERVICE_REF      serv_ref,
                                                     _out_ char            *service_delivery_json)
{
    SYSTEM_STATUS   status = SYSTEM_STATUS_NOT_OK;
    char            dvb_uri[MAX_TEMP_STRING_LENGTH] = {0};
    uint8_t         delivery_type;
    struct in_addr  IPAddr;

    DBS_DECLARE_FUNCTION("DBS_UTIL_BatCreateDeliveryJson");
    DBS_LOG_FN_ENTRY();

    if ((service_delivery_json!=NULL) && (delivery_desc!=NULL) && (delivery_desc->tag!=0x00))
    {
        delivery_type = (uint8_t)DBS_DB_GetServiceDeliveryType(
                                                ConvertCoreDelTagToApiDelTag(delivery_desc->tag));

        switch (delivery_type)
        {
            case SERVICE_DELIVERY_TYPE_SAT:
            {
                sprintf(service_delivery_json,SAT_DELIVERY_JSON_FORMAT,
                delivery_desc->network.satellite.FEC_inner,
                delivery_desc->network.satellite.frequency,
                delivery_desc->network.satellite.modulation,
                delivery_desc->network.satellite.orbital_position,
                delivery_desc->network.satellite.polarisation,
                delivery_desc->network.satellite.symbol_rate,
                delivery_desc->network.satellite.west_east_flag);
            }
            status = SYSTEM_STATUS_OK;
            break;

            case SERVICE_DELIVERY_TYPE_IP:
            {
                IPAddr.s_addr = delivery_desc->network.ip.address.ip_address.address.IPv4_Address;

                sprintf(dvb_uri, "dvb://%x.%x.%x", serv_ref.original_network_id,
                    serv_ref.transport_stream_id,serv_ref.service_id);

                sprintf(service_delivery_json,MULTICAST_DELIVERY_JSON_FORMAT,
                    inet_ntoa(IPAddr),
                    getMcAddrTypeStr(IPV4ASM),     //Hardcoding as "ipv4asm" as DELIVERY_DESC doesn't hold this info.
                    delivery_desc->network.ip.port,
                    dvb_uri);
            }
            status = SYSTEM_STATUS_OK;
            break;
            case SERVICE_DELIVERY_TYPE_CABLE:
                /*At present Delivery Jason not required for CABLE*/
                status = SYSTEM_STATUS_OK;
            break;

            default:
                DBS_LOG_ERROR(("Invalid Service Delivery Type:%d", delivery_type));
                status = SYSTEM_STATUS_NOT_OK;
                break;
        }
    }
    else
    {
        DBS_LOG_ERROR(("Invalid Delivery Tag input "));
    }

    DBS_LOG_FN_EXIT(status);
    return status;
}

STATUS DBS_UTIL_GetDeliveryStruct(const char            *json,
                                JSON_SERVICE_DELIVERY   *json_serv_delivery,
                                SERVICE_DELIVERY        *serv_delivery)
{
    STATUS status = ERROR;
    JSON_STRING_OBJECT *str_obj = NULL;

    DBS_DECLARE_FUNCTION("DBS_UTIL_GetDeliveryStruct");
    DBS_LOG_FN_ENTRY();

    if (!json_serv_delivery->type.length)
    {
        DBS_LOG_ERROR(("DBS_UTIL_GetDeliveryStruct : JSON Delivery structure is NULL"));
        goto Exit;
    }

    str_obj = &json_serv_delivery->type;
    if (!strncmp(&json[str_obj->start_index], CMDC_SERVICE_DELIVERY_TYPE_ABR_STR, str_obj->length))
    {
        serv_delivery->del_type = CMDC_API_PB_SERVICE_DELIVERY_TYPE_ABR;

        /* URI */
        memset(serv_delivery->delivery_info.abr_delivery.uri, 0,
            json_serv_delivery->json_delivery_info.abr_delivery.uri.length+1);
        memcpy(serv_delivery->delivery_info.abr_delivery.uri,
            &json[json_serv_delivery->json_delivery_info.abr_delivery.uri.start_index],
            json_serv_delivery->json_delivery_info.abr_delivery.uri.length);

        /* URI Length */
        serv_delivery->delivery_info.abr_delivery.uri_length =
            json_serv_delivery->json_delivery_info.abr_delivery.uri.length;

        /* ABR Mode*/
        str_obj = &json_serv_delivery->json_delivery_info.abr_delivery.abr_mode;
        if (!strncmp(&json[str_obj->start_index], (const char *)abr_mode_str[HLSABR], str_obj->length))
        {
            serv_delivery->delivery_info.abr_delivery.abr_mode = HLSABR;
        }
        else if (!strncmp(&json[str_obj->start_index], (const char *)abr_mode_str[NDSABR], str_obj->length))
        {
            serv_delivery->delivery_info.abr_delivery.abr_mode = NDSABR;
        }
        else if (!strncmp(&json[str_obj->start_index], (const char *)abr_mode_str[SMOOTHABR], str_obj->length))
        {
            serv_delivery->delivery_info.abr_delivery.abr_mode = SMOOTHABR;
        }
        else if (!strncmp(&json[str_obj->start_index], (const char *)abr_mode_str[MPEGDAHABR], str_obj->length))
        {
            serv_delivery->delivery_info.abr_delivery.abr_mode = MPEGDAHABR;
        }

        /* Restart Type*/
        str_obj = &json_serv_delivery->json_delivery_info.abr_delivery.restart_type;
        if (!strncmp(&json[str_obj->start_index], (const char *)CMDC_SERVICE_DELIVERY_RESTART_TYPE_EVENT_STR,
            str_obj->length))
        {
            serv_delivery->delivery_info.abr_delivery.restart_type = CMDC_API_PB_SERVICE_DELIVERY_RESTART_TYPE_EVENT;
        }
        else if (!strncmp(&json[str_obj->start_index], (const char *)CMDC_SERVICE_DELIVERY_RESTART_TYPE_WINDOW_STR,
            str_obj->length))
        {
            serv_delivery->delivery_info.abr_delivery.restart_type = CMDC_API_PB_SERVICE_DELIVERY_RESTART_TYPE_WINDOW;
        }
        else
        {
            serv_delivery->delivery_info.abr_delivery.restart_type = CMDC_API_PB_SERVICE_DELIVERY_RESTART_TYPE_UNDEF;
        }

        /* Restart Window */
        serv_delivery->delivery_info.abr_delivery.restart_window =
            (ULONG)xint64_t_low(&(json_serv_delivery->json_delivery_info.abr_delivery.restart_window));

        status = OK;
    }
    else if (!strncmp(&json[str_obj->start_index], CMDC_SERVICE_DELIVERY_TYPE_MULTICAST_STR, str_obj->length))
    {
        serv_delivery->del_type = CMDC_API_PB_SERVICE_DELIVERY_TYPE_MULTICAST;

        /* Addr Type*/
        str_obj = &json_serv_delivery->json_delivery_info.multicast_delivery.multicast_addr_type;
        if (!strncmp(&json[str_obj->start_index], (const char *)multicast_addr_type_str[IPV4ASM], str_obj->length))
        {
            serv_delivery->delivery_info.multicast_delivery.multicast_addr_type = IPV4ASM;
        }
        else if (!strncmp(&json[str_obj->start_index], (const char *)multicast_addr_type_str[IPV4SSM], str_obj->length))
        {
            serv_delivery->delivery_info.multicast_delivery.multicast_addr_type = IPV4SSM;
        }
        else if (!strncmp(&json[str_obj->start_index], (const char *)multicast_addr_type_str[IPV6ASM], str_obj->length))
        {
            serv_delivery->delivery_info.multicast_delivery.multicast_addr_type = IPV6ASM;
        }
        else if (!strncmp(&json[str_obj->start_index], (const char *)multicast_addr_type_str[IPV6SSM], str_obj->length))
        {
            serv_delivery->delivery_info.multicast_delivery.multicast_addr_type = IPV6SSM;
        }

        /* Group Addr*/
        str_obj = &json_serv_delivery->json_delivery_info.multicast_delivery.group_addr;
        memset(serv_delivery->delivery_info.multicast_delivery.group_addr, 0, str_obj->length+1);
        memcpy(serv_delivery->delivery_info.multicast_delivery.group_addr,
            &json[str_obj->start_index], str_obj->length);

        /* Addr Length */
        serv_delivery->delivery_info.multicast_delivery.addr_length =
            json_serv_delivery->json_delivery_info.multicast_delivery.group_addr.length;

        /* Port */
        serv_delivery->delivery_info.multicast_delivery.port =
            xint64_t_low(&(json_serv_delivery->json_delivery_info.multicast_delivery.port));

        status = OK;
    }
    else
    {
        DBS_LOG_ERROR(("DBS_UTIL_GetDeliveryStruct : Only \"abr\" and \"multicast\" delivery type supported"));
    }

Exit:
    DBS_LOG_FN_EXIT(status);
    return status;
}

/******************************************************************************
*  Function Name : DBS_UTIL_ParsePriceInfoAndNameFromServiceName
******************************************************************************/
/*!
*  \brief         This function will parse price info associated coming in service name.
*                   For service name coming as NATIONAL GEOGRAPHIC HD @ Rs 19 - price info is 19.
*                   For service name coming as Airtel Welcome @ FREE - price info is FREE.
*  \param         [in]service_name_with_price_info - service_name with price info.
*                     [out]service_name - service_name without price info.
*                     [out]name_length - service_name string length.
*                     [out]price_length - price info string length.
*
*  \return        SYSTEM_STATUS_NOT_OK  - Failed to process
*                 SYSTEM_STATUS_OK      - Processed successfully.
******************************************************************************/
SYSTEM_STATUS DBS_UTIL_ParsePriceInfoAndNameFromServiceName(_in_ const char *service_name_with_price_info,
                                                                            _out_ char *service_name,
                                                                            _out_ char *price_info,
                                                                            _out_ USHORT *name_length,
                                                                            _out_ USHORT *price_length)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;
    char *price_ptr = NULL;
    char *name_ptr = NULL;

    DBS_DECLARE_FUNCTION("DBS_UTIL_ParsePriceInfoAndNameFromServiceName");
    DBS_LOG_FN_ENTRY();

    if((EOK == strstr_s((char*)service_name_with_price_info, MAX_SERVICE_NAME,
        g_dbs_configurations.price_delimiter, MAX_PRICE_INFO_DELIMITER_LENGTH, &price_ptr)) && (price_ptr != NULL))
    {
        DBS_LOG_INFO1(("Price Info found for service_name[%s]", service_name_with_price_info));
        /*Save a copy of price_ptr pointing to "@ RS 19" for parsing service name without price info.*/
        name_ptr = price_ptr;
        /*Traverse till end of delimiter.*/
        price_ptr += strlen(g_dbs_configurations.price_delimiter);
        if(EOK == strcpy_s((char *)price_info, MAX_PRICE_INFO,(const char*) price_ptr))
        {
            DBS_LOG_INFO1(("Price Info[%s]", price_info));
            /*Below statement is to just to avoid warning in release mode.*/
            status = SYSTEM_STATUS_OK;
        }
    }
    else if((EOK == strcasestr_s((char*)service_name_with_price_info, MAX_SERVICE_NAME,
        g_dbs_configurations.free_delimiter, MAX_PRICE_INFO_DELIMITER_LENGTH, &price_ptr)) && (price_ptr != NULL))
    {
        DBS_LOG_INFO1(("Price Info found as FREE service_name[%s]", service_name_with_price_info));
        /*Save a copy of price_ptr pointing to "@ FREE" for parsing service name without price info.*/
        name_ptr = price_ptr;
        if(EOK == strcpy_s((char *)price_info, MAX_PRICE_INFO,(const char*) PRICE_INFO_FREE))
        {
            DBS_LOG_INFO1(("Price Info[%s]", price_info));
            /*Below statement is to just to avoid warning in release mode.*/
            status = SYSTEM_STATUS_OK;
        }
    }

    if(name_ptr != NULL)
    {
        /*Remove extra space before price/free delimiter*/
        name_ptr--;
        if(EOK == strncpy_s((char *)service_name, MAX_SERVICE_NAME, (const char *) service_name_with_price_info, (name_ptr - service_name_with_price_info)))
        {
            /*Null terminate the service name*/
            service_name[name_ptr - service_name_with_price_info] = '\0';
            status = SYSTEM_STATUS_OK;
        }
    }
    else
    {
        if(EOK == strcpy_s((char *)service_name, MAX_SERVICE_NAME, (const char *) service_name_with_price_info))
        {
            DBS_LOG_INFO1(("Service name[%s]", service_name));
            /*Below statement is to just to avoid warning in release mode.*/
            status = SYSTEM_STATUS_OK;
        }
    }

    *name_length = strlen(service_name);
    *price_length = strlen(price_info);

    DBS_LOG_FN_EXIT(status);
    return status;
}

