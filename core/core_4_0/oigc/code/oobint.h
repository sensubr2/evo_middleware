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
*  File Name           : oobint.h
*  Author              : Sharda B.
*  Originated          :
*
*  Description         : This header defines the data structures and interfaces
*                        internal to the OOB module.
*
******************************************************************************
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/
#ifndef _OOB_INT_H
#define _OOB_INT_H

/*Configurable defines*/
#define OOB_NUM_SERVER_TYPES                        (1)
#define OOB_MAX_REDUNDANT_SERVERS                   (8)
#define OOB_MAX_SIMUL_SYNC_REQS                     (3)
#define MAX_REQUESTS_BETWEEN_RECOVERY               (26) /* must be less than 254 if using UBYTE! 255 is sentinal value */

#define OOB_MAX_REQUEST_SIZE                        (1024)

/* For CQ:685341 - EPG had increased the no. of services and in their request but the parition
   size was not enough to hold the response of that many services.
   Now we calculate considering the max response that a OOB request might contain if in future
   some new method is implemented which carries response of greater size this has to be updated */

#define OOB_MAX_RESPONSE_SIZE                       ((sizeof (OIG_SI_GET_GRID_INFO_EX_RES)) \
                                                     + ((OOB_MAX_GRID_SERVICES) * sizeof(GRID_SERV)) \
                                                     + ((OOB_MAX_GRID_SERVICES) * (OOB_MAX_GRID_EVENTS) * sizeof(GRID_EV)))


#define OOB_PARTITION_SIZE                          ((OOB_MAX_REQUEST_SIZE) + (OOB_MAX_RESPONSE_SIZE))

/* Events for the OOB task */
#define OOB_EV_INFO_REQ                             (1)
#define OOB_EV_RETRY_SEND                           (2)
#define OOB_EV_SEND_RESULT                          (3)
#define OOB_EV_UPDATE_SERVER_LIST                   (5)
#define OOB_EV_INFO_REQ_RESPONSE                    (6)

#define BITS_RESERVED_4                 (4)
#define BITS_RESERVED_5                 (5)
#define BITS_RESERVED_6                 (6)
#define BITS_RESERVED_7                 (7)
#define BITS_RESERVED_11                (11)

/* xpush */
typedef enum identifier_type
{
    UPID =0x00,
    SERIES=0x01,
    PUSH=0x02,
    PULL=0x03,
    PUSH_VOD=0x04,
    INVALID_ID_TYPE
}IDENTIFIER_TYPE;

typedef void (*OOB_SERVER_STATUS_CB)(ULONG request_id, OOB_SERVER_STATUS server_status);

typedef struct pl_oob_req_sync_return
{
    STATUS status;
}PL_OOB_REQ_SYNC_RETURN;

typedef struct pl_oob_info_req
{
    OOB_REQ_ID oob_req_id;
}PL_OOB_INFO_REQ;

typedef struct oob_session
{
    OS_EVENT *oob_session_sem;
    OOB_SERVER_PROTOCOL oob_server_protocol;
    OOB_STATUS  oob_req_status;
    MEMORY_TAG oob_info_req_tag;
    OOB_INFO_REQ *oob_info_request;
    MEMORY_TAG oob_info_resp_tag;
    BOOLEAN in_use;
    OOB_REQ_ID oob_req_id;
    MEMORY_TAG oob_file_name_tag;
    USHORT oob_file_name_len;
    UBYTE *oob_file_name;
    MEMORY_TAG oob_trans_resp_tag;
    ULONG oob_trans_resp_len;
    UBYTE *oob_trans_resp;
    USHORT oob_trans_req_id;
    USHORT oob_server_port;
    UBYTE  oob_server_ip[OOB_MAX_SERV_STR_LEN];
}OOB_SESSION;

typedef struct oob_session_sem
{
    OS_EVENT* oob_session_sem;
    BOOLEAN in_use;
}OOB_SESSION_SEM;

typedef struct pl_oob_retry_send
{
    OOB_STATUS  oob_req_status;
    OOB_REQ_ID  oob_req_id;                   /* to identify the request */
}PL_OOB_RETRY_SEND;

typedef struct pl_oob_send_result
{
    OOB_STATUS  oob_req_status;
    ULONG oob_resp_len;                        /* actual length of the data received from the OIG server*/
    OOB_REQ_ID  oob_req_id;       /* to identify the request */
    UBYTE *oob_resp;
}PL_OOB_SEND_RESULT;

typedef struct oob_server
{
    OOB_SERVER_TYPE oob_server_type;
    OOB_SERVER_STATE state;
    UBYTE  request_count;
    BOOLEAN flag_ping_sent;
    union
    {
        OIG_SERVER_DETAILS oig_server_details;
    }oob_server_details;
}OOB_SERVER;

OOB_STATUS GetOobReqIdByTransId(USHORT oob_trans_req_id, OOB_SERVER_PROTOCOL oob_server_protocol,
                                OOB_REQ_ID *oob_req_id);
OOB_STATUS OobPostSendResultEvent(OOB_REQ_ID oob_req_id, OOB_STATUS oob_req_status,
                                  UBYTE *oob_trans_resp, ULONG oob_trans_resp_len);
OOB_STATUS OobPostSendRetryEvent(OOB_REQ_ID oob_req_id, OOB_STATUS oob_req_status);

#endif

