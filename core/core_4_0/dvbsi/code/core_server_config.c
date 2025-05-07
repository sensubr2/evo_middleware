/*****************************************************************************
*  Copyright (c) 2013  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name      :
*  Task/Module Name  : nPVR
*  File Name         : core_server_config.c
*  Author            : Abhijit Pal
*  Originated        :
*
*  Description       :
*
******************************************************************************
*  Last Modification  (Ref. ClearCase for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/
#include <stdio.h>
#include <string.h>
#include "type.h"
#include "apitype.h"
#include "apiprov.h"
#include "provmgr.h"
#include "systemstring.h"
#include "systemlocator.h"
#include "systemlang.h"
#include "dupm_api.h"
#include "core_server_config.h"
/*For debugs*/
#include "coredbg.h"
#include "apixdbg.h"

/*******************************************************************************
 *
 *  Function Name : CreateServerRootURL
 *  Description   : This function creates the NPVR related server locations
 *                    URL from the parameters passed
 *                        in oct_server_info_ex
 *  Parameters    : IN : OCT_SERVER_INFORMATION_EX  *oct_server_info_ex ,TAG srv_tag
 *  Changes       : NONE
 *  Returns       : status = NOT_OK incase of error
 *                  status = OK incase of success
 *
 ******************************************************************************/
STATUS CreateServerRootURL(PROV_INFO_TYPE prov_info_type,OCT_SERVER_INFORMATION_EX *oct_server_info_ex,UBYTE *url)
{
    STATUS status = NOT_OK;
    USHORT server_addr_len;
    UBYTE *server_FQDN_or_ip = NULL;
    BOOLEAN is_uri_reqs_addi_path = FALSE;
    
    server_FQDN_or_ip = strlen((char *)(oct_server_info_ex->server))?oct_server_info_ex->server:oct_server_info_ex->server_ip_address;

    if(!strlen((char *)oct_server_info_ex->protocol))
    {
        /*If protocol is not passed, consider the default protocol as "http" */
       strcpy((char *)oct_server_info_ex->protocol,"http");
    }

    switch(prov_info_type)
    {
        case UPM_SERVER_INFO:
            is_uri_reqs_addi_path = TRUE;
            /*If server additional path is not passed, consider the default path as "upm" for UPM server*/
            if(!strlen((char *)oct_server_info_ex->parameter))
            {
               strcpy((char *)oct_server_info_ex->parameter,"upm");
            }
            break;
        default:
            break;
    }

    if(strlen((char *)(oct_server_info_ex->port)) > 0)
    {
        server_addr_len = snprintf((char *)url,CORE_MAX_SERVER_URL_LEN,"%s://%s:%s",
                                                             oct_server_info_ex->protocol,
                                                             server_FQDN_or_ip,
                                                             oct_server_info_ex->port);
    }
    else
    {
        server_addr_len = snprintf((char *)url,CORE_MAX_SERVER_URL_LEN,"%s://%s",
                                                             oct_server_info_ex->protocol,
                                                             server_FQDN_or_ip);
    }

	/* For PPS server uri, PPS lient will take care of appending additional param in URI */
    if ((is_uri_reqs_addi_path) && 
        (0 < (CORE_MAX_SERVER_URL_LEN -server_addr_len)))
    {
        server_addr_len += snprintf((char *)(url + server_addr_len), (CORE_MAX_SERVER_URL_LEN -server_addr_len),"/%s/",
                                                             oct_server_info_ex->parameter);
    }
    
    if(server_addr_len < CORE_MAX_SERVER_URL_LEN)
    {
        API_DVBSI_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CreateServerRootURL","URL created: %s",url));
        status = OK;
    }
    else
    {
        API_DVBSI_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CreateServerRootURL",
            "Passed URL length %u exceeding the max allowed length: %u", server_addr_len,CORE_MAX_SERVER_URL_LEN));
    }

    return(status);
}


/*******************************************************************************
 *
 *  Function Name : DUPMGetProvisionInfo
 *  Description   : This function fetches the required server address from DUPM
 *  Parameters    : IN : OCT_SERVER_INFORMATION_EX  *oct_server_info_ex ,TAG srv_tag
 *  Changes       : NONE
 *  Returns       : status = NOT_OK incase of error
 *                  status = OK incase of success
 *
 ******************************************************************************/
STATUS DUPMGetProvisionInfo(PRIV_PROV_INFO_TYPE priv_prov_info_type, void * priv_prov_info)
{
    STATUS status = NOT_OK;
    DUPM_API_STATUS dupm_status = DUPM_API_STATUS_NOT_OK;

    switch(priv_prov_info_type)
    {
        case PRIV_UPM_SERVER_INFO:
            dupm_status = DUPM_API_GetProvisionInfo(DUPM_API_SERVER_TYPE_UPM,priv_prov_info);
            break;
#ifdef ENABLE_NPVR
        case PRIV_PPS_SERVER_INFO:
            dupm_status = DUPM_API_GetProvisionInfo(DUPM_API_SERVER_TYPE_PPS,priv_prov_info);
            break;
#endif
#ifdef ENABLE_ABR_SESSION_MANAGEMENT
        case PRIV_PRM_SERVER_INFO:
            dupm_status = DUPM_API_GetProvisionInfo(DUPM_API_SERVER_TYPE_PRM,priv_prov_info);
            break;
#endif
        default:
            break;
    }

    if(dupm_status == DUPM_API_STATUS_OK)
    {
        status = OK;
    }
    return status;
}
