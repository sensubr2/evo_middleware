/*****************************************************************************
*  Copyright (c) 2001       : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : NDS Core Middleware
*  Task/Module Name    : DVBSI: configure CMDC component
*  File Name           : core_configure_cmdc.c
*  Author              : Aravind T
*  Originated          : 26/11/11
*
*  Description         : This module is the interface to configure
*                        the CMDC component through core.
*                        This file should compile only if FEATURE_IP_CMDC_CLIENT
*                        is used.
*                        CQ1112522
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.26  $$Author:   dharmendrap  $$Date:   Jul 03 2007 15:15:10  $
*
******************************************************************************/
#if (defined(ENABLE_CMDC_SUPPORT) || defined(OCT_USED))

/* ANSI includes */
#include <string.h>

/* General includes */
#include "type.h"
#include "ucos.h"

/* API includes */
#include "apitype.h"
#include "apiprov.h"

/* Intermodule includes */
#include "cmi_cmm.h"
#include "coredbg.h"
#include "apixdbg.h"

/*Intramodule incudes */ 
#include "core_cmdc_configure.h"

typedef void (*server_url_chain)(UBYTE *url, OCT_SERVER_INFORMATION_EX  *oct_server_info_ex);

void server_url_protocol (UBYTE *url, OCT_SERVER_INFORMATION_EX  *oct_server_info_ex);
void server_url_servloc(UBYTE *url, OCT_SERVER_INFORMATION_EX  *oct_server_info_ex);
void server_url_port (UBYTE *url, OCT_SERVER_INFORMATION_EX  *oct_server_info_ex);
void server_url_addinfo(UBYTE *url, OCT_SERVER_INFORMATION_EX  *oct_server_info_ex);

server_url_chain f_serverurl_oct[] = { server_url_protocol,
                                    server_url_servloc,
                                    server_url_port,
                                    server_url_addinfo,
                                    NULL };

void server_url_protocol (UBYTE *url, OCT_SERVER_INFORMATION_EX  *oct_server_info_ex)
{
    /* Append the protocol */
        if( strlen((char *)(oct_server_info_ex->protocol)) > 0)
        {
            (void)strncpy((char *)url, (char *)(oct_server_info_ex->protocol), MAX_PROTOCOL_STR_LEN);
        }    
        else
        {
             (void)strncpy((char *)url, HTTP_DEFAULT_PROTOCOL, MAX_PROTOCOL_STR_LEN);
        }
        (void)strcat((char *)url,"://");
}

void server_url_servloc(UBYTE *url, OCT_SERVER_INFORMATION_EX  *oct_server_info_ex)
{
    /* Append FQDN or the IP */
        /* If FQDN is given, take it */
        if( strlen((char *)(oct_server_info_ex->server)) > 0)
        {
            (void)strcat((char *)url,(char *)(oct_server_info_ex->server));
        }
        /* FQDN is not given, so try if the IP is given */
        else if(strlen((char *)(oct_server_info_ex->server_ip_address)) > 0)
        {
            (void)strcat((char *)url,(char *)(oct_server_info_ex->server_ip_address));
        }
}

void server_url_port (UBYTE *url, OCT_SERVER_INFORMATION_EX  *oct_server_info_ex)
{
    /* Append the port if its given */
        if(strlen((char *)(oct_server_info_ex->port)) > 0)
        {
            (void)strcat((char *)url,":");
            (void)strcat((char *)url,(char *)(oct_server_info_ex->port));
        }
    
}

void server_url_addinfo(UBYTE *url, OCT_SERVER_INFORMATION_EX  *oct_server_info_ex)
{
    /* If any additional parameter like /CMDC is given that needs to be appended to */
    /* to form the base URL, we will need to use that as well.                      */
        if(strlen((char *)(oct_server_info_ex->parameter)) > 0)
        {
            (void)strcat((char *)url,"/");
            (void)strcat((char *)url,(char *)(oct_server_info_ex->parameter));  
        }
}

/*******************************************************************************
 *
 *  Function Name : CoreCreateServerURLfromOCT
 *  Description   : This function creates the server location URL from the parameters passed 
 *                        in oct_server_info_ex 
 *  Parameters    : IN  : OCT_SERVER_INFORMATION_EX  *oct_server_info_ex 
 *                : OUT : UBYTE *url
 *  Changes       : NONE
 *  Returns       : status = NOT_OK incase of error
 *                  status = OK incase of success
 *
 ******************************************************************************/
STATUS CoreCreateServerURLfromOCT(OCT_SERVER_INFORMATION_EX  *oct_server_info_ex, UBYTE *url)
{
    STATUS status = NOT_OK;
    server_url_chain *iterator = f_serverurl_oct;

    if(NULL != url)
    {
        while (*iterator != NULL)
        {
            (*iterator++)(url, oct_server_info_ex);
        }
        status = OK;
    }
    return(status);
}
#else
static const char dummy=0; /* ST20 compiler doesn't like empty files */
#endif /* ENABLE_CMDC_SUPPORT || OCT_USED */

