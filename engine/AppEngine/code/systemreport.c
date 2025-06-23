/******************************************************************************
Copyright (c) Synamedia Limited 2019

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
Synamedia Limited and may not be used except in accordance with the terms
of the licence that you have entered into with Synamedia Limited. 
Use of this material without an express license from Synamedia Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.

*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  AppTask                                             *
*  File Name           :  systemreport.c                                      *
*  Author              :  Vasundhara Kamat                                    *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Engine interface for SYSTEM REPORT Module           *
*                      :                                                      *
*                                                                             *
*******************************************************************************
******************************************************************************/
/* General Includes */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "type.h"
#include "device.h"

/* CiscoSafeC includes */
#ifdef ENABLE_SAFEC_LIB_SUPPORT
#include <safe_lib.h>
#endif /* ENABLE_SAFEC_LIB_SUPPORT */

/* Middleware specific headers */
#include "apitype.h"
#include "apievent.h"

/* Middleware specific headers */
#include "xtv1_037.h"
#if API >= 40
#include "xtvtypes.h"
#endif
#include "apisvm.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apigui.h"
#include "apisienq.h"
#include "api_cmm.h"
#include "apicdb.h"
#include "apicagen.h"
#include "apidld.h"
#include "apimodem.h"
#include "api_ffs.h"
#include "apicontext.h"
#include "locator.h"
#include "apidlddg.h"
#include "apioig.h"
#include "apierror.h"

#ifdef FEATURE_IP_SUPPORT
#include "apioig.h"
#include "apierror.h"
#include "appip.h"
#endif /* FEATURE_IP_SUPPORT */

#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* Navigator */
#include "navitypes.h"
#include "parambagtypes.h"
#include "parambagapi.h"
#include "naviapi.h"

/* Girgit */
#include "gimtypes.h"

/* Internal includes */
#include "appbase.h"
#include "storage.h"
#include "dvbsim.h"
#include "transportstream.h"
#include "networksearch.h"
#include "system.h"
#include "remotebook.h"
#include "streamstate.h"
#include "onsim.h"
#include "parental.h"
#include "videoguard.h"
#include "simonitoring.h"
#include "housekeeping.h"
#include "autofav.h"
#include "epgads.h"
#include "dlna.h"
#include "advsearch.h"
#include "diagnostics.h"
#ifdef FEATURE_IP_SUPPORT
#include "ip.h"
#endif /* FEATURE_IP_SUPPORT */
#include "clientdef.h"
#include "systemreport.h"

/* For Logging */
#include "appenglog.h"

#if (defined _DEBUG || defined WIN32)
    #define EPGE_DBG(params) EPGE_SYSREPORT_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

/***************************Global and static variables ************************/


/***************** local structure and enumaration declaration ****************/


/***************** local static function declaration **************************/
static SYS_REPORT_STATUS CreateRequestURL(_in_ SYSTEM_REPORT_REQUEST *request,
                                                _out_ ULONG *request_id,
                                                _out_ UBYTE *url_buff);

static void UpdateSTBInfoInURL(_in_ UBYTE *url_buff, _in_out_ USHORT *offset);

static void UpdateIpStatusInURL(_in_ UBYTE *url_buff, _in_out_ USHORT *offset);

/************************** External functions ********************************/

/*******************************************************************************
 *  Function    : ENGAPISysReportCreateURLRequest
 *  Description : Interface to generate URL request. Caller has to free the URL memory.
 *
 *  Parameters  : request, request_id, url
 *  Returns     : STATUS OK if success else ERROR
 ******************************************************************************/
SYS_REPORT_STATUS ENGAPISysReportCreateURLRequest(_in_ SYSTEM_REPORT_REQUEST *request,
                                                               _out_ ULONG *request_id,
                                                               _out_ UBYTE **url)
{
    SYS_REPORT_STATUS status = SYS_REPORT_STATUS_NOT_OK;
    UBYTE *url_buff = NULL;

    EPGE_ENTRY_DBG(("ENGAPISysReportCreateURLRequest"));
    if ((request != NULL) && (request_id != NULL) && (url != NULL))
    {
        EPGE_DBG(("ENGAPISysReportCreateURLRequest: request flag [%x]", request->request_flag));

        url_buff = (UBYTE *)APIMalloc(SYS_REPORT_MAX_URL_SIZE);
        if(url_buff != NULL )
        {
            status = CreateRequestURL(request, request_id, url_buff);
            *url = url_buff;
        }
        else
        {
            EPGE_FATAL_DBG(("ENGAPISysReportCreateURLRequest: APIMalloc() failed for size: %u", SYS_REPORT_MAX_URL_SIZE));
        }
    }

    EPGE_DBG(("ENGAPISysReportCreateURLRequest: status [%d]", status));
    EPGE_EXIT_DBG(("ENGAPISysReportCreateURLRequest"));
    return status;
}

static SYS_REPORT_STATUS CreateRequestURL(_in_ SYSTEM_REPORT_REQUEST *request,
                                                _out_ ULONG *request_id,
                                                _out_ UBYTE *url_buff)
{
    USHORT offset = 0;
    USHORT bytes_written = 0;
    SYS_REPORT_STATUS status = SYS_REPORT_STATUS_OK;
    OCT_SERVER_TYPE server_type = SERVER_TYPE_CSR;
    OCT_SERVER_INFO oct_server_info = {{0}};

    /* Request id shall be invalid for sync and async non zero/valid */
    *request_id = SYS_REPORT_INVALID_REQUEST_ID;

    memset_s((char *)url_buff, SYS_REPORT_MAX_URL_SIZE, 0, SYS_REPORT_MAX_URL_SIZE);

    if ((OK == ENGAPIStorageGetOCTServerInfo(server_type, &oct_server_info)) ||
        (OK == CLIENT_GetDefaultOCTServerInfo((LONG)server_type, (void*)&oct_server_info)) )
    {

        /*fill protocol*/
        bytes_written = snprintf((char *)(url_buff) ,SYS_REPORT_MAX_URL_SIZE, SYS_REPORT_URL_PROTOCOL);
        offset += bytes_written;

        /*fill domain name*/
        bytes_written = snprintf((char *)(url_buff + offset) ,SYS_REPORT_MAX_URL_SIZE - offset ,"%s", oct_server_info.serverName);
        offset += bytes_written;

        /*Fill port number if its available*/
        if(oct_server_info.portNumber[0] != '\0' )
        {
            if(strlen(oct_server_info.portNumber) > MAX_PORT_STR_LEN)
            {
                oct_server_info.portNumber[MAX_PORT_STR_LEN] = '\0';
            }
            bytes_written = snprintf((char *)(url_buff + offset), SYS_REPORT_MAX_URL_SIZE - offset, ":%s", oct_server_info.portNumber);
            offset += bytes_written;
        }

        /*Fill url path*/
        bytes_written = snprintf((char *)(url_buff + offset), SYS_REPORT_MAX_URL_SIZE - offset, SYS_REPORT_URL_PATH);
        offset += bytes_written;

        /* Fill application data */
        if((request->app_data != NULL) && (SYS_REPORT_MAX_URL_SIZE > offset + APP_SYS_REPORT_MAX_APP_DATA_SIZE))
        {
            bytes_written = snprintf((char *)(url_buff + offset), APP_SYS_REPORT_MAX_APP_DATA_SIZE, "%s", request->app_data);
            offset += bytes_written;
        }

        /* Update generic STB information in the URL */
        UpdateSTBInfoInURL(url_buff, &offset);

        /* Update IP status in the URL */
        if(request->request_flag & SYS_REQUEST_FLAG_IP_STATUS)
        {
            UpdateIpStatusInURL(url_buff , &offset);
        }

        if(offset >= SYS_REPORT_MAX_URL_SIZE)
        {
            status = SYS_REPORT_STATUS_NOT_OK;
        }

        EPGE_DBG(("CreateRequestURL: url [%s]", url_buff));
    }
    else
    {
        status = SYS_REPORT_STATUS_NOT_OK;
    }
    return status;
}

static void UpdateSTBInfoInURL(_in_ UBYTE *url_buff, _in_out_ USHORT *offset)
{
    USHORT bytes_written = 0;
    ULONG card_id = 0;
    DIAGNOSTICS_HARDWARE hardware_diagnostics = {0};
    DIAGNOSTICS_VERSION version = {0};
    UBYTE *stb_version = NULL;
    UBYTE temp_buf[SYS_REPORT_STB_INFO_BUF] = {0};


    /* Get the card ID */
    if( OK == VIDEOGUARD_GetSmartCardID(&card_id))
    {
        if (OK == APPBASE_Itoa(card_id, &temp_buf, DECIMAL_BASE))
        {
            bytes_written = snprintf((char *)(url_buff + *offset), SYS_REPORT_MAX_URL_SIZE - (*offset), "&%s=%s",
                                      SYS_STB_INFO_CARD_ID_STR, temp_buf);
            *offset += bytes_written;
        }
    }

    /* Get the stb ID */

    memset_s((char *)temp_buf, SYS_REPORT_STB_INFO_BUF, 0, SYS_REPORT_STB_INFO_BUF);
    if (OK == ENGAPIDiagnosticsGetHardwareDiagnostics(&hardware_diagnostics))
    {
        if (OK == APPBASE_Itoa(hardware_diagnostics.serialNumber, &temp_buf, DECIMAL_BASE))
        {
            bytes_written = snprintf((char *)(url_buff + *offset), SYS_REPORT_MAX_URL_SIZE - (*offset), "&%s=%s",
                              SYS_STB_INFO_STB_ID_STR, temp_buf);
            *offset += bytes_written;
        }

        /* Get the STB Hardware ID */
        memset_s((char *)temp_buf, SYS_REPORT_STB_INFO_BUF, 0, SYS_REPORT_STB_INFO_BUF);
        if (OK == APPBASE_Itoa(hardware_diagnostics.hardwareID, &temp_buf, DECIMAL_BASE))
        {
            bytes_written = snprintf((char *)(url_buff + *offset), SYS_REPORT_MAX_URL_SIZE - (*offset), "&%s=%s",
                              SYS_STB_INFO_STB_HARDWARE_ID_STR, temp_buf);
            *offset += bytes_written;
        }
    }

    /* Get the STB version */
    stb_version = GetReceiverSwVersion();

    if(NULL != stb_version)
    {
        if(OK == DIAGNOSTICS_GetVersionFromString(stb_version, &version))
        {
            bytes_written = snprintf((char *)(url_buff + *offset), SYS_REPORT_MAX_URL_SIZE - (*offset), "&%s=%s",
                              SYS_STB_INFO_STB_VERSION_STR, version.id);
            *offset += bytes_written;
        }
    }
     EPGE_DBG(("UpdateSTBInfoInURL: url [%s]", url_buff));
}

static void UpdateIpStatusInURL(_in_ UBYTE *url_buff, _in_out_ USHORT *offset)
{
    USHORT bytes_written = 0;
    DIAGNOSTIC_PARAMETER ipdiagnostics_info = {0};
    ULONG ip_connection_state = COMM_LINK_NOT_CONNECTED;

    if(OK == ENGAPIIPGetIPDiagnostics(STB_NI_IFACE_NAME, &ipdiagnostics_info, INVALID_DEV))
    {
        bytes_written = snprintf((char *)(url_buff + *offset), SYS_REPORT_MAX_URL_SIZE - (*offset), "&%s=%s",
                          SYS_REQUEST_FLAG_IP_STATUS_STR, ipdiagnostics_info.stb_iface_name);
        *offset += bytes_written;

        if(OK ==ENGAPIGetIPConnectionState(RETURN_PATH_ETHERNET, 0, &ip_connection_state))
        {
            if(ip_connection_state == COMM_LINK_CONNECTED)
            {
                bytes_written = snprintf((char *)(url_buff + *offset), SYS_REPORT_MAX_URL_SIZE - (*offset), "~connected");
            }
            else
            {
                bytes_written = snprintf((char *)(url_buff + *offset), SYS_REPORT_MAX_URL_SIZE - (*offset), "~notConnected");
            }
            *offset += bytes_written;
        }
    }
    EPGE_DBG(("UpdateIpStatusInURL: url [%s]", url_buff));
}
