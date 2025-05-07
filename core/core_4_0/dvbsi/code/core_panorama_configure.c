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
*  Task/Module Name  : Panorama
*  File Name         : core_panorama_configure.c
*  Author            : Avinash Monappa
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
#include "core_panorama_configure.h"
/*For debugs*/
#include "coredbg.h"
#include "apixdbg.h"

static STATUS add_server_protocol(PROV_INFO_TYPE prov_info_type,OCT_SERVER_INFORMATION_EX *oct_server_info_ex,UBYTE *url);
static STATUS add_server_ip(PROV_INFO_TYPE prov_info_type,OCT_SERVER_INFORMATION_EX *oct_server_info_ex,UBYTE *url);
static STATUS add_server_port(PROV_INFO_TYPE prov_info_type,OCT_SERVER_INFORMATION_EX *oct_server_info_ex,UBYTE *url);
static STATUS add_server_addinfo(PROV_INFO_TYPE prov_info_type,OCT_SERVER_INFORMATION_EX *oct_server_info_ex,UBYTE *url);

/*******************************************************************************
 *
 *  Function Name : CreateServerLocationInfo
 *  Description   : This function creates the string with Panorama server info
 *                  which is then passed to Panorama and RNC components
 *  Parameters    : IN : OCT_SERVER_INFORMATION_EX  *oct_server_info_ex ,PROV_INFO_TYPE prov_info_type
 *                  OUT: UBYTE *url
 *  Returns       : status = NOT_OK incase of error
 *                  status = OK incase of success
 *
 ******************************************************************************/
STATUS CreateServerLocationInfo(PROV_INFO_TYPE prov_info_type,OCT_SERVER_INFORMATION_EX *oct_server_info_ex,UBYTE *url)
{
    STATUS status = NOT_OK;
    if(url != NULL)
    {
        status = add_server_protocol(prov_info_type, oct_server_info_ex, url);
        status |= add_server_ip(prov_info_type, oct_server_info_ex, url);
        status |= add_server_port(prov_info_type, oct_server_info_ex, url);
        status |= add_server_addinfo(prov_info_type, oct_server_info_ex, url);
    }
    return status;
}

static STATUS add_server_protocol(PROV_INFO_TYPE prov_info_type,OCT_SERVER_INFORMATION_EX *oct_server_info_ex,UBYTE *url)
{
    STATUS status = OK;

    /*Get the Protocol*/
    if( (oct_server_info_ex->protocol != NULL)&& strlen((char *)(oct_server_info_ex->protocol)) > 0)
    {
        (void)strncpy((char *)url, (char *)(oct_server_info_ex->protocol), MAX_PROTOCOL_STR_LEN);
    }
    else if(prov_info_type == CONNECTION_MANAGER_INFO_EX)
    {
         (void)strncpy((char *)url, "xmpp", MAX_PROTOCOL_STR_LEN);
    }
    else
    {
        (void)strncpy((char *)url, "http", MAX_PROTOCOL_STR_LEN);
    }

    if(prov_info_type == CONNECTION_MANAGER_INFO_EX)
    {
        (void)strcat((char *)url,":");
    }
    else
    {
        (void)strcat((char *)url,"://");
    }
    return status;
}

static STATUS add_server_ip(PROV_INFO_TYPE prov_info_type,OCT_SERVER_INFORMATION_EX *oct_server_info_ex,UBYTE *url)
{
    STATUS status = OK;

    /*Append the server ip*/
    if( (oct_server_info_ex->server != NULL) && strlen((char *)(oct_server_info_ex->server)) > 0)
    {
        (void)strcat((char *)url,(char *)(oct_server_info_ex->server));
    }
    else if( (oct_server_info_ex->server_ip_address != NULL) && strlen((char *)(oct_server_info_ex->server_ip_address)) > 0)
    {
        (void)strcat((char *)url,(char *)(oct_server_info_ex->server_ip_address));
    }
    else
    {
        API_DVBSI_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CreateServerLocationInfo","No server info"));
        status = NOT_OK;
    }
    return status;
}

static STATUS add_server_port(PROV_INFO_TYPE prov_info_type,OCT_SERVER_INFORMATION_EX *oct_server_info_ex,UBYTE *url)
{
    STATUS status = OK;

    /*Append the server port*/
    if( (oct_server_info_ex->port != NULL) && strlen((char *)(oct_server_info_ex->port)) > 0)
    {
        (void)strcat((char *)url,":");
        (void)strcat((char *)url,(char *)(oct_server_info_ex->port));
    }
    else
    {
        API_DVBSI_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CreateServerLocationInfo","No port info"));
        status = NOT_OK;
    }
    return status;
}

static STATUS add_server_addinfo(PROV_INFO_TYPE prov_info_type,OCT_SERVER_INFORMATION_EX *oct_server_info_ex,UBYTE *url)
{
    STATUS status = OK;

    /*Append the additional info if required*/
    if( (oct_server_info_ex->parameter != NULL) && strlen((char *)(oct_server_info_ex->parameter)) > 0)
    {
        (void)strcat((char *)url,(char *)(oct_server_info_ex->parameter));
    }
    else if (prov_info_type == ACS_SERVER_INFO_EX)
    {
        (void)strcat((char *)url,"/dps/TR069");
    }
    return status;
}


