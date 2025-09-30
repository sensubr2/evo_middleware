/*****************************************************************************
*  Copyright (c) 1997-99  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Broadcast Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name     : CORE
*  Task/Module Name : CAL
*  File Name        :
*  Author           : Deepika Kini
*  Originated       : 8/5/2012
*
*  Description      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.26  $$Author:     $$Date:     $
*
******************************************************************************/
#ifdef CAL_CONFIG_DOC_SUPPORT
/*Standard Includes*/
#include <stdint.h>
#include <stdio.h>
#include <string.h>

/* General includes */
#include "type.h"
#include "ucos.h"
#include "xtvtypes.h"
#include "device.h"

/*API Includes*/
#include "apitype.h"
#include "api_cmm.h"
#include "apisvm.h"
#include "apirtc.h"

/*Intermodule includes*/
#include "cmdc_api.h"
#include "cmdc_api_pb.h"
#include "cmdc_api_common.h"
#include "cmdc_property.h"
#include "coredbg.h"
#include "coresock.h"
#include "provmgr.h"
#include "rtc.h"
#include "database.h"
#include "apisienq.h"
#include "sienq.h"
#include "si_nq.h"
#include "oob.h"
#include "cal_sienq.h"
#include "hdivideo.h"
#include "dldcore.h"
/*Intramodule includes*/
#include "cal_cmdc_common_pb.h"
#include "cal.h"
#include "ca_core.h"

#ifdef IP_CMDC_SI_CLIENT
static BOOLEAN siParseFlag = FALSE;
static BOOLEAN caParseFlag = FALSE;
static BOOLEAN swdlParseFlag = FALSE;



/* CQ1266623 */
#define PROV_INFO_SIZE 1

static USAGE GetCalUsageType(uint32_t usagetype);
static MODE GetCalModeType(uint32_t modetype);
static ADDRESS_TYPE GetCalAddressType(uint32_t addresstype);

static STATUS ConfigDoc_Response_Usage(OOBTUNNEL *oobdata,CAL_CMDC_RESPONSE_OBJECT *current_response);
static STATUS ConfigDoc_Response_Mode(OOBTUNNEL *oobdata,CAL_CMDC_RESPONSE_OBJECT *current_response);
static STATUS ConfigDoc_Response_CA_System_ID(OOBTUNNEL *oobdata,CAL_CMDC_RESPONSE_OBJECT *current_response);
static STATUS ConfigDoc_Response_Hardware_ID_Manufacturer_ID_And_Model_ID(OOBTUNNEL *oobdata,CAL_CMDC_RESPONSE_OBJECT *current_response);


static STATUS ConfigDoc_Response_DestAddress(OOBTUNNEL *oobdata,CAL_CMDC_RESPONSE_OBJECT *current_response);


static STATUS ConfigDoc_Address_AddressType(ADDRESS *address_info,CAL_CMDC_RESPONSE_OBJECT *current_response, ULONG usage);
static STATUS ConfigDoc_Address_Address(ADDRESS *address_info,CAL_CMDC_RESPONSE_OBJECT *current_response, ULONG usage);
static STATUS ConfigDoc_Address_Port(ADDRESS *address_info,CAL_CMDC_RESPONSE_OBJECT *current_response, ULONG usage);


static STATUS set_swdl_address(OOBTUNNEL *oob_tunnel, PRIV_PROV_INFO_TYPE prov_type);

static STATUS Retrieve_ConfigDocInfo(OOBTUNNEL *oob_tunnel,
                                         CAL_CMDC_RESPONSE_OBJECT *current_response);
static STATUS Set_ConfigDocInfo(OOBTUNNEL *oob_tunnel);


typedef STATUS (*CONFIGDOC_RESPONSE_HANDLER)(OOBTUNNEL *oobdata, CAL_CMDC_RESPONSE_OBJECT *current_response);

CONFIGDOC_RESPONSE_HANDLER f_cmdc_configdoc_response[]={
                                              ConfigDoc_Response_Usage ,
                                              ConfigDoc_Response_Mode,
                                              ConfigDoc_Response_CA_System_ID,
                                              ConfigDoc_Response_Hardware_ID_Manufacturer_ID_And_Model_ID,
                                              ConfigDoc_Response_DestAddress,
                                              NULL};

static STATUS retrieve_Box_Configurations(STB_IDENTITY_EX *stb_properties);


typedef STATUS (*CONFIGDOC_IPADDRESS_RESPONSE_HANDLER)(ADDRESS *address_info, CAL_CMDC_RESPONSE_OBJECT *current_response, ULONG usage);

CONFIGDOC_IPADDRESS_RESPONSE_HANDLER f_cmdc_address_response[]={
                                            ConfigDoc_Address_AddressType,
                                            ConfigDoc_Address_Address,
                                            ConfigDoc_Address_Port,
                                            NULL};

/******************************************************************************
 *
 *  Function Name : GetCalUsageType
 *  Description   : Converts the usage type from CMDC type to CAL type
 *
 *  Params        :[IN] uint32_t usage type
 *  Changes       : none
 *  Returns       : [OUT]enum USAGE
 *
 ******************************************************************************/
static USAGE GetCalUsageType(uint32_t usagetype)
{
    USAGE ret_usage = 0;
    switch(usagetype)
    {
        case CMDC_API_PB_OOB_TUNNEL_I_USAGE_UNDEF:
        {
            ret_usage = CAL_OOB_TUNNEL_I_USAGE_UNDEF;
        }
        break;
        case CMDC_API_PB_OOB_TUNNEL_I_USAGE_MHSI:
        {
            ret_usage = CAL_OOB_TUNNEL_I_USAGE_MHSI;
        }
        break;
        case CMDC_API_PB_OOB_TUNNEL_I_USAGE_SI:
        {
            ret_usage = CAL_OOB_TUNNEL_I_USAGE_SI;
        }
        break;
        case CMDC_API_PB_OOB_TUNNEL_I_USAGE_SWDL:
        {
            ret_usage = CAL_OOB_TUNNEL_I_USAGE_SWDL;
        }
        break;
        case CMDC_API_PB_OOB_TUNNEL_I_USAGE_EMM:
        {
            ret_usage = CAL_OOB_TUNNEL_I_USAGE_EMM;
        }
        break;

        default:
        break;
    }
    return ret_usage;
}

/******************************************************************************
 *
 *  Function Name : GetCalModeType
 *  Description   : Converts the model type from CMDC type to CAL type
 *
 *  Params        :[IN] uint32_t model type
 *  Changes       : none
 *  Returns       : [OUT]enum MODE
 *
 ******************************************************************************/
static MODE GetCalModeType(uint32_t modetype)
{
    MODE ret_mode = 0;
    switch(modetype)
    {
        case CMDC_API_PB_OOB_TUNNEL_I_MODE_UNDEF:
        {
            ret_mode = CAL_OOB_TUNNEL_I_MODE_UNDEF;
        }
        break;
        case CMDC_API_PB_OOB_TUNNEL_I_MODE_IP:
        {
            ret_mode = CAL_OOB_TUNNEL_I_MODE_IP;
        }
        break;
        case CMDC_API_PB_OOB_TUNNEL_I_MODE_DSG:
        {
            ret_mode = CAL_OOB_TUNNEL_I_MODE_DSG;
        }
        break;
        default:
        break;
    }
    return ret_mode;
}

/******************************************************************************
 *
 *  Function Name : GetCalAddressType
 *  Description   : Converts the address type from CMDC type to CAL type
 *
 *  Params        :[IN] uint32_t address type
 *  Changes       : none
 *  Returns       : [OUT]enum ADDRESS_TYPE
 *
 ******************************************************************************/
static ADDRESS_TYPE GetCalAddressType(uint32_t address_type)
{
    ADDRESS_TYPE ret_addresstype = 0;
    switch(address_type)
    {
        case CMDC_API_PB_IPADDRESS_I_ADDRESSTYPE_UNDEF:
        {
            ret_addresstype = CAL_IPADDRESS_I_ADDRESSTYPE_UNDEF;
        }
        break;
        case CMDC_API_PB_IPADDRESS_I_ADDRESSTYPE_IPV4:
        {
            ret_addresstype = CAL_IPADDRESS_I_ADDRESSTYPE_IPV4;
        }
        break;
        case CMDC_API_PB_IPADDRESS_I_ADDRESSTYPE_IPV6:
        {
            ret_addresstype = CAL_IPADDRESS_I_ADDRESSTYPE_IPV6;
        }
        break;
        case CMDC_API_PB_IPADDRESS_I_ADDRESSTYPE_FQDN:
        {
            ret_addresstype = CAL_IPADDRESS_I_ADDRESSTYPE_FQDN;
        }
        break;
        default:
        break;
    }
    return ret_addresstype;
}

/******************************************************************************
 *
 *  Function Name : GetCalAddressType
 *  Description   : Converts the address type from CAL type to API type
 *
 *  Params        :[IN] enum ADDRESS_TYPE
 *  Changes       : none
 *  Returns       : [OUT]UBYTE
 *
 ******************************************************************************/
static UBYTE CaltoApiAddressType(ADDRESS_TYPE addrtype)
{
    UBYTE ret_addresstype= 0;
    switch(addrtype)
    {
        case CAL_IPADDRESS_I_ADDRESSTYPE_IPV4:
        {
            ret_addresstype = IPV4_ADDRESS_TYPE;
        }
        break;
        case CAL_IPADDRESS_I_ADDRESSTYPE_IPV6:
        {
            ret_addresstype = IPV6_ADDRESS_TYPE;
        }
        break;
        default:
        break;
    }
    return ret_addresstype;
}

/******************************************************************************
 *
 *  Function Name : CAL_CONFIGDOC_RESPONSE_Usage
 *  Description   : Retrieves the usage field of oob tunnel object
 *
 *  Params        :  [IN] CAL_CMDC_RESPONSE_OBJECT *current_response
 *                [OUT] OOBTUNNEL *OOB tunnel
 *  Changes       : none
 *  Returns       : [OUT]OK-Success, NOT_OK- Failure
 *
 ******************************************************************************/
static STATUS ConfigDoc_Response_Usage(OOBTUNNEL *oobdata, CAL_CMDC_RESPONSE_OBJECT *current_response)
{
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;
    STATUS ret_status = NOT_OK;
    ULONG int_prop_data = 0;

    cmdc_api_status = Get_PropertyInt(current_response->object_handle,
                                                CMDC_API_PROPERTY_OOB_TUNNEL_I_USAGE,
                                                &int_prop_data);
    GetStatusFromCMDCStatus(cmdc_api_status, &ret_status, INS_FILE_LINE);

    if (OK == ret_status)
    {
        oobdata->usage = GetCalUsageType(int_prop_data);
    }
    return ret_status;
}

/******************************************************************************
 *
 *  Function Name : CAL_CONFIGDOC_RESPONSE_Mode
 *  Description   : Retrieves the mode field of oob tunnel object
 *
 *  Params        : [IN] CAL_CMDC_RESPONSE_OBJECT *current_response
 *               [OUT] OOBTUNNEL *OOB tunnel
 *  Changes       : none
 *  Returns       : [OUT]OK-Success, NOT_OK- Failure
 *
 ******************************************************************************/
static STATUS ConfigDoc_Response_Mode(OOBTUNNEL *oobdata, CAL_CMDC_RESPONSE_OBJECT *current_response)
{
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;
    STATUS ret_status = NOT_OK;
    ULONG int_prop_data = 0;

    cmdc_api_status = Get_PropertyInt(current_response->object_handle,
                                         CMDC_API_PROPERTY_OOB_TUNNEL_I_MODE,
                                         &int_prop_data);

    GetStatusFromCMDCStatus(cmdc_api_status, &ret_status, INS_FILE_LINE);

    if (OK == ret_status)
    {
        oobdata->mode = GetCalModeType(int_prop_data);
    }
    return ret_status;
}

/******************************************************************************
 *
 *  Function Name : CAL_CONFIGDOC_ADDRESS_AddressType
 *  Description   : Retrieves the address type field of ADDRESS object
 *
 *  Params        :[IN] CAL_CMDC_RESPONSE_OBJECT *current_response
 *              [OUT] ADDRESS *address_info
 *  Changes       : none
 *  Returns       : [OUT]OK-Success, NOT_OK- Failure
 *
 ******************************************************************************/
static STATUS  ConfigDoc_Address_AddressType(ADDRESS *address_info,CAL_CMDC_RESPONSE_OBJECT *current_response, ULONG usage)
{
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;
    STATUS ret_status = NOT_OK;
    ULONG int_prop_data = 0;

    cmdc_api_status = Get_PropertyInt(current_response->object_handle,
                                        CMDC_API_PROPERTY_IPADDRESS_I_ADDRESSTYPE,
                                        &int_prop_data);
    GetStatusFromCMDCStatus(cmdc_api_status, &ret_status, INS_FILE_LINE);

    if (OK == ret_status)
    {
        address_info->address_type = GetCalAddressType(int_prop_data);
    }
    return ret_status;
}

/******************************************************************************
 *
 *  Function Name : CAL_CONFIGDOC_ADDRESS_Address
 *  Description   : Retrieves the address field of ADDRESS object
 *
 *  Params        :[IN] CAL_CMDC_RESPONSE_OBJECT *current_response
 *              [OUT] ADDRESS *address_info
 *  Changes       : none
 *  Returns       : [OUT]OK-Success, NOT_OK- Failure
 *
 ******************************************************************************/
static STATUS  ConfigDoc_Address_Address(ADDRESS *address_info,CAL_CMDC_RESPONSE_OBJECT *current_response, ULONG usage)
{
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;
    STATUS ret_status = NOT_OK;
    uint32_t num_req_objects = 1;
    SYSTEMSTRING_Handle ret_systemstring = NULL;

    cmdc_api_status = CMDC_API_Create_PropertyString(current_response->object_handle,
                                                    CMDC_API_PROPERTY_IPADDRESS_S_ADDRESS,
                                                    0,
                                                    &num_req_objects,
                                                    &ret_systemstring);
    GetStatusFromCMDCStatus(cmdc_api_status, &ret_status, INS_FILE_LINE);

    if (OK == ret_status)
    {
        ret_status = Cal_SystemStringGetBytes(ret_systemstring,
                                            address_info->address,
                                            CMDC_MAX_ADDRESS_LENGTH,
                                            (ULONG *)&address_info->addr_size);

        Cal_SystemStringDestroy(ret_systemstring);
    }

    return ret_status;
}

/******************************************************************************
 *
 *  Function Name : CAL_CONFIGDOC_ADDRESS_Address
 *  Description   : Retrieves the port field of ADDRESS object
 *
 *  Params        :[IN] CAL_CMDC_RESPONSE_OBJECT *current_response
 *              [OUT] ADDRESS *address_info
 *  Changes       : none
 *  Returns       : [OUT]OK-Success, NOT_OK- Failure
 *
 ******************************************************************************/
static STATUS  ConfigDoc_Address_Port(ADDRESS *address_info,CAL_CMDC_RESPONSE_OBJECT *current_response, ULONG usage)
{
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;
    STATUS ret_status = NOT_OK;
    ULONG int_prop_data = 0;

    cmdc_api_status = Get_PropertyInt(current_response->object_handle,
                                        CMDC_API_PROPERTY_IPADDRESS_I_PORT,
                                        &int_prop_data);

    GetStatusFromCMDCStatus(cmdc_api_status, &ret_status, INS_FILE_LINE);

    if (OK == ret_status)
    {
        /* This peice code is implemented based on OIG IPMC profile.*/
        if (CAL_OOB_TUNNEL_I_USAGE_SWDL == usage)
        {
            address_info->port = ntohs(int_prop_data);
        }
        else
        {
            address_info->port = int_prop_data;
        }
    }
    return ret_status;
}

/******************************************************************************
 *
 *  Function Name : CAL_CONFIGDOC_RESPONSE_DestAddress
 *  Description   : Retrieves the destination address object
 *
 *  Params        :[IN] CAL_CMDC_RESPONSE_OBJECT *current_response
 *              [OUT] OOBTUNNEL *oobdata
 *  Changes       : none
 *  Returns       : [OUT]OK-Success, NOT_OK- Failure
 *
 ******************************************************************************/
static STATUS ConfigDoc_Response_DestAddress(OOBTUNNEL *oobdata,CAL_CMDC_RESPONSE_OBJECT *current_response)
{
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;
    STATUS ret_status = NOT_OK;
    uint32_t num_req_objects = 1;
    CONFIGDOC_IPADDRESS_RESPONSE_HANDLER *ip_address_response_handler = f_cmdc_address_response;
    CAL_CMDC_RESPONSE_OBJECT sub_object = {0};

    cmdc_api_status = CMDC_API_Get_PropertyObject(current_response->object_handle,
                                      CMDC_API_PROPERTY_OOB_TUNNEL_OBJECT_DSTADDRESS,
                                      0,
                                      &num_req_objects,
                                      &sub_object.object_handle);

    GetStatusFromCMDCStatus(cmdc_api_status, &ret_status, INS_FILE_LINE);

    if (OK == ret_status)
    {
        while ((NULL != *ip_address_response_handler) && (ret_status == OK))
        {
            ret_status = (*ip_address_response_handler++)(&oobdata->addr.dest_address, &sub_object, oobdata->usage);
        }
    }
    return ret_status;
}

static STATUS ConfigDoc_Response_CA_System_ID(OOBTUNNEL *oobdata,CAL_CMDC_RESPONSE_OBJECT *current_response)
{
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;
    STATUS ret_status = NOT_OK;
    ULONG int_prop_data = 0;

    switch(oobdata->usage)
    {
        case CAL_OOB_TUNNEL_I_USAGE_SI:
        case CAL_OOB_TUNNEL_I_USAGE_SWDL:
        {
            ret_status = OK;
            oobdata->caSystemId = int_prop_data;
        }
        break;
        case CAL_OOB_TUNNEL_I_USAGE_EMM:
        {
            cmdc_api_status = Get_PropertyInt(current_response->object_handle,
                                                CMDC_API_PROPERTY_OOB_TUNNEL_I_CA_SYSTEM_ID,
                                                &int_prop_data);

            GetStatusFromCMDCStatus(cmdc_api_status, &ret_status, INS_FILE_LINE);

            if (OK == ret_status)
            {
                oobdata->caSystemId  = int_prop_data;
            }
        }
        break;
        default:
        break;
    }
    return ret_status;
}

static STATUS ConfigDoc_Response_Hardware_ID_Manufacturer_ID_And_Model_ID(OOBTUNNEL *oobdata,CAL_CMDC_RESPONSE_OBJECT *current_response)
{
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;
    STATUS ret_status = NOT_OK;
    ULONG int_prop_data = 0;

    switch(oobdata->usage)
    {
        case CAL_OOB_TUNNEL_I_USAGE_SI:
        case CAL_OOB_TUNNEL_I_USAGE_EMM:
        {
            ret_status = OK;
            oobdata->hardwareId = oobdata->manufacturerId = oobdata->modelId = int_prop_data;
        }
        break;
        case CAL_OOB_TUNNEL_I_USAGE_SWDL:
        {
            cmdc_api_status = Get_PropertyInt(current_response->object_handle,
                                                CMDC_API_PROPERTY_OOB_TUNNEL_I_HARDWARE_ID,
                                                &int_prop_data);
            GetStatusFromCMDCStatus(cmdc_api_status, &ret_status, INS_FILE_LINE);

            if (OK == ret_status)
            {
                oobdata->hardwareId = int_prop_data;
            }

            cmdc_api_status = Get_PropertyInt(current_response->object_handle,
                                                CMDC_API_PROPERTY_OOB_TUNNEL_I_MANUFACTURER_ID,
                                                &int_prop_data);
            GetStatusFromCMDCStatus(cmdc_api_status, &ret_status, INS_FILE_LINE);

            if (OK == ret_status)
            {
                oobdata->manufacturerId = int_prop_data;
            }

            cmdc_api_status = Get_PropertyInt(current_response->object_handle,
                                                CMDC_API_PROPERTY_OOB_TUNNEL_I_MODEL_ID,
                                                &int_prop_data);
            GetStatusFromCMDCStatus(cmdc_api_status, &ret_status, INS_FILE_LINE);

            if (OK == ret_status)
            {
                oobdata->modelId = int_prop_data;
            }
        }
        break;
        default:
        break;
    }
    return ret_status;
}

/******************************************************************************
 *
 *  Function Name : set_si_emm_info
 *  Description   : Sets the SI/emm Info with the Provision Manager
 *
 *  Params        :[IN] OOBTUNNEL oobdata
 *              [IN] PRIV_PROV_INFO_TYPE prov_type
 *  Changes       : none
 *  Returns       : [OUT]OK-Success, NOT_OK- Failure
 *
 ******************************************************************************/
STATUS set_si_emm_info(OOBTUNNEL *oob_tunnel, PRIV_PROV_INFO_TYPE prov_type)
{
    PROVISION_INFORMATION provisional_info = {{0}};
    IPADDRESS_AND_PORT ipaddr_port = {{0}};
    STATUS status = NOT_OK;

    ipaddr_port.ipaddr.type = CaltoApiAddressType(oob_tunnel->addr.dest_address.address_type);
    ipaddr_port.ipaddr.address.IPv4_Address = inet_aton((char *)oob_tunnel->addr.dest_address.address);
    ipaddr_port.port = oob_tunnel->addr.dest_address.port;
    provisional_info.ip_info_list.addr_list = &ipaddr_port;
    provisional_info.ip_info_list.size = PROV_INFO_SIZE;
    provisional_info.ip_info_list.index = 0;

    status = SetProvInfo(prov_type, &provisional_info);

    return status;
}

/******************************************************************************
 *
 *  Function Name : cal_set_swdl_address
 *  Description   : Sets the software download address with the Provision Manager
 *
 *  Params        :[IN] OOBTUNNEL oobdata
 *              [IN] PRIV_PROV_INFO_TYPE prov_type
 *  Changes       : none
 *  Returns       : [OUT]OK-Success, NOT_OK- Failure
 *
 ******************************************************************************/
static STATUS set_swdl_address(OOBTUNNEL *oob_tunnel, PRIV_PROV_INFO_TYPE prov_type)
{
    PRIV_PROV_SW_DLD_STREAM_INFO sw_dld_stream_info = {0};

    sw_dld_stream_info.source_address_included = 0;

    memset((void *)&sw_dld_stream_info.source_ip_address, 0, sizeof(IP_ADDRESS_INFO));

    sw_dld_stream_info.group_download_timeout = 0;
    /*CHECK THIS*/

    sw_dld_stream_info.group_ip_address.inet_address_family = IPV4_ADDRESS_TYPE;

    (void)strncpy((char *)sw_dld_stream_info.group_ip_address.address_type.ip_v4_address.ip_address,
            (char *)oob_tunnel->addr.dest_address.address,
            oob_tunnel->addr.dest_address.addr_size);

    sw_dld_stream_info.group_ip_address.port_no = oob_tunnel->addr.dest_address.port;

    sw_dld_stream_info.filename_len = 0;

    SetSwdlInfo(prov_type, &sw_dld_stream_info);

    return OK;
}

/******************************************************************************
 *
 *  Function Name : Process_ConfigDoc
 *  Description   : Retrieves and Sets the Config Doc Info
 *
 *  Params        :[IN] CAL_CMDC_RESPONSE_OBJECT *current_response
 *  Changes       : none
 *  Returns       : [OUT]OK-Success, NOT_OK- Failure
 *
 ******************************************************************************/
STATUS Process_ConfigDoc(CAL_CMDC_RESPONSE_OBJECT *current_response)
{
    uint32_t numelem = 0, indx = 0;
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;
    STATUS ret_status = NOT_OK;
    OOBTUNNEL oob_tunnel = {0};
    uint32_t num_result_elems = 1;


    cmdc_api_status = CMDC_API_Get_PropertyCount(current_response->response_handle, CMDC_API_PROPERTY_OOB_TUNNEL_OBJECT, &numelem);

    GetStatusFromCMDCStatus(cmdc_api_status, &ret_status, INS_FILE_LINE);
    
    if (OK == ret_status)
    {
        current_response->total = numelem;
        for (indx =0 ; indx < numelem ; indx++)
        {
            /*get the object handle for every index */
            cmdc_api_status = CMDC_API_Get_PropertyObject(current_response->response_handle,
                                                CMDC_API_PROPERTY_OOB_TUNNEL_OBJECT,
                                                indx,
                                                &num_result_elems,
                                                &current_response->object_handle);

            GetStatusFromCMDCStatus(cmdc_api_status, &ret_status, INS_FILE_LINE);

            if (OK == ret_status)
            {
                /*Retrieve required fields from config doc*/
                ret_status = Retrieve_ConfigDocInfo(&oob_tunnel,
                                                  current_response);
                /*Set the retrieved Info */
                if (OK == ret_status)
                {
                    ret_status = Set_ConfigDocInfo(&oob_tunnel);
                }
            }
        }
    }
    ret_status = (ret_status == NOT_OK) ? ((siParseFlag == TRUE && caParseFlag == TRUE && swdlParseFlag == TRUE) ? OK : NOT_OK): OK;
    siParseFlag = FALSE;
    caParseFlag = FALSE;
    swdlParseFlag = FALSE;
    return ret_status;
}

/******************************************************************************
 *
 *  Function Name : Retrieve_ConfigDocInfo
 *  Description   : Retrieves the Config Doc Info
 *
 *  Params        :[IN] CMDC_CONFIGDOC_RESPONSE_HANDLER *configdoc_response_handler
 *                      [IN]CAL_CMDC_RESPONSE_OBJECT *current_response
 *                      [OUT] OOBTUNNEL *oob_tunnel
 *  Changes       : none
 *  Returns       : [OUT]OK-Success, NOT_OK- Failure
 *
 ******************************************************************************/
static STATUS Retrieve_ConfigDocInfo(OOBTUNNEL *oob_tunnel,
                                         CAL_CMDC_RESPONSE_OBJECT *current_response)
{
    STATUS ret_status = OK;
    CONFIGDOC_RESPONSE_HANDLER *configdoc_response_handler = f_cmdc_configdoc_response;

    memset((void *)oob_tunnel, 0, sizeof(OOBTUNNEL));

    while ((NULL != *configdoc_response_handler) && (OK == ret_status))
    {
        ret_status = (*configdoc_response_handler++)(oob_tunnel, current_response);
    }

    return ret_status;
}

/******************************************************************************
 *
 *  Function Name : Set_ConfigDocInfo
 *  Description   : Sets the Config Doc Info
 *
 *  Params        : OOBTUNNEL oob_tunnel
 *  Changes       : none
 *  Returns       : [OUT]OK-Success, NOT_OK- Failure
 *
 ******************************************************************************/
static STATUS Set_ConfigDocInfo(OOBTUNNEL *oob_tunnel)
{
/*Set the Provisional Info based on the *usage*  field  */
    STATUS ret_status = NOT_OK;
    CA_ATTRIBUTE ca_attr = {0};
    STB_IDENTITY_EX stb_properties = {0};

    switch(oob_tunnel->usage)
    {
        case CAL_OOB_TUNNEL_I_USAGE_SI:
        {
            /* Set the SI address */
            ret_status = set_si_emm_info(oob_tunnel, PRIV_SI_IP_GROUP_TAG_INFO);

            /* We will not get any update of config doc after it is acquired on bootup. Upon connection loss, config doc should be retrieved.
            But above function will not allow to join the existing multicast address. If above method return's NOT_OK then futher retrieval
            of config doc should be prevented. Below flag prevent configdoc retrieval*/
            siParseFlag = TRUE;
        }
        break;
        case CAL_OOB_TUNNEL_I_USAGE_SWDL:
        {
            if (OK == retrieve_Box_Configurations(&stb_properties)
                && stb_properties.identity.hardware_id == oob_tunnel->hardwareId
                && stb_properties.identity.manufacturer_id == oob_tunnel->manufacturerId
                && stb_properties.identity.model_id == oob_tunnel->modelId)
            {
                /* Set the Software download address */
                ret_status = set_swdl_address(oob_tunnel,PRIV_SW_DW_NAME_TAG_INFO);
                swdlParseFlag = (ret_status == OK) ? TRUE : FALSE;
                /* Check if the download delivery descriptor has changed and update it*/
                FGDLNewConfigDoc();

            }
        }
        break;
        case CAL_OOB_TUNNEL_I_USAGE_EMM:
        {
            if ((retrieve_CA_System_ID(&ca_attr) == OK) && (ca_attr.ca_system_id == oob_tunnel->caSystemId))
            {
                /* Set the EMM address */
                ret_status = set_si_emm_info(oob_tunnel, PRIV_CA_IP_GROUP_TAG_INFO);
                /* We will not get any update of config doc after it is acquired on bootup. Upon connection loss, config doc should be retrieved.
                But above function will not allow to join the existing multicast address. If above method return's NOT_OK then futher retrieval
                of config doc should be prevented. Below flag prevent configdoc retrieval*/
                caParseFlag =  TRUE;

            }
        }
        break;
        default:
        break;
    }

    return ret_status;
}

/******************************************************************************
 *
 *  Function Name : retrieve_CA_System_ID
 *  Description   : Sets the Config Doc Info
 *
 *  Params        : CA_ATTRIBUTE ca_attr
 *  Changes       : none
 *  Returns       : [OUT]OK-Success, NOT_OK- Failure
 *
 ******************************************************************************/
STATUS retrieve_CA_System_ID(CA_ATTRIBUTE *ca_attr)
{
    STATUS ret_status = NOT_OK;

    if (CA_GetAttribute(CA_CA_SYSTEM_ID, ca_attr) != NULL)
    {
        ret_status = OK;
    }
    return ret_status;
}

/******************************************************************************
 *
 *  Function Name : retrieve_Box_Configurations
 *  Description   : Sets the Config Doc Info
 *
 *  Params        : STB_IDENTITY_EX stb_properties
 *  Changes       : none
 *  Returns       : [OUT]OK-Success, NOT_OK- Failure
 *
 ******************************************************************************/
static STATUS retrieve_Box_Configurations(STB_IDENTITY_EX *stb_properties)
{
    STATUS ret_status = NOT_OK;

    if (OK == APIEnquireSTBIdentityEx(stb_properties))
    {
        ret_status = OK;
    }
    return ret_status;
}

#endif /*IP_CMDC_SI_CLIENT */

#endif /*CAL_CONFIG_DOC_SUPPORT*/
