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
*  Project Name        : Core 4.0
*  Task/Module Name    : OOB Client(OIGC)
*  File Name           : oigint.h
*  Author              : Sharda B.
*  Originated          :
*
*  Description         : This header defines the OIG specific data structures and
*                        interfaces internal to the OOB module.
*
******************************************************************************
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/

#ifndef _OIGINT_INCLUDE_H
#define _OIGINT_INCLUDE_H


#define OIG_MAX_SERV_STR_LEN                        (128) /* Length of the OIG server name str */

/* basic request/response sizes */
#define OIG_BASIC_HEADER_LEN                            (5)
#define OIG_BASIC_LENGTH_SIZE_MIULTIPLIER               (3)
#define OOB_REQUEST_SEPERATOR                           ("/")


/*CLASS AND METHOD for Getting Config File */
#define OIG_CI_CLASS                                    ("CI")
#define OIG_CI_GD_METHOD                                ("GD")
#define OIG_CI_GD_REQUEST_LEN                           (5 * OIG_BASIC_LENGTH_SIZE_MIULTIPLIER)

/* class methods */
#define OIG_PI_CLASS                                    ("PI")
#define OIG_PI_IA_METHOD                                ("IA")
#define OIG_PI_IA_REQ_LEN                               (1 * OIG_BASIC_LENGTH_SIZE_MIULTIPLIER)
/********************************************************************************************/
/* EI class                                                                                 */
/********************************************************************************************/
#define OIG_EI_CLASS                                    ("EI")          /* EIT_SC requests */

/* methods - name/request size/response size */
#define OIG_EI_GI_METHOD                                ("GI")/* getGridInfo() */
#define OIG_EI_GI_REQUEST_LEN                           (5 * OIG_BASIC_LENGTH_SIZE_MIULTIPLIER)
#define OIG_EI_GI_RESPONSE_LEN                          (MAX_ON_DEMAND_SI_RESPONSE_SIZE)

#define OIG_EI_IX_METHOD                                ("IX")/* getGridInfoEx() */
#define OIG_EI_IX_REQ_FIXED_PART_LEN                    (6) /* In terms of OIG_BASIC_LENGTH_SIZE_MIULTIPLIER */

                                                        /* Derived as Fixed part in the request is 17 bytes hence (6*3)
                                                           each service ref is 6 bytes so total length is (no.of services * 2 * 3)
                                                           And the request structure should be aligned to 3 byte boundary hence we
                                                           use OIG_BASIC_LENGTH_SIZE_MIULTIPLIER as 3bytes(24 bits).
                                                           Please refer OIG interface doc for more info */
#define OIG_EI_IX_REQUEST_LEN                           (((OIG_EI_IX_REQ_FIXED_PART_LEN)  \
                                                        + ((OOB_MAX_GRID_SERVICES) * 2)) \
                                                        * OIG_BASIC_LENGTH_SIZE_MIULTIPLIER) /*AT LEAST*/

#define OIG_EI_IX_RESPONSE_LEN                          (MAX_ON_DEMAND_SI_RESPONSE_SIZE)

#define OIG_EI_GE_METHOD                                ("GE")/* getExtendedEventInfo() */
#define OIG_EI_GE_REQUEST_LEN                           (5 * OIG_BASIC_LENGTH_SIZE_MIULTIPLIER)
#define OIG_EI_GE_RESPONSE_LEN                          (MAX_ON_DEMAND_SI_RESPONSE_SIZE)

#define OIG_EI_EX_METHOD                                ("EX")/* getExtendedEventInfoEx() */
#define OIG_EI_EX_REQUEST_LEN                           (7 * OIG_BASIC_LENGTH_SIZE_MIULTIPLIER) /*AT LEAST*/
#define OIG_EI_EX_RESPONSE_LEN                          (MAX_ON_DEMAND_SI_RESPONSE_SIZE)

#define OIG_EI_GF_METHOD                                ("GF")/* getFECM() */
#define OIG_EI_GF_REQUEST_LEN                           (4 * OIG_BASIC_LENGTH_SIZE_MIULTIPLIER)
#define OIG_EI_GF_RESPONSE_LEN                          (MAX_ON_DEMAND_SI_RESPONSE_SIZE)

#define OIG_EI_GX_METHOD                                ("GX")/* getFECMEx() */
#define OIG_EI_GX_REQUEST_LEN                           (4 * OIG_BASIC_LENGTH_SIZE_MIULTIPLIER)
#define OIG_EI_GX_RESPONSE_LEN                          (MAX_ON_DEMAND_SI_RESPONSE_SIZE)
#define OIG_EI_GL_METHOD                                ("GL")/* getEventList() */
#define OIG_EI_GL_REQUEST_LEN                           (7 * OIG_BASIC_LENGTH_SIZE_MIULTIPLIER)/* AT LEAST!!*/
#define OIG_EI_GL_RESPONSE_LEN                          (MAX_ON_DEMAND_SI_RESPONSE_SIZE)

#define OIG_EI_GS_METHOD                                ("GS")/* getSeries() */
#define OIG_EI_GS_REQUEST_LEN                           (4 * OIG_BASIC_LENGTH_SIZE_MIULTIPLIER)/* AT LEAST!!*/
#define OIG_EI_GS_RESPONSE_LEN                          (MAX_ON_DEMAND_SI_RESPONSE_SIZE)

#define OIG_EI_SE_METHOD                                ("SE")/* getSeriesEvents() */
#define OIG_EI_SE_REQUEST_LEN                           (6 * OIG_BASIC_LENGTH_SIZE_MIULTIPLIER)
#define OIG_EI_SE_RESPONSE_LEN                          (MAX_ON_DEMAND_SI_RESPONSE_SIZE)

#define OIG_EI_GM_METHOD                                ("GM")/* getGroupMembers() */
#define OIG_EI_GM_REQUEST_LEN                           (11 * OIG_BASIC_LENGTH_SIZE_MIULTIPLIER)
#define OIG_EI_GM_RESPONSE_LEN                          (MAX_ON_DEMAND_SI_RESPONSE_SIZE)

#define OIG_EI_GM_EX_METHOD                             ("MX")/* getGroupMembersEx() */

/* TODO:
#define EI_GG_METHOD                                ("GG")-- getEventsByGenre() --
#define EI_GG_REQUEST_LEN                           (5 * OIG_BASIC_LENGTH_SIZE_MIULTIPLIER)
#define EI_GG_RESPONSE_LEN                          (MAX_ON_DEMAND_SI_RESPONSE_SIZE)
*/

typedef struct oig_server_details
{
    OIG_VERSION  oig_version;
    OOB_SERVER_PROTOCOL oig_protocol;
    ULONG   timeout;
    ULONG   retries;
    USHORT  port;
    UBYTE   server[OIG_MAX_SERV_STR_LEN];
}OIG_SERVER_DETAILS;

OOB_STATUS OigSendRequest(BOOLEAN synch, UBYTE *request,USHORT request_len,
                          UBYTE *trans_response, ULONG *trans_resp_len,
                          OIG_SERVER_DETAILS *oig_server, USHORT *request_id);

ULONG OigCalculateResponseSize(OIG_INFO_REQ oig_info_req);

OOB_STATUS OigFormatReqEventList(OIG_SI_GET_EVENT_LIST_REQ get_event_list_req,
                                 OIG_VERSION oig_version, MEMORY_TAG *file_name_tag,
                                 USHORT *file_name_len, UBYTE **filename_pointer);

OOB_STATUS OigFormatReqGetConfigDoc(OIG_GET_CONFIG_DOC_REQ get_config_doc_req,
                                    OIG_VERSION oig_version, MEMORY_TAG *file_name_tag,
                                    USHORT *file_name_len, UBYTE **filename_pointer);

OOB_STATUS OigFormatReqIsAlive(OIG_IS_ALIVE_REQ is_alive_req, OIG_VERSION oig_version,
                               MEMORY_TAG *file_name_tag, USHORT *file_name_len,
                               UBYTE **filename_pointer);

OOB_STATUS OigFormatReqGetGridInfo(OIG_SI_GET_GRID_INFO_REQ get_grid_info_req,
                                   OIG_VERSION oig_version, MEMORY_TAG *file_name_tag,
                                   USHORT *file_name_len, UBYTE **filename_pointer);

OOB_STATUS OigFormatReqGetGridInfoEx(OIG_SI_GET_GRID_INFO_EX_REQ get_grid_info_ex_req,
                                     OIG_VERSION oig_version, MEMORY_TAG *file_name_tag,
                                     USHORT *file_name_len, UBYTE **filename_pointer);

OOB_STATUS OigFormatReqGetExtEvInfo(OIG_SI_GET_EXT_EVENT_INFO_REQ get_ext_event_info_req,
                                    OIG_VERSION oig_version, MEMORY_TAG *file_name_tag,
                                    USHORT *file_name_len, UBYTE **filename_pointer);

OOB_STATUS OigFormatReqGetExtEvInfoEx(OIG_SI_GET_EXT_EV_INFO_EX_REQ get_ext_event_info_ex_req,
                                      OIG_VERSION oig_version, MEMORY_TAG *file_name_tag,
                                      USHORT *file_name_len, UBYTE **filename_pointer);

OOB_STATUS OigFormatReqGetFecm(OIG_SI_GET_FECM_REQ get_fecm_req, OIG_VERSION oig_version,
                               MEMORY_TAG *file_name_tag, USHORT *file_name_len,
                               UBYTE **filename_pointer);

OOB_STATUS OigFormatReqGetExtFecm(OIG_SI_GET_FECM_EX_REQ get_fecm_ext_req,OIG_VERSION oig_version,
                                  MEMORY_TAG *file_name_tag, USHORT *file_name_len,
                                  UBYTE **filename_pointer);

OOB_STATUS OigFormatReqGetGroupMembers(OIG_SI_GET_GROUP_MEMBERS_REQ get_group_members_req,
                                   OIG_VERSION oig_version, MEMORY_TAG *file_name_tag,
                                   USHORT *file_name_len, UBYTE **filename_pointer);

OOB_STATUS OigFormatResponseConfigDoc(MEMORY_TAG resp_tag, MEMORY_TAG trans_resp_tag,
                                      ULONG trans_resp_len);

OOB_STATUS OigFormatResponseIsAlive(MEMORY_TAG resp_tag, MEMORY_TAG trans_resp_tag,
                                    ULONG trans_resp_len);

OOB_STATUS OigFormatResponseGridInfo(MEMORY_TAG resp_tag, MEMORY_TAG trans_resp_tag,
                                     ULONG trans_resp_len, UBYTE num_events_req);

OOB_STATUS OigFormatResponseGridInfoEx(MEMORY_TAG resp_tag, MEMORY_TAG trans_resp_tag,
                                       ULONG trans_resp_len, UBYTE num_events_req,OOB_INFO_REQ *oob_info_req);

OOB_STATUS OigFormatResponseExtEvInfo(MEMORY_TAG resp_tag, MEMORY_TAG trans_resp_tag,
                                      ULONG trans_resp_len);

OOB_STATUS OigFormatResponseExtEvInfoEx(MEMORY_TAG resp_tag, MEMORY_TAG trans_resp_tag,
                                        ULONG trans_resp_len);

OOB_STATUS OigFormatResponseFecm(MEMORY_TAG resp_tag, MEMORY_TAG trans_resp_tag,
                                 ULONG trans_resp_len);

OOB_STATUS OigFormatResponseExtFecm(MEMORY_TAG *resp_tag, MEMORY_TAG trans_resp_tag,
                                    ULONG trans_resp_len);

OOB_STATUS OigFormatResponseEventList(MEMORY_TAG resp_tag, MEMORY_TAG trans_resp_tag,
                                      ULONG trans_resp_len,UBYTE max_events);

OOB_STATUS OigFormatResponseGroupMembers(MEMORY_TAG resp_tag, MEMORY_TAG trans_resp_tag,
                                      ULONG trans_resp_len,UBYTE max_events);

#endif

