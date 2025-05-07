/*****************************************************************************
*  Copyright (c) 1995  : DMV - DigiMedia Vision
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Core 4.0
*  Task/Module Name    : OIG Client(OIGC)
*  File Name           : oqtpint.h
*  Author              : Prathima K.
*  Originated          :
*  Description         : OQTP Internal defines and structures
*                      :
*
******************************************************************************
*
*  Modification History
*  --------------------
*  Issue    Author   Date     Time     Comment
*
*  $Revision:
******************************************************************************/

#ifndef _OQTP_INT_INCLUDE_H_
#define _OQTP_INT_INCLUDE_H_

/* HDI includes */
#include "device.h"
#include "hditype.h"
#include "hdifront.h"
#include "hdivideo.h"

/* API includes */
#include "apitype.h"
#include "apisvm.h"
#include "apihdtv.h"
#include "apirtc.h"

/* Intermodule includes*/
#include "svmdiags.h"
#include "ca_core.h"
#include "ucos.h"
#include "rtc.h"

#define MAX_NUM_QUEUE_ITEMS (25)

/* as per the OQTP doc */
#define MAX_REQUEST_ID_VALUE (32767)
/* Events */

#define OQTP_EVENT_BASE      (0x000C0000UL)

#define OQTP_EV_SYNC_RETURN  (OQTP_EVENT_BASE)

#define OQTP_EV_SEND_OIG_REQUEST     (OQTP_EVENT_BASE + 1)
#define OQTP_EV_REQUEST_TIMEOUT (OQTP_EVENT_BASE + 2)
#define OQTP_EV_CANCEL_REQUEST (OQTP_EVENT_BASE + 3)
#define OQTP_EV_POLL_TIMER  (OQTP_EVENT_BASE + 4)
/* ULive01282138:[Power Manager] Changes to support low power (<0.5W) in passive standby mode */
#define OQTP_EV_CLOSE_SOCKETS  (OQTP_EVENT_BASE + 5)


#define OQTP_POLL_TICK_LENGTH    40 /* 40ms polling period */

/* Calculate number of RTC Timer ticks we require between events (round up) */
#define OQTP_RTC_TIMER_TICKS ((OQTP_POLL_TICK_LENGTH + (RTC_TIMER_UNITS_MS - 1)) / RTC_TIMER_UNITS_MS)

/* OQTP Packet Size */
#define OQTP_PKTSIZE (1500)

/* OQTP return codes */
#define OQTP_ERR_BASE (0x8000)

#define OQTP_SUCCESS                            (OQTP_ERR_BASE + 1)
#define OQTP_ERROR                              (OQTP_ERR_BASE + 2)
#define OQTP_TIMEOUT                            (OQTP_ERR_BASE + 3)
#define OQTP_EBUF                               (OQTP_ERR_BASE + 4)
#define OQTP_EINVAL                             (OQTP_ERR_BASE + 5)
#define OQTP_ESOCK                              (OQTP_ERR_BASE + 6)
#define OQTP_BAD_REQUEST                        (OQTP_ERR_BASE + 7)
#define OQTP_PROTOCOL_ERROR                     (OQTP_ERR_BASE + 8)
#define OQTP_NETWORK_CONNECTIVITY_LOST          (OQTP_ERR_BASE + 9)
#define OQTP_NAME_RESOLUTION_FAILED             (OQTP_ERR_BASE + 10)
#define OQTP_INTERNAL_ERROR                     (OQTP_ERR_BASE + 11)
#define OQTP_INSUFFICIENT_MEMORY                (OQTP_ERR_BASE + 12)
/* SGW Errors */
#define OQTP_SGW_ERROR                          (OQTP_ERR_BASE + 13)
#define OQTP_SGW_CARD_STATUS_FAIL               (OQTP_ERR_BASE + 14)
#define OQTP_SGW_CARD_IN_PROGRESS               (OQTP_ERR_BASE + 15)
#define OQTP_SGW_CARD_NOT_ENOUGH_BUFFER_SPACE   (OQTP_ERR_BASE + 16)
#define OQTP_SGW_CARD_AUTHENTICATION_FAILED     (OQTP_ERR_BASE + 17)
#define OQTP_SGW_CARD_COMMUNICATION_TIMEOUT     (OQTP_ERR_BASE + 18)
#define OQTP_SGW_CARD_DATA_INVALID              (OQTP_ERR_BASE + 19)
#define OQTP_SGW_CARD_NO_FREE_BUFFER            (OQTP_ERR_BASE + 20)
#define OQTP_SGW_CARD_INVALID_ID                (OQTP_ERR_BASE + 21)
#define OQTP_SGW_CARD_INVALID_CHALLENGE         (OQTP_ERR_BASE + 22)
#define OQTP_SGW_CARD_BUFFER_OVERFLOW           (OQTP_ERR_BASE + 23)
#define OQTP_SGW_CARD_SEND_OVERFLOW             (OQTP_ERR_BASE + 24)
#define OQTP_SGW_CARD_SEND_FAILURE              (OQTP_ERR_BASE + 25)
#define OQTP_SGW_REQUEST_RESENT                 (OQTP_ERR_BASE + 26)
#define OQTP_PARTIAL_DATA                       (OQTP_ERR_BASE + 27)

#define TM_TYPE_ASCII   (1)
#define TM_TYPE_BINARY  (2)

typedef enum oqtp_session_state
{
    OQTP_SESSION_USED,
    OQTP_SESSION_UNUSED
}OQTP_SESSION_STATE;

typedef struct oqtp_synchronous_resp
{
    STATUS *response_status;
    ULONG *response_len;
}OQTP_SYNCHRONOUS_RESP;

typedef struct
{
    OQTP_SESSION_STATE state;
    MEMORY_TAG request_tag;
    MEMORY_TAG url_tag;
    UBYTE *response;
    ULONG timeout;
    USHORT request_id;  /* request identifier alloted to client */
    USHORT oqtp_req_id; /* Core internal req_id generated for each request 
                           to identify the response recevied from server */
    UBYTE protocol_type;
    BOOLEAN synch;
    OqtpResponseCBFuncPtr oqtpCBFuncPtr;/* this contain the address of the
                    callback function which needs to be called  */
    ULONG timer_id;
    USHORT retry;   /* number of retries to be made*/
    USHORT num_of_retries; /* number of retries done*/
    int socket_desc;
    USHORT request_len;
    OQTP_SYNCHRONOUS_RESP synchronous_resp;
}OQTP_SESSION_DETAILS;


/* payload */
typedef struct oqtp_pl_send_request_data
{
    MEMORY_TAG request_tag;
    MEMORY_TAG url_tag;
    UBYTE *response_buffer;
    ULONG response_len;
    USHORT request_len;
    USHORT request_id;
    OIG_SERVER_CONFIG_INFO server;
}OQTP_PL_SEND_REQUEST_DATA;

typedef struct oqtp_pl_recv_data
{
    USHORT socket_desc;
}OQTP_PL_RECV_DATA;

typedef struct oqtp_pl_sync_handle
{
    STATUS status;
}OQTP_PL_SYNC_RETURN;

/* Function Prototype */
void InitialiseOqtpSessionDetails(void);

USHORT OqtpSetTimeoutAndRetry(ULONG timeout, USHORT retry, USHORT request_id);

USHORT OqtpGetTimeoutAndRetry(ULONG *timeout, USHORT *retry, USHORT request_id);

void OqtpCloseSocket(USHORT socket_fd);

void RemoveOqtpRequestFromList(USHORT request_id);

USHORT OqtpRetrySend(USHORT request_id);

void OqtpRecvFile(USHORT socket_fd);

void OqtpSendResponseStatus(USHORT response_status, USHORT response_message_id,
                            ULONG response_len);

USHORT OqtpSendRequestData(UBYTE  *filename, USHORT filename_len,
                            struct sockaddr *remote_addr,
                            BYTE  *buf,
                            ULONG bufsize,
                            USHORT mode,
                            USHORT request_id);

USHORT OqtpCreateSocket(void);

OQTP_SESSION_DETAILS *GetOqtpSessionDetailsByOqtpReqId(USHORT oqtp_req_id);

OQTP_SESSION_DETAILS *GetOqtpSessionDetailsByTimerId(ULONG timer_id);

void OqtpSetRequestRetry(USHORT request_id, USHORT retries);

void *GetOQTPServerIPDetailsByRequestID(USHORT request_id);

STATUS ClearBufferAndResetOqtpConnEntries(USHORT request_id);

void CheckPendingSessionAndStartPollTimer(void);

STATUS GetOqtpReqIdByClientReqId(USHORT request_id, USHORT *oqtp_req_id);

void GetOqtpRequestIdentifier(USHORT *oqtp_request_id);

void ResetOqtpSessionDetails(USHORT request_id);

#endif /* _OIG_INT_INCLUDE_H_ */


