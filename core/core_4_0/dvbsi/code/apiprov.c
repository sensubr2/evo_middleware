/*****************************************************************************
*  Copyright (c) 1995  : DMV - DigiMedia Vision
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
*****************************************************************************
*
*  Project Name        :  Core version 4.0
*  Task/Module Name    :  Provision Manager
*  File Name           :  apiprov.c
*  Author              :  Susant Rathod
*  Originated          :  04/12/07
*
*  Description         :  File for the API functions related to
*                      :  the provision manager( OCT table )
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/
/* ANSI includes */
#include <string.h>
#include <stdlib.h>
#ifdef ENABLE_DUPMC
#include <stdint.h>
#include <stdbool.h>
#endif

/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"
#include "device.h"

/* API includes */
#include "apitype.h"
#include "apievent.h"
#include "apisvm.h"
#include "apidev.h"
#include "apiprov.h"
#include "apixdbg.h"
#include "coresock.h"

/* Intermodule includes */
#include "coredbg.h"
#include "provmgr.h"
#include "oct_nq.h"
#include "ca_core.h"
#include "dbm_if.h"
#include "cmi_cmm.h"
#include "oob.h"
#include "coretask.h"
#include "core_cmdc_configure.h"

/* CQ1112522 */
#ifdef ENABLE_CMDC_SUPPORT  /* Include only when CMDC is used */
#include "mhcmwif.h"
#include "dbmevent.h"
#endif

#if (defined(ENABLE_DUPMC) || defined(ENABLE_NPVR) || defined(ENABLE_ABR_SESSION_MANAGEMENT))
#include "systemstring.h"
#include "systemlocator.h"
#include "systemtime.h"
#include "dupm_api.h"
#include "core_server_config.h"
#ifdef ENABLE_NPVR
#include "ppsc_api.h"
#endif
#ifdef ENABLE_ABR_SESSION_MANAGEMENT
#include "prmc_api.h"
#endif
#endif

#ifdef FEATURE_REMOTEDIAG_PANORAMA
#include "core_panorama_configure.h"
#endif

#ifdef ENABLE_VOICE_COMMAND
#include "vcpwsc_api.h"
#endif

/* Intramodule includes */


#ifdef ENABLE_CONFIG_DOC_SUPPORT
#include "cfgdc_nq.h"
#endif

#ifdef TRECK_USED
#ifndef MAX_IP_MULTICAST_LIST
#define MAX_IP_MULTICAST_LIST (5)
#endif
#define MAX_IP_ADDRESS_LIST   (2)
#define MAX_SERVER_ADDRESS_LIST   (2)
#define MAX_SERVER_INFO_LIST      (8)

typedef struct ip_multicast_info_list
{
    PRIV_PROV_INFO_TYPE priv_prov_type;
    IPADDRESS_AND_PORT addr_list[MAX_IP_ADDRESS_LIST];
    UBYTE size;
}IP_MULTICAST_INFO_LIST;

static IP_MULTICAST_INFO_LIST     ip_multicast_list[MAX_IP_MULTICAST_LIST] = {{PRIV_UNKNOWN_PROV_INFO}};

/*CQ964348*/
typedef struct _server_info_list_
{
    PRIV_PROV_INFO_TYPE priv_prov_type;
    OCT_SERVER_INFORMATION_EX  addr_list[MAX_SERVER_ADDRESS_LIST];
    UBYTE size;
}SERVER_INFO_LIST;

static SERVER_INFO_LIST     server_list[MAX_SERVER_INFO_LIST];

#endif /*TRECK_USED*/

typedef enum info_type
{
    /* 0x00 */ SERVER_NAME_TYPE, /* type of info to be set is server url */
    /* 0x01 */ IP_INFO_TYPE, /* type of info to be set is server IP address */
    /* 0x02 */ UNKNOWN_TYPE
}INFO_TYPE;

#ifdef OCT_USED
STATUS GetSGWAddrFromServerList(UBYTE *sgw_addr);
static STATUS FindOCTServer(LONG protocol,void * oct_server_list, UBYTE *last_used_instance);
static STATUS FindOCTServerEx(LONG protocol,void * oct_server_list_ex, UBYTE *last_used_instance);
#endif
static STATUS GetServerStatus(PROV_SERVER_STATUS_INFO * server_status_info);

#ifdef ENABLE_OOB_SUPPORT
STATUS OIGPingCallback(OOB_STATUS status, MEMORY_TAG resp_tag, OOB_REQ_ID req_id);
static STATUS OigSendServerStatusReq(char *server, char *port, ULONG *req_id, OOB_CALLBACK oob_server_status_cb);
#endif /* ENABLE_OOB_SUPPORT */

#ifdef TRECK_USED
static STATUS GetUserConfigProvInfo(PRIV_PROV_INFO_TYPE priv_prov_type, void *priv_prov_info);
static STATUS GetUserConfigExtendedProvInfo(PRIV_PROV_INFO_TYPE priv_prov_type,void *priv_prov_info);
static void GetPrivProvInfoType(PROV_INFO_TYPE prov_info_type, PRIV_PROV_INFO_TYPE *priv_prov_type);
static BOOLEAN IsSGWInfoChanged(PROVISION_INFORMATION *provision_info);

/*CQ964348*/
static STATUS GetServerConfigInfo(PRIV_PROV_INFO_TYPE priv_prov_type, void *priv_prov_info);

#ifdef ENABLE_CMDC_SUPPORT
static STATUS CreateSetCMDCServLocation(PROVISION_INFORMATION  *provision_info);
static STATUS HandleCMDCServerInfo(PROVISION_INFORMATION  *provision_info);
extern BOOLEAN IsIpAddressAcquired(void);
#endif

#ifdef ENABLE_VOICE_COMMAND
static STATUS CreateSetVCPWSServLocation(PROVISION_INFORMATION  *provision_info);
static STATUS HandleVCPWSServerInfo(PROVISION_INFORMATION  *provision_info);
#endif /* ENABLE_VOICE_COMMAND */

#ifdef FEATURE_REMOTEDIAG_PANORAMA
static STATUS HandlePANServerInfo(PROVISION_INFORMATION *provision_info,PROV_INFO_TYPE prov_info_type);
#endif


#ifdef ENABLE_DUPMC
static STATUS HandleServerInfo(PROVISION_INFORMATION *provision_info,PROV_INFO_TYPE prov_info_type);
#endif
#ifdef ENABLE_NPVR
#define NUM_PPS_SERVER_CONFIG_INFO  (4)
#endif
#ifdef ENABLE_ABR_SESSION_MANAGEMENT
#define NUM_PRM_SERVER_CONFIG_INFO  (4)
#endif


#ifdef CAL_CONFIG_DOC_SUPPORT
static PRIV_PROV_SW_DLD_STREAM_INFO ip_swdl_info;
static STATUS GetSwdlInfo(PRIV_PROV_SW_DLD_STREAM_INFO *sw_dld_stream_info);
static STATUS Update_Entry_List(PRIV_PROV_INFO_TYPE prov_type, PROVISION_INFORMATION *provisional_info, BYTE indx);
static void Get_Entry_list(BYTE *indx);
#endif


#ifdef ENABLE_DRMSAC_SUPPORT
static void HandleSACSGWInfo(PROVISION_INFORMATION *provision_info);
static void GetSACSGWServerInfo(SGW_SERVER_INFO *sgw_info, CA_SGW_SERVER_INFORMATION_EX *ca_sgw_info);
#endif /* ENABLE_DRMSAC_SUPPORT */
/*******************************************************************************
 *
 *  Function Name : GetUserConfigProvInfo
 *  Description   : This function gets the provision information from Core cache set by appln earlier
 *                   if not available  from OCT or CONFIG Document.
 *
 *  Parameters    : IN priv_prov_type - provision type
 *                : OUT priv_prov_info - provision information
 *
 *  Returns STATUS      :
 *        OK,                       OK
 *        NOT_OK                    Error
 *        STATUS_PROV_OVERFLOW      Insufficient Memory for complete info
 ******************************************************************************/

static STATUS GetUserConfigProvInfo(PRIV_PROV_INFO_TYPE priv_prov_type, void *priv_prov_info)
{
    UBYTE group_list_index = 0;
    UBYTE addr_list_index = 0;
    STATUS status = NOT_OK;
    UBYTE *indx = NULL;
    UBYTE *size = NULL;
    IP_MULTICAST_GROUP_INFO *multicast_group_info = NULL;

    switch(priv_prov_type)
    {
        case PRIV_OIG_INFO:        /* fall through */
        case PRIV_SRM_INFO:        /* fall through */
        case PRIV_CAMC_INFO:       /* fall through */
        case PRIV_ICHANNEL_INFO:   /* fall through */
        case PRIV_XTV_SERVER_INFO: /* fall through */
        case PRIV_OQTP_INFO:       /*CQ964348*/
        case PRIV_OIG_INFO_EX:
        case PRIV_SRM_INFO_EX:
        case PRIV_CAMC_INFO_EX:
        case PRIV_ICHANNEL_INFO_EX:
        case PRIV_XTV_SERVER_INFO_EX:
        case PRIV_OQTP_INFO_EX:
        case PRIV_SGW_INFO_EX:
        case PRIV_CMDC_SERVER_INFO:
        case PRIV_RCMD_SERVER_INFO:
        case PRIV_VCPWS_SERVER_INFO_EX:
        case PRIV_CSR_SERVER_INFO_EX:
        {
             /*CQ964348*/
             status = GetServerConfigInfo(priv_prov_type, priv_prov_info);
             break;
        }
        case PRIV_CA_IP_GROUP_TAG_INFO:   /* fall through */
        case PRIV_SI_IP_GROUP_TAG_INFO:   /* fall through */
        case PRIV_SNTP_SERVER_INFO:
        {
           multicast_group_info = (IP_MULTICAST_GROUP_INFO *)priv_prov_info;
           indx = &multicast_group_info->index;
           size = &multicast_group_info->size;

            for(group_list_index = 0; group_list_index < MAX_IP_MULTICAST_LIST; group_list_index++)
            {
                if(ip_multicast_list[group_list_index].priv_prov_type == priv_prov_type)
                {
                    /* the requested indx should fall within the size available */

                    if(*indx < ip_multicast_list[group_list_index].size)
                    {
                        /* the no of copies being made should not exceed the size requested and the indx being copied should be within the size available */

                        for(addr_list_index = *indx; ((addr_list_index - *indx) < *size) && (addr_list_index < ip_multicast_list[group_list_index].size); addr_list_index++)
                        {
                            if(NULL != multicast_group_info->addr_list)
                            {
                                *(multicast_group_info->addr_list) = ip_multicast_list[group_list_index].addr_list[addr_list_index];
                            }
                            else
                            {
                                status = ILLEGAL_PARAMETER;
                                break;
                            }
                            multicast_group_info->addr_list++;
                        }
                        if(status != ILLEGAL_PARAMETER)
                        {
                            if((addr_list_index >= *size) && (addr_list_index < ip_multicast_list[group_list_index].size))
                            {
                               status = STATUS_PROV_OVERFLOW;
                               *size = ip_multicast_list[group_list_index].size - addr_list_index;
                               *indx = addr_list_index;
                            }
                            else
                            {
                               *size = addr_list_index - *indx;
                                status = OK;
                            }
                        }
                    }
                    break;
                }
            }/*end of for loop*/
            break;
        }

        default:
            break;
    }
    return status;
}

/*******************************************************************************
 *
 *  Function Name : GetUserConfigExtendedProvInfo
 *  Description   : This function gets the extended provision information from Core cache set by
 *                  appln earlier if not available  from OCT or CONFIG Document.
 *
 *  Parameters    : IN priv_prov_type - provision type
 *                : OUT priv_prov_info - provision information
 *
 *  Returns STATUS      :
 *        OK,                       OK
 *        NOT_OK                    Error
 *        STATUS_PROV_OVERFLOW      Insufficient Memory for complete info
 ******************************************************************************/

static STATUS GetUserConfigExtendedProvInfo(PRIV_PROV_INFO_TYPE priv_prov_type, void *priv_prov_info)
{
    UBYTE group_list_index = 0;
    UBYTE addr_list_index = 0;
    UBYTE assigned_index = 0;
    STATUS status = NOT_OK;
    IP_MULTICAST_GROUP_INFO *sntp_ip_info = NULL;
    PRIV_PROV_EMM_STREAM_INFO *emm_multicast_group_info = NULL;
    PRIV_PROV_SI_STREAM_INFO *si_multicast_group_info = NULL;
    UBYTE *indx = NULL;
    UBYTE *size = NULL;
    struct in_addr  inAddr;

    switch(priv_prov_type)
    {
        case PRIV_OIG_INFO:             /* fall through */
        case PRIV_SRM_INFO:             /* fall through */
        case PRIV_CAMC_INFO:            /* fall through */
        case PRIV_ICHANNEL_INFO:        /* fall through */
        case PRIV_XTV_SERVER_INFO:      /* fall through */
        case PRIV_OQTP_INFO:            /*CQ964348*/
        case PRIV_OIG_INFO_EX:
        case PRIV_SRM_INFO_EX:
        case PRIV_CAMC_INFO_EX:
        case PRIV_ICHANNEL_INFO_EX:
        case PRIV_XTV_SERVER_INFO_EX:
        case PRIV_OQTP_INFO_EX:
        case PRIV_SGW_INFO_EX:
        case PRIV_CMDC_SERVER_INFO:
        case PRIV_RCMD_SERVER_INFO:
        case PRIV_VCPWS_SERVER_INFO_EX:
        case PRIV_CSR_SERVER_INFO_EX:
        {
             /*CQ964348*/
             status = GetServerConfigInfo(priv_prov_type, priv_prov_info);
             break;
        }
        case PRIV_SNTP_SERVER_INFO:
        {
            sntp_ip_info = (IP_MULTICAST_GROUP_INFO *)priv_prov_info;
            indx = &sntp_ip_info->index;
            size = &sntp_ip_info->size;

            for(group_list_index = 0; group_list_index < MAX_IP_MULTICAST_LIST; group_list_index++)
            {
                if(ip_multicast_list[group_list_index].priv_prov_type == priv_prov_type)
                {
                    /* the requested indx should fall within the size available */

                    if(*indx < ip_multicast_list[group_list_index].size)
                    {
                        /* the no of copies being made should not exceed the size requested and the indx being copied should be within the size available */

                        for(addr_list_index = *indx; ((addr_list_index - *indx) < *size) && (addr_list_index < ip_multicast_list[group_list_index].size); addr_list_index++)
                        {
                            *(sntp_ip_info->addr_list) = ip_multicast_list[group_list_index].addr_list[addr_list_index];
                            sntp_ip_info->addr_list++;
                        }
                        if((addr_list_index >= *size) && (addr_list_index < ip_multicast_list[group_list_index].size))
                        {
                           status = STATUS_PROV_OVERFLOW;
                           *size = ip_multicast_list[group_list_index].size - addr_list_index;
                           *indx = addr_list_index;
                        }
                        else
                        {
                           *size = addr_list_index - *indx;
                            status = OK;
                        }
                    }
                    break;
                }
            }/*end of for loop*/
            break;
        }
        case PRIV_CA_IP_GROUP_TAG_INFO:
        {
            emm_multicast_group_info = (PRIV_PROV_EMM_STREAM_INFO *)priv_prov_info;
            indx = &emm_multicast_group_info->index;
            size = &emm_multicast_group_info->size;

            for(group_list_index = 0; group_list_index < MAX_IP_MULTICAST_LIST; group_list_index++)
            {
                if(ip_multicast_list[group_list_index].priv_prov_type == priv_prov_type)
                {
                    /* the requested indx should fall within the size available */

                    if(*indx < ip_multicast_list[group_list_index].size)
                    {
                        /* the no of copies being made should not exceed the size requested and the indx being copied should be within the size available */

                        for(addr_list_index = *indx,assigned_index = 0; ((addr_list_index - *indx) < *size) && (addr_list_index < ip_multicast_list[group_list_index].size); addr_list_index++,assigned_index++)
                        {
                            emm_multicast_group_info->emm_group_info[assigned_index].port_no = ip_multicast_list[group_list_index].addr_list[addr_list_index].port;
                            emm_multicast_group_info->emm_group_info[assigned_index].inet_address_family = ip_multicast_list[group_list_index].addr_list[addr_list_index].ipaddr.type;
                            inAddr.s_addr = (ip_multicast_list[group_list_index].addr_list[addr_list_index].ipaddr.address.IPv4_Address);
                            strcpy((char *)(emm_multicast_group_info->emm_group_info[assigned_index].address_type.ip_v4_address.ip_address),(char *)inet_ntoa(inAddr));
                        }
                        if((addr_list_index >= *size) && (addr_list_index < ip_multicast_list[group_list_index].size))
                        {
                           status = STATUS_PROV_OVERFLOW;
                           *size = ip_multicast_list[group_list_index].size - addr_list_index;
                           *indx = addr_list_index;
                        }
                        else
                        {
                           *size = addr_list_index - *indx;
                            status = OK;
                        }
                    }
                    break;
                }
            }/*end of for loop*/
            break;
        }
        case PRIV_SI_IP_GROUP_TAG_INFO:
        {
            si_multicast_group_info = (PRIV_PROV_SI_STREAM_INFO *)priv_prov_info;
            indx = &si_multicast_group_info->index;
            size = &si_multicast_group_info->size;

            for(group_list_index = 0; group_list_index < MAX_IP_MULTICAST_LIST; group_list_index++)
            {
                if(ip_multicast_list[group_list_index].priv_prov_type == priv_prov_type)
                {
                    /* the requested indx should fall within the size available */

                    if(*indx < ip_multicast_list[group_list_index].size)
                    {
                        /* the no of copies being made should not exceed the size requested and the indx being copied should be within the size available */

                        for(addr_list_index = *indx, assigned_index = 0; ((addr_list_index - *indx) < *size) && (addr_list_index < ip_multicast_list[group_list_index].size); addr_list_index++,assigned_index++)
                        {
                            si_multicast_group_info->si_stream_info[assigned_index].table_pid = (USHORT)0x0011;/*PID_BAT;*/
                            si_multicast_group_info->si_stream_info[assigned_index].table_id = (UBYTE)0x4A;/*TID_BAT*/
                            si_multicast_group_info->si_stream_info[assigned_index].si_group_info.port_no = ip_multicast_list[group_list_index].addr_list[addr_list_index].port;
                            si_multicast_group_info->si_stream_info[assigned_index].si_group_info.inet_address_family = ip_multicast_list[group_list_index].addr_list[addr_list_index].ipaddr.type;
                            inAddr.s_addr = (ip_multicast_list[group_list_index].addr_list[addr_list_index].ipaddr.address.IPv4_Address);

                            strcpy((char *)(si_multicast_group_info->si_stream_info[assigned_index].si_group_info.address_type.ip_v4_address.ip_address), (char *)inet_ntoa(inAddr));
                        }
                        if((addr_list_index >= *size) && (addr_list_index < ip_multicast_list[group_list_index].size))
                        {
                            status = STATUS_PROV_OVERFLOW;
                            *size = ip_multicast_list[group_list_index].size - addr_list_index;
                            *indx = addr_list_index;
                        }
                        else
                        {
                            *size = addr_list_index - *indx;
                            status = OK;
                        }
                    }
                    break;
                }
            }/*end of for loop*/
            break;
        }
     #ifdef CAL_CONFIG_DOC_SUPPORT
     case PRIV_SW_DW_NAME_TAG_INFO:
     {
        status = GetSwdlInfo((PRIV_PROV_SW_DLD_STREAM_INFO*)priv_prov_info);
     }
     #endif

        default:
            break;
    }
    return status;
}
/*******************************************************************************
 *
 *  Function Name : GetServerConfigInfo
 *  Description   : This function gets the server information from Core cache set by
 *                  appln earlier if not available  from OCT .
 *
 *  Parameters    : IN priv_prov_type - provision type
 *                : OUT priv_prov_info - provision information
 *
 *  Returns STATUS      :
 *        OK,                       OK
 *        NOT_OK                    Error
 *        STATUS_PROV_OVERFLOW      Insufficient Memory for complete info
 *CQ964348
 ******************************************************************************/

static STATUS GetServerConfigInfo(PRIV_PROV_INFO_TYPE priv_prov_type, void *priv_prov_info)
{
    OCT_SERVER_INFO_LIST *server_name_list = NULL;
    OCT_SERVER_INFO_LIST_EX *server_name_list_ex = NULL;
    UBYTE *indx = NULL;
    UBYTE *size = NULL;
    UBYTE group_list_index = 0;
    UBYTE addr_list_index = 0;
    STATUS status = NOT_OK;

    API_DVBSI_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "GetServerConfigInfo",
                     "Entered for Priv prov type = %d",priv_prov_type));

    switch(priv_prov_type)
    {
        case PRIV_OIG_INFO:
        case PRIV_SRM_INFO:
        case PRIV_CAMC_INFO:
        case PRIV_ICHANNEL_INFO:
        case PRIV_XTV_SERVER_INFO:
        case PRIV_OQTP_INFO:
        {
            server_name_list = (OCT_SERVER_INFO_LIST*)priv_prov_info;
            indx = &(server_name_list->index);
            size = &(server_name_list->size);

            for(group_list_index = 0; group_list_index < MAX_SERVER_INFO_LIST; group_list_index++)
            {
                if(server_list[group_list_index].priv_prov_type == priv_prov_type)
                {
                    /* the requested indx should fall within the size available */

                    if(*indx < server_list[group_list_index].size)
                    {
                        /* the no of copies being made should not exceed the size requested and the indx being copied should be within the size available */

                        for(addr_list_index = *indx; ((addr_list_index - *indx) < *size) && (addr_list_index < server_list[group_list_index].size); addr_list_index++)
                        {
                            if(NULL != server_name_list->oct_server_info)
                            {

                                strncpy((char *)server_name_list->oct_server_info->protocol,
                                        (char *)server_list[group_list_index].addr_list[addr_list_index].protocol,
                                        MAX_PROTOCOL_STR_LEN);

                                strncpy((char *)server_name_list->oct_server_info->server,
                                        (char *)server_list[group_list_index].addr_list[addr_list_index].server,
                                        MAX_SERV_STR_LEN);

                                strncpy((char *)server_name_list->oct_server_info->port,
                                        (char *)server_list[group_list_index].addr_list[addr_list_index].port,
                                        MAX_PORT_STR_LEN);

                                strncpy((char *)server_name_list->oct_server_info->parameter,
                                        (char *)server_list[group_list_index].addr_list[addr_list_index].parameter,
                                        MAX_PARAM_STR_LEN);

                                strncpy((char *)server_name_list->oct_server_info->addInfo,
                                        (char *)server_list[group_list_index].addr_list[addr_list_index].addInfo,
                                        MAX_INFO_STR_LEN);

                                server_name_list->oct_server_info->timeout =
                                   server_list[group_list_index].addr_list[addr_list_index].timeout;
                                server_name_list->oct_server_info->retries =
                                   server_list[group_list_index].addr_list[addr_list_index].retries;


                            }
                            else
                            {
                                status = ILLEGAL_PARAMETER;
                                break;
                            }
                            server_name_list->oct_server_info++;
                        }

                        if(status != ILLEGAL_PARAMETER)
                        {
                            if((addr_list_index >= *size) && (addr_list_index < server_list[group_list_index].size))
                            {
                               status = STATUS_PROV_OVERFLOW;
                               *size = server_list[group_list_index].size - addr_list_index;
                               *indx = addr_list_index;
                            }
                            else
                            {
                               *size = addr_list_index - *indx;
                                status = OK;
                            }
                        }
                    }
                    break;
                }
            }/*end of for loop*/
        }
        break;
        case PRIV_OIG_INFO_EX:             /* fall through */
        case PRIV_SRM_INFO_EX:             /* fall through */
        case PRIV_CAMC_INFO_EX:            /* fall through */
        case PRIV_ICHANNEL_INFO_EX:        /* fall through */
        case PRIV_XTV_SERVER_INFO_EX:      /* fall through */
        case PRIV_OQTP_INFO_EX:            /* fall through */
        case PRIV_CMDC_SERVER_INFO:
        case PRIV_SGW_INFO_EX:
        case PRIV_RCMD_SERVER_INFO:
        case PRIV_VCPWS_SERVER_INFO_EX:
        case PRIV_CSR_SERVER_INFO_EX:       /* fall through */
        {
            server_name_list_ex = (OCT_SERVER_INFO_LIST_EX *)priv_prov_info;
            indx = &(server_name_list_ex->index);
            size = &(server_name_list_ex->size);

            for(group_list_index = 0; group_list_index < MAX_SERVER_INFO_LIST; group_list_index++)
            {
                if(server_list[group_list_index].priv_prov_type == priv_prov_type)
                {
                    /* the requested indx should fall within the size available */
                    if(*indx < server_list[group_list_index].size)
                    {
                        /* the no of copies being made should not exceed the size requested and the indx being copied should be within the size available */

                        for(addr_list_index = *indx; ((addr_list_index - *indx) < *size) && (addr_list_index < server_list[group_list_index].size); addr_list_index++)
                        {
                            if(NULL != (server_name_list_ex->oct_server_info_ex + addr_list_index))
                            {
                                *(server_name_list_ex->oct_server_info_ex + addr_list_index) = server_list[group_list_index].addr_list[addr_list_index];
                            }
                            else
                            {
                                status = ILLEGAL_PARAMETER;
                                break;
                            }

                        }

                        if(status != ILLEGAL_PARAMETER)
                        {
                            if((addr_list_index >= *size) && (addr_list_index < server_list[group_list_index].size))
                            {
                               status = STATUS_PROV_OVERFLOW;
                               *size = server_list[group_list_index].size - addr_list_index;
                               *indx = addr_list_index;
                            }
                            else
                            {
                               *size = addr_list_index - *indx;
                                status = OK;
                            }
                        }
                    }
                    break;
                }
            }/*end of for loop*/
            break;
        }
        default:
               API_DVBSI_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "GetServerConfigInfo",
                                "Invalid Priv prov type"));

               status = ILLEGAL_PARAMETER;
               break;

    }

    API_DVBSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "GetServerConfigInfo",
                     "Returns status = %d",status));
    return status;
}

/*******************************************************************************
 *
 *  Function Name : IsSGWInfoChanged
 *  Description   : This function gets the server information already stored and checks
 *                  whether given server information different from stored one.
 *
 *  Parameters    : IN : PROVISION_INFORMATION *provision_info
 *
 *  Returns STATUS      :
 *        OK,                       OK
 *        NOT_OK                    Error
 *
 ******************************************************************************/
static BOOLEAN IsSGWInfoChanged(PROVISION_INFORMATION *provision_info)
{
    STATUS status = NOT_OK;
    OCT_SERVER_INFO_LIST_EX sgw_server_info_list_ex_old;
    OCT_SERVER_INFORMATION_EX  sgw_server_info_ex_old;
    BOOLEAN is_changed = TRUE;
    int comparison = 0;

    memset(&sgw_server_info_list_ex_old, 0, sizeof(OCT_SERVER_INFO_LIST_EX));
    memset(&sgw_server_info_ex_old, 0, sizeof(OCT_SERVER_INFORMATION_EX));

    sgw_server_info_list_ex_old.oct_server_info_ex = &sgw_server_info_ex_old;
    sgw_server_info_list_ex_old.size = 1;

    /* Get stored SGW information */
    status = GetServerConfigInfo(PRIV_SGW_INFO_EX, &sgw_server_info_list_ex_old);
    if(OK == status)
    {
        /* Compare stored SGW information with given SGW information
         * Note : Currently server and port informaton are compared.
         * If required, other information comparison can be added
         */

        /*
            In boot up, SGW information from NVRAM shall be configured to CORE.
            Protocol information is not coming when information coming from NVRAM.
            After OCT update, proper protocol information is provided to CORE.
            To compare these two values, we see difference.
            To avoid comparison failure in this case, Protocol comparison is commented.
        comparison = strncmp(sgw_server_info_ex_old.protocol,
                              (provision_info->server_name_list_ex.oct_server_info_ex->protocol),
                              MAX_PROTOCOL_STR_LEN);
        */
        comparison |= strncmp((const char *)sgw_server_info_ex_old.server,
                              (const char *)(provision_info->server_name_list_ex.oct_server_info_ex->server),
                              MAX_SERV_STR_LEN);

        comparison |= strncmp((const char *)sgw_server_info_ex_old.port,
                              (const char *)(provision_info->server_name_list_ex.oct_server_info_ex->port),
                              MAX_PORT_STR_LEN);
        if(0 == comparison)
        {
            /* No change in parameter */
            is_changed = FALSE;
        }
    }
    else
    {
        API_DVBSI_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "IsSGWInfoChanged","GetServerConfigInfo is failed to get SC_GW_INFO_EX info with status = %d",status));
    }

    API_DVBSI_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "IsSGWInfoChanged","SGW change status = %d",is_changed));

    return is_changed;
}

#endif /*TRECK_USED*/

/*******************************************************************************
 *
 *  Function Name : GetPrivProvInfoType
 *  Description   : This function converts application provision info type to
 *                  private provision type.
 *
 *  Parameters    : Input : PROV_INFO_TYPE - prov_info_type
 *                  Output : PRIV_PROV_INFO_TYPE * - priv_prov_type
 *
 *  Changes       :
 *  Returns       : None
 *
 ******************************************************************************/

static void GetPrivProvInfoType(PROV_INFO_TYPE prov_info_type, PRIV_PROV_INFO_TYPE *priv_prov_type)
{
    switch(prov_info_type)
    {
        case OIG_INFO:
            *priv_prov_type = PRIV_OIG_INFO;
            break;
        case SRM_INFO:
            *priv_prov_type = PRIV_SRM_INFO;
            break;
        case CAMC_INFO:
            *priv_prov_type = PRIV_CAMC_INFO;
            break;
        case ICHANNEL_INFO:
            *priv_prov_type = PRIV_ICHANNEL_INFO;
            break;
        case XTV_SERVER_INFO:
            *priv_prov_type = PRIV_XTV_SERVER_INFO;
            break;
        case OQTP_INFO:
            *priv_prov_type = PRIV_OQTP_INFO;
            break;
        case SNTP_SERVER_INFO:
            *priv_prov_type = PRIV_SNTP_SERVER_INFO;
            break;
        case CMDC_SERVER_INFO:
            *priv_prov_type = PRIV_CMDC_SERVER_INFO;
            break;
        case UPM_SERVER_INFO:
            *priv_prov_type = PRIV_UPM_SERVER_INFO;
            break;
        case PPS_SERVER_INFO:
            *priv_prov_type = PRIV_PPS_SERVER_INFO;
            break;
        case PRM_SERVER_INFO:
            *priv_prov_type = PRIV_PRM_SERVER_INFO;
            break;
        case SW_DW_NAME_SOURCE_INFO: /* CQ964348 */
            *priv_prov_type = PRIV_SW_DW_NAME_SOURCE_INFO;
            break;
        case SC_GW_INFO :
            *priv_prov_type = PRIV_SGW_INFO;
            break;
        case VGS_PRIMARY_SERVER_INFO :
            *priv_prov_type = PRIV_VGS_PRIMARY_SERVER_INFO;
            break;
        case VGS_BACKUP_SERVER_INFO :
            *priv_prov_type = PRIV_VGS_BACKUP_SERVER_INFO;
            break;
         case RESOURCE_SERVER_INFO :
             *priv_prov_type = PRIV_RESOURCE_SERVER_INFO;
             break;
        case CA_IP_GROUP_TAG_INFO:
            *priv_prov_type = PRIV_CA_IP_GROUP_TAG_INFO;
            break;
        case SI_IP_GROUP_TAG_INFO:
            *priv_prov_type = PRIV_SI_IP_GROUP_TAG_INFO;
            break;
         case CA_DSG_GROUP_TAG_INFO : /* CQ964348 */
             *priv_prov_type = PRIV_CA_DSG_GROUP_TAG_INFO;
             break;
         case CA_DAVIC_GROUP_TAG_INFO:
             *priv_prov_type = PRIV_CA_DAVIC_GROUP_TAG_INFO;
             break;
         case SI_DSG_GROUP_TAG_INFO:
             *priv_prov_type = PRIV_SI_DSG_GROUP_TAG_INFO;
             break;
        case SI_DAVIC_GROUP_TAG_INFO:
            *priv_prov_type = PRIV_SI_DAVIC_GROUP_TAG_INFO;
            break;
         case SW_DW_NAME_TAG_INFO:
             *priv_prov_type = PRIV_SW_DW_NAME_TAG_INFO;
             break;
         case SW_DLD_MCAST_ADDRESS:
             *priv_prov_type = PRIV_SW_DLD_MCAST_ADDRESS_EX;
             break;
        case OIG_INFO_EX:
            *priv_prov_type = PRIV_OIG_INFO_EX;
            break;
        case SRM_INFO_EX:
            *priv_prov_type = PRIV_SRM_INFO_EX;
            break;
        case CAMC_INFO_EX:
            *priv_prov_type = PRIV_CAMC_INFO_EX;
            break;
        case ICHANNEL_INFO_EX:
            *priv_prov_type = PRIV_ICHANNEL_INFO_EX;
            break;
        case XTV_SERVER_INFO_EX:
            *priv_prov_type = PRIV_XTV_SERVER_INFO_EX;
            break;
        case OQTP_INFO_EX:
            *priv_prov_type = PRIV_OQTP_INFO_EX;
            break;
        case SW_DW_SERVER_INFO_EX: /* ULive01270607 */
            *priv_prov_type = PRIV_SW_DW_SERVER_INFO_EX;
            break;
        case SNTP_SERVER_INFO_EX:
            *priv_prov_type = PRIV_SNTP_SERVER_INFO_EX;
            break;
        case SW_DW_NAME_SOURCE_INFO_EX:
            *priv_prov_type = PRIV_SW_DW_NAME_SOURCE_INFO_EX;
            break;
        case SC_GW_INFO_EX :
            *priv_prov_type = PRIV_SGW_INFO_EX;
            break;
        case VGS_PRIMARY_SERVER_INFO_EX :
            *priv_prov_type = PRIV_VGS_PRIMARY_SERVER_INFO_EX;
            break;
        case VGS_BACKUP_SERVER_INFO_EX :
            *priv_prov_type = PRIV_VGS_BACKUP_SERVER_INFO_EX;
            break;
        case RESOURCE_SERVER_INFO_EX :
             *priv_prov_type = PRIV_RESOURCE_SERVER_INFO_EX;
             break;
        case EPG_DISPATCH_INFO:
            *priv_prov_type = PRIV_EPG_DISPATCH_INFO;
            break;
        case TSTV_DISPATCH_INFO:
            *priv_prov_type = PRIV_TSTV_DISPATCH_INFO;
            break;
        case SAC_SGW_SERVER_INFO_EX:
            *priv_prov_type = PRIV_SAC_SGW_SERVER_INFO_EX;
            break;
        case ACS_SERVER_INFO_EX:
            *priv_prov_type = PRIV_ACS_SERVER_INFO_EX;
            break;
        case TMS_SERVER_INFO_EX:
            *priv_prov_type = PRIV_TMS_SERVER_INFO_EX;
            break;
        case CONNECTION_MANAGER_INFO_EX:
            *priv_prov_type = PRIV_CONNECTION_MANAGER_INFO_EX;
            break;
        case RCMD_SERVER_INFO:
            *priv_prov_type = PRIV_RCMD_SERVER_INFO;
            break;
        case VCPWS_SERVER_INFO_EX:
            *priv_prov_type = PRIV_VCPWS_SERVER_INFO_EX;
            break;
        case CSR_SERVER_INFO_EX:
            *priv_prov_type = PRIV_CSR_SERVER_INFO_EX;
            break;
        default:
            *priv_prov_type = PRIV_UNKNOWN_PROV_INFO;
            break;
    }
}

/*******************************************************************************
 *
 *  Function Name : APISetProvisionInformation
 *  Description   : This function is the interface exposed by core to set any
 *                  provision information which otherwise can be part of OCT or
 *                  Configuration document.
 *
 *  Parameters    : Input : PROV_INFO_TYPE - prov_info_type
 *                  Output : PROVISON_INFORMATION * - provision_info
 *
 *  Changes       :
 *  Returns       : OK                        Succes
 *                  NOT_OK                    Error
 *                  ILLEGAL_PARAMETER         Param Error
 *
 ******************************************************************************/

STATUS APISetProvisionInformation(PROV_INFO_TYPE prov_info_type,
                                  PROVISION_INFORMATION  *provision_info)
{
    STATUS ret_status = NOT_OK;
#ifdef TRECK_USED
    PRIV_PROV_INFO_TYPE priv_prov_type = PRIV_UNKNOWN_PROV_INFO;
    PRIV_PROV_INFO_TYPE temp_priv_prov_type = PRIV_UNKNOWN_PROV_INFO;
    BYTE indx = -1;
    UBYTE group_list_index = 0;
    UBYTE addr_list_index = 0;
    OCT_SERVER_INFORMATION  *server_info = NULL; /*!< pointer to array of structures */
    OCT_SERVER_INFORMATION_EX  *server_info_ex = NULL;
    IPADDRESS_AND_PORT *addr_list = NULL;
    BOOLEAN extended_type = FALSE;
    BOOLEAN is_sgw_info_changed = TRUE;

    INFO_TYPE info_type = UNKNOWN_TYPE;
    if(provision_info != NULL)
    {
        GetPrivProvInfoType(prov_info_type, &priv_prov_type);
        if(PRIV_UNKNOWN_PROV_INFO != priv_prov_type)
        {
            switch(prov_info_type)
            {
                case OIG_INFO:           /* fall through */
                case SRM_INFO:           /* fall through */
                case CAMC_INFO:          /* fall through */
                case ICHANNEL_INFO:      /* fall through */
                case XTV_SERVER_INFO:    /* fall through */
                case OQTP_INFO:
                     info_type = SERVER_NAME_TYPE;
                     break;
                 /*CQ964348*/
                case OIG_INFO_EX:           /* fall through */
                case SRM_INFO_EX:           /* fall through */
                case CAMC_INFO_EX:          /* fall through */
                case ICHANNEL_INFO_EX:      /* fall through */
                case XTV_SERVER_INFO_EX:    /* fall through */
                case OQTP_INFO_EX:
                case SC_GW_INFO_EX :
                case CMDC_SERVER_INFO :     /* fall through */
                case RCMD_SERVER_INFO :     /* fall through */
                case UPM_SERVER_INFO:       /* fall through */
                case PPS_SERVER_INFO:       /* fall through */
                case PRM_SERVER_INFO:       /* fall through */
                case ACS_SERVER_INFO_EX:       /* fall through */
                case TMS_SERVER_INFO_EX:       /* fall through */
                case CONNECTION_MANAGER_INFO_EX:       /* fall through */
                case VCPWS_SERVER_INFO_EX:  /* fall through */
                case CSR_SERVER_INFO_EX:    /* fall through */
                    extended_type = TRUE;
                    info_type = SERVER_NAME_TYPE;

                    if(SC_GW_INFO_EX == prov_info_type)
                    {
                        /* SGW needs to informed to CASM->Verifier only if there is change in previous value*/
                        is_sgw_info_changed = IsSGWInfoChanged(provision_info);
                    }
                    break;
                case SNTP_SERVER_INFO:        /* fall through */
                case CA_IP_GROUP_TAG_INFO:    /* fall through */
                case SI_IP_GROUP_TAG_INFO:
                    info_type = IP_INFO_TYPE;
                    break;
                case SAC_SGW_SERVER_INFO_EX:
                    info_type = UNKNOWN_TYPE; /*No need to cache it in core, It is cached in CASM */
                    ret_status = OK;
                    break;
                default:
                    break;
            }
            if(info_type == SERVER_NAME_TYPE)
            {
                for(group_list_index = 0; group_list_index < MAX_SERVER_INFO_LIST; group_list_index++)
                {
                    if(server_list[group_list_index].priv_prov_type == priv_prov_type)
                    {
                        indx = (BYTE)group_list_index;
                        break;
                    }
                    else if(server_list[group_list_index].priv_prov_type == temp_priv_prov_type /* PRIV_UNKNOWN_PROV_INFO */)
                    {
                        temp_priv_prov_type = priv_prov_type; /* From next search, empty slot not required hence reset the type*/
                        indx = (BYTE)group_list_index;
                    }
                }
                if(indx != -1)
                {
                    server_list[indx].priv_prov_type = priv_prov_type;

                    if(TRUE == extended_type)
                    {
                        /*CQ964348*/
                        server_info_ex = provision_info->server_name_list_ex.oct_server_info_ex;

                        for(addr_list_index = 0; (addr_list_index < provision_info->server_name_list_ex.size) && (addr_list_index < MAX_SERVER_ADDRESS_LIST); addr_list_index++, server_info_ex++)
                        {
                            if(server_info_ex != NULL)
                            {
                                server_list[indx].addr_list[addr_list_index] = *server_info_ex;
                            }
                            else
                            {
                                ret_status = ILLEGAL_PARAMETER;
                                break;
                            }
                        }
                        if(ILLEGAL_PARAMETER != ret_status)
                        {
                            server_list[indx].size = addr_list_index;
                            ret_status = OK;
                        }
                    }
                    else
                    {
                        /*CQ964348: This is for backward compatibility for APP code which
                          sets OCT_SERVER_INFORMATION with core we copy induvidually into the
                          global cache which can store OCT_SERVER_INFORMATION_EX */
                        server_info = provision_info->server_name_list.oct_server_info;

                        for(addr_list_index = 0; (addr_list_index < provision_info->server_name_list.size) && (addr_list_index < MAX_SERVER_ADDRESS_LIST); addr_list_index++, server_info++)
                        {
                            if(server_info != NULL)
                            {
                                memset(&(server_list[indx].addr_list[addr_list_index]),
                                       0 , sizeof(server_list[indx].addr_list[addr_list_index]));
                                strncpy((char *)server_list[indx].addr_list[addr_list_index].protocol,
                                       (char *)server_info->protocol,
                                       MAX_PROTOCOL_STR_LEN);
                                strncpy((char *)server_list[indx].addr_list[addr_list_index].server,
                                       (char *)server_info->server,
                                       MAX_SERV_STR_LEN);
                                strncpy((char *)server_list[indx].addr_list[addr_list_index].port,
                                       (char *)server_info->port,
                                       MAX_PORT_STR_LEN);
                                strncpy((char *)server_list[indx].addr_list[addr_list_index].parameter,
                                       (char *)server_info->parameter,
                                       MAX_PARAM_STR_LEN);
                                strncpy((char *)server_list[indx].addr_list[addr_list_index].addInfo,
                                        (char *)server_info->addInfo,
                                        MAX_INFO_STR_LEN);

                                /* Store 0 in this field as APP would have passed OCT_SERVER_INFORMATION
                                   but we store in OCT_SERVER_INFORMATION_EX which is a super class */
                                server_list[indx].addr_list[addr_list_index].server_ip_address[0] = 0;

                                server_list[indx].addr_list[addr_list_index].retries =
                                       server_info->retries;
                                server_list[indx].addr_list[addr_list_index].timeout =
                                       server_info->timeout;

                            }
                            else
                            {
                                ret_status = ILLEGAL_PARAMETER;
                                break;
                            }
                        }
                        if(ILLEGAL_PARAMETER != ret_status)
                        {
                            server_list[indx].size = addr_list_index;
                            ret_status = OK;
                        }

                    }
                }
            }
            else if(info_type == IP_INFO_TYPE)
            {
                for(group_list_index = 0; group_list_index < MAX_IP_MULTICAST_LIST; group_list_index++)
                {
                    if(ip_multicast_list[group_list_index].priv_prov_type == priv_prov_type)
                    {
                        indx = (BYTE)group_list_index;
                        break;
                    }
                    else if(ip_multicast_list[group_list_index].priv_prov_type == temp_priv_prov_type /* PRIV_UNKNOWN_PROV_INFO */)
                    {
                        /*Found an empty slot but dont brk as we may have an already existing entry for CA type*/
                        temp_priv_prov_type = priv_prov_type; /* From next search, empty slot not required hence reset the type*/
                        indx = (BYTE)group_list_index;
                    }
                }
                if(indx != -1)
                {
                    ip_multicast_list[indx].priv_prov_type = priv_prov_type;

                    addr_list = provision_info->ip_info_list.addr_list;

                    for(addr_list_index = 0; (addr_list_index < provision_info->ip_info_list.size) && (addr_list_index < MAX_IP_ADDRESS_LIST); addr_list_index++, addr_list++)
                    {
                        if(addr_list != NULL)
                        {
                            ip_multicast_list[indx].addr_list[addr_list_index] = *addr_list;
                        }
                        else
                        {
                            ret_status = ILLEGAL_PARAMETER;
                            break;
                        }
                    }

                    if(ILLEGAL_PARAMETER != ret_status)
                    {
                        ip_multicast_list[indx].size = addr_list_index;

                        /* Should we inform if there was store overflow ?? */

                        ret_status = OK;
                    }
                }
            }
#ifdef FEATURE_REMOTEDIAG_PANORAMA
            if((OK==ret_status) &&
               (ACS_SERVER_INFO_EX == prov_info_type) ||
               (TMS_SERVER_INFO_EX == prov_info_type) ||
               (CONNECTION_MANAGER_INFO_EX == prov_info_type))
            {
                ret_status = HandlePANServerInfo(provision_info, prov_info_type);
            }

#endif

/* CQ1112522 */
#ifdef ENABLE_CMDC_SUPPORT  /* Call this only when CMDC is being used */
/* For CMDC, we will need to set the server location here itself */
/* OCT flow and OOB Cfg Doc flow also need to be touched to include CMDC_SERVER_INFO */
            if((OK==ret_status) &&
               (CMDC_SERVER_INFO == prov_info_type))
            {
                ret_status = HandleCMDCServerInfo(provision_info);
            }
#endif
#if (defined(ENABLE_NPVR) || defined(ENABLE_DUPMC) || defined(ENABLE_ABR_SESSION_MANAGEMENT))
            if((OK==ret_status) &&
               ((UPM_SERVER_INFO == prov_info_type)||(PPS_SERVER_INFO == prov_info_type) || (PRM_SERVER_INFO == prov_info_type)))
            {
                ret_status = HandleServerInfo(provision_info,prov_info_type);
            }
#endif
#ifdef ENABLE_DRMSAC_SUPPORT
            if((OK==ret_status) && (SAC_SGW_SERVER_INFO_EX == prov_info_type))
            {
                /* Need to call the  CASM API to set the IP address. */
                HandleSACSGWInfo(provision_info);
            }
#endif /* ENABLE_DRMSAC_SUPPORT */
            if((OK == ret_status) && (SC_GW_INFO_EX == prov_info_type) && (TRUE == is_sgw_info_changed))
            {
                /* Need to call the  CASM API to set the IP address. */
                CA_NotifySGWInfoUpdate();
            }
#ifdef ENABLE_VOICE_COMMAND
            if((OK == ret_status) && (VCPWS_SERVER_INFO_EX == prov_info_type))
            {
                ret_status = HandleVCPWSServerInfo(provision_info);
            }
#endif /* ENABLE_VOICE_COMMAND */
        }
    }
    else
    {
        ret_status = ILLEGAL_PARAMETER;
    }
#endif    /*TRECK_USED*/
    return ret_status;
}

#ifdef ENABLE_DRMSAC_SUPPORT

/****************************************************************************
*
*  Function Name:  HandleSACSGWInfo
*  Description   :Sets the SGW  server info with CASM
*  Parameters  : PROVISION_INFORMATION  *provision_info
*  Returns        : None
*
*****************************************************************************/
static void HandleSACSGWInfo(PROVISION_INFORMATION *provision_info)
{
	SGW_SERVER_INFO sgw_server_info = {{0}};
	CA_SGW_SERVER_INFORMATION_EX ca_sgw_info = {{0}};

	/*For OTT DRM only One SGW Server info will present  */
	memcpy(&sgw_server_info,&provision_info->sac_sgw_server_info_list.sac_sgw_server_info[0] ,sizeof(sgw_server_info));
	GetSACSGWServerInfo( &sgw_server_info, &ca_sgw_info);

	API_DVBSI_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "HandleSACSGWInfo","Setting SGW info to CASM"));
	/* Set The SGW info to casm */
	CA_SetSGWURI(&ca_sgw_info);
 }

/****************************************************************************
*
*  Function Name:  GetSACSGWServerInfo
*  Description   :Sets the SGW  server info with CASM
*  Parameters  : PROVISION_INFORMATION  *provision_info
*  Returns        : None
*
*****************************************************************************/
static void GetSACSGWServerInfo(SGW_SERVER_INFO *sgw_server_info, CA_SGW_SERVER_INFORMATION_EX *ca_sgw_info)
{
	/*Casm needs only the server name and port  */
	strncpy((char *)ca_sgw_info->server, (char *)sgw_server_info->server,sizeof(ca_sgw_info->server));
	strncpy((char *)ca_sgw_info->port,(char *)sgw_server_info->port, sizeof(ca_sgw_info->port));
}

#endif /* ENABLE_DRMSAC_SUPPORT */

#ifdef ENABLE_CMDC_SUPPORT
/****************************************************************************
*
*  Function Name:  CreateSetCMDCServLocation
*  Description   :Creates the CMDC server location from the OCt
*  Parameters    : PROVISION_INFORMATION  *provision_info
*  Returns       : OK/NOT_OK
*
*****************************************************************************/
static STATUS CreateSetCMDCServLocation(PROVISION_INFORMATION  *provision_info)
{

    STATUS ret_status = NOT_OK;
    MEMORY_TAG cmdc_server_tag;
    DBM_PL_CMDC_SERVER_URL  payload;
    UBYTE *url = NULL;

    /* Create and Set the CMDC server location */
    if (OK == CMIMemoryRequest(&cmdc_server_tag, NO_DISCARD, CMDC_MAX_SERVER_URL_LEN))
    {
        ret_status = CMIMemoryLock(cmdc_server_tag, (void **) &url);
        if((OK == ret_status) && (NULL != url))
        {
            ret_status = CoreCreateServerURLfromOCT(provision_info->server_name_list_ex.oct_server_info_ex, url);
            ret_status |= CMIMemoryUnlock(cmdc_server_tag);
        }

        if (OK == ret_status)
        {
                payload.serv_tag = cmdc_server_tag;

                (void)OSQEasyPost((void *)&payload,
                           sizeof(payload),
                           DBM_EV_QUEUE,
                           APP_TASK,
                           DBM_TASK,
                           DBM_EV_CMDC_SERVER_URL);
        }
    }
    else
    {
        API_DVBSI_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "APISetProvisionInformation",
                "CMIMemoryRequest Failed"));
    }
    return ret_status;
}

/****************************************************************************
*
*  Function Name:  HandleCMDCServerInfo
*  Description   : Creates CMDC Server Location and check for furtehr processing
*  Parameters    : PROVISION_INFORMATION  *provision_info
*  Returns       : STATUS
*
*****************************************************************************/
static STATUS HandleCMDCServerInfo(PROVISION_INFORMATION  *provision_info)
{
    STATUS ret_status = NOT_OK;

    ret_status = CreateSetCMDCServLocation(provision_info);

    return ret_status;
}

#endif /* ENABLE_CMDC_SUPPORT */

#ifdef ENABLE_VOICE_COMMAND
/****************************************************************************
*
*  Function Name : CreateSetVCPWSServLocation
*  Description   : Creates the VCPWS server location from the OCT
*  Parameters    : PROVISION_INFORMATION  *provision_info
*  Returns       : OK/NOT_OK
*
*****************************************************************************/
static STATUS CreateSetVCPWSServLocation(PROVISION_INFORMATION  *provision_info)
{
    STATUS ret_status = NOT_OK;
    MEMORY_TAG vcpws_server_tag;
    DBM_PL_VCPWS_SERVER_URL payload;
    UBYTE *url = NULL;

    /* Create and Set the CMDC server location */
    if (OK == CMIMemoryRequest(&vcpws_server_tag, NO_DISCARD, VCPWS_SERVER_NAME_MAX_LEN))
    {
        ret_status = CMIMemoryLock(vcpws_server_tag, (void **)&url);
        if((OK == ret_status) && (NULL != url))
        {
            ret_status = CoreCreateServerURLfromOCT(provision_info->server_name_list_ex.oct_server_info_ex, url);
            ret_status |= CMIMemoryUnlock(vcpws_server_tag);
        }

        if (OK == ret_status)
        {
            payload.serv_tag = vcpws_server_tag;

            (void)OSQEasyPost((void *)&payload,
                              sizeof(payload),
                              DBM_EV_QUEUE,
                              APP_TASK,
                              DBM_TASK,
                              DBM_EV_VCPWS_SERVER_URL);
        }
    }
    else
    {
        API_DVBSI_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CreateSetVCPWSServLocation",
                "CMIMemoryRequest Failed"));
    }
    return ret_status;
}

/****************************************************************************
*
*  Function Name:  HandleVCPWSServerInfo
*  Description   : Creates VCPWS Server Location and check for further processing
*  Parameters    : PROVISION_INFORMATION  *provision_info
*  Returns       : STATUS
*
*****************************************************************************/
static STATUS HandleVCPWSServerInfo(PROVISION_INFORMATION  *provision_info)
{
    STATUS ret_status = NOT_OK;

    ret_status = CreateSetVCPWSServLocation(provision_info);

    return ret_status;
}
#endif /* ENABLE_VOICE_COMMAND */

#ifdef FEATURE_REMOTEDIAG_PANORAMA
static STATUS HandlePANServerInfo(PROVISION_INFORMATION *provision_info,PROV_INFO_TYPE prov_info_type)
{
    STATUS ret_status = NOT_OK;
    STATUS status;
    MEMORY_TAG server_tag;
    DBM_PL_ACS_SERVER_URL  payload_acs;
#ifdef ENABLE_NOTIFICATION_SERVICES_SUPPORT
    DBM_PL_TMS_SERVER_URL  payload_tms;
    DBM_PL_CONNECTION_MANAGER_CFG  payload_xmpp;
#endif
    UBYTE *server_url = NULL;
    OCT_SERVER_INFORMATION_EX *server_info_ex = provision_info->server_name_list_ex.oct_server_info_ex;

    API_DVBSI_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "HandlePANServerInfo","Entering for prov type: 0x%x", prov_info_type));
    /*Create and Set the Panorama server locations*/
    if(OK == CMIMemoryRequest(&server_tag, NO_DISCARD, CORE_MAX_PAN_SERVER_INFO_LEN))
    {
        status = CMIMemoryLock(server_tag,(void **)&server_url);
        if(status == OK)
        {
            status = CreateServerLocationInfo(prov_info_type,server_info_ex,server_url);
            if(OK == status)
            {
                switch(prov_info_type)
                {
                    case ACS_SERVER_INFO_EX:
                            payload_acs.serv_tag = server_tag;

                            (void)OSQEasyPost((void *)&payload_acs,
                                       sizeof(payload_acs),
                                       DBM_EV_QUEUE,
                                       APP_TASK,
                                       DBM_TASK,
                                       DBM_EV_ACS_SERVER_URL);
                            ret_status = OK;

#ifdef ENABLE_NOTIFICATION_SERVICES_SUPPORT
                    case TMS_SERVER_INFO_EX:
                            payload_tms.serv_tag = server_tag;

                            (void)OSQEasyPost((void *)&payload_tms,
                                       sizeof(payload_tms),
                                       DBM_EV_QUEUE,
                                       APP_TASK,
                                       DBM_TASK,
                                       DBM_EV_TMS_SERVER_URL);
                            ret_status = OK;
                        break;

                    case CONNECTION_MANAGER_INFO_EX:
                            payload_xmpp.serv_tag = server_tag;
                            payload_xmpp.retries = provision_info->server_name_list_ex.oct_server_info_ex->retries;
                            payload_xmpp.timeout = provision_info->server_name_list_ex.oct_server_info_ex->timeout;

                            (void)OSQEasyPost((void *)&payload_xmpp,
                                       sizeof(payload_xmpp),
                                       DBM_EV_QUEUE,
                                       APP_TASK,
                                       DBM_TASK,
                                       DBM_EV_CONNECTION_MANAGER_URL);
                            ret_status = OK;
                        break;
#endif
                    default:
                        break;
                }
            }
        }
    }
    else
    {
        API_DVBSI_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HandlePANServerInfo","CMIMemoryRequest Failed"));
    }
    return ret_status;
}
#endif



#ifdef ENABLE_NPVR
/****************************************************************************
*
*  Function Name:  SetPPSServerInfo
*  Description   : Creates Server Location URL for all the NPVR related servers
*                  and updates it to required Client
*  Parameters    : PROVISION_INFORMATION  *provision_info
*  Returns       : STATUS
*
*****************************************************************************/
static STATUS SetPPSServerInfo(UBYTE *server_url,OCT_SERVER_INFORMATION_EX *server_info_ex)
{
    STATUS status = OK;
    SYSTEM_STATUS sys_status;
    SYSTEMLANG_ISO639 lang = SYSTEMLANG_TO_NUMBER('e', 'n', 'g');
    PPSC_API_CONFIG_INFO_PARAMS config_info_params[NUM_PPS_SERVER_CONFIG_INFO];
    PPSC_API_CONFIG_INFO config_info = {NUM_PPS_SERVER_CONFIG_INFO,config_info_params};
    UBYTE config_info_idx = 0;
    PPSC_API_STATUS ppsc_status = PPSC_API_STATUS_NOT_OK;
    SYSTEMSTRING_Handle ppsc_server_uri = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMSTRING_Handle ppsc_server_uri_addi_param = SYSTEMSTRING_NULL_HANDLE;

    /*Add the server URI*/
    /*System String is already intitlized here before this call is received from Engine*/
    sys_status = SYSTEMSTRING_CreateLong((uint8_t *)server_url,
                                     strlen((char *)server_url),
                                     SYSTEMSTRING_ENCODING_UTF8,
                                     lang,true,
                                     &ppsc_server_uri);

    if((!SYSTEM_STATUS_IS_OK(sys_status))||(ppsc_server_uri == SYSTEMSTRING_NULL_HANDLE))
    {
        API_DVBSI_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SetPPSServerInfo","System string creation failed"));
        status = NOT_OK;
    }
    /*Add the additional path for server URI*/
    /*System String is already intitlized here before this call is received from Engine*/
    else if (!strlen((char *) server_info_ex->parameter))
    {
        API_DVBSI_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SetPPSServerInfo","There is no additional path from OCT"));
    }
    else if (!SYSTEM_STATUS_IS_OK(SYSTEMSTRING_CreateLong((uint8_t *)server_info_ex->parameter,
                                     strlen((char *) server_info_ex->parameter),
                                     SYSTEMSTRING_ENCODING_UTF8,
                                     lang,true,
                                     &ppsc_server_uri_addi_param)))
    {
        API_DVBSI_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SetPPSServerInfo","System string creation failed for additional path"));
        status = NOT_OK;
    }

    if (OK == status)
    {
        /*Server Location*/
        config_info.config_info_params[config_info_idx].param_type = PPSC_API_CONFIG_INFO_PARAM_TYPE_S_PPS_SERVER_LOC;
        config_info.config_info_params[config_info_idx].param.ppsc_server_loc = ppsc_server_uri;

        if (SYSTEMSTRING_NULL_HANDLE != ppsc_server_uri_addi_param)
        {
            /*Go to the next config*/
            config_info_idx++;
            /*Additional path*/
            config_info.config_info_params[config_info_idx].param_type = PPSC_API_CONFIG_INFO_PARAM_TYPE_S_PPS_SERVER_LOC_ADDI_PARAM;
            config_info.config_info_params[config_info_idx].param.ppsc_server_loc_addi_param = ppsc_server_uri_addi_param;
        }

        /*Go to the next config*/
        config_info_idx++;
        /*Number of retries*/
        config_info.config_info_params[config_info_idx].param_type = PPSC_API_CONFIG_INFO_PARAM_TYPE_I_NO_OF_RETRY;
        config_info.config_info_params[config_info_idx].param.no_of_retry = server_info_ex->retries;

        /*Go to the next config*/
        config_info_idx++;
        /*time out value*/
        config_info.config_info_params[config_info_idx].param_type = PPSC_API_CONFIG_INFO_PARAM_TYPE_I_TIME_OUT;
        config_info.config_info_params[config_info_idx].param.no_of_retry = server_info_ex->timeout;

        config_info.no_of_params = config_info_idx + 1;
        ppsc_status = PPSC_API_SetConfigInfo(&config_info);

        if (PPSC_API_STATUS_OK != ppsc_status)
        {
            status = NOT_OK;
            API_DVBSI_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SetPPSServerInfo",
                                                             "PPSC Server address set failed. Status: %#X",ppsc_status));
        }
        else
        {
            API_DVBSI_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SetPPSServerInfo", "PPSC Server address set"));
        }
    }

    if (SYSTEMSTRING_NULL_HANDLE != ppsc_server_uri_addi_param)
    {
        SYSTEMSTRING_Destroy(ppsc_server_uri_addi_param);
    }

    if (SYSTEMSTRING_NULL_HANDLE != ppsc_server_uri)
    {
        SYSTEMSTRING_Destroy(ppsc_server_uri);
    }

    return status;
}
#endif

#ifdef ENABLE_ABR_SESSION_MANAGEMENT
/****************************************************************************
*
*  Function Name:  SetPRMServerInfo
*  Description     : Sets the PRM server information & other configs with the PRM Client.
*  Parameters    : server_url  - PRM server URL to be set with the client.
*                         server_info_ex - Contains the extended information like timeout, number
*                                                   of retries etc.
*  Returns          : STATUS - OK if the config info was set successfully.
*                                      - NOT_OK otherwise.
*
*****************************************************************************/
static STATUS SetPRMServerInfo(UBYTE *server_url,OCT_SERVER_INFORMATION_EX *server_info_ex)
{
    STATUS status = NOT_OK;
    PRMC_API_CONFIG_PARAMS config_params[NUM_PRM_SERVER_CONFIG_INFO];
    PRMC_API_CONFIG_INFO config_info = {NUM_PRM_SERVER_CONFIG_INFO,config_params};
    UBYTE config_info_idx = 0;
    PRMC_API_STATUS prmc_status = PRMC_API_STATUS_NOT_OK;

    if (0 != strlen((const char *)server_url))
    {
        /*Server Location*/
        config_info.config_params[config_info_idx].config_type = PRMC_API_CONFIG_PARAM_TYPE_SERVER_URL;
        config_info.config_params[config_info_idx].params.server_url = (char *)server_url;

        /*Additional path*/
        if (!strlen((char *) server_info_ex->parameter))
        {
            API_DVBSI_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SetPRMServerInfo","There is no additional path from OCT"));
        }
        else
        {
            /*Go to the next config*/
            config_info_idx++;
            config_info.config_params[config_info_idx].config_type = PRMC_API_CONFIG_PARAM_TYPE_ADD_INFO;
            config_info.config_params[config_info_idx].params.additional_info = (char *)server_info_ex->parameter;
        }

        /*Go to the next config*/
        config_info_idx++;
        /*Number of retries*/
        config_info.config_params[config_info_idx].config_type = PRMC_API_CONFIG_PARAM_TYPE_NUMBER_OF_RETRY;
        config_info.config_params[config_info_idx].params.no_of_retry = server_info_ex->retries;

        /*Go to the next config*/
        config_info_idx++;
        /*Time out value*/
        config_info.config_params[config_info_idx].config_type = PRMC_API_CONFIG_PARAM_TYPE_TIME_OUT;
        config_info.config_params[config_info_idx].params.time_out = server_info_ex->timeout;

        config_info.num_of_configs = config_info_idx + 1;
        prmc_status = PRMC_API_SetConfigInfo(&config_info);

        if (PRMC_API_STATUS_OK == prmc_status)
        {
            status = OK;
            API_DVBSI_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SetPRMServerInfo", "PRMC Server address set"));

        }
        else
        {
            API_DVBSI_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SetPRMServerInfo",
                                                             "PRMC Server address set failed. Status: %#X",prmc_status));
        }

    }

    return status;
}
#endif /*ENABLE_ABR_SESSION_MANAGEMENT */

#if (defined(ENABLE_DUPMC) || defined(ENABLE_NPVR) || defined(ENABLE_ABR_SESSION_MANAGEMENT))
/****************************************************************************
*
*  Function Name:  HandleServerInfo
*  Description   : Creates Server Location URL for all the NPVR related servers
*                  and updates it to required Client
*  Parameters    : PROVISION_INFORMATION  *provision_info
*  Returns       : STATUS
*
*****************************************************************************/
static STATUS HandleServerInfo(PROVISION_INFORMATION *provision_info,PROV_INFO_TYPE prov_info_type)
{
    STATUS ret_status = NOT_OK;
    STATUS status;
    DUPM_API_STATUS dupm_status;
    MEMORY_TAG server_uri_tag;
    DUPM_API_UPM_SERVER_INFO upm_server_info;
    UBYTE *server_url;
    OCT_SERVER_INFORMATION_EX *server_info_ex = provision_info->server_name_list_ex.oct_server_info_ex;

    /*Create and Set the UPM server location*/
    if(OK == CMIMemoryRequest(&server_uri_tag,NO_DISCARD,CORE_MAX_SERVER_URL_LEN))
    {
        status = CMIMemoryLock(server_uri_tag,(void **)&server_url);
        if(status == OK)
        {
            status = CreateServerRootURL(prov_info_type,server_info_ex,server_url);
            if(OK == status)
            {
                switch(prov_info_type)
                {
#ifdef ENABLE_DUPMC
                    case UPM_SERVER_INFO:
                        upm_server_info.server_address = server_url;
                        upm_server_info.retries = server_info_ex->retries;
                        upm_server_info.timeout = server_info_ex->timeout;

                        dupm_status = DUPM_API_SetUPMServerAddress(&upm_server_info);
                        if(dupm_status == DUPM_API_STATUS_OK)
                        {
                            ret_status = OK;
                            API_DVBSI_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HandleServerInfo","DUPM server address set"));
                        }
                        break;
#endif
#ifdef ENABLE_NPVR
                    case PPS_SERVER_INFO:
                        ret_status = SetPPSServerInfo(server_url,server_info_ex);
                        if(ret_status == OK)
                        {
                            API_DVBSI_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HandleServerInfo","PPS server address set"));
                        }
                        break;
#endif
#ifdef ENABLE_ABR_SESSION_MANAGEMENT
                    case PRM_SERVER_INFO:
                        ret_status = SetPRMServerInfo(server_url,server_info_ex);
                        if(ret_status == OK)
                        {
                            API_DVBSI_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HandleServerInfo","PRM server address set"));
                        }
                        break;
#endif
                    default:
                        break;
                }
            }
            CMIMemoryUnlock(server_uri_tag);
        }
        CMIMemoryRelease(&server_uri_tag);
    }
    else
    {
        API_DVBSI_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HandleServerInfo","CMIMemoryRequest Failed"));
    }
    return ret_status;
}
#endif


#ifdef CAL_CONFIG_DOC_SUPPORT
STATUS SetProvInfo(PRIV_PROV_INFO_TYPE prov_type, PROVISION_INFORMATION *provisional_info)
{
    INFO_TYPE info_type = UNKNOWN_TYPE;
    BYTE indx = -1;
    STATUS ret_status = NOT_OK;

    switch(prov_type)
    {
        case PRIV_SI_IP_GROUP_TAG_INFO:
        case PRIV_CA_IP_GROUP_TAG_INFO:
        {
            info_type = IP_INFO_TYPE;
        }
        break;
        default:
        break;
    }
    if (IP_INFO_TYPE == info_type)
    {
        /*Get an empty entry in the list */
        Get_Entry_list(&indx);

        /*Fill up the prov info in the empty slot if available */
        if (-1 != indx)
        {
            ret_status = Update_Entry_List(prov_type, provisional_info, indx);
        }
    }
    return ret_status;
}

static STATUS Update_Entry_List(PRIV_PROV_INFO_TYPE prov_type, PROVISION_INFORMATION *provisional_info, BYTE indx)
{
    IPADDRESS_AND_PORT *ipaddr_port = NULL;
    STATUS ret_status = NOT_OK;
    UBYTE list_index;

    ip_multicast_list[indx].priv_prov_type = prov_type;

    ipaddr_port = provisional_info->ip_info_list.addr_list;

    for (list_index = 0 ; (list_index < provisional_info->ip_info_list.size) && (list_index < MAX_IP_MULTICAST_LIST); list_index++, ipaddr_port++)
    {
        if (ipaddr_port != NULL)
        {
            ip_multicast_list[indx].addr_list[list_index] = *ipaddr_port;
        }
        else
        {
            ret_status = ILLEGAL_PARAMETER;
            break;
        }
    }

    if (ret_status != ILLEGAL_PARAMETER)
    {
        ip_multicast_list[indx].size = list_index;
        ret_status = OK;
    }
    return ret_status;
}

static void Get_Entry_list(BYTE *indx)
{
    UBYTE list_index = 0;
    for (list_index = 0; list_index < MAX_IP_MULTICAST_LIST; list_index ++)
    {
        if (ip_multicast_list[list_index].priv_prov_type == PRIV_UNKNOWN_PROV_INFO)
        {
            /*Found an empty slot */
            *indx = (BYTE)list_index;
            break;
            /*We will not get any update of config doc after it is acquired on bootup*/
        }
    }
}
void  SetSwdlInfo(PRIV_PROV_INFO_TYPE prov_type, PRIV_PROV_SW_DLD_STREAM_INFO *sw_dld_stream_info)
{
    ip_swdl_info.source_address_included = sw_dld_stream_info->source_address_included;

    memcpy((void *)&ip_swdl_info.source_ip_address,
                (void *)&sw_dld_stream_info->source_ip_address,
                sizeof(IP_ADDRESS_INFO));

    ip_swdl_info.group_download_timeout = sw_dld_stream_info->group_download_timeout;

    memcpy((void *)&ip_swdl_info.group_ip_address,
             (void *)&sw_dld_stream_info->group_ip_address,
             sizeof(IP_ADDRESS_INFO));

    ip_swdl_info.filename_len = sw_dld_stream_info->filename_len;

    (void)strncpy((char *)ip_swdl_info.filename,
                (const char *)sw_dld_stream_info->filename,
                ip_swdl_info.filename_len);
}

static STATUS GetSwdlInfo(PRIV_PROV_SW_DLD_STREAM_INFO *sw_dld_stream_info)
{

    sw_dld_stream_info->source_address_included = ip_swdl_info.source_address_included;

    memcpy((void *)&sw_dld_stream_info->source_ip_address,
            (void *)&ip_swdl_info.source_ip_address,
            sizeof(IP_ADDRESS_INFO));

       sw_dld_stream_info->group_download_timeout = ip_swdl_info.group_download_timeout ;

    memcpy((void *)&sw_dld_stream_info->group_ip_address,
             (void *)&ip_swdl_info.group_ip_address,
             sizeof(IP_ADDRESS_INFO));

    sw_dld_stream_info->filename_len = ip_swdl_info.filename_len;

    (void)strncpy((char *)sw_dld_stream_info->filename,
                (const char *)ip_swdl_info.filename,
                ip_swdl_info.filename_len);

    return OK;
}
#endif /*CAL_CONFIG_DOC_SUPPORT*/


/*******************************************************************************
 *
 *  Function Name : APIGetProvisionInformation
 *  Description   : This function is the interface exposed by core to get any
 *                  information which is part of the OCT.
 *
 *  Parameters    : Input : PROV_INFO_TYPE - prov_info_type
 *                  Output : PROVISON_INFORMATION * - provision_info
 *
 *  Changes       :
 *  Returns       : OK                        OK
 *                  NOT_OK,                   Error
 *                  STATUS_NOT_HANDLED,       Not handled
 *                  STATUS_PROV_NO_INFO,      No info available
 *                  ILLEGAL_PARAMETER,        Param Error
 *                  STATUS_PROV_OVERFLOW      Insufficient Memory for info
 *
 ******************************************************************************/
STATUS APIGetProvisionInformation(PROV_INFO_TYPE prov_info_type,
                                  PROVISION_INFORMATION  *provision_info)
{
    STATUS ret_status = NOT_OK;
    PRIV_PROV_INFO_TYPE priv_prov_type = PRIV_UNKNOWN_PROV_INFO;
    void * priv_prov_info = NULL;


    switch(prov_info_type)
    {
        case SERVER_STATUS_INFO :
        {
            if(OK == GetServerStatus(&(provision_info->server_status_info)))
            {
                ret_status = STATUS_ASYNCHRONOUS;
            }
            else
            {
                API_DVBSI_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "APIGetProvisionInformation",
                "ERROR!! GetServerStatus FAIL"));
            }
        }
        break;
        case OIG_INFO:
        case SRM_INFO:
        case CAMC_INFO:
        case ICHANNEL_INFO:
        case XTV_SERVER_INFO:
        case OQTP_INFO:
        case SW_DW_SERVER_INFO:
        case SW_DW_NAME_SOURCE_INFO:
        case SC_GW_INFO :
        case VGS_PRIMARY_SERVER_INFO :
        case VGS_BACKUP_SERVER_INFO :
        case SNTP_SERVER_INFO:
        case RESOURCE_SERVER_INFO :
        {
            GetPrivProvInfoType (prov_info_type, &priv_prov_type);
            priv_prov_info = &(provision_info->server_name_list);
            break;
        }
        case OIG_INFO_EX:
        case SRM_INFO_EX:
        case CAMC_INFO_EX:
        case ICHANNEL_INFO_EX:
        case XTV_SERVER_INFO_EX:
        case OQTP_INFO_EX:
        case SW_DW_SERVER_INFO_EX:
        case SW_DW_NAME_SOURCE_INFO_EX:
        case SC_GW_INFO_EX :
        case VGS_PRIMARY_SERVER_INFO_EX :
        case VGS_BACKUP_SERVER_INFO_EX :
        case SNTP_SERVER_INFO_EX:
        case RESOURCE_SERVER_INFO_EX :
        case EPG_DISPATCH_INFO:
        case TSTV_DISPATCH_INFO:
        case CMDC_SERVER_INFO:
        case RCMD_SERVER_INFO:
        case UPM_SERVER_INFO:
        case PPS_SERVER_INFO:
        case PRM_SERVER_INFO:
        case SAC_SGW_SERVER_INFO_EX:
        case ACS_SERVER_INFO_EX:
        case TMS_SERVER_INFO_EX:
        case CONNECTION_MANAGER_INFO_EX:
        case VCPWS_SERVER_INFO_EX:
        case CSR_SERVER_INFO_EX:
        {
            GetPrivProvInfoType (prov_info_type, &priv_prov_type);
            priv_prov_info = &(provision_info->server_name_list_ex);
            break;
        }
        case OCT_TABLE_ID_INFO :
        {
            priv_prov_type = PRIV_OCT_TABLE_ID_INFO;
            break;
        }
        case CA_IP_GROUP_TAG_INFO:
        case SI_IP_GROUP_TAG_INFO:
        case CA_DSG_GROUP_TAG_INFO :
        case CA_DAVIC_GROUP_TAG_INFO:
        case SI_DSG_GROUP_TAG_INFO:
        case SI_DAVIC_GROUP_TAG_INFO:
        case SW_DW_NAME_TAG_INFO:
        case SW_DLD_MCAST_ADDRESS:
        {
            GetPrivProvInfoType (prov_info_type, &priv_prov_type);
            priv_prov_info = &(provision_info->ip_info_list);
            break;
        }
        case OPERATOR_IDENTIFIER :
        {
            priv_prov_type = PRIV_OPERATOR_IDENTIFIER;
            priv_prov_info = &(provision_info->operator_id);
            break;
        }
        case SI_REGION_IDENTIFIER :
        {
            priv_prov_type = PRIV_SI_REGION_IDENTIFIER;
            priv_prov_info = &(provision_info->si_region_id);
            break;
        }
        case EPG_RESOURCE_PKG :
        {
            priv_prov_type = PRIV_EPG_RESOURCE_PKG;
            priv_prov_info = &(provision_info->epg_rsrc_pkg);
            break;
        }
        default:
        {
            priv_prov_type = PRIV_UNKNOWN_PROV_INFO;
            break;
        }
    }

    if( PRIV_UNKNOWN_PROV_INFO != priv_prov_type )
    {
        ret_status = GetProvisionInformation(priv_prov_type, priv_prov_info, FALSE);
    }

    return ret_status;
}

/*******************************************************************************
 *
 *  Function Name : GetServerStatus
 *  Description   : This function returns the status of the server requested
 *
 *  Parameters    : Input :
 *                  Output :
 *
 *  Returns       : OK                        OK
 *                  NOT_OK,                   Error
 *
 ******************************************************************************/
STATUS GetServerStatus(PROV_SERVER_STATUS_INFO * server_status_info)
{
    STATUS status = NOT_OK;

#ifdef ENABLE_OOB_SUPPORT
    status = OigSendServerStatusReq((char *)server_status_info->server
                                ,(char *)server_status_info->port
                                ,(ULONG*)&(server_status_info->request_id)
                                ,OIGPingCallback);
#endif /* ENABLE_OOB_SUPPORT */

    return status;
}

#ifdef ENABLE_OOB_SUPPORT
/*****************************************************************************
 *
 *  Function Name : OigSendServerStatusReq
 *
 *  Description   : This function sends IsAlive/Ping req to OIG server
 *
 *  Parameters    : Input-   server_info               : server details to which request be sent
 *                  Output-  req_id                    : req_id generated used to identify
 *                                                       the request when response from OIG
 *                                                       comes
 *  Changes       : None
 *  Returns       :
 *                  OK                                     Success.
 *                  ERROR                                  Memory could not be allocated.
 *                  ON_DEMAND_SERVERS_NOT_AVAILABLE        Server for which status is requested is
 *                                                         not present in the server list
 *                  OS_COULD_NOT_POST                      Failed to post the req to OOB_EV_QUEUE
 *
 ******************************************************************************/
static STATUS OigSendServerStatusReq(char *server, char *port, ULONG *req_id, OOB_CALLBACK oob_server_status_cb)
{
    OOB_INFO_REQ oob_info_req;
    MEMORY_TAG is_alive_resp_tag;

    ULONG response_size;
    STATUS status = OK;

    oob_info_req.synch = FALSE;
    oob_info_req.oob_callback = oob_server_status_cb;
    oob_info_req.info_req.oig_info_req.oig_api = OIG_API_IS_ALIVE;
    oob_info_req.info_req.oig_info_req.oig_req.is_alive_req.data[0] = 'A';
    oob_info_req.info_req.oig_info_req.oig_req.is_alive_req.data[1] = 'B';
    oob_info_req.info_req.oig_info_req.oig_req.is_alive_req.data[2] = 'C';
    oob_info_req.oob_server_type = OOB_SERVER_TYPE_OIG;
    oob_info_req.info_req.oig_info_req.oig_version = OIG2;
    oob_info_req.oob_server_protocol = OOB_SERVER_OQTP_PROTOCOL;

    oob_info_req.info_req.oig_info_req.oig_req.is_alive_req.port = (USHORT)atoi(port);
    strcpy((char*)oob_info_req.info_req.oig_info_req.oig_req.is_alive_req.server, server);

    oob_info_req.info_req.oig_info_req.oig_req.is_alive_req.timeout = OOB_DEFAULT_SERVER_TIMEOUT;
    oob_info_req.info_req.oig_info_req.oig_req.is_alive_req.retries = OOB_DEFAULT_SERVER_RETRIES;

    response_size = sizeof(OIG_IS_ALIVE_RES);

    status = CMIMemoryRequest(&is_alive_resp_tag, NO_DISCARD, response_size);

    if(status == OK)
    {
        GetSIRequestIdentifier(&oob_info_req.oob_req_id);

        status = (STATUS)OOB_InfoRequest(&oob_info_req, is_alive_resp_tag);

        if(status == OK)
        {
             *req_id = oob_info_req.oob_req_id;
        }
        else
        {
            CMIMemoryRelease(&is_alive_resp_tag);
        }
    }
    else
    {
        API_DVBSI_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "OigSendServerStatusReq",
                      "ERROR!! Memory Request Failed"));
    }

    return(status);
}



/*****************************************************************************
 *
 *  Function Name : OIGPingCallback
 *
 *  Description   : This function is called as a CallBack when OIG response
 *                  comes to IsAlive request.
 *
 *  Parameters    : Input-   error_code       : oig response status
 *                  Input-   resp_tag         : memory tag pointing to the
                                                response buffer
 *                  Input-   req_id           : request id to identify the oob
                                                asynch request
 *                  Input-   no_of_events     : Not Used

 *  Changes       : None
 *  Returns       : OK
 *
 ******************************************************************************/
STATUS OIGPingCallback(OOB_STATUS status, MEMORY_TAG resp_tag, OOB_REQ_ID req_id)
{
    OIG_IS_ALIVE_RES *oig_is_alive_res;

    PL_PROV_SERVER_STATUS payload;

    payload.request_id = req_id;
    payload.server_status = SERVER_STATUS_NOT_RUNNING;

    if(OK == status)
    {
        CMIMemoryLock(resp_tag, (void**)&oig_is_alive_res);

        payload.server_status = oig_is_alive_res->server_status;

        CMIMemoryUnlock(resp_tag);
    }

    if(resp_tag != NULL)
    {
        CMIMemoryRelease(&resp_tag);
    }
    API_DVBSI_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "OIGPingCallback", "INFO!! server_status = %d",
                payload.server_status));
    OSQEasyPost(&payload, sizeof(payload), APP_EV_QUEUE, OSGetTaskID(), APP_TASK, EV_PROV_SERVER_STATUS);
    return OK;
}
#endif /* ENABLE_OOB_SUPPORT */

#ifdef OCT_USED
/*******************************************************************************
 *
 *  Function Name : GetOCTServerInformation
 *  Description   : This function returns the IP-address, port and other
 *                  information depending on the type of the service requested
 *
 *  Parameters    : Input : PROV_INFO_TYPE - servtype
 *                  Output : PROVISION_INFORMATION * - ip_info
 *                           UBYTE *last_used_instance
 *
 *  Returns       : OK                        OK
 *                  NOT_OK,                   Error
 *                  STATUS_NOT_HANDLED,       Not handled
 *                  STATUS_PROV_NO_INFO,      No info available
 *                  ILLEGAL_PARAMETER,        Param Error
 *                  STATUS_PROV_OVERFLOW      Insufficient Memory for info
 *                  STATUS_ASYNCHRONOUS       Request for async info success
 *
 ******************************************************************************/
STATUS GetOCTServerInformation(PRIV_PROV_INFO_TYPE servtype, void * prov_info, UBYTE *last_used_instance)
{
    LONG protocol = UNKNOWN_SERVER_PROTOCOL;
    USHORT ret_status = STATUS_NOT_HANDLED;
    OCT_SERVER_INFO_LIST *server_info_list = NULL;
    OCT_SERVER_INFO_LIST_EX *server_info_list_ex = NULL;


    switch(servtype)
    {
        /* These sets of ENUMS are used to process both FQDN and IP address of OCT */
        case PRIV_OIG_INFO_EX:
        case PRIV_SRM_INFO_EX:
        case PRIV_CAMC_INFO_EX:
        case PRIV_ICHANNEL_INFO_EX:
        case PRIV_XTV_SERVER_INFO_EX:
        case PRIV_OQTP_INFO_EX:
        case PRIV_SW_DW_SERVER_INFO_EX:
        case PRIV_SW_DW_NAME_SOURCE_INFO_EX:
        case PRIV_SGW_INFO_EX:
        case PRIV_VGS_PRIMARY_SERVER_INFO_EX:
        case PRIV_VGS_BACKUP_SERVER_INFO_EX:
        case PRIV_SNTP_SERVER_INFO_EX:
        case PRIV_RESOURCE_SERVER_INFO_EX:
        case PRIV_EPG_DISPATCH_INFO:
        case PRIV_TSTV_DISPATCH_INFO:
        case PRIV_CMDC_SERVER_INFO:
        case PRIV_SAC_SGW_SERVER_INFO_EX:
        case PRIV_ACS_SERVER_INFO_EX:
        case PRIV_TMS_SERVER_INFO_EX:
        case PRIV_CONNECTION_MANAGER_INFO_EX:
        case PRIV_VCPWS_SERVER_INFO_EX:
        case PRIV_UPM_SERVER_INFO:
        case PRIV_CSR_SERVER_INFO_EX:
        {
            server_info_list_ex = (OCT_SERVER_INFO_LIST_EX*)prov_info;

            /* Check whether the function pointer to be registered is NULL */
            if((server_info_list_ex == NULL)||(0 == server_info_list_ex->size))
            {
                API_DVBSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "GetOCTServerInformation", " ERROR !! NULL PARAM"));
                ret_status = ILLEGAL_PARAMETER;
            }
            break;
        }

        /* This case is used to process only OCT contain field (either FQDN or IP) */
        default:
        {
            server_info_list = (OCT_SERVER_INFO_LIST*)prov_info;
            /* Check whether the function pointer to be registered is NULL */
            if( (PRIV_UNKNOWN_PROV_INFO == servtype)
            || (NULL == server_info_list)
            || (0 == server_info_list->size))
            {
                API_DVBSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "GetOCTServerInformation", " ERROR !! NULL PARAM"));
                ret_status = ILLEGAL_PARAMETER;
            }
            break;
        }
    }

    if( ILLEGAL_PARAMETER != ret_status )
    {
        /* populate the corresponding protocol field for particular info type requested */
        switch(servtype)
        {
            case PRIV_OIG_INFO:
            case PRIV_OIG_INFO_EX:
                protocol = OIG_SERVER_PROTOCOL;
                break;
            case PRIV_SRM_INFO:
            case PRIV_SRM_INFO_EX:
                protocol = SRM_SERVER_PROTOCOL;
                break;
            case PRIV_CAMC_INFO:
            case PRIV_CAMC_INFO_EX:
                protocol = CAMC_SERVER_PROTOCOL;
                break;
            case PRIV_ICHANNEL_INFO:
            case PRIV_ICHANNEL_INFO_EX:
                protocol = ICHANNEL_SERVER_PROTOCOL;
                break;
            case PRIV_XTV_SERVER_INFO:
            case PRIV_XTV_SERVER_INFO_EX:
                protocol = PASFE_SERVER_PROTOCOL;
                break;
            case PRIV_OQTP_INFO:
            case PRIV_OQTP_INFO_EX:
                protocol = OQTP_SERVER_PROTOCOL;
                break;
            case PRIV_SGW_INFO:
            case PRIV_SGW_INFO_EX:
                protocol = SCGW_SERVER_PROTOCOL;
                break;
            case PRIV_SAC_SGW_SERVER_INFO_EX:
                protocol = SAC_SCGW_SERVER_PROTOCOL;
                break;
            case PRIV_SW_DW_SERVER_INFO:
            case PRIV_SW_DW_SERVER_INFO_EX:
                protocol = SW_DOWNLOAD_SERVER_PROTOCOL;
                break;
            case PRIV_SNTP_SERVER_INFO:
            case PRIV_SNTP_SERVER_INFO_EX:
                protocol = SNTP_SERVER_PROTOCOL;
                break;
            case PRIV_RESOURCE_SERVER_INFO:
            case PRIV_RESOURCE_SERVER_INFO_EX:
                protocol = RESOURCE_SERVER_PROTOCOL;
                break;
            /* CQ1112522 */
            case PRIV_CMDC_SERVER_INFO:     /* CMDC Protocol */
#ifdef ENABLE_CMDC_SERVER_PROTOCOL_SUPPORT
                protocol = CLEAR_SCGW_SERVER_PROTOCOL;
#else
                protocol = CMDC_SERVER_PROTOCOL;
#endif /*ENABLE_CMDC_SERVER_PROTOCOL_SUPPORT*/
                break;
            /* CQ 775921 */
            case PRIV_EPG_DISPATCH_INFO:
                protocol = HTTP_SERVER_PROTOCOL;
                break;
            /* CQ 793222 */
            case PRIV_TSTV_DISPATCH_INFO:
                protocol = TSTV_SERVER_PROTOCOL;
                break;
            case PRIV_ACS_SERVER_INFO_EX:
                protocol = ACS_SERVER_PROTOCOL;
                break;
            case PRIV_TMS_SERVER_INFO_EX:
                protocol = TMS_SERVER_PROTOCOL;
                break;
            case PRIV_CONNECTION_MANAGER_INFO_EX:
                protocol = CONNECTION_MANAGER_SERVER_PROTOCOL;
                break;
            case PRIV_VCPWS_SERVER_INFO_EX:
                protocol = VCPWS_SERVER_PROTOCOL;
                break;
            case PRIV_UPM_SERVER_INFO:
                protocol = UPM_SERVER_PROTOCOL;
                break;
            case PRIV_CSR_SERVER_INFO_EX:
                protocol = CSR_SERVER_PROTOCOL;
                break;
            case PRIV_CA_IP_GROUP_TAG_INFO:
            case PRIV_SI_IP_GROUP_TAG_INFO:
            case PRIV_SW_DW_NAME_SOURCE_INFO:
            case PRIV_VGS_PRIMARY_SERVER_INFO:
            case PRIV_VGS_BACKUP_SERVER_INFO:
            case PRIV_SW_DW_NAME_SOURCE_INFO_EX:
            case PRIV_VGS_PRIMARY_SERVER_INFO_EX:
            case PRIV_VGS_BACKUP_SERVER_INFO_EX:
            default:
                break;
        }

        if(UNKNOWN_SERVER_PROTOCOL != protocol)
        {
            if (server_info_list_ex != NULL)
            {
                ret_status = FindOCTServerEx(protocol, prov_info, last_used_instance);
            }
            else
            {
                ret_status = FindOCTServer(protocol, prov_info, last_used_instance);
            }
        }
    }

    return ret_status;
}

/*******************************************************************************
 *
 *  Function Name : FindOCTServer
 *  Description   : Searches the server list and returns the diagnostic parameters
 *                  for a particular instance of the server.
 *
 *  Parameters    : Input : LONG - protocol
 *
 *  Changes       :
 *  Returns       : If the handler can supply the piece of data that is being
 *                  queried it returns HANDLED_OK, otherwise NOT_HANDLED
 *
 ******************************************************************************/
static STATUS FindOCTServer(LONG protocol, void * oct_server_list, UBYTE *last_used_instance)
{
    UBYTE list_index = 0;
    UBYTE list_size = 0;
    UBYTE count = 0;
    UBYTE * serv_path = NULL;
    USHORT i = list_index;
    USHORT j = 0;
    OCT_SERVER_INFORMATION *serv_name_list = NULL;
    STATUS prov_ret_status = NOT_OK;
    SERVER_CONFIG server_config = {0};
    UBYTE temp_instance = 0;
    struct in_addr  inAddr;
    BOOLEAN url_without_protocol_n_slash = FALSE;

    if((NULL != oct_server_list) && (NULL != last_used_instance))
    {
        list_index = ((OCT_SERVER_INFO_LIST *)oct_server_list)->index;
        list_size = ((OCT_SERVER_INFO_LIST *)oct_server_list)->size;
        serv_name_list = ((OCT_SERVER_INFO_LIST *)oct_server_list)->oct_server_info;

        while(DVBSI_GetServerConfig((UBYTE)i, &server_config) == OK)
        {
            API_DVBSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "FindOCTServer", "Protocol = %x",protocol));
            if(server_config.protocol == protocol)
            {
                serv_path = server_config.path;
                if( count < list_size )
                {
                    if((*serv_path) && (strstr((char*)server_config.path,"//") == NULL ))
                    { 
                        /* server name has come without protocol "http or https .... " & without "//" . Ex: dbshep.in.nds.com:33222  */
                        url_without_protocol_n_slash = TRUE; 
                    } 

                    temp_instance = (UBYTE)i;
                    /* Protocol is empty. Ex: //dbshep.in.nds.com:33222  */
                    if((*serv_path) && (*serv_path == '/'))
                    {
                        serv_name_list[count].protocol[0] = '\0';
                        API_DVBSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "FindOCTServer", "INFO!! protocol str empty"));
                    }
                    /* protocol name is present, copy it */
                    else
                    {
                        if (url_without_protocol_n_slash == FALSE)
                        {
                            /* protocol name is present, copy it.. Ex:  https://dbshep.in.nds.com:33222 */
                            j = 0;
                            while((*serv_path) && (*serv_path != ':'))
                            {
                                serv_name_list[count].protocol[j++] = *serv_path++;
                            }

                            /* add string terminating character */
                            serv_name_list[count].protocol[j] = '\0';
                            serv_path++;

                            prov_ret_status = OK;
                        }
                    }

                    /* Check if server name is present */
                    if(*serv_path)
                    {
                        if (url_without_protocol_n_slash == FALSE)
                        {
                            /* Remove the leading "//" string  from //dbshep.in.nds.com:33222  */
                            serv_path = (UBYTE *)&(serv_path[2]);
                        }

                        /* Initialise the loop variable to 0 */
                        j = 0;
                        while((*serv_path) && (*serv_path != '/') && (*serv_path != ':'))
                        {
                            serv_name_list[count].server[j++] = *serv_path++;
                        }

                        /* add string terminating character */
                        serv_name_list[count].server[j] = '\0';

                        prov_ret_status = OK;
                    }
                    else
                    {
                        serv_name_list[count].server[0] = '\0';
                        API_DVBSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "FindOCTServer", "INFO!!server str empty"));
                    }
                    j = 0;
                    if( server_config.group != 0xFFFFFFFF )
                    {
                        inAddr.s_addr = server_config.group;
                        strcpy((char *)serv_name_list[count].server,(const char*)inet_ntoa(inAddr));
                    }

                    API_DVBSI_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                    "FindOCTServer",
                                   "server name = %s\n",
                                    serv_name_list[count].server));

                    /* Check if port number is present */
                    if( *serv_path && (*serv_path == ':'))
                    {
                        /* Remove the leading ':' character */
                        serv_path++;

                        /* Initialise the loop variable to 0 */
                        j = 0;

                        while((*serv_path) && (*serv_path != '/'))
                        {
                            serv_name_list[count].port[j++] = *serv_path++;
                        }

                        /* add string terminating character */
                        serv_name_list[count].port[j] = '\0';

                        prov_ret_status = OK;
                    }
                    else
                    {
                        serv_name_list[count].port[0] = '\0';
                        API_DVBSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "FindOCTServer", "INFO!!port str empty"));
                    }


                    /* Check if parameter str is present */
                    if(*serv_path  && (*serv_path == '/'))
                    {

                        /* Initialise the loop variable to 0 */
                        j = 0;

                        while((*serv_path) && (j < MAX_PARAM_STR_LEN))
                        {
                            serv_name_list[count].parameter[j++] = *serv_path++;
                        }

                        /* add string terminating character */
                        /*1270863 */
                        if(j >= MAX_PARAM_STR_LEN)
                        {
                            j = MAX_PARAM_STR_LEN - 1;
                            serv_name_list[count].parameter[j] = '\0';
                            prov_ret_status = OK;
                        }
                        else
                        {
                            prov_ret_status = NOT_OK;
                        }
                    }
                    else
                    {
                        serv_name_list[count].parameter[0] = '\0';
                        API_DVBSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "FindOCTServer", "INFO!!parameter str empty"));
                    }

                    /* Copy the retries and timeout values */
                    serv_name_list[count].retries = (UBYTE)server_config.retries;
                    serv_name_list[count].timeout = (UBYTE)server_config.timeout;
                }

                if(('\0' != serv_name_list[count].protocol[0])
                   || ('\0' != serv_name_list[count].server[0])
                   || ('\0' != serv_name_list[count].port[0])
                   || ('\0' != serv_name_list[count].parameter[0])
                  )
                {
                    count++;
                }

            }
            i++;
        }

    if(0 == count)
    {
        prov_ret_status = NOT_OK;
    }
    else if( count > list_size )
    {
        ((OCT_SERVER_INFO_LIST *)oct_server_list)->size = ( count - list_size );
        prov_ret_status = STATUS_PROV_OVERFLOW;
    }
    else
    {
        ((OCT_SERVER_INFO_LIST *)oct_server_list)->size = count;
        prov_ret_status = OK;
    }

    ((OCT_SERVER_INFO_LIST *)oct_server_list)->index = count;

    if(prov_ret_status == OK)
    {
        *last_used_instance = temp_instance;
    }
    }

    return prov_ret_status;
}


/*******************************************************************************
 *
 *  Function Name : FindOCTServerEx
 *  Description   : Searches the server list and returns the diagnostic parameters
 *                      for a particular instance of the server.
 *
 *  Parameters    : Input : LONG - protocol
 *
 *  Changes       :
 *  Returns       : If the handler can supply the piece of data that is being
 *                         queried it returns HANDLED_OK, otherwise NOT_HANDLED
 *
 ******************************************************************************/
static STATUS FindOCTServerEx(LONG protocol, void * oct_server_list_ex, UBYTE *last_used_instance)
{
    UBYTE list_index = 0;
    UBYTE list_size = 0;
    UBYTE count = 0;
    UBYTE * serv_path = NULL;
    USHORT i = list_index;
    USHORT j = 0;
    OCT_SERVER_INFORMATION_EX *serv_name_list_ex = NULL;
    STATUS prov_ret_status = NOT_OK;
    SERVER_CONFIG server_config = {0};
    UBYTE temp_instance = 0;
    struct in_addr  inAddr;
    BOOLEAN url_without_protocol_n_slash = FALSE;

    if((NULL != oct_server_list_ex) && (NULL != last_used_instance))
    {
        list_index = ((OCT_SERVER_INFO_LIST_EX*)oct_server_list_ex)->index;
        list_size = ((OCT_SERVER_INFO_LIST_EX*)oct_server_list_ex)->size;
        serv_name_list_ex = ((OCT_SERVER_INFO_LIST_EX *)oct_server_list_ex)->oct_server_info_ex;

        while(DVBSI_GetServerConfig((UBYTE)i, &server_config) == OK)
        {
            if(server_config.protocol == protocol)
            {
                API_DVBSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "FindOCTServerEx", "Protocol = %x",protocol));
                serv_path = server_config.path;
                if( count < list_size )
                {
                    if((*serv_path) && (strstr((char*)server_config.path,"//") == NULL ))
                    { 
                        /* server name has come without protocol "http or https .... " & without "//" . Ex: dbshep.in.nds.com:33222  */
                        url_without_protocol_n_slash = TRUE; 
                    } 

                    temp_instance = (UBYTE)i;
                    /* Protocol is empty */
                    if((*serv_path) && (*serv_path == '/'))
                    {
                        serv_name_list_ex[count].protocol[0] = '\0';
                        API_DVBSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "FindOCTServerEx", "INFO!! protocol str empty"));
                    }
                    /* protocol name is present, copy it */
                    else
                    {
                        if (url_without_protocol_n_slash == FALSE)
                        {

                            /* protocol name is present, copy it.. Ex:  https://dbshep.in.nds.com:33222 */
                            j = 0;
                            while((*serv_path) && (*serv_path != ':'))
                            {
                                serv_name_list_ex[count].protocol[j++] = *serv_path++;
                            }

                            /* add string terminating character */
                            serv_name_list_ex[count].protocol[j] = '\0';
                            serv_path++;

                            prov_ret_status = OK;
                        }
                    }

                    /* Check if server name is present */
                    if(*serv_path)
                    {
                        if (url_without_protocol_n_slash == FALSE)
                        {
                            /* Remove the leading "//" string  from //dbshep.in.nds.com:33222  */
                            serv_path = (UBYTE *)&(serv_path[2]);
                        }                    

                        /* Initialise the loop variable to 0 */
                        j = 0;
                        while((*serv_path) && (*serv_path != '/') && (*serv_path != ':'))
                        {
                            serv_name_list_ex[count].server[j++] = *serv_path++;
                        }

                        /* add string terminating character */
                        serv_name_list_ex[count].server[j] = '\0';

                        prov_ret_status = OK;
                    }
                    else
                    {
                        serv_name_list_ex[count].server[0] = '\0';
                        API_DVBSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "FindOCTServerEx", "INFO!!server str empty"));
                    }

                    j = 0;
                    if( server_config.group != 0xFFFFFFFF )
                    {
                        inAddr.s_addr = server_config.group;
                        strcpy((char *)serv_name_list_ex[count].server_ip_address,(const char*)inet_ntoa(inAddr));
                        API_DVBSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
                                            "FindOCTServerEx",
                                            "server name = %s ,server_ip_addr = %s",
                                               serv_name_list_ex[count].server,serv_name_list_ex[count].server_ip_address));
                    }

                    /* Check if port number is present */
                    if( *serv_path && (*serv_path == ':'))
                    {
                        /* Remove the leading ':' character */
                        serv_path++;

                        /* Initialise the loop variable to 0 */
                        j = 0;

                        while((*serv_path) && (*serv_path != '/'))
                        {
                            serv_name_list_ex[count].port[j++] = *serv_path++;
                        }

                        /* add string terminating character */
                        serv_name_list_ex[count].port[j] = '\0';

                        prov_ret_status = OK;
                    }
                    else
                    {
                        serv_name_list_ex[count].port[0] = '\0';
                        API_DVBSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "FindOCTServerEx", "INFO!!port str empty"));
                    }


                    /* Check if parameter str is present */
                    if(*serv_path  && (*serv_path == '/'))
                    {

                        /* Initialise the loop variable to 0 */
                        j = 0;

                        while(*serv_path)
                        {
                            serv_name_list_ex[count].parameter[j++] = *serv_path++;
                        }

                        /* add string terminating character */
                        serv_name_list_ex[count].parameter[j] = '\0';

                        prov_ret_status = OK;
                    }
                    else
                    {
                        serv_name_list_ex[count].parameter[0] = '\0';
                        API_DVBSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "FindOCTServerEx", "INFO!!parameter str empty"));
                    }
                    /* Copy the retries and timeout values */
                    serv_name_list_ex[count].retries = (UBYTE)server_config.retries;
                    serv_name_list_ex[count].timeout = (UBYTE)server_config.timeout;
                }

                if(('\0' != serv_name_list_ex[count].protocol[0])
                   || ('\0' != serv_name_list_ex[count].server[0])
                   || ('\0' != serv_name_list_ex[count].port[0])
                   || ('\0' != serv_name_list_ex[count].parameter[0])
                  )
                {
                    count++;
                }

            }
            i++;
        }

        if(0 == count)
        {
            prov_ret_status = NOT_OK;
        }
        else if( count > list_size )
        {
            ((OCT_SERVER_INFO_LIST_EX *)oct_server_list_ex)->size = ( count - list_size );
            prov_ret_status = STATUS_PROV_OVERFLOW;
        }
        else
        {
            ((OCT_SERVER_INFO_LIST_EX *)oct_server_list_ex)->size = count;
            prov_ret_status = OK;
        }

        ((OCT_SERVER_INFO_LIST_EX *)oct_server_list_ex)->index = count;

        if(prov_ret_status == OK)
        {
            *last_used_instance = temp_instance;
        }
    }
    return prov_ret_status;
}

/* Though GetSGWAddrFromServerList function can be placed under HEP FD,
 * these are kept under OCT_USED FD since we do not have HEP FD
 */
/*******************************************************************************
 *
 *  Function Name : GetSGWAddrFromServerList
 *  Description   : Getting SGW address URL from server list
 *                  provision information API sets server list.
 *                  This function reads server list and makes url.
 *
 *  Parameters    : Output : UBYTE *sgw_addr - SGW URL
 *
 *  Changes       :
 *  Returns       : OK                        Succes
 *                  NOT_OK                    Error
 *
 ******************************************************************************/
STATUS GetSGWAddrFromServerList(UBYTE *sgw_addr)
{
    STATUS status = NOT_OK;
    OCT_SERVER_INFO_LIST_EX sgw_server_info_list_ex;
    OCT_SERVER_INFORMATION_EX  sgw_server_info_ex;

    memset(&sgw_server_info_list_ex, 0, sizeof(OCT_SERVER_INFO_LIST_EX));
    memset(&sgw_server_info_ex, 0, sizeof(OCT_SERVER_INFORMATION_EX));

    sgw_server_info_list_ex.oct_server_info_ex = &sgw_server_info_ex;
    sgw_server_info_list_ex.size = 1;

    /* Get SGW from server list */
    status = GetServerConfigInfo(PRIV_SGW_INFO_EX, &sgw_server_info_list_ex);
    if(OK == status)
    {
        /* Create URL from server information */
        status = CoreCreateServerURLfromOCT(&sgw_server_info_ex, sgw_addr);
    }

    return status;
}

#endif
/*******************************************************************************
 *
 *  Function Name : GetProvisionInformation
 *  Description   : This function is gets the provision information either from
 *                  OCT or CONFIG Document.
 *
 *  Parameters    : IN priv_prov_info_type - provision type
 *                : OUT priv_prov_info - provision information
 *                : IN prov_ex_req - API Call / Internal COre Call
 *
 *  Returns STATUS      :
 *        OK,                       OK
 *        NOT_OK,                   Error
 *        STATUS_NOT_HANDLED,       Not handled
 *        STATUS_PROV_NO_INFO,      No info available
 *        ILLEGAL_PARAMETER,        Param Error
 *        STATUS_PROV_OVERFLOW      Insufficient Memory for info
 *        STATUS_ASYNCHRONOUS       Request for async info success
 ******************************************************************************/
STATUS GetProvisionInformation(PRIV_PROV_INFO_TYPE priv_prov_info_type, void * priv_prov_info, BOOLEAN prov_ex_req)
{
    STATUS status = NOT_OK;

#ifdef ENABLE_CONFIG_DOC_SUPPORT
    UBYTE *raw_config_doc = NULL;
    USHORT config_doc_size = 0;
    PRIV_PROV_INFO_VERSION *provision_info_ex = (PRIV_PROV_INFO_VERSION *)priv_prov_info;
    BOOLEAN lock_dbm_confdoc = TRUE;
#endif /* ENABLE_CONFIG_DOC_SUPPORT */

#ifdef OCT_USED
    UBYTE last_used_ins = 0;
    status = GetOCTServerInformation(priv_prov_info_type, priv_prov_info, &last_used_ins);
#endif
/*Seperated this as both OCT Used and Config doc support needs to be enabled*/
#ifdef ENABLE_CONFIG_DOC_SUPPORT

    if(priv_prov_info_type == PRIV_PROV_INFO_SRC_VERSION &&
                        provision_info_ex->prov_info_src == SRC_CONFIG_DOC &&
                        provision_info_ex->prov_info_ver.config_doc.raw_config_doc)
    {
        lock_dbm_confdoc = FALSE;
    }
    if(lock_dbm_confdoc == TRUE)
    {

        if((status = DBMANLockConfigDoc(&raw_config_doc, &config_doc_size)) == OK)
        {
            status = ConfigDocParser(raw_config_doc, config_doc_size, priv_prov_info_type, prov_ex_req, (void*)priv_prov_info);
            DBMANUnlockConfigDoc();
        }
    }
    else
    {
        status = ConfigDocParser(raw_config_doc, config_doc_size, priv_prov_info_type, prov_ex_req, (void*)priv_prov_info);

    }
#endif
#ifdef ENABLE_DUPMC
    if(status != OK)
    {
        status = DUPMGetProvisionInfo(priv_prov_info_type,priv_prov_info);
    }
#endif
#ifdef TRECK_USED
    if((status != OK) && (status != STATUS_PROV_OVERFLOW))
    {
        if(prov_ex_req == TRUE)
        {
            status = GetUserConfigExtendedProvInfo(priv_prov_info_type, priv_prov_info);
        }
        else
        {
            status = GetUserConfigProvInfo(priv_prov_info_type, priv_prov_info);
        }
    }
#endif /*TRECK_USED*/

        /* Below macro is temparary. Once SWDL from tftp server is done.
            We will remove this conditional compilance.*/
#if defined CAL_CONFIG_DOC_SUPPORT
        if (status != OK && PRIV_SW_DW_SERVER_INFO == priv_prov_info_type)
        {
            status = OK;
        }
#endif
    return status;
}
/*******************************************************************************
 *
 *  Function Name : IPProvMnagerTest
 *  Description   : This function is a test function to test the provision magr
 *

 *  Returns STATUS      :
 *        OK,                       OK
 *        NOT_OK,                   Error
 *        STATUS_NOT_HANDLED,       Not handled
 *        STATUS_PROV_NO_INFO,      No info available
 *        ILLEGAL_PARAMETER,        Param Error
 *        STATUS_PROV_OVERFLOW       Insufficient Memory for info
 ******************************************************************************/
#ifdef ENABLE_PROV_MANAGER_TEST
void IPProvManagerTest(void)
{
    PROVISION_INFORMATION provision_info;
    OCT_SERVER_INFO_LIST test_serv_list;
    OCT_SERVER_INFORMATION test_serv_info[5];
    IP_MULTICAST_GROUP_INFO test_ca_ip_list;
    IP_ADDRESS_INFO test_addr_list[4];
    PROV_SERVER_STATUS_INFO server_state;
    USHORT i = 0;

    test_serv_list.oct_server_info = test_serv_info;
    test_serv_list.size = 5;
    test_serv_list.index = 0;
    provision_info.server_name_list = test_serv_list;

    API_DVBSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "IPProvManagerTest", "INFO!! Test APIGetProvisionInformation()"));

    if(OK == APIGetProvisionInformation(OIG_INFO,&provision_info))
    {
        for( i = 0; i < provision_info.server_name_list.size; i++ )
        {
            API_DVBSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "IPProvManagerTest", "INFO!! OIG INFO inst = %d, protocol = %s, server = %s, port = %s, parameter = %s",
                      i, provision_info.server_name_list.oct_server_info[i].protocol,
                      provision_info.server_name_list.oct_server_info[i].server,
                      provision_info.server_name_list.oct_server_info[i].port,
                      provision_info.server_name_list.oct_server_info[i].parameter));
        }
    }
    else
    {
        API_DVBSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "IPProvManagerTest", " ERROR!! OIG INFO APIGetProvisionInformation failure"));
    }

    provision_info.server_name_list.index = 0;
    if(OK == APIGetProvisionInformation(SRM_INFO,&provision_info))
    {
        for( i = 0; i < provision_info.server_name_list.size; i++ )
        {
            API_DVBSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "IPProvManagerTest", "INFO!! SRM_INFO inst = %d, protocol = %s, server = %s, port = %s, parameter = %s",
                      i, provision_info.server_name_list.oct_server_info[i].protocol,
                      provision_info.server_name_list.oct_server_info[i].server,
                      provision_info.server_name_list.oct_server_info[i].port,
                      provision_info.server_name_list.oct_server_info[i].parameter));
        }
    }
    else
    {
        API_DVBSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "IPProvManagerTest", " ERROR!! SRM_INFO APIGetProvisionInformation failure"));
    }

    provision_info.server_name_list.index = 0;
    if(OK == APIGetProvisionInformation(CAMC_INFO,&provision_info))
    {
        for( i = 0; i < provision_info.server_name_list.size; i++ )
        {
            API_DVBSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "IPProvManagerTest", "INFO!! CAMC_INFO inst = %d, protocol = %s, server = %s, port = %s, parameter = %s",
                      i, provision_info.server_name_list.oct_server_info[i].protocol,
                      provision_info.server_name_list.oct_server_info[i].server,
                      provision_info.server_name_list.oct_server_info[i].port,
                      provision_info.server_name_list.oct_server_info[i].parameter));
        }
    }
    else
    {
        API_DVBSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "IPProvManagerTest", "ERROR!! CAMC_INFO APIGetProvisionInformation failure"));
    }

    provision_info.server_name_list.index = 0;
    if(OK == APIGetProvisionInformation(ICHANNEL_INFO,&provision_info))
    {
        for( i = 0; i < provision_info.server_name_list.size; i++ )
        {
            API_DVBSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "IPProvManagerTest", "IPProvManagerTest() - INFO!! ICHANNEL_INFO inst = %d, protocol = %s, server = %s, port = %s, parameter = %s",
                      i, provision_info.server_name_list.oct_server_info[i].protocol,
                      provision_info.server_name_list.oct_server_info[i].server,
                      provision_info.server_name_list.oct_server_info[i].port,
                      provision_info.server_name_list.oct_server_info[i].parameter));
        }
    }
    else
    {
        API_DVBSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "IPProvManagerTest", "ERROR!! ICHANNEL_INFO APIGetProvisionInformation failure"));
    }

    provision_info.server_name_list.index = 0;
    if(OK == APIGetProvisionInformation(XTV_SERVER_INFO,&provision_info))
    {
        for( i = 0; i < provision_info.server_name_list.size; i++ )
        {
            API_DVBSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "IPProvManagerTest", "INFO!! XTV_SERVER_INFO inst = %d, protocol = %s, server = %s, port = %s, parameter = %s",
                      i, provision_info.server_name_list.oct_server_info[i].protocol,
                      provision_info.server_name_list.oct_server_info[i].server,
                      provision_info.server_name_list.oct_server_info[i].port,
                      provision_info.server_name_list.oct_server_info[i].parameter));
        }
    }
    else
    {
        API_DVBSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "IPProvManagerTest", "ERROR!!XTV_SERVER_INFO APIGetProvisionInformation failure"));
    }

    provision_info.server_name_list.index = 0;
    if(OK == APIGetProvisionInformation(OQTP_INFO,&provision_info))
    {
        for( i = 0; i < provision_info.server_name_list.size; i++ )
        {
            API_DVBSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "IPProvManagerTest", "INFO!! OQTP INFOinst = %d, protocol = %s, server = %s, port = %s, parameter = %s",
                      i, provision_info.server_name_list.oct_server_info[i].protocol,
                      provision_info.server_name_list.oct_server_info[i].server,
                      provision_info.server_name_list.oct_server_info[i].port,
                      provision_info.server_name_list.oct_server_info[i].parameter));
        }
    }
    else
    {
        API_DVBSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "IPProvManagerTest", "ERROR!! OQTP INFO APIGetProvisionInformation failure"));
    }

    provision_info.server_name_list.index = 0;
    if(OK == APIGetProvisionInformation(SW_DW_SERVER_INFO,&provision_info))
    {
        for( i = 0; i < provision_info.server_name_list.size; i++ )
        {
            API_DVBSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "IPProvManagerTest", "INFO!! SC_GW_INFO inst = %d, protocol = %s, server = %s, port = %s, parameter = %s",
                      i, provision_info.server_name_list.oct_server_info[i].protocol,
                      provision_info.server_name_list.oct_server_info[i].server,
                      provision_info.server_name_list.oct_server_info[i].port,
                      provision_info.server_name_list.oct_server_info[i].parameter));
        }
    }
    else
    {
        API_DVBSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "IPProvManagerTest", "ERROR!! SC_GW_INFO APIGetProvisionInformation failure"));
    }

    if(OK == APIGetProvisionInformation(SC_GW_INFO,NULL))
    {
        API_DVBSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "IPProvManagerTest", "ERROR!! NULL PARAM TEST APIGetProvisionInformation failure"));
    }
    else
    {
        API_DVBSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "IPProvManagerTest", "INFO!! NULL PARAM TEST APIGetProvisionInformation success"));
    }

}
#endif /* ENABLE_PROV_MANAGER_TEST */

