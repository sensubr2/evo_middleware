/*****************************************************************************
*  Copyright (c) 2002  : NDS Ltd
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    Core
*  Task/Module Name    :    DBMAN
*  File Name           :    OobSi_Ei.c
*  Author              :    Chris Power
*  Creation Date       :    01/11/02
*
*  Description         :    This file contains on demand SI functionality.
*
******************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:   1.1  $$Author:   dharmendrap  $$Date:   Jul 04 2007 14:44:54  $
*
******************************************************************************/
#include <stdio.h>
#include <string.h>
#include "type.h"
#include "xtvtypes.h"
#include "xt_t048.h"
#include "apitype.h"
#include "apisienq.h"
#include "cmi_cmm.h"
#include "ucos.h"
#include "oobsisvr.h"
#include "oob_nq.h"
#include "enqutils.h"
#include "database.h"
#include "sienq.h"
#include "si_nq.h"
#include "dvb.h"
/* for section pushing */
#include "coretask.h"
#include "ca_core.h"
#include "mhcmwif.h"
#include "dbmevent.h"
#include "hdisectn.h"

#define OOB_REQUEST_SEPERATOR                       ("/")

/* class methods */
/********************************************************************************************/
/* EI class                                                                                 */
/********************************************************************************************/
#define EI_CLASS                                    ("EI")          /* EIT_SC requests */

/* methods - name/request size/response size */
#define EI_GI_METHOD                                ("GI")/* getGridInfo() */
#define EI_GI_REQUEST_LEN                           (5 * BASIC_LENGTH_SIZE_MIULTIPLIER)
#define EI_GI_RESPONSE_LEN                          (MAX_ON_DEMAND_SI_RESPONSE_SIZE)

#define EI_GE_METHOD                                ("GE")/* getExtendedEventInfo() */
#define EI_GE_REQUEST_LEN                           (4 * BASIC_LENGTH_SIZE_MIULTIPLIER)
#define EI_GE_RESPONSE_LEN                          (MAX_ON_DEMAND_SI_RESPONSE_SIZE)

#define EI_GF_METHOD                                ("GF")/* getFECM() */
#define EI_GF_REQUEST_LEN                           (4 * BASIC_LENGTH_SIZE_MIULTIPLIER)
#define EI_GF_RESPONSE_LEN                          (MAX_ON_DEMAND_SI_RESPONSE_SIZE)

#define EI_GL_METHOD                                ("GL")/* getEventList() */
#define EI_GL_REQUEST_LEN                           (7 * BASIC_LENGTH_SIZE_MIULTIPLIER)/* AT LEAST!!*/
#define EI_GL_RESPONSE_LEN                          (MAX_ON_DEMAND_SI_RESPONSE_SIZE)

/* TODO:
#define EI_GG_METHOD                                ("GG")-- getEventsByGenre() --
#define EI_GG_REQUEST_LEN                           (5 * BASIC_LENGTH_SIZE_MIULTIPLIER)
#define EI_GG_RESPONSE_LEN                          (MAX_ON_DEMAND_SI_RESPONSE_SIZE)
*/

/* general bit manipulation defines */
#define LOWER_2_BITS                                (0x03)
#define LOWER_3_BITS                                (0x07)
#define LOWER_5_BITS                                (0x1f)

#define MS_1_BITS_OF_BYTE                           (0x80)
#define MS_5_BITS_OF_BYTE                           (0xF8)

#define FECM_SECTION_OVERHEAD                       (27)
#define DESCRIPTOR_HEADER_LENGTH                    (2)
#define FECM_OUTER_LOOP_DESCRIPTOR_TAG              (0x89)
#define FECM_INNER_LOOP_DESCRIPTOR_TAG              (0x81)

#define FECM_OUTER_LOOP_DESCRIPTOR_LEN              (0x04)

static STATUS OOBSIRequestOnDemandFecm(SERVICE_REF *service_ref, USHORT event_id, USHORT cas_id, UBYTE fecm_enumeration, UBYTE *p_fecm, USHORT *fecm_length);
static UBYTE OOBSIResponseOnDemandGridInfo(GENRE_SCH_GRID_EVENT *p_grid_event, UBYTE max_size, UBYTE max_events, UBYTE *p_decoded);
static void OOBSIResponseOnDemandExtendedEventInfo(EXTENDED_EVENT_INFO *p_event_info, UBYTE *p_response);
static UBYTE OOBSIResponseOnDemandEventList(GENRE_SCH_GRID_LIST *p_grid_list, UBYTE max_events, UBYTE *p_decoded);
static USHORT FormatRequestGetGridInfo(UBYTE *p_filename, USHORT filename_len, GENRE_SCH_GRID_EVENT *grid_event, SERVICE_REF *service_ref, BOOLEAN present_following);
static USHORT FormatRequestExtendedEventInfo(UBYTE *p_filename, USHORT filename_len, SERVICE_REF *service_ref, USHORT event_id);
static USHORT FormatRequestFecm(UBYTE *p_filename, USHORT filename_len, SERVICE_REF *service_ref, USHORT event_id, USHORT cas_id, UBYTE fecm_enumeration);
static USHORT FormatRequestEventList(UBYTE *p_filename, USHORT filename_len, UBYTE max_events, USHORT flags, USHORT filter_bouquet_id, UBYTE filter_content, NDS_TIME *loc_start_date_time, SERVICE_REF *loc_service_ref, UBYTE *p_loc_title);
static USHORT SerializeServiceRef(UBYTE *p_filename, SERVICE_REF *service_ref);
static USHORT SerializeLanguage(UBYTE *p_filename);
       USHORT BinaryToBcdTime(ULONG time, UBYTE *p_outfile);

static UBYTE f_fecm_version_number = 0;

/*******************************************************************************
 *
 *  Function Name : OOBSIRequestOnDemandGridInfo
 *  Description   : This function will perform the 'GI' interface request on a
 *                : TFTP server and process the subsiquent response.
 *
 *                : EI-GI
 *
 *  Parameters    : GENRE_SCH_GRID_EVENT *grid_event    - response object
 *                : UBYTE max_size                      - the max length of the
 *                :                                       title string of each
 *                :                                       grid_event element
 *                : SERVICE_REF *service_ref            - service to query
 *                : UBYTE *max_events                   - the max number of events
 *                :                                       to request, o/p as the
 *                :                                       actual number of events
 *                :                                       retrieved.
 *                : BOOLEAN present_following           - include present event
 *                :                                       in response
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS OOBSIRequestOnDemandGridInfo(GENRE_SCH_GRID_EVENT *p_grid_event,
                                    UBYTE max_size,
                                    UBYTE *max_events,
                                    SERVICE_REF *service_ref,
                                    BOOLEAN present_following)
{
    GENRE_SCH_GRID_EVENT *p_event;
    UBYTE *p_filename = NULL;
    UBYTE *p_request = NULL;
    UBYTE *p_response = NULL;
    STATUS status = ERROR;
    USHORT filename_len;
    USHORT response_len;

    p_filename = APIPseudoMalloc(EI_GI_REQUEST_LEN);
    p_response = APIPseudoMalloc(EI_GI_RESPONSE_LEN);
    p_request = APIPseudoMalloc(BASIC_HEADER_LEN + MimeEncodeStringLength(EI_GI_REQUEST_LEN));

    if((p_filename) &&
       (p_request) &&
       (p_response))
    {
        p_event = p_grid_event;
        p_request[0] = STRING_TERMINATOR;

        strcat((char*)p_request, EI_CLASS);
        strcat((char*)p_request, EI_GI_METHOD);
        strcat((char*)p_request, OOB_REQUEST_SEPERATOR);

        filename_len = FormatRequestGetGridInfo(p_filename,
                                                EI_GI_REQUEST_LEN,
                                                p_event,
                                                service_ref,
                                                present_following);

        MimeEncodeString(p_filename, filename_len, &p_request[BASIC_HEADER_LEN]);

        if((*oob_server.class->Access)(&oob_server, OOB_SI_APP_TIMEOUT) == OK)
        {
            memset(p_response, 0, EI_GI_RESPONSE_LEN);

            response_len = EI_GI_RESPONSE_LEN;

            if((status = (*oob_server.class->GetDataFile)(&oob_server,
                                                          p_request,
                                                          1,
                                                          p_response,
                                                          &response_len)) == OK)
            {
                    *max_events = OOBSIResponseOnDemandGridInfo(p_event,
                                                                max_size,
                                                                *max_events,
                                                                p_response);
            }
            else
            {
                /* there was a problem */
                *max_events = 0;
            }

            (*oob_server.class->Release)(&oob_server);
        }
    }

    /* free the memory */
    if(p_request)
    {
        APIPseudoFree(p_request);
    }

    if(p_response)
    {
        APIPseudoFree(p_response);
    }

    if(p_filename)
    {
        APIPseudoFree(p_filename);
    }

    return(status);
}

/*******************************************************************************
 *
 *  Function Name : OOBSIRequestOnDemandExtendedEventInfo
 *  Description   : This function will request the GE method from a TFTP server
 *
 *                : EI-GE
 *
 *  Parameters    : EXTENDED_EVENT_INFO *p_event_info   - pointer to output structure
 *                : SERVICE_REF *service_ref        - service reference of event
 *                : USHORT event_id                 - event id for enquiry
 *
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS OOBSIRequestOnDemandExtendedEventInfo(EXTENDED_EVENT_INFO *p_event_info,
                                             SERVICE_REF *service_ref,
                                             USHORT event_id)
{
    UBYTE *p_filename = NULL;
    UBYTE *p_request = NULL;
    UBYTE *p_response = NULL;
    STATUS status = ERROR;
    USHORT filename_len;
    USHORT response_len;

    p_filename = APIPseudoMalloc(EI_GE_REQUEST_LEN);
    p_response = APIPseudoMalloc(EI_GE_RESPONSE_LEN);
    p_request = APIPseudoMalloc(BASIC_HEADER_LEN + MimeEncodeStringLength(EI_GE_REQUEST_LEN));

    if((p_filename) &&
       (p_request) &&
       (p_response))
    {
        p_request[0] = STRING_TERMINATOR;

        /* set the basic request header */
        strcat((char*)p_request, EI_CLASS);
        strcat((char*)p_request, EI_GE_METHOD);
        strcat((char*)p_request, OOB_REQUEST_SEPERATOR);

        /* generate the requested file */
        filename_len = FormatRequestExtendedEventInfo(p_filename,
                                                      EI_GE_REQUEST_LEN,
                                                      service_ref,
                                                      event_id);

        /* join the filename to the request encoding as we go */
        MimeEncodeString(p_filename, filename_len, &p_request[BASIC_HEADER_LEN]);

        /* access our servers */
        if((*oob_server.class->Access)(&oob_server, OOB_SI_APP_TIMEOUT) == OK)
        {
            memset(p_response, 0, EI_GE_RESPONSE_LEN);
            response_len = EI_GE_RESPONSE_LEN;
            /* process the request */
            if((status = (*oob_server.class->GetDataFile)(&oob_server,
                                                          p_request,
                                                          1,
                                                          p_response,
                                                          &response_len)) == OK)
            {
                    OOBSIResponseOnDemandExtendedEventInfo(p_event_info,
                                                           p_response);
            }

            (*oob_server.class->Release)(&oob_server);
        }
    }

    /* free the memory */
    if(p_request)
    {
        APIPseudoFree(p_request);
    }

    if(p_response)
    {
        APIPseudoFree(p_response);
    }

    if(p_filename)
    {
        APIPseudoFree(p_filename);
    }

    return(status);
}

/*******************************************************************************
 *
 *  Function Name : OOBSIRequestOnDemandFecm
 *  Description   : This function will perform the 'GF' interface request on a
 *                : TFTP server and process the subsiquent response.
 *
 *                : EI-GF
 *
 *  Parameters    : SERVICE_REF *service_ref    - service reference for FECM
 *                : USHORT event_id             - event id required
 *                : USHORT cas_id               - cas-id of system
 *                : UBYTE fecm_enumeration      - for later use
 *                : UBYTE *p_fecm               - bufferr to store fecm data in
 *                : USHORT *fecm_length         - size of p_fecm buffer
 *
 *  Changes       : p_fecm                      - buffer contents
 *                : fecm_length                 - amount of data stored in p_fecm
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS OOBSIRequestOnDemandFecm(SERVICE_REF *service_ref,
                                       USHORT event_id,
                                       USHORT cas_id,
                                       UBYTE fecm_enumeration,
                                       UBYTE *p_fecm,
                                       USHORT *fecm_length)
{
    UBYTE *p_filename = NULL;
    UBYTE *p_request = NULL;
    UBYTE *p_response = NULL;
    STATUS status = ERROR;
    USHORT filename_len;
    USHORT response_len;

#ifdef OOB_FECM_DBG
    {
        int i = 0;

        /* just the provate data in the secont loop */
        p_fecm[i++] = 'A';
        p_fecm[i++] = 'B';
        p_fecm[i++] = 'C';
        p_fecm[i++] = 'D';
        p_fecm[i++] = 'E';
        p_fecm[i++] = 'F';
        p_fecm[i++] = 'G';
        p_fecm[i++] = 'H';
        p_fecm[i++] = 'I';
        p_fecm[i++] = 'J';
        p_fecm[i++] = 'K';
        p_fecm[i++] = 'L';
        p_fecm[i++] = 'M';
        p_fecm[i++] = 'N';
        p_fecm[i++] = 'O';
        p_fecm[i++] = 'P';
        p_fecm[i++] = 'Q';
        p_fecm[i++] = 'R';
        p_fecm[i++] = 'S';
        p_fecm[i++] = 'T';
        p_fecm[i++] = 'U';
        p_fecm[i++] = 'V';
        p_fecm[i++] = 'W';
        p_fecm[i++] = 'X';
        p_fecm[i++] = 'Y';
        p_fecm[i++] = 'Z';

        *fecm_length = i;

        return(OK);
    }
#else

    p_filename = APIPseudoMalloc(EI_GF_REQUEST_LEN);
    p_response = APIPseudoMalloc(EI_GF_RESPONSE_LEN);
    p_request = APIPseudoMalloc(BASIC_HEADER_LEN + MimeEncodeStringLength(EI_GF_REQUEST_LEN));

    if((p_filename) &&
       (p_response) &&
       (p_request))
    {
        p_request[0] = STRING_TERMINATOR;

        strcat((char*)p_request, EI_CLASS);
        strcat((char*)p_request, EI_GF_METHOD);
        strcat((char*)p_request, OOB_REQUEST_SEPERATOR);

        filename_len = FormatRequestFecm(p_filename,
                                         EI_GF_REQUEST_LEN,
                                         service_ref,
                                         event_id,
                                         cas_id,
                                         fecm_enumeration);

        MimeEncodeString(p_filename, filename_len, &p_request[BASIC_HEADER_LEN]);

        if((*oob_server.class->Access)(&oob_server, OOB_SI_APP_TIMEOUT) == OK)
        {
            memset(p_response, 0, EI_GF_RESPONSE_LEN);
            response_len = EI_GF_RESPONSE_LEN;
            if((status = (*oob_server.class->GetDataFile)(&oob_server,
                                                          p_request,
                                                          1,
                                                          p_response,
                                                          &response_len)) == OK)
            {
                /* check we're not going to overflow our buffer */
                if((*fecm_length > 0) && (*fecm_length >= response_len))
                {
                    memcpy(p_fecm, p_response, response_len);
                }
                else
                {
                    status = ERROR;
                }
            }

            (*oob_server.class->Release)(&oob_server);
        }
    }

    /* free the memory */
    if(p_request)
    {
        APIPseudoFree(p_request);
    }

    if(p_response)
    {
        APIPseudoFree(p_response);
    }

    if(p_filename)
    {
        APIPseudoFree(p_filename);
    }

    return(status);
#endif /* OOB_FECM_DBG */
}

/*******************************************************************************
 *
 *  Function Name : OOBSIRequestOnDemandEventList
 *  Description   : This function will request the GL method from a TFTP server,
 *                : returning a filtered and sorted list of events
 *
 *                : EI-GL
 *
 *  Parameters    : GENRE_SCH_GRID_LIST *p_grid_list
 *                : UBYTE *max_events
 *                : USHORT flags
 *                : USHORT filter_bouquet_id
 *                : UBYTE filter_content
 *                : NDS_TIME *loc_start_date_time
 *                : SERVICE_REF *loc_service_ref
 *                : UBYTE *p_loc_title
 *
 *      flags:
 *          lsb 0:  set indicates use of content nibble 2 in search
 *              1:  set if located event should be included in response
 *              2:  direction 0 = forwards from time, 1 = backwards from time
 *              3:  - reserved
 *              4:  - reserved
 *              5:  - reserved
 *              6:  - reserved
 *          msb 7:  - reserved
 *          lsb 0:  \_ sort type, 0 = sort by time, 1 = sort by A-Z
 *              1:  /             2,3 reserved for future use
 *              2:  - reserved
 *              3:  - reserved
 *              4:  - reserved
 *              5:  - reserved
 *              6:  - reserved
 *          msb 7:  - reserved
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS OOBSIRequestOnDemandEventList(GENRE_SCH_GRID_LIST *p_grid_list,
                                     UBYTE *max_events,
                                     USHORT flags,
                                     USHORT filter_bouquet_id,
                                     UBYTE filter_content,
                                     NDS_TIME *loc_start_date_time,
                                     SERVICE_REF *loc_service_ref,
                                     UBYTE *p_loc_title)
{
    GENRE_SCH_GRID_LIST *p_list;
    UBYTE *p_filename = NULL;
    UBYTE *p_request = NULL;
    UBYTE *p_response = NULL;
    STATUS status = ERROR;
    USHORT filename_len;
    USHORT response_len;


    filename_len = EI_GL_REQUEST_LEN + (USHORT)strlen((char*)p_loc_title);

    while(filename_len%BASIC_LENGTH_SIZE_MIULTIPLIER)
    {
        filename_len++;
    }

    p_filename = APIPseudoMalloc(filename_len);
    p_response = APIPseudoMalloc(EI_GL_RESPONSE_LEN);
    p_request = APIPseudoMalloc(BASIC_HEADER_LEN + MimeEncodeStringLength(filename_len));

    if((p_filename) &&
       (p_response) &&
       (p_request))
    {
        p_list = p_grid_list;
        p_request[0] = STRING_TERMINATOR;

        /* set the basic request header */
        strcat((char*)p_request, EI_CLASS);
        strcat((char*)p_request, EI_GL_METHOD);
        strcat((char*)p_request, OOB_REQUEST_SEPERATOR);

        /* generate the requested file */
        filename_len = FormatRequestEventList(p_filename,
                                              filename_len,
                                              *max_events,
                                              flags,
                                              filter_bouquet_id,
                                              filter_content,
                                              loc_start_date_time,
                                              loc_service_ref,
                                              p_loc_title);

        /* join the filename to the request encoding as we go */
        MimeEncodeString(p_filename, filename_len, &p_request[BASIC_HEADER_LEN]);

        /* access our servers */
        if((*oob_server.class->Access)(&oob_server, OOB_SI_APP_TIMEOUT) == OK)
        {
            memset(p_response, 0, EI_GL_RESPONSE_LEN);
            response_len = EI_GL_RESPONSE_LEN;

            /* process the request */
            if((status = (*oob_server.class->GetDataFile)(&oob_server,
                                                          p_request,
                                                          1,
                                                          p_response,
                                                          &response_len)) == OK)
            {
                    *max_events = OOBSIResponseOnDemandEventList(p_list,
                                                                 *max_events,
                                                                 p_response);
            }

            (*oob_server.class->Release)(&oob_server);
        }
    }

    /* free the memory */
    if(p_request)
    {
        APIPseudoFree(p_request);
    }

    if(p_response)
    {
        APIPseudoFree(p_response);
    }

    if(p_filename)
    {
        APIPseudoFree(p_filename);
    }

    return(status);
}

/*******************************************************************************
 *
 *  Function Name : OOBSIResponseOnDemandGridInfo
 *  Description   : This function will process a response message from a TFTP
 *                : server and copy the data to the original request object.
 *
 *                : EI-GI
 *
 *  Parameters    : GENRE_SCH_GRID_EVENT *p_grid_event
 *                : UBYTE max_size
 *                : UBYTE *p_decoded
 *                : USHORT response_length
 *
 *  Changes       :
 *  Returns       : UBYTE  - number of events processed
 *
 ******************************************************************************/
static UBYTE OOBSIResponseOnDemandGridInfo(GENRE_SCH_GRID_EVENT *p_grid_event,
                                           UBYTE max_size,
                                           UBYTE max_events,
                                           UBYTE *p_decoded)
{
    USHORT bits_processed = 0;
    USHORT num_events_in_response;
    USHORT j = 0;
    UBYTE event_name_length;
    UBYTE useable_name_length;

    num_events_in_response = RetrieveByteFromSection(p_decoded, &bits_processed);

    while((j < max_events) && (j < num_events_in_response))
    {
        p_grid_event->event_id = RetrieveShortFromSection(p_decoded, &bits_processed);
        p_grid_event->event_start_day = RetrieveShortFromSection(p_decoded, &bits_processed);
        p_grid_event->event_start_time = BcdTimeToBinary(RetrieveThreeBytesFromSection(p_decoded, &bits_processed));
        p_grid_event->event_duration = BcdTimeToBinary(RetrieveThreeBytesFromSection(p_decoded, &bits_processed));
        p_grid_event->event_rating = RetrieveByteFromSection(p_decoded, &bits_processed);
        p_grid_event->event_genre = RetrieveByteFromSection(p_decoded, &bits_processed);
        p_grid_event->event_content = RetrieveByteFromSection(p_decoded, &bits_processed);

        event_name_length = RetrieveByteFromSection(p_decoded, &bits_processed);

        if(p_grid_event->event_name != NULL)
        {
            if(event_name_length > 0)
            {
                if(event_name_length >= max_size)
                {
                    useable_name_length = max_size - 1;
                }
                else
                {
                    useable_name_length = event_name_length;
                }

                memcpy(p_grid_event->event_name,
                       &p_decoded[bits_processed >> BITS_TO_BYTES],
                       useable_name_length);

                p_grid_event->event_name[useable_name_length] = STRING_TERMINATOR;
            }
            else
            {
                p_grid_event->event_name[0] = STRING_TERMINATOR;
            }
        }

        bits_processed += (event_name_length * BITS_IN_BYTE);

        j++;
        p_grid_event++;
    }

    return((UBYTE)j);
}

/*******************************************************************************
 *
 *  Function Name : OOBSIResponseOnDemandExtendedEventInfo
 *  Description   : This function will process a response message from a TFTP
 *                : server and copy the data to the original request object.
 *
 *                : EI-GE
 *
 *  Parameters    : UBYTE *event_description
 *                : UBYTE *p_decoded
 *
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
static void OOBSIResponseOnDemandExtendedEventInfo(EXTENDED_EVENT_INFO *p_event_info,
                                                   UBYTE *p_decoded)
{
    USHORT bits_processed = 0;
    UBYTE length;

    p_event_info->event_rating = RetrieveByteFromSection(p_decoded, &bits_processed);
    p_event_info->event_genre = RetrieveByteFromSection(p_decoded, &bits_processed);
    p_event_info->event_content = RetrieveByteFromSection(p_decoded, &bits_processed);

    length = RetrieveByteFromSection(p_decoded, &bits_processed);

    if(p_event_info->event_title != NULL)
    {
        if((p_event_info->event_title_length > 0) &&
           (length > 0))
        {
            memcpy(p_event_info->event_title,
                   &p_decoded[bits_processed >> BITS_TO_BYTES],
                   length);

            p_event_info->event_title[length] = STRING_TERMINATOR;
        }
        else
        {
            p_event_info->event_title[0] = STRING_TERMINATOR;
        }
    }

    bits_processed += (length * BITS_IN_BYTE);

    length = RetrieveByteFromSection(p_decoded, &bits_processed);

    if(p_event_info->event_synopsis != NULL)
    {
        if((p_event_info->event_synopsis_length > 0) &&
           (length > 0))
        {
            memcpy(p_event_info->event_synopsis,
                   &p_decoded[bits_processed >> BITS_TO_BYTES],
                   length);

            p_event_info->event_synopsis[length] = STRING_TERMINATOR;
        }
        else
        {
            p_event_info->event_synopsis[0] = STRING_TERMINATOR;
        }
    }

}

/*******************************************************************************
 *
 *  Function Name : OOBSIResponseOnDemandEventList
 *  Description   : This function will process a response message from a TFTP
 *                : server and copy the data to the original request object.
 *
 *                : EI-GL
 *
 *  Parameters    : GENRE_SCH_GRID_LIST *p_grid_list    - grid list to place
 *                :                                       response into
 *                : UBYTE max_events                    - max number of events to
 *                :                                       process from response
 *                : UBYTE *p_decoded                    - pointer to response
 *
 *  Changes       : p_fecm
 *  Returns       : UBYTE
 *
 ******************************************************************************/
static UBYTE OOBSIResponseOnDemandEventList(GENRE_SCH_GRID_LIST *p_grid_list,
                                            UBYTE max_events,
                                            UBYTE *p_decoded)
{
    USHORT bits_processed = 0;
    USHORT j = 0;
    UBYTE num_events_in_response;
    UBYTE event_name_length;

    num_events_in_response = RetrieveByteFromSection(p_decoded, &bits_processed);

    while((j < max_events) && (j < num_events_in_response))
    {
        p_grid_list->service_ref.original_network_id = RetrieveShortFromSection(p_decoded, &bits_processed);
        p_grid_list->service_ref.transport_stream_id = RetrieveShortFromSection(p_decoded, &bits_processed);
        p_grid_list->service_ref.service_id = RetrieveShortFromSection(p_decoded, &bits_processed);
        p_grid_list->event_id = RetrieveShortFromSection(p_decoded, &bits_processed);
        p_grid_list->event_start_day = RetrieveShortFromSection(p_decoded, &bits_processed);
        p_grid_list->event_start_time = BcdTimeToBinary(RetrieveThreeBytesFromSection(p_decoded, &bits_processed));
        p_grid_list->event_duration = BcdTimeToBinary(RetrieveThreeBytesFromSection(p_decoded, &bits_processed));
        p_grid_list->event_rating = RetrieveByteFromSection(p_decoded, &bits_processed);
        p_grid_list->event_genre = RetrieveByteFromSection(p_decoded, &bits_processed);
        p_grid_list->event_content = RetrieveByteFromSection(p_decoded, &bits_processed);

        event_name_length = RetrieveByteFromSection(p_decoded, &bits_processed);

        memcpy(p_grid_list->event_name,
               &p_decoded[bits_processed >> BITS_TO_BYTES],
               event_name_length);

        p_grid_list->event_name[event_name_length] = STRING_TERMINATOR;

        bits_processed += (event_name_length * BITS_IN_BYTE);

        j++;
        p_grid_list++;
    }

    return((UBYTE)j);
}

/*******************************************************************************
 *
 *  Function Name : FormatRequestGetGridInfo
 *  Description   : This function will format a request string for an on demand
 *                : SI request - 'GI' style.
 *
 *  Parameters    : UBYTE *p_filename
 *                : USHORT filename_len
 *                : GENRE_SCH_GRID_EVENT *grid_event
 *                : SERVICE_REF *service_ref
 *                : BOOLEAN present_following
 *  Changes       : p_filename
 *  Returns       : USHORT  - bytes written
 *
 ******************************************************************************/
static USHORT FormatRequestGetGridInfo(UBYTE *p_filename,
                                     USHORT filename_len,
                                     GENRE_SCH_GRID_EVENT *p_grid_event,
                                     SERVICE_REF *service_ref,
                                     BOOLEAN present_following)
{
    USHORT i = 0;

    if((filename_len >= (EI_GE_REQUEST_LEN)) &&
       (p_filename))
    {
        i = SerializeServiceRef(p_filename, service_ref);

        p_filename[i++] = MSB_ONLY(p_grid_event->event_start_day);
        p_filename[i++] = LSB_ONLY(p_grid_event->event_start_day);

        i += BinaryToBcdTime(p_grid_event->event_start_time, &p_filename[i]);

        i += SerializeLanguage(&p_filename[i]);

        p_filename[i++] = ((present_following == SI_PRESENT_EVENT)?0xFF:0xFE);
    }

    return(i);
}

/*******************************************************************************
 *
 *  Function Name : FormatRequestExtendedEventInfo
 *  Description   : This function will format a request string for an on demand
 *                : SI request - 'GE' style.
 *
 *  Parameters    : UBYTE *p_filename
 *                : USHORT filename_len
 *                : SERVICE_REF service_ref
 *                : USHORT event_id
 *  Changes       : p_filename
 *  Returns       : USHORT                      - bytes written
 *
 ******************************************************************************/
static USHORT FormatRequestExtendedEventInfo(UBYTE *p_filename,
                                             USHORT filename_len,
                                             SERVICE_REF *service_ref,
                                             USHORT event_id)
{
    USHORT i = 0;

    if((filename_len >= EI_GE_REQUEST_LEN) &&
       (p_filename))
    {
        i = SerializeServiceRef(p_filename, service_ref);

        p_filename[i++] = MSB_ONLY(event_id);
        p_filename[i++] = LSB_ONLY(event_id);

        i += SerializeLanguage(&p_filename[i]);

        p_filename[i++] = 0xFF;
    }

    return(i);
}

/*******************************************************************************
 *
 *  Function Name : FormatRequestFecm
 *  Description   : This function will format a request string for an on demand
 *                : FECM request - 'GF' style.
 *
 *  Parameters    : UBYTE *p_filename
 *                : USHORT filename_len
 *                : SERVICE_REF *service_ref
 *                : USHORT event_id
 *                : USHORT cas_id
 *                : UBYTE fecm_enumeration
 *
 *  Changes       : p_filename
 *  Returns       : USHORT
 *
 ******************************************************************************/
static USHORT FormatRequestFecm(UBYTE *p_filename,
                                USHORT filename_len,
                                SERVICE_REF *service_ref,
                                USHORT event_id,
                                USHORT cas_id,
                                UBYTE fecm_enumeration)
{
    USHORT i = 0;

    if((filename_len >= EI_GF_REQUEST_LEN) &&
       (p_filename))
    {
        i = SerializeServiceRef(p_filename, service_ref);

        p_filename[i++] = MSB_ONLY(event_id);
        p_filename[i++] = LSB_ONLY(event_id);

        p_filename[i++] = MSB_ONLY(cas_id);
        p_filename[i++] = LSB_ONLY(cas_id);

        p_filename[i++] = 0; /* not using fecm_enumeration just yet */
        p_filename[i++] = 0xFF;
    }

    return(i);
}

/*******************************************************************************
 *
 *  Function Name : FormatRequestEventList
 *  Description   : This function will format a request string for an on demand
 *                : event list request - 'GL' style.
 *
 *  Parameters    : UBYTE *p_filename               - destination buffer
 *                : USHORT filename_len             - size of destination buffer
 *                : UBYTE max_events                - number of events to return
 *                : USHORT flags                    - flags field, see below,
 *                : USHORT filter_bouquet_id        - location bouquet id
 *                : UBYTE filter_content            - content nibbles
 *                : NDS_TIME *loc_start_date_time   - time to start search at
 *                : SERVICE_REF *loc_service_ref    - service reference to start
 *                :                                   search at
 *                : UBYTE *p_loc_title              - title string to search for
 *                :                                   (NULL terminated)
 *      flags:
 *          lsb 0:  set indicates use of content nibble 2 in search
 *              1:  set if located event should be included in response
 *              2:  direction 0 = forwards from time, 1 = backwards from time
 *              3:  - reserved
 *              4:  - reserved
 *              5:  - reserved
 *              6:  - reserved
 *          msb 7:  - reserved
 *          lsb 0:  \_ sort type, 0 = sort by time, 1 = sort by A-Z
 *              1:  /             2,3 reserved for future use
 *              2:  - reserved
 *              3:  - reserved
 *              4:  - reserved
 *              5:  - reserved
 *              6:  - reserved
 *          msb 7:  - reserved
 *
 *  Changes       : p_filename
 *  Returns       : USHORT  - length of formatted request
 *
 ******************************************************************************/
static USHORT FormatRequestEventList(UBYTE *p_filename,
                                     USHORT filename_len,
                                     UBYTE max_events,
                                     USHORT flags,
                                     USHORT filter_bouquet_id,
                                     UBYTE filter_content,
                                     NDS_TIME *loc_start_date_time,
                                     SERVICE_REF *loc_service_ref,
                                     UBYTE *p_loc_title)
{
    USHORT i = 0;
    UBYTE title_len;

    if((filename_len >= EI_GL_REQUEST_LEN) &&
       (p_filename))
    {
        p_filename[i++] = (MS_1_BITS_OF_BYTE |
                           ((max_events & LOWER_5_BITS) << 2) |
                           (MSB_ONLY(flags) & LOWER_2_BITS));

        p_filename[i++] = (MS_5_BITS_OF_BYTE |
                           (LSB_ONLY(flags) & LOWER_3_BITS));

        i += SerializeLanguage(&p_filename[i]);

        p_filename[i++] = MSB_ONLY(filter_bouquet_id);
        p_filename[i++] = LSB_ONLY(filter_bouquet_id);
        p_filename[i++] = filter_content;
        p_filename[i++] = MSB_ONLY(loc_start_date_time->mjd);
        p_filename[i++] = LSB_ONLY(loc_start_date_time->mjd);

        i += BinaryToBcdTime(loc_start_date_time->mutc, &p_filename[i]);

        i += SerializeServiceRef(&p_filename[i], loc_service_ref);

        title_len = (UBYTE)strlen((char*)p_loc_title) + 1;

        p_filename[i++] = title_len;

        memcpy(&p_filename[i], p_loc_title, title_len);

        i += title_len;

        while(i%BASIC_LENGTH_SIZE_MIULTIPLIER)
        {
            p_filename[i++] = 0xFF;
        }
    }

    return(i);
}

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
 *  Function Name : SerializeLanguage
 *  Description   : This function will write the preffered SI language to a
 *                : stream in network byte order (msb first).  The language is
 *                : retrieved from "apisienq.c" preferred_storage
 *
 *  Parameters    : UBYTE *p_filename   - stream to write to
 *
 *  Changes       : p_filename
 *  Returns       : USHORT              - bytes written
 *
 ******************************************************************************/
static USHORT SerializeLanguage(UBYTE *p_filename)
{
    USHORT i = 0;
    /* prefered language set in "apisienq.c" */
    p_filename[i++] = (UBYTE)((preferred_storage.language & 0x00FF0000 )>> BITS_IN_SHORT);
    p_filename[i++] = (UBYTE)((preferred_storage.language & 0x0000FF00 )>> BITS_IN_BYTE);
    p_filename[i++] = (UBYTE) (preferred_storage.language & 0x000000FF);

    return(i);
}

/*******************************************************************************
 *
 *  Function Name : BinaryToBcdTime
 *  Description   : This function copnverts from a time stamp (seconds since
 *                : midnight) to a BCD version of this. for example 39900
 *                : [actual time 11:05:00] = returns 0x110500.
 *
 *  Parameters    : ULONG time
 *                : UBYTE *p_outfile
 *  Changes       : p_outfile
 *  Returns       : USHORT
 *
 ******************************************************************************/
USHORT BinaryToBcdTime(ULONG binary_time, UBYTE *p_outfile)
{
    USHORT i = 0;

    /* hours */
    p_outfile[i]    = (UBYTE)(((binary_time / BCD_HOURS) / 10) << BITS_IN_BCD);
    p_outfile[i++] |= (UBYTE)((binary_time/BCD_HOURS) % 10);
    /* minutes */
    p_outfile[i]    = (UBYTE)((((binary_time % BCD_HOURS) / BCD_MIN) / 10) << BITS_IN_BCD);
    p_outfile[i++] |= (UBYTE)(((binary_time % BCD_HOURS) / BCD_MIN) % 10);
    /* seconds */
    p_outfile[i]    = (UBYTE)(((binary_time % BCD_MIN) / 10) << BITS_IN_BCD);
    p_outfile[i++] |= (UBYTE)((binary_time % BCD_MIN) % 10);

    return(i);
}

/*******************************************************************************
 *
 *  Function Name : GetOnDemandFecm
 *  Description   : This function will perform an OOB On-Demand FECM request
 *                : and if successfull will format the response as a section
 *                : and push it into the SI database for later use
 *
 *  Parameters    : TID_EXTENSIONS *tid_extensions
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
void GetOnDemandFecm(TID_EXTENSIONS *tid_extensions)
{
    TAG fecm_tag = NULL;
    UBYTE *p_fecm_data = NULL;
    SERVICE_REF service_ref;
    CA_ATTRIBUTE attr;

    /*
     * the tid_extensions sent from CASM are not actually the
     * classic triplet, they are formatted such that...
     *
     * table_id_extensions.extension_1 == event_id
     * table_id_extensions.extension_2 == service_id
     * table_id_extensions.extension_3 == original_network_id
     */
    service_ref.service_id = tid_extensions->table_id_extension_2;
    service_ref.original_network_id = tid_extensions->table_id_extension_3;
    service_ref.transport_stream_id = 0;

    /* get the ts-id as this is not sent by CASM */
    if(GetTsidFromSdt(&service_ref) == OK)
    {
        if(CMIMemoryRequest(&fecm_tag, 0, MAX_ON_DEMAND_SI_RESPONSE_SIZE) == OK)
        {
            if(CMIMemoryLock(fecm_tag, (void**)&p_fecm_data) == OK)
            {
                USHORT payload_length = MAX_ON_DEMAND_SI_RESPONSE_SIZE;

                CA_GetAttribute(CA_CA_SYSTEM_ID, &attr);    /* Shouldn't fail */
                if(OOBSIRequestOnDemandFecm(&service_ref,
                                            tid_extensions->table_id_extension_1,
                                            attr.ca_system_id,
                                            0,
                                            p_fecm_data,
                                            &payload_length) == OK)
                {
                    DBM_PL_ADD_SUPPLEMENTARY_SECTION pld;
                    UBYTE *section_data;
                    
                    /*CQ 882883 - separating the section memory pool from the existing section memory pool*/
                    /*
                     * COREGetSectionBuffer should not be called. added this error as
                     * this code is not used. In future if this function is used, 
                     * the call to CoreGetSectionBuffer has to be replaced with 
                     * call to GetSupplementarySectionBuffer".
                     */
                    #error "COREGetSectionBuffer should not be called in GetOnDemandFecm()"
                    /* format the section */
                    if((p_fecm_data != NULL) &&
                       (COREGetSectionBuffer((payload_length +
                                              FECM_SECTION_OVERHEAD),
                                             &section_data,
                                             &pld.section) == OK))
                    {
                        DBM_PL_SYNC_RETURN ret_pl;
                        ULONG ret_ev;
                        USHORT i = 0;
                        USHORT section_length;

                        if(f_fecm_version_number == MAX_VERSION_NUMBER)
                        {
                            f_fecm_version_number = 0;
                        }
                        else
                        {
                            f_fecm_version_number++;
                        }

                        section_length = payload_length +
                                         FECM_SECTION_OVERHEAD +
                                         LEN_CRC -
                                         LEN_SEC_START;

                        section_data[i++] = FIRST_FECM_TABLE_ID;
                        section_data[i++] = SI_UPPER_NIBBLE_MASK |
                                            (MSB_ONLY(section_length) &
                                             SI_LOWER_NIBBLE_MASK);
                        section_data[i++] = LSB_ONLY(section_length);
                        /* evenbt id */
                        section_data[i++] = MSB_ONLY(tid_extensions->table_id_extension_1);
                        section_data[i++] = LSB_ONLY(tid_extensions->table_id_extension_1);
                        /* version number & current_next indicator */
                        section_data[i++] = (UBYTE)(0xC0 |
                                                    f_fecm_version_number << 1 |
                                                    0x01);
                        /* section number */
                        section_data[i++] = 0;
                        /* last section number */
                        section_data[i++] = 0;
                        /* service_id */
                        section_data[i++] = MSB_ONLY(service_ref.service_id);
                        section_data[i++] = LSB_ONLY(service_ref.service_id);
                        /* original_network_id */
                        section_data[i++] = MSB_ONLY(service_ref.original_network_id);
                        section_data[i++] = LSB_ONLY(service_ref.original_network_id);

                        /* outer loop length */
                        section_data[i++] = SI_UPPER_NIBBLE_MASK |
                                            (MSB_ONLY(FECM_OUTER_LOOP_DESCRIPTOR_LEN +\
                                                      DESCRIPTOR_HEADER_LENGTH) &
                                             SI_LOWER_NIBBLE_MASK);
                        section_data[i++] = LSB_ONLY(FECM_OUTER_LOOP_DESCRIPTOR_LEN +\
                                                     DESCRIPTOR_HEADER_LENGTH);
                        /* outer loop single descriptor */
                        section_data[i++] = FECM_OUTER_LOOP_DESCRIPTOR_TAG;
                        section_data[i++] = FECM_OUTER_LOOP_DESCRIPTOR_LEN;
                        section_data[i++] = MSB_ONLY(attr.ca_system_id);
                        section_data[i++] = LSB_ONLY(attr.ca_system_id);
                        section_data[i++] = MSB_ONLY(attr.ca_system_id);
                        section_data[i++] = LSB_ONLY(attr.ca_system_id);

                        /* main loop header/preamble */
                        section_data[i++] = MSB_ONLY(attr.ca_system_id);
                        section_data[i++] = LSB_ONLY(attr.ca_system_id);
                        section_data[i++] = SI_UPPER_NIBBLE_MASK |
                                            SI_LOWER_NIBBLE_MASK;
                        section_data[i++] = SI_UPPER_NIBBLE_MASK |
                                            SI_LOWER_NIBBLE_MASK;
                        /* inner loop length */
                        section_data[i++] = SI_UPPER_NIBBLE_MASK |
                                            (MSB_ONLY(payload_length +\
                                                      DESCRIPTOR_HEADER_LENGTH) &
                                             SI_LOWER_NIBBLE_MASK);
                        section_data[i++] = LSB_ONLY(payload_length +\
                                                     DESCRIPTOR_HEADER_LENGTH);
                        /* inner loop payload descriptor */
                        section_data[i++] = FECM_INNER_LOOP_DESCRIPTOR_TAG;
                        section_data[i++] = LSB_ONLY(payload_length);
                        memcpy(&section_data[i], p_fecm_data, payload_length);

                        /*
                         * we don't actually care about the return status of
                         * the event, but this insersion must be complete
                         * before CASM is allowed to continue.
                         */
                        OSQEasyPostSync(&pld,
                                        sizeof(pld),
                                        DBM_EV_QUEUE,
                                        OSGetTaskID(),
                                        DBM_TASK,
                                        DBM_EV_ADD_SUPPLEMENTARY_SECTION,
                                        &ret_ev,
                                        &ret_pl,
                                        sizeof(ret_pl));
                    }
                }
            }

            /*
             * we can get rid of the fecm data now as it
             * has hopefuly been placed in section memory
             */
            CMIMemoryRelease(&fecm_tag);
        }
    }
}

