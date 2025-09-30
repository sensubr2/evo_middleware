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
#ifndef _SERVICE_UTIL_H_
#define _SERVICE_UTIL_H_


/*Structure to fill abr delivery object*/
typedef struct json_abr_delivery
{
    JSON_STRING_OBJECT uri;
    JSON_STRING_OBJECT abr_mode;
    JSON_STRING_OBJECT restart_type;
    xint64_t           restart_window;
} JSON_ABR_DELIVERY;

/*Structure to fill multicast delivery object*/
typedef struct json_multicast_delivery
{
    JSON_STRING_OBJECT multicast_addr_type;
    JSON_STRING_OBJECT group_addr;
    xint64_t           port;
} JSON_MULTICAST_DELIVERY;


/* Structure to fill service delivery object */
typedef struct _JSON_SERVICE_DELIVERY_
{
    JSON_STRING_OBJECT type;
    union
    {
       JSON_ABR_DELIVERY abr_delivery;
       JSON_MULTICAST_DELIVERY multicast_delivery;
    } json_delivery_info;
} JSON_SERVICE_DELIVERY;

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
    _out_ JSON_SERVICE_DELIVERY *json_serv_delivery);

#ifdef IP_CMDC_SI_CLIENT
SYSTEM_STATUS DBS_UTIL_CalCreateDeliveryJson(_in_ SERVICE_DELIVERY  *service_delivery,
                                                     _in_ SERVICE_REF       serv_ref,
                                                     _out_ char             *service_delivery_json);

#endif
SYSTEM_STATUS DBS_UTIL_BatCreateDeliveryJson(_in_ DELIVERY_DESC     *delivery_desc,
                                                     _in_ SERVICE_REF       serv_ref,
                                                     _out_ char             *service_delivery_json);

STATUS DBS_UTIL_GetDeliveryStruct(const char              *json,
                                JSON_SERVICE_DELIVERY   *json_serv_delivery,
                                SERVICE_DELIVERY        *serv_delivery);

SYSTEM_STATUS DBS_UTIL_ParsePriceInfoAndNameFromServiceName(_in_ const char *service_name_with_price_info,
                                                                            _out_ char *service_name,
                                                                            _out_ char *price_info,
                                                                            _out_ USHORT *name_length,
                                                                            _out_ USHORT *price_length);

#endif /* _SERVICE_UTIL_H_ */

