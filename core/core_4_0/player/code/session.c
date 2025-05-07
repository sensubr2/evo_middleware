/*****************************************************************************
*  Copyright (c) 1996-1999  : NDS Ltd.
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  VOD over IP
*  Task/Module Name    :  PLAYER
*  File Name           :  Session.c
*  Author              :  Felix J
*  Originated          :  April 29, 2006
*
*  Description         :  VOD Session
*                         All processes which are invloved with VOD session
*                         creation are handled here.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*  $Revision:   1.1  $$Author:   natarajanb  $$Date:   Aug 14 2007 13:39:56  $
*
******************************************************************************/
/* Standard includes */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#include "type.h"

/* General includes */
#include "xtvtypes.h"
#include "xt_t048.h"
#include "ucos.h"

/* HDI includes */
#include "hditype.h"
#include "hdidemux.h"
#include "hdiipstr.h"
#include "hdivideo.h"
#include "hdiaudio.h"
#include "hdiscart.h"

/* API includes */
#include "apitype.h"
#include "apievent.h"
#include "apisvm.h"
#include "apicagen.h"
#include "apiplay.h"
#include "api_cmm.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apixdbg.h"

/* Intermodule includes */
#include "svmevent.h"
#include "coretask.h"
#include "play.h"
#include "plevent.h"
#include "v_ip.h"
#include "pfm.h"
#include "bb_if.h"
#include "coredbg.h"
#include "dvb.h"
#include "ca_core.h"
#include "socket.h"
#include "provmgr.h"

#ifdef OCT_USED
#include "oct_nq.h"
#endif /* OCT_USED */

#include "ofs.h"
#include "vcal.h"

#define MAX_MD_BLOB_LENGTH      (256)
#define MAX_TICKET_BLOB_LENGTH  (200)
#define MAX_TICKET_FECM_LENGTH  (188)
#define PAS_INFO_LENGTH         (6)
#define PAS_CONFIG_PARAM_LENGTH (2)
#define MD_RECEPTION_TIMEOUT    (5 * 100)

#define MB                      (1024 * 1024)
#define STATUS_MD_ERR_FAIL_TO_GET_METADATA  (0x08)

UBYTE md_reception_status = NOT_OK;

static void CreateTicketDescriptorBlob(UBYTE *ticket_blob_in, LONG *ticket_blob_in_len, UBYTE *fecm, USHORT fecm_len);

static void SplitULONGIntoBytes(UBYTE *bytes_proc, char *bts, ULONG val);
static void SplitUSHORTIntoBytes(UBYTE *bytes_proc, UBYTE *bts, USHORT val);

static void CreateMDDescriptorBlob(UBYTE *md_blob,
                                   UBYTE *md_blob_len,
                                   USHORT ticket_len,
                                   UBYTE *ticket_blob,
                                   ULONG pas_ip_addr,
                                   USHORT pas_port,
                                   ULONG pas_timeout,
                                   ULONG pas_retries,
                                   UBYTE *asset_id,
                                   UBYTE asset_id_len);

extern STATUS GetPlayListFromSRM(UBYTE *ticket_blob,
                                 UBYTE ticket_blob_len,
                                 UBYTE *asset_id,
                                 USHORT asset_id_len,
                                 BOOLEAN use_ichannel,
                                 MEMORY_TAG *playlist_tag,
                                 ULONG *playlist_len,
                                 USHORT *player_error_code,
                                 UBYTE *extended_error_info);

extern void ReportDiagnosticParameter(DIAGNOSTIC_TYPE diag_type, void *parameter);
STATUS CreateSession(PLAYER_SESSION_PARAMS *session_info,
                     USHORT *player_error_code,
                     UBYTE *extended_error_info);
STATUS DestroySession(ULONG session_configuration);

/*******************************************************************************
 *
 *  Function Name : CreateSession
 *  Description   : Creates the VOD session by communicating with the various
 *                  head-end components like SRM, PAS, iChannel etc. depending
 *                  upon the setting up of the various usage flags.
 *
 *  Parameters    : client_handle - VOD client handle
 *                  session_info  - Information for session creation like FECM,
 *                                  ASSET_ID, PLAYLIST buffer etc.
 *                  playlist      - If SRM is used, then the playlist is returned
 *                                  via this buffer.
 *                  player_error_code - Player Error Code on return - if any.
 *                  extended_error_info - Extended Error information on return.
 *
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS CreateSession(PLAYER_SESSION_PARAMS *session_info,
                     USHORT *player_error_code,
                     UBYTE *extended_error_info)
{
    STATUS status = NOT_OK;
    PFHOSTENT host_entry = NULL;
    UBYTE  md_blob[MAX_MD_BLOB_LENGTH] = {0},
           ticket_blob_in[MAX_TICKET_BLOB_LENGTH] = {0},
           ticket_blob[MAX_TICKET_BLOB_LENGTH] = {0},
           md_blob_len = 0,
           err = 0;
    LONG ticket_blob_in_len = 0;
    USHORT ticket_blob_len = 0;
    USHORT ticket_status = NOT_OK;
    UBYTE indx=0, size = 1;
    UBYTE last_used_ins =0xFF;
#ifdef OCT_USED
    OCT_SERVER_STATE xtvfs_server_status;
#endif
    PRIV_PROV_SERVER_INFO_LIST server_info_list;
    PRIV_PROV_SERVER_INFO  server_info;

    PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CreateSession", "SessionConfigParams: TICKET = %s SRM = %s PAS = %s iChannel = %s",
                            ((session_info->session_configuration & TICKET_USAGE_FLAG) ? "USED" : "NOT USED"),
                            ((session_info->session_configuration & SRM_USAGE_FLAG) ? "USED" : "NOT USED"),
                            ((session_info->session_configuration & PAS_USAGE_FLAG) ? "USED" : "NOT USED"),
                            ((session_info->session_configuration & ICHANNEL_USAGE_FLAG) ? "USED" : "NOT USED")));

    /* Create ticket if mentioned in the FLAGS */
    if(session_info->session_configuration & TICKET_USAGE_FLAG)
    {
        /* Prepare ticket by passing FECM */
        CreateTicketDescriptorBlob(ticket_blob_in,
                                   &ticket_blob_in_len,
                                   session_info->fecm,
                                   session_info->fecm_len);

        /* Generate the TICKET - Blocking call */
        ticket_status = CA_PrepareTicket(0 /* Always 0 */,
                                         ticket_blob_in,
                                         ticket_blob_in_len,
                                         (UBYTE *)ticket_blob,
                                         &ticket_blob_len,
                                         1 /* blocking call */);

        /* Generate the TICKET - Blocking call */
        if(OK == ticket_status)
        {
            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CreateSession", "__________CA_PrepareTicket returned %d____SUCCESS_________", ticket_status));
            status = OK;
        }
        else
        {
            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CreateSession", "____CA_PrepareTicket returned %d____FAILURE___ - Either Asset not purchased or Card problem ", ticket_status));
            *player_error_code = IP_PLAYER_TICKET_CREATION_ERROR;
            *extended_error_info = NOT_OK;
            status = NOT_OK;
        }
    }

    if(OK == status)
    {
        if(session_info->session_configuration & PAS_USAGE_FLAG)
        {
            /* PAS IP & PORT from OCT */
            server_info_list.oct_server_info = &server_info;
            server_info_list.index = indx;
            server_info_list.size = size;

#ifdef OCT_USED
            status = GetOCTServerInformation(PRIV_XTV_SERVER_INFO , &server_info_list, &last_used_ins);
#else
            status = GetProvisionInformation(PRIV_XTV_SERVER_INFO, &server_info_list, TRUE);
#endif /* OCT_USED */

            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CreateSession","PRIV_XTV_SERVER_INFO status= %d ", status));

#ifdef OCT_USED
            if(status == OK)
            {
                DVBSI_UpdateActiveServerInstance(last_used_ins, PASFE_SERVER_PROTOCOL);
            }
            else
            {
                *player_error_code = IP_PLAYER_PAS_INFO_UNAVAILABLE;
                *extended_error_info = NOT_OK;
            }
#endif
            host_entry = gethostbyname((PFCHAR) server_info.server);

            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CreateSession", "Server = %s , Port = %s", server_info.server,server_info.port));

            if(host_entry)
            {
                PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CreateSession", "IP = 0x%X Port = %d",

                ntohl(host_entry->ip_addr.s_un.s_addr), (USHORT) atoi((char *)server_info.port)));

                CreateMDDescriptorBlob(md_blob,
                                       &md_blob_len,
                                       ticket_blob_len,
                                       ticket_blob,
                                       ntohl(host_entry->ip_addr.s_un.s_addr),
                                       (USHORT) atoi((char *)server_info.port),
                                       server_info.timeout,
                                       server_info.retries,
                                       session_info->assetID,
                                       session_info->assetID_len);

                status = CA_MDReceptionStart( 0, md_blob, md_blob_len);
            }
            else
            {
                *player_error_code = IP_PLAYER_PAS_NAME_RESOLUTION_FAILED;
                *extended_error_info = NOT_OK;
                PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CreateSession"," gethostbyname FAILED!!!"));
                status = NOT_OK;
            }

            if(OK == status)
            {
                /* Wait for MD reception - Need to fill in the timeout for MD reception */

                PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CreateSession", "Waiting before MD sem"));

                OSSemPend(ticket_md_sync_sem, 0, &err);

                if(OK == md_reception_status)
                {
                    PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CreateSession", "Verifier Meta data reception successful"));
                    status = OK;
#ifdef OCT_USED
                    DVBSI_UpdateServerAccessInfo(PASFE_SERVER_PROTOCOL, OCT_SERVER_ACCESS_TIME, NULL, NULL);
                    xtvfs_server_status = OCT_SERVER_OK;
                    DVBSI_UpdateServerAccessInfo(PASFE_SERVER_PROTOCOL, OCT_SERVER_STATUS, (void *)&xtvfs_server_status, NULL);
#endif
                }
                else
                {
                    PLAYER_MSG((CORE_SEVERITY_CAUTION, INS_FILE_LINE,"CreateSession", "ERROR !! Verifier Meta data reception ErrorCode - %d", md_reception_status));
                    *player_error_code = IP_PLAYER_PAS_ERROR;
                    *extended_error_info = md_reception_status;

                    /* CQ 798801 : If there was some problem in CA_MDReceptionStart(), we need to call this to close the session with verifier.*/
                    /* CA_MDReceptionStart() can fail when SRM goes down */
                    status = CA_MDReceptionEnd(0);

                    PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CreateSession", "CA_MDReceptionEnd() = %d", status));
                    status = NOT_OK;

                    if(md_reception_status == STATUS_MD_ERR_FAIL_TO_GET_METADATA)
                    {
                        *player_error_code = IP_PLAYER_FAILED_TO_GET_METADATA;
#ifdef OCT_USED
                        xtvfs_server_status = OCT_SERVER_DOWN;
                        DVBSI_UpdateServerAccessInfo(PASFE_SERVER_PROTOCOL, OCT_SERVER_STATUS, (void *)&xtvfs_server_status, NULL);
#endif
                    }
                }

            }
        }
    }
#ifdef SRM_USED
    if(OK == status)
    {
        if(session_info->session_configuration & SRM_USAGE_FLAG)
        {
            status = GetPlayListFromSRM(ticket_blob,
                                        ticket_blob_len,
                                        session_info->assetID,
                                        session_info->assetID_len,
                                        ((session_info->session_configuration & ICHANNEL_USAGE_FLAG) ? TRUE : FALSE),
                                        session_info->playlist_buffer_tag,
                                        &(session_info->playlist_buff_size),
                                        player_error_code,
                                        extended_error_info
                                        );
            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CreateSession", "GetPlayListFromSRM: status=%d File_sz=%d", status, (session_info->playlist_buff_size)));

        }
    }
#endif

    /* ULive01725143 */
    if((NOT_OK == status) && (TRUE == IsPASError(*player_error_code)))
    {
        PlayerReportLastErrorToDiag(*player_error_code);
    }
    
    PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CreateSession","status = %d", status));
    return status;
}

/*******************************************************************************
 *
 *  Function Name : DestroySession
 *  Description   : Destroys the VOD session by sending messages to verifier & other vod componenets
 *
 *  Parameters    :  ULONG session_configuration

 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS DestroySession(ULONG session_configuration)
{

    PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CreateSession","SessionConfigParams: TICKET = %s SRM = %s PAS = %s iChannel = %s",
                            ((session_configuration & TICKET_USAGE_FLAG) ? "USED" : "NOT USED"),
                            ((session_configuration & SRM_USAGE_FLAG) ? "USED" : "NOT USED"),
                            ((session_configuration & PAS_USAGE_FLAG) ? "USED" : "NOT USED"),
                            ((session_configuration & ICHANNEL_USAGE_FLAG) ? "USED" : "NOT USED")));

    if(session_configuration & PAS_USAGE_FLAG)
    {
        CA_MDReceptionEnd(0);
    }

    return OK;
}


/*******************************************************************************
 *  Function Name : CreateMDDescriptorBlob
 *  Description   : Frames the metadata descriptor blob & posts the same to
 *                  verifier for MD reception.
 *
 *  Parameters    : Input: USHORT ticket_len,
 *                         UBYTE *ticket_blob,
 *                         ULONG pas_ip_addr,
 *                         USHORT pas_port,
 *                         ULONG pas_timeout,
 *                         ULONG pas_retries,
 *                         UBYTE *asset_id,
 *                         UBYTE asset_id_len
 *                  Output: UBYTE *md_blob,
 *                          UBYTE *md_blob_len
 *  Returns       : None
 ******************************************************************************/
static void CreateMDDescriptorBlob(UBYTE *md_blob,
                                   UBYTE *md_blob_len,
                                   USHORT ticket_len,
                                   UBYTE *ticket_blob,
                                   ULONG pas_ip_addr,
                                   USHORT pas_port,
                                   ULONG pas_timeout,
                                   ULONG pas_retries,
                                   UBYTE *asset_id,
                                   UBYTE asset_id_len)
{
    UBYTE bytes_proc = 0;
    UBYTE pas_info_len = PAS_INFO_LENGTH; /* PAS IP address & PAS port */
    UBYTE config_param_len = PAS_CONFIG_PARAM_LENGTH; /* PAS timeout & retries each converted to 1 byte*/

    md_blob[bytes_proc++] = NDS_TICKET_BLOB_TAG;

    /* Ticket Length */
    SplitUSHORTIntoBytes(&bytes_proc, &md_blob[bytes_proc], ticket_len);

    if(ticket_blob)
    {
        memcpy(&md_blob[bytes_proc], ticket_blob, ticket_len);
        bytes_proc += ticket_len;
    }

    /* Copy PAS Information */
    md_blob[bytes_proc++] = NDS_PAS_CONNECTION_INFO_TAG;
    SplitUSHORTIntoBytes(&bytes_proc, &md_blob[bytes_proc], pas_info_len);
    SplitULONGIntoBytes(&bytes_proc, (char *)&md_blob[bytes_proc], pas_ip_addr);
    SplitUSHORTIntoBytes(&bytes_proc, &md_blob[bytes_proc], pas_port);

    /* Copy Config Parameters */
    md_blob[bytes_proc++] = NDS_CONFIG_PARAMETERS_TAG;
    SplitUSHORTIntoBytes(&bytes_proc, &md_blob[bytes_proc], config_param_len);
    md_blob[bytes_proc++] = (UBYTE) (pas_timeout & 0x000000FF);
    md_blob[bytes_proc++] = (UBYTE) (pas_retries & 0x000000FF);

    /* Copy ASSETID Information */
    md_blob[bytes_proc++] = NDS_ASSET_ID_STRING_TAG;
    SplitUSHORTIntoBytes(&bytes_proc, &md_blob[bytes_proc], asset_id_len);

    if(asset_id)
    {
        memcpy(&md_blob[bytes_proc], asset_id, asset_id_len);
        bytes_proc += asset_id_len;
    }

    /* Copy the md_blob_len as output */
    *md_blob_len = bytes_proc;
}

/*******************************************************************************
 *  Function Name : CreateTicketDescriptorBlob
 *  Description   : Frames the ticket descriptor blob using FECM.
 *
 *  Parameters    : Input: UBYTE *fecm,
 *                         USHORT fecm_len
 *                  Output: UBYTE *ticket_blob_in,
 *                          LONG *ticket_blob_in_len,
 *  Returns       : None
 ******************************************************************************/
static void CreateTicketDescriptorBlob(UBYTE *ticket_blob_in,
                                       LONG *ticket_blob_in_len,
                                       UBYTE *fecm,
                                       USHORT fecm_len)
{
    UBYTE bytes_proc = 0;

    ticket_blob_in[bytes_proc++] = NDS_FECM_BLOB_TAG;

    /* Store the FECM length in BLOB */
    SplitUSHORTIntoBytes(&bytes_proc, &ticket_blob_in[bytes_proc], fecm_len);

    /* Copy the FECM */
    if(fecm)
    {
        memcpy(&ticket_blob_in[bytes_proc], fecm, fecm_len);
    }

    *ticket_blob_in_len = (bytes_proc + fecm_len);
}

/*******************************************************************************
 *  Function Name : SplitUSHORTIntoBytes
 *  Description   : Splits the given USHORT into Bytes
 *
 *  Parameters    : I/O: UBYTE *bytes_proc,
 *                  I/O: UBYTE *bts,
 *                  Input: USHORT val
 *  Returns       : None
 ******************************************************************************/
static void SplitUSHORTIntoBytes (UBYTE *bytes_proc, UBYTE *bts, USHORT val)
{
    bts[0] = (val & 0xFF00) >> 8;
    bts[1] = (val & 0x00FF);
    *bytes_proc += 2;
}

/*******************************************************************************
 *  Function Name : SplitULONGIntoBytes
 *  Description   : Splits the given ULONG into Bytes
 *
 *  Parameters    : I/O: UBYTE *bytes_proc,
 *                  I/O: UBYTE *bts,
 *                  Input: ULONG val
 *  Returns       : None
 ******************************************************************************/
static void SplitULONGIntoBytes (UBYTE *bytes_proc, char *bts, ULONG val)
{
    bts[0] = (UBYTE) ((val & 0xFF000000) >> 24);
    bts[1] = (UBYTE) ((val & 0x00FF0000) >> 16);
    bts[2] = (UBYTE) ((val & 0x0000FF00) >> 8);
    bts[3] = (UBYTE)  (val & 0x000000FF) ;
    *bytes_proc += 4;
}

/*******************************************************************************
 *  Function Name : CORE_MDStatus
 *  Description   : Called by verifier to indicate success or failure for
 *                  MD reception
 *
 *  Parameters    : Input: ULONG x_connection,
 *                  Input: int status
 *  Returns       : OK
 ******************************************************************************/
USHORT CORE_MDStatus(ULONG x_connection, int status)
{
    /* Update the MD Reception Status */
    md_reception_status = status;

    OSSemPost(ticket_md_sync_sem);

    PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CORE_MDStatus", "XConn = %d Status = %d", x_connection, status));

    return OK;
}

/*******************************************************************************
 *  Function Name : CORE_ResponseToPrepareTicket
 *  Description   : Called by verifier to indicate success or failure for
 *                  Ticket creation
 *
 *  Parameters    : Input: ULONG ticket_handle,
 *                         UBYTE *response_blob_descriptors,
 *                         int *response_blob_descriptors_length
 *  Returns       : OK
 ******************************************************************************/
USHORT CORE_ResponseToPrepareTicket (ULONG ticket_handle,
                                     UBYTE *response_blob_descriptors,
                                     int *response_blob_descriptors_length)
{
    /* Verifier CB for generating ticket - We use blocking call - So no CB needed for now */

    PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CORE_ResponseToPrepareTicket", "ticket_handle = %d", ticket_handle));

    return OK;
}


