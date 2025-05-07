/*****************************************************************************
*  Copyright (c) 2001  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Core 4.0
*  Task/Module Name    : Oig Client
*  File Name           : apioig.c
*  Author              : Prathima K
*  Originated          :
*
*  Description         : OIG API Implementation
*
*                      :
******************************************************************************
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/

/* ANSI includes */
#include <stdio.h>
#include <string.h>

/* General includes */
#include "type.h"
#include "ucos.h"

/* API includes */
#include "apitype.h"
#include "apievent.h"
#include "apioig.h"
#include "apixdbg.h"
#include "apicagen.h"
#include "apiplay.h"
#include "apiofs.h"

/* Intermodule includes*/
#include "coretask.h"
#include "coredbg.h"
#include "oqtpc.h"


/* defines */
#define ILLEGAL_REQUEST_ID (0)
#define MAX_NUM_OIG_REQUESTS (30)

/* typedefs */
typedef struct oig_info
{
    USHORT request_id;
    UBYTE protocol_type;
}OIG_REQUEST_INFO;

static OIG_REQUEST_INFO oig_request_info[MAX_NUM_OIG_REQUESTS];

/* Funtion Prototypes */
static void AddOigRequestInfoToList(USHORT *request_id, UBYTE protocol_type);
static void RemoveOigRequestInfoFromList(USHORT request_id);
static STATUS GetProtocolTypeFromList(USHORT request_id, UBYTE *protocol_type);
void  OIGResponseData(OIG_RESPONSE_DATA oig_response);

/*******************************************************************************
 *
 *  Function Name : APIOigSendRequest
 *  Description   :   This function will send request to OIG server
 *  Parameters    :
                i/p - request: request string(payload)
                i/p - request_len: request length
                i/p - response: pointing to response buffer
                      allocated by application
                i/p - response_len: buffer size
                0/p - request_id: unique request identifier
                i/p - server: url and port number of server to which request
                      to be sent
 *  Changes       :
 *  Returns       : request id
 *
 ******************************************************************************/
STATUS APIOigSendRequest(UBYTE *request, USHORT request_len,
                         UBYTE  *response, ULONG response_len,
                         USHORT *request_id, OIG_SERVER_CONFIG_INFO *server)
{
    STATUS status = ILLEGAL_FEATURE;
#ifdef OQTP_USED
	BOOLEAN synch = FALSE;

    if((request == NULL) || (response == NULL) ||
       (request_id == NULL) || (server == NULL))
    {
        status = ILLEGAL_PARAMETER;
        OIG_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"APIOigSendRequest", " ERR!!! - Invalid Parameter \n"));
    }
    else
    {
        switch(server->protocol_type)
        {
            case OQTP:
                status = OQTPSendRequest(request, request_len, response, &response_len,
                                         request_id, server, synch, OIGResponseData);

                if(status == OK && synch == FALSE)
                {
                    AddOigRequestInfoToList(request_id, server->protocol_type);
                }
                break;

            default:
                status = PROTOCOL_NOT_SUPPORTED;
                break;
        }
    }

    OIG_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"APIOigSendRequest", " Status: %d \n", status));
#endif

    return status;
}

 /*******************************************************************************
 *
 *  Function Name : APICancelOigRequest
 *  Description   :  Cancels the request being made
 *  Parameters    :
 *  Changes       : none
 *  Returns       : OK-  request cancellation is sucess
                    NOT_OK - cancel request failed
 *
 ******************************************************************************/
STATUS APICancelOigRequest(USHORT request_id)
{
    STATUS status = ILLEGAL_FEATURE;
#ifdef OQTP_USED
    UBYTE protocol_type=(UBYTE)OQTP;

    if(request_id <= 0)
    {
        status = INVALID_TAG;
        OIG_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "APICancelOigRequest", "ERR!!! - Invalid Oig Request Identifier\n "));
    }
    else
    {
        status = GetProtocolTypeFromList(request_id, &protocol_type);
        switch(protocol_type)
        {
            case OQTP:
                /* Release the memory used for request */
                status = OQTPCancelRequest(request_id);

                if(status == OK)
                {
                    RemoveOigRequestInfoFromList(request_id);
                }
                break;

            default:
                break;
        }
    }

    OIG_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"APICancelOigRequest", " Status : %d\n", status));
#endif

    return status;
}

 /*******************************************************************************
 *
 *  Function Name : OIGResponseData
 *  Description   : posts an event to application to inform the
                    status of request being made.
                    oig_response contains request_id, response_len and ptr to response
                    buffer filled with response data
 *  Parameters    : oig response data
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
void OIGResponseData(OIG_RESPONSE_DATA oig_response)
{
    USHORT status  = NOT_OK;
    PL_OIG_SERVER_REQUEST_STATUS pld;

    pld.request_status = oig_response.status;
    pld.request_tag = oig_response.request_id;
    pld.response = oig_response.response;
    pld.response_len = oig_response.response_len;

    OIG_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"OIGResponseData", " request_status: %d request_id: %d response_len: %d \n",
                                                 pld.request_status,
                                                 pld.request_tag,
                                                 pld.response_len));

    status = OSQEasyPost(&pld, sizeof(pld), APP_EV_QUEUE,
                          OSGetTaskID(), APP_TASK, EV_OIG_SERVER_REQUEST_STATUS);

    RemoveOigRequestInfoFromList(oig_response.request_id);
}

/*******************************************************************************
*
*  Function Name : AddOigRequestInfoToList
*  Description   : Stores oig request info in the list
*  Parameters    : request_id
*                  protocol_type
*  Changes       : Updates the oig_request_info with new values
*  Returns       : None
*
******************************************************************************/
static void AddOigRequestInfoToList(USHORT *request_id, UBYTE protocol_type)
{
    USHORT i = 0;

    for(i = 0; i < MAX_NUM_OIG_REQUESTS; i++)
    {
        if(oig_request_info[i].request_id == ILLEGAL_REQUEST_ID)
        {
            oig_request_info[i].request_id = *request_id;
            oig_request_info[i].protocol_type = protocol_type;
            break;
        }
    }
}

/*******************************************************************************
*
*  Function Name : RemoveOigRequestInfoFromList
*  Description   : removes the oig request info from the list
*  Parameters    : request_id
*  Changes       : updates the oig_request_info structure
*  Returns       : NONE
*
******************************************************************************/
static void RemoveOigRequestInfoFromList(USHORT request_id)
{
    USHORT i = 0;

    for(i = 0; i < MAX_NUM_OIG_REQUESTS; i++)
    {
        if(oig_request_info[i].request_id == request_id)
        {
            oig_request_info[i].request_id = ILLEGAL_REQUEST_ID;
            break;
        }
    }
}

/*******************************************************************************
*
*  Function Name : GetProtocolTypeFromList
*  Description   : Returns protocol type for the required request
*                  identifier
*  Parameters    : input-request_id
*                  output- protocol_type
*  Changes       : None
*  Returns       : STATUS - OK -request found
*                  NOT_OK- request doesn't exist
*******************************************************************************/
static STATUS GetProtocolTypeFromList(USHORT request_id, UBYTE *protocol_type)
{
    USHORT status  = NOT_OK;
    USHORT i = 0;

    for(i = 0; i < MAX_NUM_OIG_REQUESTS; i++)
    {
        if(oig_request_info[i].request_id == request_id)
        {
            *protocol_type = oig_request_info[i].protocol_type;
            status = OK;
            break;
        }
    }
    return status;
}

/* VOD-1 Catalogue Acquisition APIs -
   Implementation available in DBS Core. Has to be merged later
*/

/*****************************************************************************
 *
 *  Function Name : APIIPGetAssetID
 *
 *  Description   : This function is used to obtain the asset ID associated with a VOD event
 *                  from the OIG Server.
 *
 *  Parameters   : Input : GENERIC_EVENT_REF content
 *                         Output : UBYTE* assetID
 *                         Input/Output: USHORT *assetID_len
 *
 *  Changes      :
 *  Returns      :
 *                  OK    Success.
 *                  ILLEGAL_PARAMETER               One or more of the parameters is invalid.
 *                  MEMORY_REQUEST_ERROR            Memory could not be allocated.
 *                  ON_DEMAND_SERVER_NOT_SET        On Demand Server not set
 *                  ON_DEMAND_SERVERS_NOT_AVAILABLE On Demand server is not available
 *                  TFTP_REQUEST_ERROR              TFTP related error
 *                  IP_CONNECTIVITY_LOST            IP connectivity is not available.
 *
 ******************************************************************************/
STATUS APIIPGetAssetID (GENERIC_EVENT_REF content,
                        UBYTE *assetID,
                        USHORT *assetID_len)
{
    return ILLEGAL_FEATURE;
}

/*****************************************************************************
 *
 *  Function Name : APIIPGetCatalogue
 *
 *  Description   : This function is used to obtain the VOD Catalogue in the form of a list of VOD
 *                  events, from the OIG.
 *
 *  Parameters    : location        VOD_EVENT_REF           Input
 *                  max_events      UBYTE *                 Input/ Output
 *                  direction       BOOLEAN                 Input
 *                  sort_type       IP_CATALOG_SORT_TYPE    Input
 *                  ippv_flag       BOOLEAN             Input
 *                  filter_genre    UBYTE               Input
 *                  BOOLEAN filter_by_sub_genre         Input
 *                  bouquet_id      UBYTE               Input
 *                  title_match_string UBYTE *          Input
 *                  title_match_len    UBYTE            Input
 *                  vod_program        VOD_PROGRAM*     Output
 *
 *  Changes       :
 *  Returns       :
 *                  OK    Success.
 *                  ILLEGAL_PARAMETER                  One or more of the parameters is invalid.
 *                  MEMORY_REQUEST_ERROR               Memory could not be allocated.
 *                  ON_DEMAND_SERVER_NOT_SET           On Demand Server not set
 *                  ON_DEMAND_SERVERS_NOT_AVAILABLE    On Demand server is not available
 *                  TFTP_REQUEST_ERROR                 TFTP related error
 *                  IP_CONNECTIVITY_LOST               IP connectivity is not available.
 *
 ******************************************************************************/
STATUS APIIPGetCatalogue (VOD_EVENT_REF location, UBYTE *max_events,
                          BOOLEAN direction, IP_CATALOG_SORT_TYPE sort_type,
                          BOOLEAN ippv_flag,UBYTE filter_genre,BOOLEAN filter_by_sub_genre,USHORT bouquet_id,
                          UBYTE *title_match_string, UBYTE title_match_len,
                          VOD_PROGRAM *vod_program)
{
    return ILLEGAL_FEATURE;
}

/*****************************************************************************
 *
 *  Function Name : APIIPGetSynopsis
 *
 *  Description   : This function is used to obtain the Synopsis for a VOD program.
 *
 *  Parameters    : content        GENERIC_EVENT_REF    Input
 *                  synopsis        UBYTE*                Output
 *                  synopsis_len    USHORT *            Input/Output
 *
 *
 *  Changes       :
 *  Returns       :
 *                  OK    Success.
 *                  ILLEGAL_PARAMETER               One or more of the parameters is invalid.
 *                  MEMORY_REQUEST_ERROR            Memory could not be allocated.
 *                  ON_DEMAND_SERVER_NOT_SET        On Demand Server not set
 *                  ON_DEMAND_SERVERS_NOT_AVAILABLE On Demand server is not available
 *                  TFTP_REQUEST_ERROR              TFTP related error
 *                  IP_CONNECTIVITY_LOST            IP connectivity is not available.
 *
 ******************************************************************************/
STATUS APIIPGetSynopsis (GENERIC_EVENT_REF content,
                         UBYTE *synopsis,
                         USHORT *synopsis_len)
{
    return ILLEGAL_FEATURE;
}

/*****************************************************************************
 *
 *  Function Name : APIIPGetFECM
 *
 *  Description   : This function is used to obtain the FECM associated with a VOD program from
 *                  the OIG server.
 *
 *  Parameters    : content   GENERIC_EVENT_REF   Input
 *                  fecm        UBYTE*              Output
 *                  fecm_len    USHORT *            Input/Output
 *
 *
 *  Changes       :
 *  Returns       :
 *                  OK    Success.
 *                  ILLEGAL_PARAMETER                 One or more of the parameters is invalid.
 *                  MEMORY_REQUEST_ERROR        Memory could not be allocated.
 *                  ON_DEMAND_SERVER_NOT_SET    On Demand Server not set
 *                  ON_DEMAND_SERVERS_NOT_AVAILABLE    On Demand server is not available
 *                  TFTP_REQUEST_ERROR            TFTP related error
 *                  IP_CONNECTIVITY_LOST            IP connectivity is not available.
 *
 ******************************************************************************/
STATUS APIIPGetFECM (GENERIC_EVENT_REF content, UBYTE *fecm, USHORT *fecm_len)
{
    return ILLEGAL_FEATURE;
}

/*****************************************************************************
 *
 *  Function Name : APIIPGetExtendedEventInformation
 *
 *  Description   : This function gives the extended event information
 *                  of a specified VOD event obtained from the OIG server.
 *
 *  Parameters    :  content            GENERIC_EVENT_REF    Input
 *                   ext_event_info     VOD_PROGRAM *        Input/Output
 *
 *
 *  Changes       :
 *  Returns       :
 *               OK                         Success.
 *               ILLEGAL_PARAMETER          One or more of the parameters is invalid.
 *               MEMORY_REQUEST_ERROR       Memory could not be allocated.
 *               ON_DEMAND_SERVER_NOT_SET   On Demand Server not set
 *               ON_DEMAND_SERVERS_NOT_AVAILABLE    On Demand server is not available
 *               TFTP_REQUEST_ERROR         TFTP related error
 *               IP_CONNECTIVITY_LOST       IP connectivity is not available.
 *
 ******************************************************************************/
STATUS APIIPGetExtendedEventInformation (GENERIC_EVENT_REF content, VOD_PROGRAM * extended_event_info)
{
    return ILLEGAL_FEATURE;
}

/*****************************************************************************
 *
 *  Function Name :  APIIPGetGroup
 *
 *  Description   : This function is used to obtain a list of available groups from the OIG.
 *
 *  Parameters    :  group_list_request    IP_GROUP_LIST_REQUEST *          Input
 *                          max_entries             UBYTE *                                       Input Output
 *                         group_list_response  IP_GROUP_LIST_RESPONSE **      Output
 *
 *  Changes       :
 *  Returns         :
 *                      OK    Success.
 *                      ILLEGAL_PARAMETER                                One or more of the parameters is invalid.
 *                      MEMORY_REQUEST_ERROR                        Memory could not be allocated.
 *                      ON_DEMAND_SERVER_NOT_SET                 On Demand Server not set
 *                      ON_DEMAND_SERVERS_NOT_AVAILABLE     On Demand server is not available
 *                      TFTP_REQUEST_ERROR                              TFTP related error
 *                      IP_CONNECTIVITY_LOST                            IP connectivity is not available.
 *                      ILLEGAL_FEATURE                                      Feature not supported
 *****************************************************************************************/
STATUS APIIPGetGroup (IP_GROUP_LIST_REQUEST *group_list_request,
                      UBYTE *max_entries,
                      IP_GROUP_LIST_RESPONSE **group_list_response)
{
    return ILLEGAL_FEATURE;
}


/*****************************************************************************
 *
 *  Function Name :  APIIPGetGroupEventList
 *
 *  Description   : This function is used to obtain the list of events in the matching group from the OIG.
 *
 *  Parameters    :   group_events_request     IP_GROUP_EVENT_LIST_REQUEST *          Input
 *                           max_entries                   UBYTE *                                                 Input/ Output
 *                           group_events_response  IP_GROUP_EVENT_LIST_RESPONSE **     Output
 *
 *  Changes       :
 *  Returns         :
 *                      OK    Success.
 *                      ILLEGAL_PARAMETER                                One or more of the parameters is invalid.
 *                      MEMORY_REQUEST_ERROR                        Memory could not be allocated.
 *                      ON_DEMAND_SERVER_NOT_SET                 On Demand Server not set
 *                      ON_DEMAND_SERVERS_NOT_AVAILABLE     On Demand server is not available
 *                      TFTP_REQUEST_ERROR                              TFTP related error
 *                      IP_CONNECTIVITY_LOST                            IP connectivity is not available.
 *                      ILLEGAL_FEATURE                                      Feature not supported
 *****************************************************************************************/
STATUS APIIPGetGroupEventList ( IP_GROUP_EVENT_LIST_REQUEST *group_events_request,
                             UBYTE *max_entries,
                             IP_GROUP_EVENT_LIST_RESPONSE **group_events_response )
{
    return ILLEGAL_FEATURE;
}

