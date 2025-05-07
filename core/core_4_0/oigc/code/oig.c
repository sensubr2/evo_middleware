/*****************************************************************************
*  Copyright (c) 2008  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :Core 4.0
*  Task/Module Name    :OOB
*  File Name           :oig.c
*  Author              :Sharda B
*  Originated          :
*
*  Description         :OIG Client Interface Implementation
*
*                      :
******************************************************************************
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/

#ifdef ENABLE_OOB_SUPPORT

/* ANSI includes */
#include <stdio.h>
#include <string.h>

/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"

/* API includes */
#include "apitype.h"
#include "apisienq.h"
#include "api_cmm.h"
#include "apioig.h"
#include "apixdbg.h"

/* Intermodule includes */
#include "oqtpc.h"
#include "enqutils.h"
#include "coredbg.h"
#include "dvb.h"
#include "cmi_cmm.h"

/* Intramodule includes */
#include "oob.h"
#include "oigint.h"
#include "oobint.h"

/*CQ1273560: IPTV window size changes */
#define RESERVED_GRIDINFOEX_BITS 0x0

extern TAG g_oob_mem_partition_tag;   /* memory partition to use */

static USHORT SerializeServiceRef(UBYTE *p_filename, SERVICE_REF *service_ref);
static USHORT SerializeDVBEventRef(UBYTE *p_filename, DVB_EVENT_REF *event_ref);
static STATUS DvbStrLenExcludingNull(const UBYTE *string, USHORT *length);
static void JoinString(UBYTE *p_in_string, USHORT in_string_len, UBYTE *p_out_string);
static void OqtpCallBack(OIG_RESPONSE_DATA oig_response);

static OOB_STATUS ConvertOqtpStatusToOobStatus(OIG_SERVER_REQUEST_STATUS oqtp_status);

static OOB_STATUS OIGExtractPrivateData(UBYTE *PrivData_p, USHORT PrivData_len, DESCRIPTOR_TAGS Desc_tag, void *Out_p);


/*******************************************************************************
 *
 *  Function Name : SerializeServiceRef
 *  Description   : This function will write a service reference to a stream in
 *                : network byte order.
 *
 *  Parameters    : UBYTE *p_filename           - stream to write to
 *                : SERVICE_REF *service_ref    - service reference to write
 *
 *  Changes       : p_filename
 *  Returns       : USHORT                      - bytes written
 *
 ******************************************************************************/
static USHORT SerializeServiceRef(UBYTE *p_filename, SERVICE_REF *service_ref)
{
    USHORT i = 0;

    p_filename[i++] = MSB_ONLY(service_ref->original_network_id);
    p_filename[i++] = LSB_ONLY(service_ref->original_network_id);
    p_filename[i++] = MSB_ONLY(service_ref->transport_stream_id);
    p_filename[i++] = LSB_ONLY(service_ref->transport_stream_id);
    p_filename[i++] = MSB_ONLY(service_ref->service_id);
    p_filename[i++] = LSB_ONLY(service_ref->service_id);

    return(i);
}

/*******************************************************************************
 *
 *  Function Name : SerializeDVBEventRef
 *  Description   : This function will write a DVB event reference to a stream in
 *                     : network byte order.
 *
 *  Parameters    : UBYTE *p_filename           - stream to write to
 *                      : DVB_EVENT_REF *event_ref    - service reference to write
 *
 *  Changes       : p_filename
 *  Returns        : USHORT                      - bytes written
 *
 ******************************************************************************/
static USHORT SerializeDVBEventRef(UBYTE *p_filename, DVB_EVENT_REF *event_ref)
{
    USHORT i = 0;

    p_filename[i++] = MSB_ONLY(event_ref->original_network_id);
    p_filename[i++] = LSB_ONLY(event_ref->original_network_id);
    p_filename[i++] = MSB_ONLY(event_ref->transport_stream_id);
    p_filename[i++] = LSB_ONLY(event_ref->transport_stream_id);
    p_filename[i++] = MSB_ONLY(event_ref->service_id);
    p_filename[i++] = LSB_ONLY(event_ref->service_id);
    p_filename[i++] = MSB_ONLY(event_ref->event_id);
    p_filename[i++] = LSB_ONLY(event_ref->event_id);

    return(i);
}

/******************************************************************************
 *
 * Function Name : DvbStrLenExcludingNull
 * Description      : Returns the length of the DVB string excluding the NULL character.
 * Arguments       : string  UBYTE*     Input
 *               : length  USHORT*   Output
 * Modifies           :length    Its length
 * Returns           : OK
 *
 ******************************************************************************/
static STATUS DvbStrLenExcludingNull(const UBYTE *string, USHORT *length)
{
    USHORT i = 0;

    switch (*string)
    {
        case DVB_UNICODE_PRE:
        {
            ++i;  /* Get past the DVB prefix */
            while (string[i] != 0x00 || string[i+1] != 0x00)
            {
            i+=2;
            }
            *length = i;  /* Excluding the NULL */
        }
        break;

        default: /* Default should be a normal ANSI string */
        case DVB_CYRILLIC_PRE:
        case DVB_ARABIC_PRE:
        case DVB_GREEK_PRE:
        case DVB_HEBREW_PRE:
        case NDS_REVERSED_HEBREW:
        case DVB_LATIN5_PRE:
        {
            while ( string[i] != 0x00)
            {
            ++i;
            }
            *length = i;   /* Excluding the NULL */
        }
        break;
    }

    return OK;
}

/*******************************************************************************
 *
 *  Function Name : JoinString
 *  Description   : This function copies a string without a string terminator to
 *                  another string
 *  Parameters    : i/p p_in_string          - string to be copied
 *                : i/p in_string_len        - length of the string to be copied
 *                : o/p p_out_string         - Output string after copy
 *
 *  Changes       : None
 *  Returns       :
 *                  OK                       Success.
 *                  ERROR                    Memory could not be allocated.
 *
 ******************************************************************************/
static void JoinString(UBYTE *p_in_string, USHORT in_string_len, UBYTE *p_out_string)
{
    USHORT i = 0;       /* input string index */

    while(i < in_string_len)
    {
        p_out_string[i] =p_in_string[i];
        i++;
    }
    p_out_string[i] = STRING_TERMINATOR;
}

/*******************************************************************************
 *
 *  Function Name : OigSendRequest
 *  Description   : This function will send request to OIG server
 *  Parameters    :
                    i/p - synch: flag specifying synch or asynch request
                    i/p - request: framed request string
                    i/p - request_len: framed request length
                    i/p - trans_response: response buffer
                    i/o - trans_resp_len: buffer size ,output only for synch req
                    o/p - request_id: unique transport request identifier
                    i/p - oig_server: details of oig server to which request
                          to be sent
 *
 *  Changes       : None
 *  Returns       : OOB_STATUS - OOB_OK
                                   OOB_NOT_OK
 *
 ******************************************************************************/
OOB_STATUS OigSendRequest(BOOLEAN synch, UBYTE *request, USHORT request_len,
                          UBYTE *trans_response, ULONG *trans_resp_len,
                          OIG_SERVER_DETAILS *oig_server, USHORT *request_id)
{
    OIG_SERVER_CONFIG_INFO server;
    OOB_STATUS oob_status = OOB_NOT_OK;
    STATUS status = NOT_OK;
    char url_string[OIG_MAX_SERV_STR_LEN];

    switch(oig_server->oig_protocol)
    {
        case OOB_SERVER_OQTP_PROTOCOL:
            server.url = url_string;
            sprintf(server.url, "%s:%d", oig_server->server,oig_server->port);
            server.protocol_type = oig_server->oig_protocol;
            server.server_info.oqtp_config.timeout = oig_server->timeout;
            server.server_info.oqtp_config.retries = oig_server->retries;

            status = OQTPSendRequest(request, request_len, trans_response,
                                      trans_resp_len, request_id, &server,
                                        synch, OqtpCallBack);
            break;
        default:
            OOB_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"OigSendRequest", \
                                "ERR!!! - Invalid OIG protocol"));
            status = PROTOCOL_NOT_SUPPORTED;
            break;
    }
    if(OK == status)
    {
        oob_status = OOB_OK;
    }
    return oob_status;
}

/*******************************************************************************
 *
 *  Function Name : OigCalculateResponseSize
 *  Description   : This function will send request to OIG server
 *  Parameters    : i/p - oig_info_req: request details structure specific to OIG
 *
 *  Changes       : None
 *  Returns       : resp_len - maxm response length expected
 *
 ******************************************************************************/
ULONG OigCalculateResponseSize(OIG_INFO_REQ oig_info_req)
{
    ULONG resp_len = 0;

    switch(oig_info_req.oig_api)
    {
        case OIG_API_IS_ALIVE:
            resp_len = sizeof(OIG_IS_ALIVE_RES);
            break;
        case OIG_API_GET_CONFIG_DOC:
            resp_len = sizeof(OIG_GET_CONFIG_DOC_RES);
            break;
        case OIG_SI_API_GET_GRID_INFO:
            resp_len = sizeof(OIG_SI_GET_GRID_INFO_RES)
                         + (OOB_MAX_GRID_EVENTS * sizeof(OIG_SI_GRID_ONE_EV_INFO));
            break;
        case OIG_SI_API_GET_GRID_INFO_EX:
            resp_len = sizeof(OIG_SI_GET_GRID_INFO_EX_RES)
                         + (oig_info_req.oig_req.get_grid_info_ex_req.num_services) * sizeof(GRID_SERV)
                         + (oig_info_req.oig_req.get_grid_info_ex_req.num_services) * OOB_MAX_GRID_EVENTS * sizeof(GRID_EV);
            break;
        case OIG_SI_API_GET_EXT_EV_INFO:
            resp_len = sizeof(OIG_SI_GET_EXT_EVENT_INFO_RES);
            break;
        case OIG_SI_API_GET_EXT_EV_INFO_EX:
            resp_len = sizeof(OIG_SI_GET_EXT_EV_INFO_EX_RES);
            break;
        case OIG_SI_API_GET_FECM:
            resp_len = sizeof(OIG_SI_GET_FECM_RES);
            break;
        case OIG_SI_API_GET_FECM_EX:
            resp_len = sizeof(OIG_SI_GET_FECM_EX_RES);
            break;
        case OIG_SI_API_GET_EVENT_LIST:
            resp_len = sizeof(OIG_SI_GET_EVENT_LIST_RES)
                         + (oig_info_req.oig_req.get_event_list_req.max_events)* sizeof(OIG_SI_ONE_EVENT);
            break;
        case OIG_SI_API_GET_GROUP_MEMBERS:
            resp_len =  sizeof(OIG_SI_GET_GROUP_MEMBERS_RES)+ (oig_info_req.oig_req.get_group_members_req.count)
                                       * sizeof(GROUP_EVENT);
            break;

        default:
            OOB_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"OigCalculateResponseSize", \
                                "ERR!!! - Invalid OIG api"));
            break;
    }

    return resp_len;
}

/*******************************************************************************
 *
 *  Function Name : OqtpCallBack
 *  Description   : calls OOB api to posts an event to OOB task to inform the
                    status of request being made
 *  Parameters    : oig response data
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
static void OqtpCallBack(OIG_RESPONSE_DATA oig_response)
{
    OOB_STATUS oob_status = OOB_NOT_OK;
    OOB_REQ_ID oob_req_id;

    OOB_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"OqtpCallBack", \
            "oqtp req status: %d, oqtp req id: %d oqtp resp len: %d", \
                oig_response.status, oig_response.request_id, oig_response.response_len));


    if((oob_status = GetOobReqIdByTransId(oig_response.request_id,
                                          OOB_SERVER_OQTP_PROTOCOL, &oob_req_id)) == OOB_OK)
    {

        oob_status = ConvertOqtpStatusToOobStatus(oig_response.status);

        if((oob_status == OOB_RECV_TIMEDOUT)||(oob_status == OOB_SERVER_NOT_AVAILABLE))
        {

            oob_status = OobPostSendRetryEvent(oob_req_id, oob_status);
        }
        else
        {

            oob_status = OobPostSendResultEvent(oob_req_id, oob_status, oig_response.response,
                                oig_response.response_len);
        }
    }


    OOB_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"OqtpCallBack", \
             "Exiting OqtpCallBack with status = %d",oob_status));

    return;
}

/*******************************************************************************
 *
 *  Function Name : ConvertOqtpToOOBError
 *  Description   : This function maps the oqtp error code to equivalent OOB error
 *                  code.
 *                :
 *
 *  Parameters    : i/p oqtp_status             - oqtp error code
 *
 *  Returns       : OOB_STATUS
 *
 ******************************************************************************/

static OOB_STATUS ConvertOqtpStatusToOobStatus(OIG_SERVER_REQUEST_STATUS oqtp_status)
{
    OOB_STATUS oob_status = OOB_OK;

    switch(oqtp_status)
    {
        case OIG_RESPONSE_OK:
             oob_status = OOB_OK;
            break;
        case OIG_SERVER_NOT_AVAILABLE:
             oob_status = OOB_SERVER_NOT_AVAILABLE;
            break;
        case OIG_BAD_REQUEST:
             oob_status = OOB_BAD_REQUEST;
            break;
        case OIG_RECV_TIMEDOUT:
             oob_status = OOB_RECV_TIMEDOUT;
            break;
        case OIG_SOCKET_ERROR:
             oob_status = OOB_SOCKET_ERROR;
            break;
        case OIG_INSUFFICIENT_MEMORY:
        case OIG_NO_BUFFER_SPACE:
             oob_status = OOB_MEMORY_ERROR;
            break;
        case OIG_NETWORK_CONNECTIVITY_LOST:
             oob_status = OOB_NETWORK_CONNECTIVITY_LOST;
            break;
        default:
            oob_status = OOB_NOT_OK;
            break;
    }

    return oob_status;
}

/*******************************************************************************
 *
 *  Function Name : OigFormatReqEventList
 *  Description   : This function will format a request string for an on demand
 *                : event list request - 'GL' style of SI package.
 *
 *  Parameters    : i/p get_event_list_req      - Event List req structure
 *                : i/p oig_version             - Version of the OIG server
 *                : o/p file_name_tag           - tag pointing to framed request string
 *                : o/p file_name_len           - framed request length
 *                : o/p filename_pointer        - buffer pointing to file_name_tag
 *  Changes       : None
 *  Returns       :
 *                  OOB_OK                        Success.
 *                  OOB_MEMORY_ERROR              Memory could not be allocated.
 *                  OOB_NOT_OK                    Failure
 ******************************************************************************/
OOB_STATUS OigFormatReqEventList(OIG_SI_GET_EVENT_LIST_REQ get_event_list_req,
                                 OIG_VERSION oig_version, MEMORY_TAG *file_name_tag,
                                 USHORT *file_name_len, UBYTE **filename_pointer)
{
    MEMORY_TAG req_tag;
    OOB_STATUS oob_status = OOB_NOT_OK;
    STATUS status = NOT_OK;
    USHORT i = 0;
    USHORT req_len;
    UBYTE *req_pointer = NULL;
    const BYTE *root_path = (BYTE*)"/SI/";
    UBYTE header_len;

    req_len = OIG_EI_GL_REQUEST_LEN + get_event_list_req.loc_title_length;

    while(req_len % OIG_BASIC_LENGTH_SIZE_MIULTIPLIER)
    {
        req_len++;
    }

    if((status = CMIMemoryRequestInPartition(g_oob_mem_partition_tag, &req_tag,
                                             NO_DISCARD, req_len)) == OK)
    {
        header_len = (UBYTE)(strlen(root_path) + OIG_BASIC_HEADER_LEN);
        /*CHECK FOR VERSION*/
        if(OIG1 == oig_version)
        {
            *file_name_len = (USHORT)(header_len + MimeEncodeStringLength(req_len));
        }
        else
        {
            *file_name_len = header_len + req_len;
        }

        if((status = CMIMemoryRequestInPartition(g_oob_mem_partition_tag, file_name_tag,
                                                 NO_DISCARD, *file_name_len+1)) == OK)
        {
            if(req_len >= OIG_EI_GL_REQUEST_LEN)
            {
                if((status = CMIMemoryLockInPartition(g_oob_mem_partition_tag, req_tag,
                                                      (void **)&req_pointer)) == OK)
                {
                    req_pointer[i++] = (MS_1_BITS_OF_BYTE |
                    ((get_event_list_req.max_events & LOWER_5_BITS) << SHIFT_2BITS) |
                    (MSB_ONLY(get_event_list_req.flags) & LOWER_2_BITS));

                     req_pointer[i++] = (MS_2_BITS_OF_BYTE |
                                           (LSB_ONLY(get_event_list_req.flags) & LOWER_6_BITS));

                    memcpy(&req_pointer[i], get_event_list_req.language.lang, 3);
                    i += 3;

                    req_pointer[i++] = MSB_ONLY(get_event_list_req.filter_bouquet_id);
                    req_pointer[i++] = LSB_ONLY(get_event_list_req.filter_bouquet_id);
                    req_pointer[i++] = get_event_list_req.filter_content;
                    req_pointer[i++] = MSB_ONLY(get_event_list_req.loc_start_date_time.mjd);
                    req_pointer[i++] = LSB_ONLY(get_event_list_req.loc_start_date_time.mjd);

                    i += BinaryToBcdTime(get_event_list_req.loc_start_date_time.mutc, &req_pointer[i]);

                    i += SerializeServiceRef(&req_pointer[i], &get_event_list_req.loc_service_ref);

                    req_pointer[i++] = get_event_list_req.loc_title_length;

                    memcpy(&req_pointer[i], get_event_list_req.p_loc_title,
                           get_event_list_req.loc_title_length);

                    i += get_event_list_req.loc_title_length;

                    while(i % OIG_BASIC_LENGTH_SIZE_MIULTIPLIER)
                    {
                        req_pointer[i++] = 0xFF;
                    }

                    if((status = CMIMemoryLockInPartition(g_oob_mem_partition_tag, *file_name_tag,
                                                          (void **)filename_pointer)) == OK)
                    {
                        *filename_pointer[0] = STRING_TERMINATOR;
                        strcat((char*)*filename_pointer, root_path);

                        strcat((char*)*filename_pointer, OIG_EI_CLASS);
                        strcat((char*)*filename_pointer, OIG_EI_GL_METHOD);
                        strcat((char*)*filename_pointer, OOB_REQUEST_SEPERATOR);

                        if(OIG1 == oig_version)
                        {
                            MimeEncodeString(req_pointer, i, &((*filename_pointer)[header_len]));
                        }
                        else
                        {
                            JoinString(req_pointer, i, &((*filename_pointer)[header_len]));
                        }
                        oob_status = OOB_OK;
                    }
                    else
                    {
                        oob_status = OOB_MEMORY_ERROR;

                        OOB_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"OigFormatReqEventList", \
                                 "CMIMemoryLockInPartition for file_name_tag Failed!!! \
                                  with status = %d",status));
                    }
                    CMIMemoryUnlockInPartition(g_oob_mem_partition_tag, req_tag);
                }
                else
                {
                    oob_status = OOB_MEMORY_ERROR;

                    OOB_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"OigFormatReqEventList", \
                             "CMIMemoryLockInPartition for req_tag Failed!!! \
                             with status = %d",status));
                }
            }
        }
        else
        {
            oob_status = OOB_MEMORY_ERROR;

            OOB_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"OigFormatReqEventList", \
                    "CMIMemoryRequestInPartition file_name_tag Failed!!! \
                    with status = %d",status));
        }
        CMIMemoryReleaseInPartition(g_oob_mem_partition_tag, &req_tag);
    }
    else
    {
        oob_status = OOB_MEMORY_ERROR;
        OOB_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"OigFormatReqEventList", \
                "CMIMemoryRequestInPartition req_tag Failed!!! with status = %d",status));
    }
    status = status;
    return(oob_status);
}

/*******************************************************************************
 *
 *  Function Name : OigFormatReqGetConfigDoc
 *  Description   : This function will format a request string for an on demand
 *                : Config Doc request - 'GD' style of UTIL package.
 *
 *  Parameters    : i/p get_config_doc_req      - Config Doc req structure
 *                : i/p oig_version             - Version of the OIG server
 *                : o/p file_name_tag           - tag pointing to framed request string
 *                : o/p file_name_len           - framed request length
 *                : o/p filename_pointer        - buffer pointing to file_name_tag
 *  Changes       : None
 *  Returns       :
 *                  OOB_OK                        Success.
 *                  OOB_MEMORY_ERROR              Memory could not be allocated.
 *                  OOB_NOT_OK                    Failure
 ******************************************************************************/
OOB_STATUS OigFormatReqGetConfigDoc(OIG_GET_CONFIG_DOC_REQ get_config_doc_req,
                                    OIG_VERSION oig_version, MEMORY_TAG *file_name_tag,
                                    USHORT *file_name_len, UBYTE **filename_pointer)
{
    OOB_STATUS oob_status = OOB_NOT_OK;
    STATUS status = NOT_OK;
    USHORT i = 0;
    const BYTE *root_path = (BYTE *)"/UTIL/";
    UBYTE req_pointer[OIG_CI_GD_REQUEST_LEN];
    UBYTE header_len;

    header_len = (UBYTE)(strlen(root_path) + OIG_BASIC_HEADER_LEN);
    /*CHECK FOR VERSION*/
    if(OIG1 == oig_version)
    {
        *file_name_len = (USHORT)(header_len + MimeEncodeStringLength(OIG_CI_GD_REQUEST_LEN));
    }
    else
    {
        *file_name_len = (USHORT)(header_len + OIG_CI_GD_REQUEST_LEN);
    }

    if((status = CMIMemoryRequestInPartition(g_oob_mem_partition_tag, file_name_tag,
                                             NO_DISCARD, *file_name_len+1)) == OK)
    {
        req_pointer[i++] = get_config_doc_req.identifier_len;

        memcpy(&req_pointer[i], get_config_doc_req.identifier_byte,
               get_config_doc_req.identifier_len);

        i += get_config_doc_req.identifier_len;

        while(i % OIG_BASIC_LENGTH_SIZE_MIULTIPLIER)
        {
            req_pointer[i++] = 0xFF;
        }

        if((status = CMIMemoryLockInPartition(g_oob_mem_partition_tag, *file_name_tag,
                                             (void **)filename_pointer)) == OK)
        {
            *filename_pointer[0] = STRING_TERMINATOR;
            strcat((char*)*filename_pointer, root_path);

            strcat((char*)*filename_pointer, OIG_CI_CLASS);
            strcat((char*)*filename_pointer, OIG_CI_GD_METHOD);
            strcat((char*)*filename_pointer, OOB_REQUEST_SEPERATOR);

            if(OIG1 == oig_version)
            {
                MimeEncodeString(req_pointer, i, &((*filename_pointer)[header_len]));
            }
            else
            {
                JoinString(req_pointer, i, &((*filename_pointer)[header_len]));
            }
            oob_status = OOB_OK;
        }
        else
        {
            OOB_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"OigFormatReqGetConfigDoc", \
                     "CMIMemoryLockInPartition for file_name_tag Failed!!! \
                     with status = %d",status));
            oob_status = OOB_MEMORY_ERROR;
        }
    }
    else
    {
        OOB_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"OigFormatReqGetConfigDoc", \
        "CMIMemoryRequestInPartition file_name_tag Failed!!! \
         with status = %d",status));

        oob_status = OOB_MEMORY_ERROR;
    }
    status = status;

    return(oob_status);
}

/*******************************************************************************
 *
 *  Function Name : OigFormatReqIsAlive
 *  Description   : This function will format a request string for an on demand
 *                : Is alive request - 'IA' style of OIG package.
 *
 *  Parameters    : i/p is_alive_req            - Is alive req structure
 *                : i/p oig_version             - Version of the OIG server
 *                : o/p file_name_tag           - tag pointing to framed request string
 *                : o/p file_name_len           - framed request length
 *                : o/p filename_pointer        - buffer pointing to file_name_tag
 *  Changes       : None
 *  Returns       :
 *                  OOB_OK                        Success.
 *                  OOB_MEMORY_ERROR              Memory could not be allocated.
 *                  OOB_NOT_OK                    Failure
 ******************************************************************************/
OOB_STATUS OigFormatReqIsAlive(OIG_IS_ALIVE_REQ is_alive_req, OIG_VERSION oig_version,
                               MEMORY_TAG *file_name_tag, USHORT *file_name_len,
                               UBYTE **filename_pointer)
{
    OOB_STATUS oob_status = OOB_NOT_OK;
    STATUS status = NOT_OK;
    USHORT i = 3;
    const BYTE *root_path = (BYTE *)"/OIG/";
    UBYTE header_len;

    header_len = (UBYTE)(strlen(root_path) + OIG_BASIC_HEADER_LEN);

    /*CHECK FOR VERSION*/
    if(OIG1 == oig_version)
    {
        *file_name_len = (USHORT)(header_len + MimeEncodeStringLength(OIG_PI_IA_REQ_LEN));
    }
    else
    {
        *file_name_len = (USHORT)(header_len + OIG_PI_IA_REQ_LEN);
    }

    if((status = CMIMemoryRequestInPartition(g_oob_mem_partition_tag, file_name_tag,
                                             NO_DISCARD, *file_name_len+1)) == OK)
    {
        if((status = CMIMemoryLockInPartition(g_oob_mem_partition_tag, *file_name_tag,
                                             (void **)filename_pointer)) == OK)
        {
            *filename_pointer[0] = STRING_TERMINATOR;
            strcat((char*)*filename_pointer,root_path);

            strcat((char*)*filename_pointer, OIG_PI_CLASS);
            strcat((char*)*filename_pointer, OIG_PI_IA_METHOD);
            strcat((char*)*filename_pointer, OOB_REQUEST_SEPERATOR);

            if(OIG1 == oig_version)
            {
                MimeEncodeString(is_alive_req.data, i, &((*filename_pointer)[header_len]));
            }
            else
            {
                JoinString(is_alive_req.data, i, &((*filename_pointer)[header_len]));
            }
            oob_status = OOB_OK;
        }
        else
        {
            OOB_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"OigFormatReqIsAlive", \
                     "CMIMemoryLockInPartition for file_name_tag Failed!!! \
                     with status = %d",status));
            oob_status = OOB_MEMORY_ERROR;
        }
    }
    else
    {
        OOB_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"OigFormatReqIsAlive", \
                "CMIMemoryRequestInPartition file_name_tag Failed!!! \
                with status = %d",status));
        oob_status = OOB_MEMORY_ERROR;
    }
    status = status;

    return(oob_status);
}

/*******************************************************************************
 *
 *  Function Name : OigFormatReqGetGridInfo
 *  Description   : This function will format a request string for an on demand
 *                : Grid Info request - 'GI' style of SI package.
 *
 *  Parameters    : i/p get_grid_info_req       - Grid Info req structure
 *                : i/p oig_version             - Version of the OIG server
 *                : o/p file_name_tag           - tag pointing to framed request string
 *                : o/p file_name_len           - framed request length
 *                : o/p filename_pointer        - buffer pointing to file_name_tag
 *  Changes       : None
 *  Returns       :
 *                  OOB_OK                        Success.
 *                  OOB_MEMORY_ERROR              Memory could not be allocated.
 *                  OOB_NOT_OK                    Failure
 ******************************************************************************/
OOB_STATUS OigFormatReqGetGridInfo(OIG_SI_GET_GRID_INFO_REQ get_grid_info_req,
                                   OIG_VERSION oig_version, MEMORY_TAG *file_name_tag,
                                   USHORT *file_name_len, UBYTE **filename_pointer)
{
    OOB_STATUS oob_status = OOB_NOT_OK;
    STATUS status = NOT_OK;
    USHORT i = 0;
    UBYTE req_pointer[OIG_EI_GI_REQUEST_LEN];
    const BYTE *root_path = (BYTE *)"/SI/";
    UBYTE header_len;

    header_len = (UBYTE)(strlen(root_path) + OIG_BASIC_HEADER_LEN);

    /*CHECK FOR VERSION*/
    if(OIG1 == oig_version)
    {
        *file_name_len = (USHORT)(header_len + MimeEncodeStringLength(OIG_EI_GI_REQUEST_LEN));
    }
    else
    {
        *file_name_len = (USHORT)(header_len + OIG_EI_GI_REQUEST_LEN);
    }

    if((status = CMIMemoryRequestInPartition(g_oob_mem_partition_tag, file_name_tag,
                                         NO_DISCARD, *file_name_len+1)) == OK)
    {
        i = SerializeServiceRef(req_pointer, &get_grid_info_req.service_ref);

        req_pointer[i++] = MSB_ONLY(get_grid_info_req.start_date_time.mjd);
        req_pointer[i++] = LSB_ONLY(get_grid_info_req.start_date_time.mjd);

        i += BinaryToBcdTime(get_grid_info_req.start_date_time.mutc, &req_pointer[i]);

        memcpy(&req_pointer[i], get_grid_info_req.language.lang, 3);
        i += 3;

        req_pointer[i++] = ((get_grid_info_req.include_current_event == (BOOLEAN)OOB_SI_PRESENT_EVENT)?0xFF:0xFE);

        if((status = CMIMemoryLockInPartition(g_oob_mem_partition_tag, *file_name_tag,
                                              (void **)filename_pointer)) == OK)
        {
            *filename_pointer[0] = STRING_TERMINATOR;
            strcat((char*)*filename_pointer, root_path);

            strcat((char*)*filename_pointer, OIG_EI_CLASS);
            strcat((char*)*filename_pointer, OIG_EI_GI_METHOD);
            strcat((char*)*filename_pointer, OOB_REQUEST_SEPERATOR);

            if(OIG1 == oig_version)
            {
                MimeEncodeString(req_pointer, i, &((*filename_pointer)[header_len]));
            }
            else
            {
                JoinString(req_pointer, i, &((*filename_pointer)[header_len]));
            }
            oob_status = OOB_OK;
        }
        else
        {
            OOB_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"OigFormatReqGetGridInfo", \
                     "CMIMemoryLockInPartition for file_name_tag Failed!!! \
                     with status = %d",status));
            oob_status = OOB_MEMORY_ERROR;
        }
    }
    else
    {
        OOB_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"OigFormatReqGetGridInfo", \
        "CMIMemoryRequestInPartition file_name_tag Failed!!! \
        with status = %d",status));

        oob_status = OOB_MEMORY_ERROR;
    }
    status = status;

    return(oob_status);
}

/*******************************************************************************
 *
 *  Function Name : OigFormatReqGetGridInfoEx
 *  Description   : This function will format a request string for an on demand
 *                : Grid Window request - 'IX' style of SI package.
 *
 *  Parameters    : i/p get_grid_info_ex_req    - Grid Window req structure
 *                : i/p oig_version             - Version of the OIG server
 *                : o/p file_name_tag           - tag pointing to framed request string
 *                : o/p file_name_len           - framed request length
 *                : o/p filename_pointer        - buffer pointing to file_name_tag
 *  Changes       : None
 *  Returns       :
 *                  OOB_OK                        Success.
 *                  OOB_MEMORY_ERROR              Memory could not be allocated.
 *                  OOB_NOT_OK                    Failure
 ******************************************************************************/
OOB_STATUS OigFormatReqGetGridInfoEx(OIG_SI_GET_GRID_INFO_EX_REQ get_grid_info_ex_req,
                                     OIG_VERSION oig_version, MEMORY_TAG *file_name_tag,
                                     USHORT *file_name_len, UBYTE **filename_pointer)
{
    STATUS status = NOT_OK;
    USHORT i = 0;
    USHORT j = 0;
    UBYTE req_pointer[OIG_EI_IX_REQUEST_LEN];
    const BYTE *root_path = (BYTE *)"/SI/";
    UBYTE header_len;

    header_len = (UBYTE)(strlen(root_path) + OIG_BASIC_HEADER_LEN);
    /*CHECK FOR VERSION*/
    if(OIG1 == oig_version)
    {
        *file_name_len = (USHORT)(header_len + MimeEncodeStringLength(OIG_EI_IX_REQUEST_LEN));
    }
    else
    {
        *file_name_len = (USHORT)(header_len + OIG_EI_IX_REQUEST_LEN);
    }
    status = CMIMemoryRequestInPartition(g_oob_mem_partition_tag, file_name_tag,
                                         NO_DISCARD, *file_name_len+1);
    if(OK == status)
    {
        req_pointer[i++] = get_grid_info_ex_req.num_services;


        req_pointer[i++] = MSB_ONLY(get_grid_info_ex_req.start_date_time.mjd);
        req_pointer[i++] = LSB_ONLY(get_grid_info_ex_req.start_date_time.mjd);

        i += BinaryToBcdTime(get_grid_info_ex_req.start_date_time.mutc, &req_pointer[i]);

        memcpy(&req_pointer[i],get_grid_info_ex_req.language.lang,3);
        i += 3;

        /*CQ1273560: IPTV window size changes */
        req_pointer[i++] = (UBYTE)((get_grid_info_ex_req.include_current_event << SHIFT_7BITS) |
                                   (get_grid_info_ex_req.include_synopsis << SHIFT_6BITS) |
                                   (RESERVED_GRIDINFOEX_BITS << SHIFT_4BITS) |
                                   (get_grid_info_ex_req.window_size & LOWER_4_BITS));

        OOB_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"OigFormatReqGetGridInfoEx",
                "Byte containing window_size is 0x%x"
                 ,req_pointer[i-1]));

        req_pointer[i++] = MSB_ONLY(get_grid_info_ex_req.currency_id);
        req_pointer[i++] = LSB_ONLY(get_grid_info_ex_req.currency_id);

        for(j = 0; j < get_grid_info_ex_req.num_services; j++)
        {
            i += SerializeServiceRef(&req_pointer[i], &get_grid_info_ex_req.service_ref[j]);
        }
        req_pointer[i++] = MSB_ONLY(get_grid_info_ex_req.private_data_length);
        req_pointer[i++] = LSB_ONLY(get_grid_info_ex_req.private_data_length);
        memcpy(&req_pointer[i], get_grid_info_ex_req.private_data_byte,
                                 get_grid_info_ex_req.private_data_length);
        i += get_grid_info_ex_req.private_data_length;

        while(i % OIG_BASIC_LENGTH_SIZE_MIULTIPLIER)
        {
            req_pointer[i++] = 0xFF;
        }

        CMIMemoryLockInPartition(g_oob_mem_partition_tag, *file_name_tag,
                                 (void **)filename_pointer);
        *filename_pointer[0] = STRING_TERMINATOR;
        strcat((char*)*filename_pointer,root_path);

        strcat((char*)*filename_pointer, OIG_EI_CLASS);
        strcat((char*)*filename_pointer, OIG_EI_IX_METHOD);
        strcat((char*)*filename_pointer, OOB_REQUEST_SEPERATOR);

        if(OIG1 == oig_version)
        {
            MimeEncodeString(req_pointer, i, &((*filename_pointer)[header_len]));
        }
        else
        {
            JoinString(req_pointer, i, &((*filename_pointer)[header_len]));
        }
        status = (STATUS)OOB_OK;
    }
    else
    {
        status = (STATUS)OOB_MEMORY_ERROR;

        OOB_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"OigFormatReqGetGridInfoEx", \
                "CMIMemoryRequestInPartition file_name_tag Failed!!! \
                 with status = %d",status));
    }
    return((OOB_STATUS)status);
}

/*******************************************************************************
 *
 *  Function Name : OigFormatReqGetExtEvInfo
 *  Description   : This function will format a request string for an on demand
 *                : Extended Event Info request - 'GE' style of SI package.
 *
 *  Parameters    : i/p get_ext_event_info_req   - Extended Event Info req structure
 *                : i/p oig_version             - Version of the OIG server
 *                : o/p file_name_tag           - tag pointing to framed request string
 *                : o/p file_name_len           - framed request length
 *                : o/p filename_pointer        - buffer pointing to file_name_tag
 *  Changes       : None
 *  Returns       :
 *                  OOB_OK                        Success.
 *                  OOB_MEMORY_ERROR              Memory could not be allocated.
 *                  OOB_NOT_OK                    Failure
 ******************************************************************************/
OOB_STATUS OigFormatReqGetExtEvInfo(OIG_SI_GET_EXT_EVENT_INFO_REQ get_ext_event_info_req,
                                    OIG_VERSION oig_version, MEMORY_TAG *file_name_tag,
                                    USHORT *file_name_len, UBYTE **filename_pointer)
{
    OOB_STATUS oob_status = OOB_NOT_OK;
    STATUS status = NOT_OK;
    USHORT i = 0;
    UBYTE req_pointer[OIG_EI_GE_REQUEST_LEN];
    const BYTE *root_path = (BYTE *)"/SI/";
    UBYTE header_len;

    header_len = (UBYTE)(strlen(root_path) + OIG_BASIC_HEADER_LEN);

    /*CHECK FOR VERSION*/
    if(OIG1 == oig_version)
    {
        *file_name_len = (USHORT)(header_len + MimeEncodeStringLength(OIG_EI_GE_REQUEST_LEN));
    }
    else
    {
        *file_name_len = (USHORT)(header_len + OIG_EI_GE_REQUEST_LEN);
    }

    if((status = CMIMemoryRequestInPartition(g_oob_mem_partition_tag, file_name_tag,
                                             NO_DISCARD, *file_name_len+1)) == OK)
    {
        i = SerializeServiceRef(req_pointer, &get_ext_event_info_req.service_ref);

        req_pointer[i++] = MSB_ONLY(get_ext_event_info_req.event_id);
        req_pointer[i++] = LSB_ONLY(get_ext_event_info_req.event_id);

        memcpy(&req_pointer[i], get_ext_event_info_req.language.lang, 3);
        i += 3;

        req_pointer[i++] = MSB_ONLY(get_ext_event_info_req.currency_id);
        req_pointer[i++] = LSB_ONLY(get_ext_event_info_req.currency_id);

        req_pointer[i++] = 0xFF; /* WE CAN USE MACRO BYTE_MASK */
        req_pointer[i++] = 0xFF;

        if((status = CMIMemoryLockInPartition(g_oob_mem_partition_tag, *file_name_tag,
                                              (void **)filename_pointer)) == OK)
        {
            *filename_pointer[0] = STRING_TERMINATOR;
            strcat((char*)*filename_pointer, root_path);

            strcat((char*)*filename_pointer, OIG_EI_CLASS);
            strcat((char*)*filename_pointer, OIG_EI_GE_METHOD);
            strcat((char*)*filename_pointer, OOB_REQUEST_SEPERATOR);

            if(OIG1 == oig_version)
            {
                MimeEncodeString(req_pointer, i, &((*filename_pointer)[header_len]));
            }
            else
            {
                JoinString(req_pointer, i, &((*filename_pointer)[header_len]));
            }
            oob_status = OOB_OK;
        }
        else
        {
            OOB_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"OigFormatReqGetExtEvInfo", \
                     "CMIMemoryLockInPartition for file_name_tag Failed!!! \
                     with status = %d",status));
            oob_status = OOB_MEMORY_ERROR;
        }
    }
    else
    {
        OOB_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"OigFormatReqGetExtEvInfo", \
        "CMIMemoryRequestInPartition file_name_tag Failed!!! \
         with status = %d",status));

        oob_status = OOB_MEMORY_ERROR;
    }
    status = status;

    return(oob_status);
}

/*******************************************************************************
 *
 *  Function Name : OigFormatReqGetExtEvInfoEx
 *  Description   : This function will format a request string for an on demand
 *                : Extended Event Info Ex request - 'EX' style of SI package.
 *
 *  Parameters    : i/p get_ext_event_info_ex_req  - Extended Event Info Ex req structure
 *                : i/p oig_version             - Version of the OIG server
 *                : o/p file_name_tag           - tag pointing to framed request string
 *                : o/p file_name_len           - framed request length
 *                : o/p filename_pointer        - buffer pointing to file_name_tag
 *  Changes       : None
 *  Returns       :
 *                  OOB_OK                        Success.
 *                  OOB_MEMORY_ERROR              Memory could not be allocated.
 *                  OOB_NOT_OK                    Failure
 ******************************************************************************/
OOB_STATUS OigFormatReqGetExtEvInfoEx(OIG_SI_GET_EXT_EV_INFO_EX_REQ get_ext_event_info_ex_req,
                                      OIG_VERSION oig_version, MEMORY_TAG *file_name_tag,
                                      USHORT *file_name_len, UBYTE **filename_pointer)
{
    OOB_STATUS oob_status = OOB_NOT_OK;
    STATUS status = NOT_OK;
    USHORT i = 0;
    UBYTE req_pointer[OIG_EI_EX_REQUEST_LEN];
    const BYTE *root_path = (BYTE *)"/SI/";
    UBYTE header_len;

    header_len = (UBYTE)(strlen(root_path) + OIG_BASIC_HEADER_LEN);

    /*CHECK FOR VERSION*/
    if(OIG1 == oig_version)
    {
        *file_name_len = (USHORT)(header_len + MimeEncodeStringLength(OIG_EI_EX_REQUEST_LEN));
    }
    else
    {
        *file_name_len = (USHORT)(header_len + OIG_EI_EX_REQUEST_LEN);
    }

    if((status = CMIMemoryRequestInPartition(g_oob_mem_partition_tag, file_name_tag,
                                             NO_DISCARD, *file_name_len+1)) == OK)
    {
        i = SerializeServiceRef(req_pointer, &get_ext_event_info_ex_req.service_ref);

        req_pointer[i++] = MSB_ONLY(get_ext_event_info_ex_req.event_id);
        req_pointer[i++] = LSB_ONLY(get_ext_event_info_ex_req.event_id);

        memcpy(&req_pointer[i], get_ext_event_info_ex_req.language.lang, 3);
        i += 3;

        req_pointer[i++] = MSB_ONLY(get_ext_event_info_ex_req.currency_id);
        req_pointer[i++] = LSB_ONLY(get_ext_event_info_ex_req.currency_id);

        req_pointer[i++] = MSB_ONLY(get_ext_event_info_ex_req.private_data_length);
        req_pointer[i++] = LSB_ONLY(get_ext_event_info_ex_req.private_data_length);

        memcpy(&req_pointer[i], get_ext_event_info_ex_req.private_data_byte,
                get_ext_event_info_ex_req.private_data_length);

        i += get_ext_event_info_ex_req.private_data_length;

        while(i % OIG_BASIC_LENGTH_SIZE_MIULTIPLIER)
        {
            req_pointer[i++] = 0xFF;
        }

        if((status = CMIMemoryLockInPartition(g_oob_mem_partition_tag, *file_name_tag,
                                              (void **)filename_pointer)) == OK)
        {
            *filename_pointer[0] = STRING_TERMINATOR;
            strcat((char*)*filename_pointer, root_path);

            strcat((char*)*filename_pointer, OIG_EI_CLASS);
            strcat((char*)*filename_pointer, OIG_EI_EX_METHOD);
            strcat((char*)*filename_pointer, OOB_REQUEST_SEPERATOR);

            if(OIG1 == oig_version)
            {
                MimeEncodeString(req_pointer, i, &((*filename_pointer)[header_len]));
            }
            else
            {
                JoinString(req_pointer, i, &((*filename_pointer)[header_len]));
            }
            oob_status = OOB_OK;
        }
        else
        {
            OOB_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"OigFormatReqGetExtEvInfoEx", \
                     "CMIMemoryLockInPartition for file_name_tag Failed!!! \
                     with status = %d",status));
            oob_status = OOB_MEMORY_ERROR;
        }
    }
    else
    {
        OOB_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"OigFormatReqGetExtEvInfoEx", \
        "CMIMemoryRequestInPartition file_name_tag Failed!!! \
         with status = %d",status));

        oob_status = OOB_MEMORY_ERROR;
    }
    status = status;

    return(oob_status);
}

/*******************************************************************************
 *
 *  Function Name : OigFormatReqGetGroupMembers
 *  Description   : This function will format a request string for an on demand
 *                : Group Member request - 'GM' style of SI package.
 *
 *  Parameters    : i/p get_group_members_req   - Group Members req structure
 *                : i/p oig_version             - Version of the OIG server
 *                : o/p file_name_tag           - tag pointing to framed request string
 *                : o/p file_name_len           - framed request length
 *                : o/p filename_pointer        - buffer pointing to file_name_tag
 *  Changes       : None
 *  Returns       :
 *                  OOB_OK                        Success.
 *                  OOB_MEMORY_ERROR              Memory could not be allocated.
 *                  OOB_NOT_OK                    Failure
 ******************************************************************************/
OOB_STATUS OigFormatReqGetGroupMembers(OIG_SI_GET_GROUP_MEMBERS_REQ get_group_members_req,
                                   OIG_VERSION oig_version, MEMORY_TAG *file_name_tag,
                                   USHORT *file_name_len, UBYTE **filename_pointer)
{
    OOB_STATUS oob_status = OOB_NOT_OK;
    STATUS status = NOT_OK;
    USHORT i = 0;
    UBYTE req_pointer[OIG_EI_GM_REQUEST_LEN];
    const BYTE *root_path = (BYTE *)"/SI/";
    UBYTE header_len;

    header_len = (UBYTE)(strlen(root_path) + OIG_BASIC_HEADER_LEN);

    /*CHECK FOR VERSION*/
    if(OIG1 == oig_version)
    {
        *file_name_len = (USHORT)(header_len + MimeEncodeStringLength(OIG_EI_GM_REQUEST_LEN));
    }
    else
    {
        *file_name_len = header_len + OIG_EI_GM_REQUEST_LEN;
    }

    if((status = CMIMemoryRequestInPartition(g_oob_mem_partition_tag, file_name_tag,
                                         NO_DISCARD, *file_name_len+1)) == OK)
    {
        req_pointer[i++] = get_group_members_req.flags;

        req_pointer[i++] = get_group_members_req.count;
        req_pointer[i++] = get_group_members_req.skip_count;

        memcpy(&req_pointer[i], get_group_members_req.language.lang, 3);
        i += 3;

        req_pointer[i++] = (UBYTE)(get_group_members_req.group_id >> SHIFT_SIX_NIBBLE);
        req_pointer[i++] = (UBYTE)(get_group_members_req.group_id >> SHIFT_FOUR_NIBBLE);
        req_pointer[i++] = (UBYTE)(get_group_members_req.group_id >> SHIFT_TWO_NIBBLE);

        req_pointer[i++] = (UBYTE)(get_group_members_req.group_id);


        req_pointer[i++] = (UBYTE)((get_group_members_req.group_type << SHIFT_4BITS)|LOWER_4_BITS);

        req_pointer[i++] = MSB_ONLY(get_group_members_req.filter_bouquet_id);
        req_pointer[i++] = LSB_ONLY(get_group_members_req.filter_bouquet_id);

        if(!(get_group_members_req.flags & MS_1_BITS_OF_BYTE))
        {
                memcpy(&req_pointer[i], &get_group_members_req.loc_program_id, 4);
                i += 4;
        }
        req_pointer[i++] = MSB_ONLY(get_group_members_req.start_date_time.mjd);
        req_pointer[i++] = LSB_ONLY(get_group_members_req.start_date_time.mjd);

        i += BinaryToBcdTime(get_group_members_req.start_date_time.mutc, &req_pointer[i]);

        i += SerializeServiceRef(&req_pointer[i], &get_group_members_req.service_ref);


        req_pointer[i++] = MSB_ONLY(get_group_members_req.currency_id);
        req_pointer[i++] = LSB_ONLY(get_group_members_req.currency_id);


        req_pointer[i++] = get_group_members_req.private_data_length;

        memcpy(&req_pointer[i], get_group_members_req.private_data_byte,
                                 get_group_members_req.private_data_length);
        i += get_group_members_req.private_data_length;

        while(i % OIG_BASIC_LENGTH_SIZE_MIULTIPLIER)
        {
            req_pointer[i++] = 0xFF;
        }

        if((status = CMIMemoryLockInPartition(g_oob_mem_partition_tag, *file_name_tag,
                                              (void **)filename_pointer)) == OK)
        {
            *filename_pointer[0] = STRING_TERMINATOR;
            strcat((char*)*filename_pointer, root_path);

            strcat((char*)*filename_pointer, OIG_EI_CLASS);
            strcat((char*)*filename_pointer, OIG_EI_GM_EX_METHOD);
            strcat((char*)*filename_pointer, OOB_REQUEST_SEPERATOR);

            if(OIG1 == oig_version)
            {
                MimeEncodeString(req_pointer, i, &((*filename_pointer)[header_len]));
            }
            else
            {
                JoinString(req_pointer, i, &((*filename_pointer)[header_len]));
            }
            oob_status = OOB_OK;
        }
        else
        {
            OOB_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"OigFormatReqGetGridInfo", \
                     "CMIMemoryLockInPartition for file_name_tag Failed!!! \
                     with status = %d",status));
            oob_status = OOB_MEMORY_ERROR;
        }
    }
    else
    {
        OOB_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"OigFormatReqGetGridInfo", \
        "CMIMemoryRequestInPartition file_name_tag Failed!!! \
        with status = %d",status));
        oob_status = OOB_MEMORY_ERROR;
    }
    status = status;

    return(oob_status);
}


/*******************************************************************************
 *
 *  Function Name : OigFormatReqGetFecm
 *  Description   : This function will format a request string for an on demand
 *                : Fecm request - 'GF' style of SI package.
 *
 *  Parameters    : i/p get_fecm_req            - Fecm req structure
 *                : i/p oig_version             - Version of the OIG server
 *                : o/p file_name_tag           - tag pointing to framed request string
 *                : o/p file_name_len           - framed request length
 *                : o/p filename_pointer        - buffer pointing to file_name_tag
 *  Changes       : None
 *  Returns       :
 *                  OOB_OK                        Success.
 *                  OOB_MEMORY_ERROR              Memory could not be allocated.
 *                  OOB_NOT_OK                    Failure
 *
 *************************************************************************************/
OOB_STATUS OigFormatReqGetFecm(OIG_SI_GET_FECM_REQ get_fecm_req, OIG_VERSION oig_version,
                               MEMORY_TAG *file_name_tag, USHORT *file_name_len,
                               UBYTE **filename_pointer)
{
    OOB_STATUS oob_status = OOB_NOT_OK;
    STATUS status = NOT_OK;
    USHORT i = 0;
    UBYTE req_pointer[OIG_EI_GF_REQUEST_LEN];
    const BYTE *root_path = (BYTE *)"/SI/";
    UBYTE header_len;

    header_len = (UBYTE)(strlen(root_path) + OIG_BASIC_HEADER_LEN);

    /*CHECK FOR VERSION*/
    if(OIG1 == oig_version)
    {
        *file_name_len = (USHORT)(header_len + MimeEncodeStringLength(OIG_EI_GF_REQUEST_LEN));
    }
    else
    {
        *file_name_len = header_len + OIG_EI_GF_REQUEST_LEN;
    }

    if((status = CMIMemoryRequestInPartition(g_oob_mem_partition_tag, file_name_tag,
                                             NO_DISCARD, *file_name_len+1)) == OK)
    {
        i = SerializeServiceRef(req_pointer, &get_fecm_req.service_ref);

        req_pointer[i++] = MSB_ONLY(get_fecm_req.event_id);
        req_pointer[i++] = LSB_ONLY(get_fecm_req.event_id);

        req_pointer[i++] = MSB_ONLY(get_fecm_req.cas_id);
        req_pointer[i++] = LSB_ONLY(get_fecm_req.cas_id);

        req_pointer[i++] = 0; /* not using fecm_enumeration just yet */
        req_pointer[i++] = 0xFF;

        if((status = CMIMemoryLockInPartition(g_oob_mem_partition_tag, *file_name_tag,
                                              (void **)filename_pointer)) == OK)
        {

            *filename_pointer[0] = STRING_TERMINATOR;
            strcat((char*)*filename_pointer, root_path);

            strcat((char*)*filename_pointer, OIG_EI_CLASS);
            strcat((char*)*filename_pointer, OIG_EI_GF_METHOD);
            strcat((char*)*filename_pointer, OOB_REQUEST_SEPERATOR);

            if(OIG1 == oig_version)
            {
                MimeEncodeString(req_pointer, i, &((*filename_pointer)[header_len]));
            }
            else
            {
                JoinString(req_pointer, i, &((*filename_pointer)[header_len]));
            }
            oob_status = OOB_OK;
        }
        else
        {
            OOB_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"OigFormatReqGetFecm", \
                     "CMIMemoryLockInPartition for file_name_tag Failed!!! \
                     with status = %d",status));
            oob_status = OOB_MEMORY_ERROR;
        }
    }
    else
    {
        OOB_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"OigFormatReqGetFecm", \
        "CMIMemoryRequestInPartition file_name_tag Failed!!! \
         with status = %d",status));
        oob_status = OOB_MEMORY_ERROR;
    }
    status = status;

    return(oob_status);
}

/*******************************************************************************
 *
 *  Function Name : OigFormatReqGetExtFecm
 *  Description   : This function will format a request string for an on demand
 *                : Fecm Extended request - 'GX' style of SI package.
 *
 *  Parameters    : i/p get_fecm_ext_req        - Fecm Extended req structure
 *                : i/p oig_version             - Version of the OIG server
 *                : o/p file_name_tag           - tag pointing to framed request string
 *                : o/p file_name_len           - framed request length
 *                : o/p filename_pointer        - buffer pointing to file_name_tag
 *  Changes       : None
 *  Returns       :
 *                  OOB_OK                        Success.
 *                  OOB_MEMORY_ERROR              Memory could not be allocated.
 *                  OOB_NOT_OK                    Failure
 ******************************************************************************/
OOB_STATUS OigFormatReqGetExtFecm(OIG_SI_GET_FECM_EX_REQ get_fecm_ext_req,OIG_VERSION oig_version,
                                  MEMORY_TAG *file_name_tag, USHORT *file_name_len,
                                  UBYTE **filename_pointer)
{
    STATUS status = NOT_OK;
    USHORT i = 0;
    UBYTE req_pointer[OIG_EI_GX_REQUEST_LEN];
    const BYTE *root_path = (BYTE *)"/SI/";
    UBYTE header_len=0;

    return(ERROR); /*hack as completely not implemented*/

    header_len = (UBYTE)(strlen(root_path) + OIG_BASIC_HEADER_LEN);

    /*CHECK FOR VERSION*/
    if(OIG1 == oig_version)
    {
        *file_name_len = (USHORT)(header_len + MimeEncodeStringLength(OIG_EI_GX_REQUEST_LEN));
    }
    else
    {
        *file_name_len = header_len + OIG_EI_GX_REQUEST_LEN;
    }
    status = CMIMemoryRequestInPartition(g_oob_mem_partition_tag, file_name_tag,
                                         NO_DISCARD, *file_name_len+1);
    if(status != OK)
    {
        return(ERROR);
    }

    i = SerializeServiceRef(req_pointer, get_fecm_ext_req.event_ref.service_id);

    req_pointer[i++] = MSB_ONLY(get_fecm_ext_req.event_ref.event_id);
    req_pointer[i++] = LSB_ONLY(get_fecm_ext_req.event_ref.event_id);

    req_pointer[i++] = MSB_ONLY(get_fecm_ext_req.cas_id);
    req_pointer[i++] = LSB_ONLY(get_fecm_ext_req.cas_id);

    req_pointer[i++] = 0; /* not using fecm_enumeration just yet */
    req_pointer[i++] = 0xFF;


    CMIMemoryLockInPartition(g_oob_mem_partition_tag, *file_name_tag, (void **)filename_pointer);
    *filename_pointer[0] = STRING_TERMINATOR;
    strcat((char*)*filename_pointer,root_path);

    strcat((char*)*filename_pointer, OIG_EI_CLASS);
    strcat((char*)*filename_pointer, OIG_EI_GX_METHOD);
    strcat((char*)*filename_pointer, OOB_REQUEST_SEPERATOR);

    if(OIG1 == oig_version)
    {
        MimeEncodeString(req_pointer, i, &((*filename_pointer)[header_len]));
    }
    else
    {
        JoinString(req_pointer, i, &((*filename_pointer)[header_len]));
    }

    CMIMemoryUnlockInPartition(g_oob_mem_partition_tag, *file_name_tag);

    return((OOB_STATUS)status);
}

/*******************************************************************************
 *
 *  Function Name : OigFormatResponseConfigDoc
 *  Description   : This function will process Config Doc response from OIG
 *                : server and copy the response data to the original request tag.
 *
 *  Parameters    : o/p resp_tag - memory tag of the original req structure
 *                                 to which response data be copied
 *                : i/p trans_resp_tag - response buffer to be copied from
 *                : i/p trans_resp_len - Not Used
 *
 *  Changes       :
 *  Returns       :
 *                  OOB_OK                        Success.
 *                  OOB_MEMORY_ERROR              Memory could not be allocated.
 *                  OOB_NOT_OK                    Failure
 ******************************************************************************/
OOB_STATUS OigFormatResponseConfigDoc(MEMORY_TAG resp_tag, MEMORY_TAG trans_resp_tag,
                                      ULONG trans_resp_len)
{
    UBYTE *trans_resp_ptr = NULL;
    OIG_GET_CONFIG_DOC_RES *config_doc_resp = NULL;
    OOB_STATUS oob_status = OOB_NOT_OK;
    STATUS status = NOT_OK;
    USHORT bits_processed = 0;
    USHORT useable_name_length = 0;

    if((status = CMIMemoryLockInPartition(g_oob_mem_partition_tag, trans_resp_tag,
                                          (void **)&trans_resp_ptr)) == OK)
    {
        if((status = CMIMemoryLock(resp_tag, (void **)&config_doc_resp)) == OK)
        {
            config_doc_resp->request_satisfied =
                         (RetrieveByteFromSection(trans_resp_ptr, &bits_processed))>>7;

            config_doc_resp->config_doc_len =
                         (RetrieveShortFromSection(trans_resp_ptr, &bits_processed))&0xfff;

            if(config_doc_resp->config_doc_len > 0)
            {
                if(config_doc_resp->config_doc_len >= OOB_MAX_CONFIG_DOC_LEN)
                {
                    useable_name_length = OOB_MAX_CONFIG_DOC_LEN;
                }
                else
                {
                    useable_name_length = config_doc_resp->config_doc_len;
                }
                memcpy(config_doc_resp->config_doc_byte,
                            &trans_resp_ptr[bits_processed >> BITS_TO_BYTES], useable_name_length);
            }

            bits_processed += (config_doc_resp->config_doc_len * BITS_IN_BYTE);
            config_doc_resp->config_doc_len = useable_name_length;

            oob_status = OOB_OK;
            CMIMemoryUnlock(resp_tag);
        }
        else
        {
            OOB_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"OigFormatResponseConfigDoc", \
                     "CMIMemoryLockInPartition for resp_tag Failed!!! \
                     with status = %d",status));
            oob_status = OOB_MEMORY_ERROR;
        }
        CMIMemoryUnlockInPartition(g_oob_mem_partition_tag, trans_resp_tag);
    }
    else
    {
        OOB_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"OigFormatResponseConfigDoc", \
                 "CMIMemoryLockInPartition for trans_resp_tag Failed!!! \
                 with status = %d",status));

        oob_status = OOB_MEMORY_ERROR;
    }
    status = status;

    return(oob_status);
}

/*******************************************************************************
 *
 *  Function Name : OigFormatResponseIsAlive
 *  Description   : This function will process Is Alive response from OIG
 *                : server and copy the response data to the original request tag.
 *
 *  Parameters    : o/p resp_tag - memory tag of the original req structure
 *                                 to which response data be copied
 *                : i/p trans_resp_tag - response buffer to be copied from
 *                : i/p trans_resp_len - Not Used
 *
 *  Changes       :
 *  Returns       :
 *                  OOB_OK                        Success.
 *                  OOB_MEMORY_ERROR              Memory could not be allocated.
 *                  OOB_NOT_OK                    Failure
 ******************************************************************************/
OOB_STATUS OigFormatResponseIsAlive(MEMORY_TAG resp_tag, MEMORY_TAG trans_resp_tag,
                                    ULONG trans_resp_len)
{
    UBYTE *trans_resp_ptr = NULL;
    OIG_IS_ALIVE_RES *is_alive_resp = NULL;
    OOB_STATUS oob_status = OOB_NOT_OK;
    STATUS status = NOT_OK;
    USHORT bits_processed = 0;

    if((status = CMIMemoryLockInPartition(g_oob_mem_partition_tag, trans_resp_tag,
                                          (void **)&trans_resp_ptr)) == OK)
    {
        if((status = CMIMemoryLock(resp_tag, (void **)&is_alive_resp)) == OK)
        {
            is_alive_resp->data[0] = (BYTE)RetrieveByteFromSection(trans_resp_ptr, &bits_processed);
            is_alive_resp->data[1] = (BYTE)RetrieveByteFromSection(trans_resp_ptr, &bits_processed);
            is_alive_resp->data[2] = (BYTE)RetrieveByteFromSection(trans_resp_ptr, &bits_processed);

            bits_processed += BITS_RESERVED_6;

            is_alive_resp->server_status = (OOB_SERVER_STATUS)RetrieveByteBitsFromSection(trans_resp_ptr, &bits_processed,2);

            oob_status = OOB_OK;

            CMIMemoryUnlock(resp_tag);
        }
        else
        {
            OOB_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"OigFormatResponseIsAlive", \
                     "CMIMemoryLock for resp_tag Failed!!! \
                     with status = %d",status));

            oob_status = OOB_MEMORY_ERROR;
        }
        CMIMemoryUnlockInPartition(g_oob_mem_partition_tag, trans_resp_tag);
    }
    else
    {
        OOB_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"OigFormatResponseIsAlive", \
                 "CMIMemoryLockInPartition for trans_resp_tag Failed!!! \
                 with status = %d",status));
        oob_status = OOB_MEMORY_ERROR;
    }
    status = status;

    return(oob_status);
}

/*******************************************************************************
 *
 *  Function Name : OigFormatResponseGridInfo
 *  Description   : This function will process Grid Info response from OIG
 *                : server and copy the response data to the original request tag.
 *
 *  Parameters    : o/p resp_tag - memory tag of the original req structure
 *                                 to which response data be copied
 *                : i/p trans_resp_tag - response buffer to be copied from
 *                : i/p trans_resp_len - Not Used
 *
 *  Changes       :
 *  Returns       :
 *                  OOB_OK                        Success.
 *                  OOB_MEMORY_ERROR              Memory could not be allocated.
 *                  OOB_NOT_OK                    Failure
 ******************************************************************************/
OOB_STATUS OigFormatResponseGridInfo(MEMORY_TAG resp_tag, MEMORY_TAG trans_resp_tag,
                                     ULONG trans_resp_len, UBYTE num_events_req)
{
    UBYTE *trans_resp_ptr = NULL;
    OIG_SI_GET_GRID_INFO_RES *grid_info_resp = NULL;
    OIG_SI_GRID_ONE_EV_INFO *oig_si_grid_one_ev = NULL;
    OOB_STATUS oob_status = OOB_NOT_OK;
    STATUS status = NOT_OK;
    USHORT bits_processed = 0;
    UBYTE event_index = 0;
    UBYTE useable_name_length = 0;

    if((status = CMIMemoryLockInPartition(g_oob_mem_partition_tag, trans_resp_tag,
                                          (void **)&trans_resp_ptr)) == OK)
    {
        if((status = CMIMemoryLock(resp_tag, (void **)&grid_info_resp)) == OK)
        {
            grid_info_resp->no_of_events = RetrieveByteFromSection(trans_resp_ptr, &bits_processed);

            if((status = CMIMemoryLock(grid_info_resp->grid_event_info_tag,
                                       (void **)&oig_si_grid_one_ev)) == OK)
            {
                while((event_index < grid_info_resp->no_of_events) && (event_index < num_events_req))
                {
                    oig_si_grid_one_ev->event_id =
                        RetrieveShortFromSection(trans_resp_ptr, &bits_processed);

                    oig_si_grid_one_ev->start_date_time.mjd =
                        RetrieveShortFromSection(trans_resp_ptr, &bits_processed);

                    oig_si_grid_one_ev->start_date_time.mutc =
                        BcdTimeToBinary(RetrieveThreeBytesFromSection(trans_resp_ptr, &bits_processed));

                    oig_si_grid_one_ev->event_duration =
                        BcdTimeToBinary(RetrieveThreeBytesFromSection(trans_resp_ptr, &bits_processed));

                    oig_si_grid_one_ev->event_rating =
                        RetrieveByteFromSection(trans_resp_ptr, &bits_processed);

                    oig_si_grid_one_ev->event_content =
                        RetrieveByteFromSection(trans_resp_ptr, &bits_processed);

                    oig_si_grid_one_ev->user_nibble =
                        RetrieveByteFromSection(trans_resp_ptr, &bits_processed);

                    oig_si_grid_one_ev->event_title_length =
                        RetrieveByteFromSection(trans_resp_ptr, &bits_processed);

                    useable_name_length = 0;

                    if(oig_si_grid_one_ev->event_title_length > 0)
                    {
                        if(oig_si_grid_one_ev->event_title_length >= OOB_MAX_TITLE_LEN)
                        {
                            useable_name_length = OOB_MAX_TITLE_LEN - 1;
                        }
                        else
                        {
                            useable_name_length = oig_si_grid_one_ev->event_title_length;
                        }

                        memcpy(oig_si_grid_one_ev->event_title,
                        &trans_resp_ptr[bits_processed >> BITS_TO_BYTES],
                        useable_name_length);

                    }
                    oig_si_grid_one_ev->event_title[useable_name_length] = STRING_TERMINATOR;

                    bits_processed += (oig_si_grid_one_ev->event_title_length * BITS_IN_BYTE);

                    oig_si_grid_one_ev->event_title_length = useable_name_length;
                    event_index++;
                    oig_si_grid_one_ev++;
                }

                oob_status = OOB_OK;

                CMIMemoryUnlock(grid_info_resp->grid_event_info_tag);
            }
            else
            {
                OOB_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"OigFormatResponseGridInfo", \
                         "CMIMemoryLock for grid_event_info_tag Failed!!! \
                         with status = %d",status));
                oob_status = OOB_MEMORY_ERROR;
            }

            grid_info_resp->no_of_events = event_index;

            CMIMemoryUnlock(resp_tag);
        }
        else
        {
            OOB_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"OigFormatResponseGridInfo", \
                     "CMIMemoryLockInPartition for resp_tag Failed!!! \
                     with status = %d",status));
            oob_status = OOB_MEMORY_ERROR;
        }
        CMIMemoryUnlockInPartition(g_oob_mem_partition_tag, trans_resp_tag);
    }
    else
    {
        OOB_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"OigFormatResponseGridInfo", \
                 "CMIMemoryLockInPartition for trans_resp_tag Failed!!! \
                 with status = %d",status));
        oob_status = OOB_MEMORY_ERROR;
    }
    status = status;

    return(oob_status);
}

/*******************************************************************************
 *
 *  Function Name : OigFormatResponseGridInfoEx
 *  Description   : This function will process Grid Window response from OIG
 *                : server and copy the response data to the original request tag.
 *
 *  Parameters    : o/p resp_tag - memory tag of the original req structure
 *                                 to which response data be copied
 *                : i/p trans_resp_tag - response buffer to be copied from
 *                : i/p trans_resp_len - Not Used
 *                : i/p *oob_info_req - used to get request parameters
 *
 *  Changes       :
 *  Returns       :
 *                  OOB_OK                        Success.
 *                  OOB_MEMORY_ERROR              Memory could not be allocated.
 *                  OOB_NOT_OK                    Failure
 ******************************************************************************/
OOB_STATUS OigFormatResponseGridInfoEx(MEMORY_TAG resp_tag, MEMORY_TAG trans_resp_tag,
                                       ULONG trans_resp_len, UBYTE num_events_req, OOB_INFO_REQ *oob_info_req)
{
    UBYTE *trans_resp_ptr = NULL;
    OIG_SI_GET_GRID_INFO_EX_RES *grid_info_ex_resp = NULL;
    GRID_SERV *grid_serv = NULL;
    GRID_EV *grid_event = NULL;
    GRID_EV extra_grid_event;
    OOB_STATUS oob_status = OOB_NOT_OK;
    STATUS status = NOT_OK;
    USHORT bits_processed = 0;
    USHORT useable_name_length = 0;
    UBYTE event_index = 0;
    UBYTE service_index = 0;
    UBYTE useable_info_length = 0;
    USHORT useable_length = 0;


    if((status = CMIMemoryLockInPartition(g_oob_mem_partition_tag, trans_resp_tag,
                                          (void **)&trans_resp_ptr)) == OK)
    {
        if((status = CMIMemoryLock(resp_tag, (void **)&grid_info_ex_resp)) == OK)
        {
            grid_info_ex_resp->req_satisfied =
                RetrieveByteBitsFromSection(trans_resp_ptr, &bits_processed,1);

            bits_processed += BITS_RESERVED_7;

            grid_info_ex_resp->num_services =
                RetrieveByteFromSection(trans_resp_ptr, &bits_processed);

            if((status = CMIMemoryLock(grid_info_ex_resp->grid_serv_mem_tag,
                                        (void **)&grid_serv)) == OK)
            {
                while(service_index < grid_info_ex_resp->num_services)
                {
                    grid_serv->serv_ref.original_network_id =
                        RetrieveShortFromSection(trans_resp_ptr, &bits_processed);

                    grid_serv->serv_ref.transport_stream_id =
                        RetrieveShortFromSection(trans_resp_ptr, &bits_processed);

                    grid_serv->serv_ref.service_id =
                        RetrieveShortFromSection(trans_resp_ptr, &bits_processed);

                    grid_serv->no_of_events =
                        RetrieveByteFromSection(trans_resp_ptr, &bits_processed);

                        OOB_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"OigFormatResponseGridInfoEx",
                                     "net_id = 0x%x, ts_id = 0x%x, serv_id = 0x%x, no_of_events = %u, num_events_req = %u",
                                      grid_serv->serv_ref.original_network_id,
                                      grid_serv->serv_ref.transport_stream_id,
                                      grid_serv->serv_ref.service_id,
                                      grid_serv->no_of_events,
                                      num_events_req));

                    if((status = CMIMemoryLock(grid_serv->grid_ev_mem_tag, (void **)&grid_event)) == OK)
                    {
                        for(event_index = 0; event_index < grid_serv->no_of_events; event_index++)
                        {
                            grid_event->event_id =
                                RetrieveShortFromSection(trans_resp_ptr, &bits_processed);

                                OOB_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"OigFormatResponseGridInfoEx",
                                     "event_id = %u",
                                      grid_event->event_id));

                            grid_event->start_date_time.mjd =
                                RetrieveShortFromSection(trans_resp_ptr, &bits_processed);

                            grid_event->start_date_time.mutc =
                                BcdTimeToBinary(RetrieveThreeBytesFromSection(trans_resp_ptr, &bits_processed));

                            grid_event->event_duration =
                                BcdTimeToBinary(RetrieveThreeBytesFromSection(trans_resp_ptr, &bits_processed));

                                OOB_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"OigFormatResponseGridInfoEx",
                                     "event_duration = %u",
                                      grid_event->event_duration));

                            grid_event->event_rating = RetrieveByteFromSection(trans_resp_ptr, &bits_processed);
                            grid_event->event_content = RetrieveByteFromSection(trans_resp_ptr, &bits_processed);
                            grid_event->user_nibble = RetrieveByteFromSection(trans_resp_ptr, &bits_processed);

                            grid_event->additional_info_len =
                                RetrieveByteFromSection(trans_resp_ptr, &bits_processed);

                             useable_info_length = 0;

                            if( grid_event->additional_info_len > 0)
                            {
                                if( grid_event->additional_info_len >= OOB_MAX_ADD_INFO_LEN)
                                {
                                     useable_info_length = OOB_MAX_ADD_INFO_LEN -1;
                                }
                                else
                                {
                                     useable_info_length = grid_event->additional_info_len;
                                }
                                memcpy( grid_event->additional_info,
                                       &trans_resp_ptr[bits_processed >> BITS_TO_BYTES],
                                        useable_info_length);

                            }
                            grid_event->additional_info[ useable_info_length] = STRING_TERMINATOR;

                            bits_processed += ( grid_event->additional_info_len * BITS_IN_BYTE);
                            grid_event->additional_info_len =  useable_info_length;

                            grid_event->event_title_length =
                                RetrieveShortFromSection(trans_resp_ptr, &bits_processed);

                            useable_name_length = 0;

                            if( grid_event->event_title_length > 0)
                            {
                                if( grid_event->event_title_length >= OOB_MAX_TITLE_LEN)
                                {
                                    useable_name_length = OOB_MAX_TITLE_LEN - 1;
                                }
                                else
                                {
                                    useable_name_length =  grid_event->event_title_length;
                                }

                                memcpy( grid_event->event_title,
                                       &trans_resp_ptr[bits_processed >> BITS_TO_BYTES],
                                       useable_name_length);

                            }
                            grid_event->event_title[useable_name_length] = STRING_TERMINATOR;

                            bits_processed += (USHORT)(grid_event->event_title_length * BITS_IN_BYTE);

                            grid_event->event_title_length = useable_name_length;

                            grid_event->synopsis_included = (BOOLEAN)RetrieveByteBitsFromSection(trans_resp_ptr, &bits_processed,1);
                            grid_event->is_ippv = (BOOLEAN)RetrieveByteBitsFromSection(trans_resp_ptr, &bits_processed,1);
                            grid_event->is_oppv = (BOOLEAN)RetrieveByteBitsFromSection(trans_resp_ptr, &bits_processed,1);
                            bits_processed += BITS_RESERVED_5;

                            grid_event->price = RetrieveShortFromSection(trans_resp_ptr, &bits_processed);

                            if(grid_event->synopsis_included)
                            {
                                grid_event->synopsis_len =
                                    RetrieveShortFromSection(trans_resp_ptr, &bits_processed);

                                useable_name_length = 0;


                                if( (grid_event->synopsis_len > 0) )
                                {
                                    if(grid_event->synopsis_len >= OOB_MAX_SYNOPSIS_LEN)
                                    {
                                        useable_name_length = OOB_MAX_SYNOPSIS_LEN -1;
                                    }
                                    else
                                    {
                                        useable_name_length = grid_event->synopsis_len;
                                    }
                                    memcpy(grid_event->synopsis,
                                           &trans_resp_ptr[bits_processed >> BITS_TO_BYTES],
                                           useable_name_length);

                                }
                                grid_event->synopsis[useable_name_length] = STRING_TERMINATOR;

                                bits_processed += (USHORT)(grid_event->synopsis_len * BITS_IN_BYTE);
                                grid_event->synopsis_len = useable_name_length;
                            }
                            grid_event->private_data_len =
                                RetrieveShortFromSection(trans_resp_ptr, &bits_processed);

                            memset(&grid_event->crid_info , 0, sizeof(CRID_INFO));

                            if(grid_event->private_data_len>0)
                            {
                                if(grid_event->private_data_len >= OOB_MAX_PRIVATE_DATA_LENGTH)
                                {
                                    useable_length = OOB_MAX_PRIVATE_DATA_LENGTH;  /*not -1 like other since not a string*/
                                }
                                else
                                {
                                    useable_length = grid_event->private_data_len ;
                                }

                                /* CQ673961: Extra unwanted information may be present in the Private data, so
                                   OIGExtractPrivateData() is used to extract only what we need. Then we increment
                                   bits_processed in one shot by the length of private_data */

                                /* extracting CRID info here, this will not change bits_processed */
                                oob_status = OIGExtractPrivateData(&trans_resp_ptr[bits_processed >> BITS_TO_BYTES],
                                                                   useable_length,
                                                                   DT_CRID_IDENTIFIER,
                                                                   &(grid_event->crid_info));

                                /* Aftter we extract CRID, we still go ahead and fill in the private_data_bytes,
                                this is redundancy, need to change this.*/
                                memcpy(grid_event->private_data_byte,
                                &trans_resp_ptr[bits_processed >> BITS_TO_BYTES],
                                useable_length);

                                /* doesnt matter what private data we extracted and what we ignoned, we
                                increment the private data appropriately */
                                bits_processed += ((USHORT)(grid_event->private_data_len * BITS_IN_BYTE));
                                grid_event->private_data_len  = useable_length;

                            }

                            if(event_index < (num_events_req - 1))
                            {
                                grid_event++;
                            }
                            else
                            {
                                grid_event = &extra_grid_event;
                            }

                        }/* event loop */

                        oob_status = OOB_OK;
                        CMIMemoryUnlock(grid_serv->grid_ev_mem_tag);

                    }
                    else
                    {
                        OOB_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"OigFormatResponseGridInfoEx", \
                                 "CMIMemoryLock for grid_ev_mem_tag Failed!!! \
                                  with status = %d",status));

                        oob_status = OOB_MEMORY_ERROR;
                    }

                    grid_serv->private_data_len =
                        RetrieveShortFromSection(trans_resp_ptr, &bits_processed);

                    if(grid_serv->private_data_len > 0)
                    {
                        if(grid_serv->private_data_len > OOB_MAX_PRIVATE_DATA_LENGTH)
                        {
                            useable_name_length = OOB_MAX_PRIVATE_DATA_LENGTH;
                        }
                        else
                        {
                            useable_name_length = grid_serv->private_data_len;
                        }
                        memcpy(grid_serv->private_data_byte,
                                               &trans_resp_ptr[bits_processed >> BITS_TO_BYTES],
                                               useable_name_length);
                        bits_processed += ((USHORT)(grid_serv->private_data_len* BITS_IN_BYTE));
                        grid_serv->private_data_len = useable_name_length;
                    }
                    service_index++;
                    grid_serv++;

                    }/* service loop */

                CMIMemoryUnlock(grid_info_ex_resp->grid_serv_mem_tag);
            }
            else
            {
                OOB_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"OigFormatResponseGridInfoEx", \
                         "CMIMemoryLock for grid_serv_mem_tag Failed!!! \
                          with status = %d",status));

                oob_status = OOB_MEMORY_ERROR;
            }
            grid_info_ex_resp->private_data_len =
                RetrieveShortFromSection(trans_resp_ptr, &bits_processed);

            if(grid_info_ex_resp->private_data_len > 0)
            {
                if(grid_info_ex_resp->private_data_len > OOB_MAX_PRIVATE_DATA_LENGTH)
                {
                    useable_name_length = OOB_MAX_PRIVATE_DATA_LENGTH;
                }
                else
                {
                    useable_name_length = grid_info_ex_resp->private_data_len;
                }
                memcpy(grid_info_ex_resp->private_data_byte,
                                       &trans_resp_ptr[bits_processed >> BITS_TO_BYTES],
                                       useable_name_length);

                bits_processed += (USHORT)(grid_info_ex_resp->private_data_len* BITS_IN_BYTE);

                grid_info_ex_resp->private_data_len = useable_name_length;
            }
            CMIMemoryUnlock(resp_tag);
        }
        else
        {
            OOB_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"OigFormatResponseGridInfoEx", \
                     "CMIMemoryLockInPartition for resp_tag Failed!!! \
                      with status = %d",status));
            oob_status = OOB_MEMORY_ERROR;
        }
        CMIMemoryUnlockInPartition(g_oob_mem_partition_tag, trans_resp_tag);
    }
    else
    {
        OOB_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"OigFormatResponseGridInfoEx", \
                 "CMIMemoryLockInPartition for trans_resp_tag Failed!!! \
                 with status = %d",status));
        oob_status = OOB_MEMORY_ERROR;
    }
    status = status;

    OOB_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"OigFormatResponseGridInfoEx",
               "oob_status = %u",
               oob_status));

    return(oob_status);
}

/*******************************************************************************
 *
 *  Function Name : OigFormatResponseGroupMembers
 *  Description   : This function processes Group Members response from OIG
 *                : server and copy the response data to the original request tag.
 *
 *  Parameters    : o/p resp_tag - memory tag of the original req structure
 *                                 to which response data be copied
 *                : i/p trans_resp_tag - response buffer to be copied from
 *                : i/p trans_resp_len - Not Used
 *
 *  Changes       :
 *  Returns       :
 *                  OOB_OK                        Success.
 *                  OOB_MEMORY_ERROR              Memory could not be allocated.
 *                  OOB_NOT_OK                    Failure
 ******************************************************************************/
OOB_STATUS OigFormatResponseGroupMembers(MEMORY_TAG resp_tag, MEMORY_TAG trans_resp_tag,
                                      ULONG trans_resp_len,UBYTE max_events)
{
    UBYTE *trans_resp_ptr = NULL;
    OIG_SI_GET_GROUP_MEMBERS_RES *group_members_resp = NULL;
    GROUP_EVENT *oig_si_one_event = NULL;
    OOB_STATUS oob_status = OOB_NOT_OK;
    STATUS status = NOT_OK;
    USHORT bits_processed = 0;
    USHORT useable_name_length = 0;
    UBYTE event_index = 0;
    UBYTE useable_length = 0;

    if((status = CMIMemoryLockInPartition(g_oob_mem_partition_tag, trans_resp_tag,
                                         (void **)&trans_resp_ptr)) == OK)
    {
        if((status = CMIMemoryLock(resp_tag, (void **)&group_members_resp)) == OK)
        {
            group_members_resp->req_satisfied =
                RetrieveByteBitsFromSection(trans_resp_ptr, &bits_processed,1);

            bits_processed += BITS_RESERVED_7;

/* Expiration Date field */
            group_members_resp->expiration_date = RetrieveShortFromSection(trans_resp_ptr, &bits_processed);

            group_members_resp->num_members = RetrieveByteFromSection(trans_resp_ptr, &bits_processed);

            if((status = CMIMemoryLock(group_members_resp->group_list_tag,
                                        (void **)&oig_si_one_event)) == OK)
            {
                while((event_index < max_events) && (event_index < group_members_resp->num_members))
                {

                    memset(oig_si_one_event, 0, sizeof(GROUP_EVENT));

                    oig_si_one_event->service_ref.original_network_id =
                        RetrieveShortFromSection(trans_resp_ptr, &bits_processed);

                    oig_si_one_event->service_ref.transport_stream_id =
                        RetrieveShortFromSection(trans_resp_ptr, &bits_processed);

                    oig_si_one_event->service_ref.service_id =
                        RetrieveShortFromSection(trans_resp_ptr, &bits_processed);

                    oig_si_one_event->event_id =
                        RetrieveShortFromSection(trans_resp_ptr, &bits_processed);

                    oig_si_one_event->start_date_time.mjd =
                        RetrieveShortFromSection(trans_resp_ptr, &bits_processed);

                    oig_si_one_event->start_date_time.mutc =
                        BcdTimeToBinary(RetrieveThreeBytesFromSection(trans_resp_ptr, &bits_processed));

/* Event expiration date */
			oig_si_one_event->expiration_date =
				RetrieveShortFromSection(trans_resp_ptr, &bits_processed);

                    oig_si_one_event->program_id =
                        RetrieveLongFromSection(trans_resp_ptr, &bits_processed);

                    oig_si_one_event->event_rating =
                        RetrieveByteFromSection(trans_resp_ptr, &bits_processed);

                    oig_si_one_event->event_duration =
                        BcdTimeToBinary(RetrieveThreeBytesFromSection(trans_resp_ptr, &bits_processed));

                    oig_si_one_event->price =
                        RetrieveShortFromSection(trans_resp_ptr, &bits_processed);

                    oig_si_one_event->order_num =
                        RetrieveShortFromSection(trans_resp_ptr, &bits_processed);

                    oig_si_one_event->is_ippv = (BOOLEAN)RetrieveByteBitsFromSection(trans_resp_ptr, &bits_processed,1);
                    oig_si_one_event->is_oppv = (BOOLEAN)RetrieveByteBitsFromSection(trans_resp_ptr, &bits_processed,1);
                    bits_processed += BITS_RESERVED_6;

                    oig_si_one_event->event_content =
                        RetrieveByteFromSection(trans_resp_ptr, &bits_processed);

                    oig_si_one_event->user_nibble =
                        RetrieveByteFromSection(trans_resp_ptr, &bits_processed);

                    bits_processed += BITS_RESERVED_4;

                    oig_si_one_event->additional_info_len =
                        RetrieveByteBitsFromSection(trans_resp_ptr, &bits_processed,4);

                    useable_length = 0;

                    if( oig_si_one_event->additional_info_len > 0)
                    {
                            if( oig_si_one_event->additional_info_len >= OOB_MAX_ADD_INFO_LEN)
                            {
                                useable_length = OOB_MAX_ADD_INFO_LEN -1;
                            }
                            else
                            {
                                useable_length =  oig_si_one_event->additional_info_len;
                            }
                            memcpy( oig_si_one_event->additional_info,
                                   &trans_resp_ptr[bits_processed >> BITS_TO_BYTES],
                                   useable_length);
                    }
                    oig_si_one_event->additional_info[useable_length] = STRING_TERMINATOR;

                    bits_processed += (oig_si_one_event->additional_info_len * BITS_IN_BYTE);
                    oig_si_one_event->additional_info_len = useable_length;

                    oig_si_one_event->event_title_len =
                        RetrieveShortFromSection(trans_resp_ptr, &bits_processed);

                    useable_name_length = 0;

                    if(oig_si_one_event->event_title_len > 0)
                    {
                        if(oig_si_one_event->event_title_len >= OOB_MAX_TITLE_LEN)
                        {
                            useable_name_length = OOB_MAX_TITLE_LEN -1;
                        }
                        else
                        {
                            useable_name_length = oig_si_one_event->event_title_len;
                        }
                        memcpy(oig_si_one_event->event_title,
                        &trans_resp_ptr[bits_processed >> BITS_TO_BYTES],
                        useable_name_length);

                    }
                    oig_si_one_event->event_title[useable_name_length] = STRING_TERMINATOR;

                    bits_processed += ((USHORT)(oig_si_one_event->event_title_len * BITS_IN_BYTE));

                    oig_si_one_event->event_title_len = useable_name_length;

                    oig_si_one_event->episode_title_len =
                        RetrieveShortFromSection(trans_resp_ptr, &bits_processed);

                    useable_name_length = 0;

                    if(oig_si_one_event->episode_title_len > 0)
                    {
                        if(oig_si_one_event->episode_title_len >= OOB_MAX_TITLE_LEN)
                        {
                            useable_name_length = OOB_MAX_TITLE_LEN - 1;
                        }
                        else
                        {
                            useable_name_length = oig_si_one_event->episode_title_len;
                        }
                        memcpy(oig_si_one_event->episode_title,
                        &trans_resp_ptr[bits_processed >> BITS_TO_BYTES],
                        useable_name_length);
                    }
                    oig_si_one_event->episode_title[useable_name_length] = STRING_TERMINATOR;

                    bits_processed += ((USHORT)(oig_si_one_event->episode_title_len * BITS_IN_BYTE));

                    oig_si_one_event->episode_title_len = useable_name_length;

/* 7 LSBits are needed for series info len, so and'ing with 0x7F */
                    oig_si_one_event->series_info_len =
                        ((0X7F) & RetrieveByteFromSection(trans_resp_ptr, &bits_processed));

                    useable_length = 0;

                    if(oig_si_one_event->series_info_len > 0)
                    {
                        if(oig_si_one_event->series_info_len >= OOB_MAX_SERIES_NAME_LEN)
                        {
                            useable_length = OOB_MAX_SERIES_NAME_LEN - 1;
                        }
                        else
                        {
                            useable_length = oig_si_one_event->series_info_len;
                        }
                        memcpy(oig_si_one_event->series_info,
                        &trans_resp_ptr[bits_processed >> BITS_TO_BYTES],
                        useable_length);
                    }
                    oig_si_one_event->series_info[useable_length] = STRING_TERMINATOR;

                    bits_processed += (oig_si_one_event->series_info_len * BITS_IN_BYTE);

                    oig_si_one_event->series_info_len = useable_length;

                    oig_si_one_event->private_data_len =
                        RetrieveByteFromSection(trans_resp_ptr, &bits_processed);

                    if(oig_si_one_event->private_data_len > 0)
                    {
                        if(oig_si_one_event->private_data_len >= OOB_MAX_PRIVATE_DATA_LENGTH)
                        {
                            useable_length = OOB_MAX_PRIVATE_DATA_LENGTH;  /*not -1 like other since not a string*/
                        }
                        else
                        {
                            useable_length = oig_si_one_event->private_data_len;
                        }
                        memcpy(oig_si_one_event->private_data_byte,
                        &trans_resp_ptr[bits_processed >> BITS_TO_BYTES],
                        useable_length);

                        bits_processed += (oig_si_one_event->private_data_len * BITS_IN_BYTE);
                        oig_si_one_event->private_data_len = useable_length;
                    }

                    event_index++;
                    oig_si_one_event++;
                }
                group_members_resp->num_members = event_index;

                oob_status = OOB_OK;

                CMIMemoryUnlock(group_members_resp->group_list_tag);
            }
            else
            {
                OOB_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"OigFormatResponseEventList", \
                         "CMIMemoryLock for event_list Failed!!! with status = %d",status));

                oob_status = OOB_MEMORY_ERROR;
            }
            CMIMemoryUnlock(resp_tag);

        }
        else
        {
            OOB_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"OigFormatResponseEventList", \
                     "CMIMemoryLockInPartition for resp_tag Failed!!! with status = %d",status));
            oob_status = OOB_MEMORY_ERROR;
        }
        CMIMemoryUnlockInPartition(g_oob_mem_partition_tag, trans_resp_tag);
    }
    else
    {
        OOB_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"OigFormatResponseEventList", \
                 "CMIMemoryLockInPartition for trans_resp_tag Failed!!! \
                 with status = %d",status));
        oob_status = OOB_MEMORY_ERROR;
    }
    status = status;

    return(oob_status);
}



/*******************************************************************************
 *
 *  Function Name : OigFormatResponseExtEvInfo
 *  Description   : This function processes Extended Event Info response from OIG
 *                : server and copy the response data to the original request tag.
 *
 *  Parameters    : o/p resp_tag - memory tag of the original req structure
 *                                 to which response data be copied
 *                : i/p trans_resp_tag - response buffer to be copied from
 *                : i/p trans_resp_len - Not Used
 *
 *  Changes       :
 *  Returns       :
 *                  OOB_OK                        Success.
 *                  OOB_MEMORY_ERROR              Memory could not be allocated.
 *                  OOB_NOT_OK                    Failure
 ******************************************************************************/
OOB_STATUS OigFormatResponseExtEvInfo(MEMORY_TAG resp_tag, MEMORY_TAG trans_resp_tag,
                                      ULONG trans_resp_len)
{
    UBYTE *trans_resp_ptr = NULL;
    OIG_SI_GET_EXT_EVENT_INFO_RES *ext_ev_info_resp = NULL;
    OOB_STATUS oob_status = OOB_NOT_OK;
    STATUS status = NOT_OK;
    USHORT bits_processed = 0;
    UBYTE useable_name_length = 0;

    if((status = CMIMemoryLockInPartition(g_oob_mem_partition_tag, trans_resp_tag,
                                          (void **)&trans_resp_ptr)) == OK)
    {
        if((status = CMIMemoryLock(resp_tag, (void **)&ext_ev_info_resp)) == OK)
        {
            ext_ev_info_resp->event_rating =
                RetrieveByteFromSection(trans_resp_ptr, &bits_processed);

            ext_ev_info_resp->event_content =
                RetrieveByteFromSection(trans_resp_ptr, &bits_processed);

            ext_ev_info_resp->user_nibble =
                RetrieveByteFromSection(trans_resp_ptr, &bits_processed);

            ext_ev_info_resp->event_title_length =
                 RetrieveByteFromSection(trans_resp_ptr, &bits_processed);

            useable_name_length = 0;

            if(ext_ev_info_resp->event_title_length > 0)
            {
                if(ext_ev_info_resp->event_title_length >= OOB_MAX_TITLE_LEN)
                {
                    useable_name_length = OOB_MAX_TITLE_LEN -1;
                }
                else
                {
                    useable_name_length = ext_ev_info_resp->event_title_length;
                }
                memcpy(ext_ev_info_resp->event_title,
                &trans_resp_ptr[bits_processed >> BITS_TO_BYTES],
                useable_name_length);
            }
            ext_ev_info_resp->event_title[useable_name_length] = STRING_TERMINATOR;

            bits_processed += (ext_ev_info_resp->event_title_length * BITS_IN_BYTE);
            ext_ev_info_resp->event_title_length = useable_name_length;

            ext_ev_info_resp->synopsis_len =
                RetrieveByteFromSection(trans_resp_ptr, &bits_processed);

            useable_name_length = 0;

            if(ext_ev_info_resp->synopsis_len > 0)
            {
                if(ext_ev_info_resp->synopsis_len >= OOB_MAX_SYNOPSIS_LEN)
                {
                    useable_name_length = OOB_MAX_SYNOPSIS_LEN -1;
                }
                else
                {
                    useable_name_length = ext_ev_info_resp->synopsis_len;
                }
                memcpy(ext_ev_info_resp->synopsis,
                &trans_resp_ptr[bits_processed >> BITS_TO_BYTES],
                useable_name_length);
            }
            ext_ev_info_resp->synopsis[useable_name_length] = STRING_TERMINATOR;

            bits_processed += (ext_ev_info_resp->synopsis_len * BITS_IN_BYTE);
            ext_ev_info_resp->synopsis_len = useable_name_length;

            ext_ev_info_resp->additional_info_len =
                RetrieveByteFromSection(trans_resp_ptr, &bits_processed);

            useable_name_length = 0;

            if(ext_ev_info_resp->additional_info_len > 0)
            {
                if(ext_ev_info_resp->additional_info_len >= OOB_MAX_ADD_INFO_LEN)
                {
                    useable_name_length = OOB_MAX_ADD_INFO_LEN -1;
                }
                else
                {
                    useable_name_length = ext_ev_info_resp->additional_info_len;
                }
                memcpy(ext_ev_info_resp->additional_info,
                &trans_resp_ptr[bits_processed >> BITS_TO_BYTES],
                useable_name_length);
            }
            ext_ev_info_resp->additional_info[useable_name_length] = STRING_TERMINATOR;

            bits_processed += (ext_ev_info_resp->additional_info_len * BITS_IN_BYTE);
            ext_ev_info_resp->additional_info_len = useable_name_length;

            ext_ev_info_resp->event_duration =
                BcdTimeToBinary(RetrieveThreeBytesFromSection(trans_resp_ptr, &bits_processed));

            ext_ev_info_resp->price = RetrieveShortFromSection(trans_resp_ptr, &bits_processed);

            bits_processed += BITS_RESERVED_6;

            ext_ev_info_resp->is_ippv = RetrieveByteBitsFromSection(trans_resp_ptr, &bits_processed,1);
            ext_ev_info_resp->is_oppv = RetrieveByteBitsFromSection(trans_resp_ptr, &bits_processed,1);

            oob_status = OOB_OK;
            CMIMemoryUnlock(resp_tag);
        }
        else
        {
            OOB_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"OigFormatResponseExtEvInfo", \
                     "CMIMemoryLockInPartition for resp_tag Failed!!! with status = %d",status));
            oob_status = OOB_MEMORY_ERROR;
        }
        CMIMemoryUnlockInPartition(g_oob_mem_partition_tag, trans_resp_tag);
    }
    else
    {
        OOB_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"OigFormatResponseExtEvInfo", \
                 "CMIMemoryLockInPartition for trans_resp_tag Failed!!! \
                  with status = %d",status));
        oob_status = OOB_MEMORY_ERROR;
    }
    status = status;

    return(oob_status);
}

/*******************************************************************************
 *
 *  Function Name : OigFormatResponseExtEvInfoEx
 *  Description   : This function processes Extended Event Info Ex response from OIG
 *                : server and copy the response data to the original request tag.
 *
 *  Parameters    : o/p resp_tag - memory tag of the original req structure
 *                                 to which response data be copied
 *                : i/p trans_resp_tag - response buffer to be copied from
 *                : i/p trans_resp_len - Not Used
 *
 *  Changes       :
 *  Returns       :
 *                  OOB_OK                        Success.
 *                  OOB_MEMORY_ERROR              Memory could not be allocated.
 *                  OOB_NOT_OK                    Failure
 ******************************************************************************/
OOB_STATUS OigFormatResponseExtEvInfoEx(MEMORY_TAG resp_tag, MEMORY_TAG trans_resp_tag,
                                        ULONG trans_resp_len)
{
    UBYTE *trans_resp_ptr = NULL;
    OIG_SI_GET_EXT_EV_INFO_EX_RES *ext_ev_info_ex_resp = NULL;
    OOB_STATUS oob_status = OOB_NOT_OK;
    STATUS status = NOT_OK;
    USHORT bits_processed = 0;
    USHORT useable_length = 0;
    UBYTE useable_name_length = 0;

    if((status = CMIMemoryLockInPartition(g_oob_mem_partition_tag, trans_resp_tag,
                                          (void **)&trans_resp_ptr)) == OK)
    {
        if((status = CMIMemoryLock(resp_tag, (void **)&ext_ev_info_ex_resp)) == OK)
        {
            ext_ev_info_ex_resp->req_satisfied =
                RetrieveByteBitsFromSection(trans_resp_ptr, &bits_processed,1);

            bits_processed += BITS_RESERVED_7;

            ext_ev_info_ex_resp->event_rating =
                RetrieveByteFromSection(trans_resp_ptr, &bits_processed);

            ext_ev_info_ex_resp->event_content =
                RetrieveByteFromSection(trans_resp_ptr, &bits_processed);

            ext_ev_info_ex_resp->user_nibble =
                RetrieveByteFromSection(trans_resp_ptr, &bits_processed);

            ext_ev_info_ex_resp->event_title_length =
                 RetrieveByteFromSection(trans_resp_ptr, &bits_processed);

            useable_name_length = 0;

            if(ext_ev_info_ex_resp->event_title_length > 0)
            {
                if(ext_ev_info_ex_resp->event_title_length >= OOB_MAX_TITLE_LEN)
                {
                    useable_name_length = OOB_MAX_TITLE_LEN -1;
                }
                else
                {
                    useable_name_length = ext_ev_info_ex_resp->event_title_length;
                }
                memcpy(ext_ev_info_ex_resp->event_title,
                &trans_resp_ptr[bits_processed >> BITS_TO_BYTES],
                useable_name_length);
            }
            ext_ev_info_ex_resp->event_title[useable_name_length] = STRING_TERMINATOR;

            bits_processed += (ext_ev_info_ex_resp->event_title_length * BITS_IN_BYTE);
            ext_ev_info_ex_resp->event_title_length = useable_name_length;

            ext_ev_info_ex_resp->synopsis_len =
                RetrieveShortFromSection(trans_resp_ptr, &bits_processed);

            useable_length = 0;

            if(ext_ev_info_ex_resp->synopsis_len > 0)
            {
                if(ext_ev_info_ex_resp->synopsis_len >= OOB_MAX_SYNOPSIS_LEN)
                {
                    useable_length = OOB_MAX_SYNOPSIS_LEN -1;
                }
                else
                {
                    useable_length = ext_ev_info_ex_resp->synopsis_len;
                }
                memcpy(ext_ev_info_ex_resp->synopsis,
                &trans_resp_ptr[bits_processed >> BITS_TO_BYTES],
                useable_length);
            }
            ext_ev_info_ex_resp->synopsis[useable_length] = STRING_TERMINATOR;

            bits_processed += ((USHORT)(ext_ev_info_ex_resp->synopsis_len * BITS_IN_BYTE));
            ext_ev_info_ex_resp->synopsis_len = useable_length;

            ext_ev_info_ex_resp->additional_info_len =
                RetrieveByteFromSection(trans_resp_ptr, &bits_processed);
            useable_name_length = 0;

            if(ext_ev_info_ex_resp->additional_info_len > 0)
            {
                if(ext_ev_info_ex_resp->additional_info_len >= OOB_MAX_ADD_INFO_LEN)
                {
                    useable_name_length = OOB_MAX_ADD_INFO_LEN -1;
                }
                else
                {
                    useable_name_length = ext_ev_info_ex_resp->additional_info_len;
                }
                memcpy(ext_ev_info_ex_resp->additional_info,
                &trans_resp_ptr[bits_processed >> BITS_TO_BYTES],
                useable_name_length);
            }

            ext_ev_info_ex_resp->additional_info[useable_name_length] = STRING_TERMINATOR;

            bits_processed += (ext_ev_info_ex_resp->additional_info_len * BITS_IN_BYTE);
            ext_ev_info_ex_resp->additional_info_len = useable_name_length;

            ext_ev_info_ex_resp->event_duration =
                BcdTimeToBinary(RetrieveThreeBytesFromSection(trans_resp_ptr, &bits_processed));

            ext_ev_info_ex_resp->price = RetrieveShortFromSection(trans_resp_ptr, &bits_processed);

            bits_processed += BITS_RESERVED_6;

            ext_ev_info_ex_resp->is_ippv = RetrieveByteBitsFromSection(trans_resp_ptr, &bits_processed,1);
            ext_ev_info_ex_resp->is_oppv = RetrieveByteBitsFromSection(trans_resp_ptr, &bits_processed,1);

            ext_ev_info_ex_resp->start_date_time.mjd =
                RetrieveShortFromSection(trans_resp_ptr, &bits_processed);

            ext_ev_info_ex_resp->start_date_time.mutc =
                BcdTimeToBinary(RetrieveThreeBytesFromSection(trans_resp_ptr, &bits_processed));

            ext_ev_info_ex_resp->private_data_length =
                RetrieveShortFromSection(trans_resp_ptr, &bits_processed);

            memset(&(ext_ev_info_ex_resp->crid_info),0,sizeof(CRID_INFO) );

            if(ext_ev_info_ex_resp->private_data_length > 0)
            {
                if(ext_ev_info_ex_resp->private_data_length >= OOB_MAX_PRIVATE_DATA_LENGTH)
                {
                    useable_length = OOB_MAX_PRIVATE_DATA_LENGTH;  /*not -1 like other since not a string*/
                }
                else
                {
                    useable_length = ext_ev_info_ex_resp->private_data_length;
                }


                /* extracting CRID info here, this will not change bits_processed */
                oob_status = OIGExtractPrivateData(     &trans_resp_ptr[bits_processed >> BITS_TO_BYTES],
                                                    useable_length,
                                                    DT_CRID_IDENTIFIER,
                                                    &(ext_ev_info_ex_resp->crid_info));

                /* Aftter we extract CRID, we still go ahead and fill in the private_data_bytes,
                this is redundancy, need to change this.*/

                memcpy(ext_ev_info_ex_resp->private_data_byte,
                &trans_resp_ptr[bits_processed >> BITS_TO_BYTES],
                useable_length);

                bits_processed += ((USHORT)(ext_ev_info_ex_resp->private_data_length * BITS_IN_BYTE));
                ext_ev_info_ex_resp->private_data_length = useable_length;
            }

            oob_status = OOB_OK;

            CMIMemoryUnlock(resp_tag);
        }
        else
        {
            OOB_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"OigFormatResponseExtEvInfoEx", \
                     "CMIMemoryLockInPartition for resp_tag Failed!!! with status = %d",status));
            oob_status = OOB_MEMORY_ERROR;
        }
        CMIMemoryUnlockInPartition(g_oob_mem_partition_tag, trans_resp_tag);
    }
    else
    {
        OOB_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"OigFormatResponseExtEvInfoEx", \
                 "CMIMemoryLockInPartition for trans_resp_tag Failed!!! \
                 with status = %d",status));
        oob_status = OOB_MEMORY_ERROR;
    }
    status = status;

    return(oob_status);

}


/*******************************************************************************
 *
 *  Function Name   :   OIGExtractPrivateData
 *  Description     :   Given a pointer to the private data part of an EIT data,
 *                      this will loop through the private data and extract
 *                      the required data based on the supplied desc_tag.
 *                      Based on the descriptor tag being requested, the Out_p
 *                      will be filled with the relevant details.
 *
 *                      Currently this supports only DT_CRID_IDENTIFIER
 *
 *  Parameters      :   IN:     PrivData_p
 *                      IN:     PrivData_len
 *                      IN:     Desc_tag,
 *                      OUT:    Out_p

 *
 *  Changes         :   Out_p
 *  Returns         :   ret_status
 *
 ******************************************************************************/

static OOB_STATUS OIGExtractPrivateData(UBYTE *PrivData_p, USHORT PrivData_len,
                                        DESCRIPTOR_TAGS Desc_tag, void *Out_p)
{

    UBYTE i = 0;
    USHORT offset = 0;
    UBYTE desc_len = 0;
    UBYTE id_length = 0;
    UBYTE id_type = 0xFF;                       /*initialize to invalid value */
    UBYTE reserved_length = 0;
    USHORT bits_processed = 0;
    BOOLEAN found_flag = FALSE;
    DESCRIPTOR_TAGS desc_tag = DT_FORBIDDEN;    /*set to forbidden tag        */
    OOB_STATUS ret_status = OOB_NOT_OK;

    /* looping thru the private data to find the descriptor we want */
    while( (offset < PrivData_len) && (FALSE == found_flag) ){

        /* here the value of 'offset' is vayring and provides a reference when */
        /* we use the RetrieveXXYY() calls. bits_processed is always set to 0  */
        /* when we begin examining a new descriptor */

        bits_processed = 0;
        desc_tag = (DESCRIPTOR_TAGS)(RetrieveByteFromSection(&PrivData_p[offset], &bits_processed));
        desc_len = RetrieveByteFromSection(&PrivData_p[offset], &bits_processed);

        if(Desc_tag != desc_tag)
        {
            /* if the desc tag did not match, we just increment the search index
            (offset) by the length of the descriptor which we now wish to skip */

/* CQ686907 : Oslo: Far schedule not displayed for all services - but on IPPVR E40.0.005, it is getting displayed. */
/* Earlier, we were not accounting for the desc_tag and desc_len retrieved above*/
/* when skipping a descriptor which did not match our search. Now 'offset' is   */
/* being incremented by BITS_IN_SHORT to account for this   */

            offset += BITS_IN_SHORT; /* tag and desc_len fields */
            offset += desc_len;
            found_flag = FALSE;
            continue;

        }
        else    /* we found the descriptor that we are asked to look for */
        {

            found_flag = TRUE;

            switch(desc_tag)
            {

                case DT_CRID_IDENTIFIER:
                {

                    OOB_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"OIGExtractPrivateData"," FOUND tag %d\n", \
                                                                    DT_CRID_IDENTIFIER));
                    while(desc_len > 0)
                    {


                        i = (UBYTE)bits_processed;

                        id_type = RetrieveByteBitsFromSection(&PrivData_p[offset], &bits_processed,3);
                        id_length = RetrieveByteBitsFromSection(&PrivData_p[offset], &bits_processed,2);
                        reserved_length = RetrieveByteBitsFromSection(&PrivData_p[offset], &bits_processed,3);


                        /*  Curently Supported Crid types are UPID and SERIES,
                            PUSH, PULL and PUSH_VOD not supported */

                        switch(id_type)
                        {

                            case UPID:
                            {

                                ((CRID_INFO *)Out_p)->upid_exp_date
                                = RetrieveShortFromSection(&PrivData_p[offset],
                                                           &bits_processed);


                                ((CRID_INFO *)Out_p)->upid
                                = RetrieveLongBitsFromSection(&PrivData_p[offset],
                                                              &bits_processed,
                                                              (UBYTE)((id_length+1)*BITS_IN_BYTE));

                                break;
                            }

                            case SERIES:
                            {

                                ((CRID_INFO *)Out_p)->series_exp_date
                                = RetrieveShortFromSection(&PrivData_p[offset],
                                                           &bits_processed);

                                ((CRID_INFO *)Out_p)->series_id
                                = (USHORT)RetrieveShortBitsFromSection(&PrivData_p[offset],
                                                                       &bits_processed,
                                                                       (UBYTE)((id_length+1)*BITS_IN_BYTE));

                                break;
                            }
                            default:
                            {

                                bits_processed += BITS_IN_SHORT; /* expiration_date */
                                bits_processed += (id_length+1)*BITS_IN_BYTE;
                                break;
                            }

                        }


                        bits_processed += reserved_length*BITS_IN_BYTE;
                        desc_len -= (UBYTE)(bits_processed  - i) >> BITS_TO_BYTES;

                    }

                    ret_status = OOB_OK;

                    break;
                }
                case DT_FORBIDDEN:              /* should never come here */
                default :
                {

                    ret_status = OOB_NOT_OK;


                    OOB_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"OIGExtractPrivateData() ", \
                                "Descriptor type DT_FORBIDDEN or in default case, status = %d \n",ret_status));

                    break;

                }
            }

            break;  /* break out of the outer while loop, as we have found what we were looking for */
        }

    }


    /* if nothing is found, the code falls thru till this point and enters the label */
    if(FALSE == found_flag){

        OOB_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"OIGExtractPrivateData()",\
                    "Descriptor tag (%d))NOT FOUND \n", Desc_tag));
        ret_status = OOB_NOT_OK;
    }


    OOB_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"OIGExtractPrivateData"," :: returning (%d)\n",ret_status));
    return (ret_status);


}

/*******************************************************************************
 *
 *  Function Name : OigFormatResponseFecm
 *  Description   : This function processes Fecm response from OIG
 *                : server and copy the response data to the original request tag.
 *
 *  Parameters    : o/p resp_tag - memory tag of the original req structure
 *                                 to which response data be copied
 *                : i/p trans_resp_tag - response buffer to be copied from
 *                : i/p trans_resp_len - Not Used
 *
 *  Changes       :
 *  Returns       :
 *                  OOB_OK                        Success.
 *                  OOB_MEMORY_ERROR              Memory could not be allocated.
 *                  OOB_NOT_OK                    Failure
 ******************************************************************************/
OOB_STATUS OigFormatResponseFecm(MEMORY_TAG resp_tag, MEMORY_TAG trans_resp_tag,
                                 ULONG trans_resp_len)
{
    UBYTE *resp_mem_pointer = NULL;
    UBYTE *trans_resp_ptr = NULL;
    OOB_STATUS oob_status = OOB_NOT_OK;
    STATUS status = NOT_OK;

    if((status = CMIMemoryLockInPartition(g_oob_mem_partition_tag, trans_resp_tag,
                                          (void **)&trans_resp_ptr)) == OK)
    {
        if((status = CMIMemoryLock(resp_tag, (void **)&resp_mem_pointer)) == OK)
        {
            /*if((*fecm_length > 0) && (*fecm_length >= trans_resp_len))*/
            if((trans_resp_len > 0) && (trans_resp_len < OOB_MAX_FECM_DATA_LEN))
            {
                memcpy(resp_mem_pointer, trans_resp_ptr, trans_resp_len);
                /* *fecm_length = response_len;*/

                oob_status = OOB_OK;
            }

            CMIMemoryUnlock(resp_tag);
        }
        else
        {
            OOB_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"OigFormatResponseFecm", \
                     "CMIMemoryLockInPartition for resp_tag Failed!!! with status = %d",status));
            oob_status = OOB_MEMORY_ERROR;
        }
        CMIMemoryUnlockInPartition(g_oob_mem_partition_tag, trans_resp_tag);
    }
    else
    {
        OOB_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"OigFormatResponseFecm", \
                 "CMIMemoryLockInPartition for trans_resp_tag Failed!!! \
                  with status = %d",status));
        oob_status = OOB_MEMORY_ERROR;
    }
    status = status;

    return(oob_status);
}

/*******************************************************************************
 *
 *  Function Name : OigFormatResponseExtFecm
 *  Description   : This function processes Extended Fecm response from OIG
 *                : server and copy the response data to the original request tag.
 *
 *  Parameters    : o/p resp_tag - memory tag of the original req structure
 *                                 to which response data be copied
 *                : i/p trans_resp_tag - response buffer to be copied from
 *                : i/p trans_resp_len - Not Used
 *
 *  Changes       :
 *  Returns       :
 *                  OOB_OK                        Success.
 *                  OOB_MEMORY_ERROR              Memory could not be allocated.
 *                  OOB_NOT_OK                    Failure
 ******************************************************************************/
OOB_STATUS OigFormatResponseExtFecm(MEMORY_TAG *resp_tag, MEMORY_TAG trans_resp_tag,
                                    ULONG trans_resp_len)
{
    UBYTE *resp_mem_pointer = NULL;
    UBYTE *trans_resp_ptr = NULL;
    OOB_STATUS oob_status = OOB_NOT_OK;

    CMIMemoryLock(resp_tag, (void **)&resp_mem_pointer);
    CMIMemoryLockInPartition(g_oob_mem_partition_tag, trans_resp_tag, (void **)&trans_resp_ptr);
     /* To be implemented */

    CMIMemoryUnlock(resp_tag);
    CMIMemoryUnlockInPartition(g_oob_mem_partition_tag, trans_resp_tag);
    return(oob_status);
}

/*******************************************************************************
 *
 *  Function Name : OigFormatResponseEventList
 *  Description   : This function processes Event List response from OIG
 *                : server and copy the response data to the original request tag.
 *
 *  Parameters    : o/p resp_tag - memory tag of the original req structure
 *                                 to which response data be copied
 *                : i/p trans_resp_tag - response buffer to be copied from
 *                : i/p trans_resp_len - Not Used
 *
 *  Changes       :
 *  Returns       :
 *                  OOB_OK                        Success.
 *                  OOB_MEMORY_ERROR              Memory could not be allocated.
 *                  OOB_NOT_OK                    Failure
 ******************************************************************************/
OOB_STATUS OigFormatResponseEventList(MEMORY_TAG resp_tag, MEMORY_TAG trans_resp_tag,
                                      ULONG trans_resp_len,UBYTE max_events)
{
    UBYTE *trans_resp_ptr = NULL;
    OIG_SI_GET_EVENT_LIST_RES *event_list_resp = NULL;
    OIG_SI_ONE_EVENT *oig_si_one_event = NULL;
    OOB_STATUS oob_status = OOB_NOT_OK;
    STATUS status = NOT_OK;
    USHORT bits_processed = 0;
    UBYTE event_index = 0;
    UBYTE useable_name_length = 0;

    if((status = CMIMemoryLockInPartition(g_oob_mem_partition_tag, trans_resp_tag,
                                         (void **)&trans_resp_ptr)) == OK)
    {
        if((status = CMIMemoryLock(resp_tag, (void **)&event_list_resp)) == OK)
        {
            event_list_resp->num_events = RetrieveByteFromSection(trans_resp_ptr, &bits_processed);

            if((status = CMIMemoryLock(event_list_resp->event_list,
                                        (void **)&oig_si_one_event)) == OK)
            {
                while((event_index < max_events) && (event_index < event_list_resp->num_events))
                {
                    oig_si_one_event->service_ref.original_network_id =
                        RetrieveShortFromSection(trans_resp_ptr, &bits_processed);

                    oig_si_one_event->service_ref.transport_stream_id =
                        RetrieveShortFromSection(trans_resp_ptr, &bits_processed);

                    oig_si_one_event->service_ref.service_id =
                        RetrieveShortFromSection(trans_resp_ptr, &bits_processed);

                    oig_si_one_event->event_id =
                        RetrieveShortFromSection(trans_resp_ptr, &bits_processed);

                    oig_si_one_event->start_date_time.mjd =
                        RetrieveShortFromSection(trans_resp_ptr, &bits_processed);

                    oig_si_one_event->start_date_time.mutc =
                        BcdTimeToBinary(RetrieveThreeBytesFromSection(trans_resp_ptr, &bits_processed));

                    oig_si_one_event->event_duration =
                        BcdTimeToBinary(RetrieveThreeBytesFromSection(trans_resp_ptr, &bits_processed));

                    oig_si_one_event->event_rating =
                        RetrieveByteFromSection(trans_resp_ptr, &bits_processed);

                    oig_si_one_event->event_content =
                        RetrieveByteFromSection(trans_resp_ptr, &bits_processed);

                    oig_si_one_event->user_nibble =
                        RetrieveByteFromSection(trans_resp_ptr, &bits_processed);

                    oig_si_one_event->event_title_len =
                        RetrieveByteFromSection(trans_resp_ptr, &bits_processed);

                    useable_name_length = 0;

                    if(oig_si_one_event->event_title_len > 0)
                    {
                        if(oig_si_one_event->event_title_len >= OOB_MAX_TITLE_LEN)
                        {
                            useable_name_length = OOB_MAX_TITLE_LEN - 1;
                        }
                        else
                        {
                            useable_name_length = oig_si_one_event->event_title_len;
                        }

                        memcpy(oig_si_one_event->event_title,
                        &trans_resp_ptr[bits_processed >> BITS_TO_BYTES],
                        useable_name_length);

                    }
                    oig_si_one_event->event_title[useable_name_length] = STRING_TERMINATOR;

                    bits_processed += (oig_si_one_event->event_title_len * BITS_IN_BYTE);

                    oig_si_one_event->event_title_len = useable_name_length;

                    event_index++;
                    oig_si_one_event++;
                }
                event_list_resp->num_events = event_index;

                oob_status = OOB_OK;

                CMIMemoryUnlock(event_list_resp->event_list);
            }
            else
            {
                OOB_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"OigFormatResponseEventList", \
                         "CMIMemoryLock for event_list Failed!!! with status = %d",status));

                oob_status = OOB_MEMORY_ERROR;
            }
            CMIMemoryUnlock(resp_tag);
        }
        else
        {
            OOB_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"OigFormatResponseEventList", \
                     "CMIMemoryLockInPartition for resp_tag Failed!!! with status = %d",status));
            oob_status = OOB_MEMORY_ERROR;
        }
        CMIMemoryUnlockInPartition(g_oob_mem_partition_tag, trans_resp_tag);
    }
    else
    {
        OOB_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"OigFormatResponseEventList", \
                 "CMIMemoryLockInPartition for trans_resp_tag Failed!!! \
                 with status = %d",status));
        oob_status = OOB_MEMORY_ERROR;
    }
    status = status;

    return(oob_status);
}
#endif /* ENABLE_OOB_SUPPORT */

