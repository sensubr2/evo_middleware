/*****************************************************************************
*  Copyright (c) 2005  : NDS Ltd
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name         : Core 4.0
*  Task/Module Name     :  OIGC
*  File Name            :  oqtp_client.c
*  Author               :
*  Originated           :
*
*  Description          :  To send/receive the data to/from the server
*
******************************************************************************
*
*  Modification History  (Ref. CVS for Modification History)
*  -------------------------------------------------------
*  $Revision:     $$Author:   prathimak  $
*
******************************************************************************/
#ifdef OQTP_USED
/*Ansi includes*/
#include <stdio.h>
#include <string.h>

/* General includes */
#include "type.h"
#include "ucos.h"


/* API includes */
#include "apitype.h"
#include "apioig.h"
#include "api_cmm.h"
#include "apixdbg.h"
#include "apierror.h"
#include "apiprov.h"
#include "apirtc.h"

/* Intermodule includes */
#include "rtc.h"
#include "oqtpc.h"
#include "coretask.h"
#include "coredbg.h"
#include "diagerror.h"
#include "coresock.h"
#include "oqtpint.h"
#include "oqtpport.h"
#ifdef OCT_USED
#include "provmgr.h"
#include "oct_nq.h"
#endif
#ifdef OQTP_SGW_USED
#include "sgwudp.h"
#endif

/**********************************************************************************
 * OQTP (On Demand Query Transport Protocol)
 *   Packet Formats :
 *
 * RRQ/WRQ Packet:
 *
 *           2 bytes         1 bit          7 bit             16 bit      n bytes
s *           ----------------------------------------------------------------------
 *          | opcode |    reserved    |    message_id   |  response_size |request_data |
 *          ------------------------------------------------------------------------
 *
 * DATA Packet:
 *
 *           2 bytes        1bit                   7 bit    2 bytes      n bytes
 *          --------------------------------------------------------------------
 *           | opcode  |    last_packet_flag | message_id |block #  |  data      |
 *          --------------------------------------------------------------------
 *
 *
 * ERROR Packet:
 *
 *           2 bytes    2 bytes       string     1 byte
 *           ----------------------------------------------
 *          | opcode  | errorcode |  errormesg  |   0    |
 *           ----------------------------------------------
 *
 **********************************************************************************/

/*
 * OQTP commands:
 * RRQ, BRQ, WRQ, DATA, ACK, ERROR
 */
#define OQTP_RRQ   1
#define OQTP_BRQ   2
#define OQTP_DATA  3
#define OQTP_ACK   4
#define OQTP_ERR   5


/* Error codes  */
#define OQTP_EUNDEF     (0)       /* not defined */
#define OQTP_ENOTFOUND  (1)       /* file not found */
#define OQTP_RESERVED_1 (2)       /* access violation */
#define OQTP_RESERVED_2 (3)       /* disk full or allocation exceeded */
#define OQTP_EBADOP     (4)       /* illegal OQTP operation */
#define OQTP_EBADID     (5)       /* unknown transfer ID */
#define OQTP_RESERVED_3 (6)       /* file already exists */
#define OQTP_RESERVED_4 (7)       /* no such user */


/* OQTP default timeout and retry values */
#define OQTP_TIMEOUT_VAL (5)
#define OQTP_RETRY_TIME  (5)

/* socket call failed */
#define SOCKET_ERROR     (-1)

/* No error */
#define OQTP_ENOERROR    (0)

/* OQTP protocol header size */
#define OQTP_HEADER_SIZE (6)

/* IP Header Size */
#define IP_HEADER_SIZE  (20)

/* UDP Header Size */
#define UDP_HEADER_SIZE (8)

/* Actual OQTP data size in the packet*/
#define OQTP_DATA_SIZE  (OQTP_PKTSIZE - (IP_HEADER_SIZE + UDP_HEADER_SIZE + OQTP_HEADER_SIZE))

#define TM_TYPE_ASCII   (1)
#define TM_TYPE_BINARY  (2)

/*****************
*   Error Codes  *
******************/
#define ERROR_BASE          200
#define TM_EIO             (ERROR_BASE+5) /* Input/output error */
#define TM_EWOULDBLOCK     (ERROR_BASE+35)/* Operation would block */

#define BIT_MASK_0 0x01

#define BIT_MASK_7FFF    0x7FFF

#define RIGHT_SHIFT_BY_15 15


/**************
* Typedefs    *
**************/

struct errmsg {
    int e_code;
    char    *e_msg;
};

static struct errmsg errmsgs[] = {
    { OQTP_EUNDEF,   "Incorrect Mode" },
    { OQTP_ENOTFOUND,    "Request not found" },
    { OQTP_RESERVED_1,  "RESERVED" },
    { OQTP_RESERVED_2, "RESERVED" },
    { OQTP_EBADOP,   "Illegal OQTP operation" },
    { OQTP_EBADID,   "Unknown transfer ID" },
    { OQTP_RESERVED_3,  "RESERVED" },
    { OQTP_RESERVED_4,  "RESERVED" },
    { -1,       0 }
};

typedef struct oqtpConnEntry
{
    struct sockaddr_in fconRemoteAddress; /* OIG server IP address */
    UBYTE fconSendBuf[OQTP_PKTSIZE];      /* Buffer to store the request to be send to OIG server */
    char * fconBufferPtrTop;			  /*  Pointer to the buffer provided by the application */
    char * fconBufferPtr;				  /*  Pointer to the buffer provided by the application  */
    ULONG fconBufferSize;				  /*  Size of the buffer provided by the application which keeps on decrementing
    											with the amount of response received */
    ULONG fconRecvSize;					  /*  The size of response received */
    ULONG fconTimeCount;
    USHORT fconEndFlag;					  /*  Flag to indicate last packet is received in Middle */
    USHORT fconLastpacketFirstflag;             /*  Flag to indicate last packet received as First Packet */
    USHORT fconBlockNum;				  /* Keeps on incrementing when ever it receives a block of response */
    USHORT fconMode;					  /*  Type of response received is of TM_TYPE_BINARY or TM_TYPE_ASCII */
    USHORT fconSendSize;				  /*  Size of the request sent  */
    USHORT oqtp_req_id;					  /*  Unique request identifier */
    SHORT fconLastBlockNo;				  /*  The block number of the last packet */
    SHORT fconLastBlockSize;			  /*  Size of the last packet */
    UBYTE fconPrevchar;					  /*  Previous char used when mode is set to TM_TYPE_ASCII */
    UBYTE fconNewline;
    UBYTE fconnNdsFlags;
    struct oqtpConnEntry *next;			  /*  Next node pointer in a linked list */
}OQTPConnEntry;

typedef OQTPConnEntry  *OQTPConnEntryPtr;


typedef struct  oqtp_header {
    USHORT th_opcode;      /* packet type */
    USHORT th_message_id;
    USHORT th_resp_size;

    union {
        USHORT tu_block;   /* block # */
        USHORT tu_code;    /* error code */
        UBYTE tu_stuff[1];    /* request packet stuff */
    } th_u;
    UBYTE th_data[1];     /* data or error string */
} OQTP_HEADER;

OQTPConnEntryPtr oqtpConnHeadPtr = (OQTPConnEntryPtr)0;

USHORT f_concurrent_oqtp_requests = 0;

OQTP_SESSION_DETAILS oqtp_session_details[MAX_NUM_CONCURRENT_OQTP_REQUESTS];

static BYTE oqtpBuf[OQTP_PKTSIZE];

int g_oqtp_socket_desc = INVALID_SOCKET;

BOOLEAN g_oqtp_poll_timer_running = FALSE;

extern OS_EVENT *OQTP_EV_QUEUE;


/*********************************************************************
             Function Prototypes
***********************************************************************/

static void OqtpErrorSend(struct sockaddr_in *remote_addr, SHORT error, USHORT request_id);

void OqtpSignalRecvCtrl(int listenDesc, int flags);

static SHORT  OqtpMakeRequest(SHORT req, UBYTE *name,  USHORT name_len,
                              OQTP_HEADER *tp, ULONG response_size, USHORT request_id);

static STATUS ConvertOqtpStatusToApiStatus(USHORT response_status,
                                            OIG_SERVER_REQUEST_STATUS * oig_request_status);

void OqtpPollTimerCB(void* alarm_id);

static STATUS RequestOqtpDataPollTimer(void);

/******************************************************************
* Function name:InitialiseOqtpSessionDetails
*
* Description:
*
* Parameters:   None
*******************************************************************/
void InitialiseOqtpSessionDetails(void)
{
    USHORT i = 0;

    for(i = 0; i < MAX_NUM_CONCURRENT_OQTP_REQUESTS; i++)
    {
        oqtp_session_details[i].socket_desc = SAL_INVALID_SOCKET;
        oqtp_session_details[i].request_id = 0;
        oqtp_session_details[i].oqtp_req_id = 0;
        oqtp_session_details[i].response = NULL;
        oqtp_session_details[i].synchronous_resp.response_len = NULL;
        oqtp_session_details[i].synchronous_resp.response_status = NULL;
        oqtp_session_details[i].oqtpCBFuncPtr = NULL;
        oqtp_session_details[i].request_tag = NULL;
        oqtp_session_details[i].request_len = 0;
        oqtp_session_details[i].url_tag = NULL;
        oqtp_session_details[i].timer_id = INVALID_TIMER_ID;
        oqtp_session_details[i].num_of_retries = 0;
        oqtp_session_details[i].timeout = 0;
        oqtp_session_details[i].retry = 0;
        oqtp_session_details[i].synch =  FALSE;
        oqtp_session_details[i].state = OQTP_SESSION_UNUSED;
    }
}

/******************************************************************
* Function name:OqtpCreateSocket
* Description:  First Checks whether ethernet cable is plugged in or not.
                If ethernet cable is plugged in, then tries to create
                socket and binds to it.
*
* Parameters:   None
* Returns:
    OQTP_NETWORK_CONNECTIVITY_LOST - if ethernet cable is plugged out
    OQTP_NOERROR  -   OK
    OQTP_ESOCK    -   Socket Error
*******************************************************************/
USHORT OqtpCreateSocket(void)
{
    SHORT status = NOT_OK;
    LONG tempInt = 0;
    ULONG nonblocking = 1;

    /* Check for ethernet cable status */
    if(OqtpGetIPStatus() == OK)
    {
        /* Checks whether socket has been already created or not
         * if not created, then create one socket  */
        if(g_oqtp_socket_desc == INVALID_SOCKET)
        {
            /*   Open and bind to a listening socket*/
            g_oqtp_socket_desc = socket(AF_INET, SOCK_DGRAM, IP_PROTOUDP);

            if(g_oqtp_socket_desc != SOCKET_ERROR)
            {
                    tempInt = 1;
                status = (USHORT)setsockopt(g_oqtp_socket_desc,
                                                SOL_SOCKET,
                                                SO_REUSEADDR,
                                                (const char *)&tempInt,
                                                sizeof(int));

                if (status == OQTP_ENOERROR)
                {
                     if(ioctlsocket(g_oqtp_socket_desc, FIONBIO, (unsigned long *)&nonblocking) != 0)
                     {
                        status = (SHORT)OQTP_ESOCK;
                        OIG_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"oqtpclnt.c: OqtpCreateSocket()", "ERR!!! -  setsockname Failed \n"));
                     }
                }
                else
                {
                    status = (SHORT)OQTP_ESOCK;
                    OIG_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "OqtpCreateSocket", "ERR!!! -  setsockname Failed"));
                }
            }
            else
            {
                status = (SHORT)OQTP_ESOCK;
                OIG_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "OqtpCreateSocket", "ERR!!! -  Socket Creation Failed"));
            }
        }
        else
        {
            status = OK;
            OIG_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "OqtpCreateSocket", "Socket has been already Created: socket_desc: %d", g_oqtp_socket_desc));
        }
    }
    else
    {
        OIG_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "OqtpCreateSocket", "ERR!!! -  NETWORK CONNECTIVITY LOST"));
            status = (SHORT)OQTP_NETWORK_CONNECTIVITY_LOST;
    }

    if(status != OQTP_ENOERROR)
    {
        if (g_oqtp_socket_desc != SOCKET_ERROR)
        {
        	OqtpCloseSocket(g_oqtp_socket_desc);
            g_oqtp_socket_desc = INVALID_SOCKET;
        }
    }
    return (USHORT)status;
}

/******************************************************************
 * Function name : OqtpSendRequestData function description:
 * Description   : sends request packet to OIG server
 * Parameters    :     Meaning
 *  i/p  request          request string to be sent to OIG server
    i/p  request_len      length of request string
 *  i/p  remote_addr      address of remote peer
 *  i/o  buf              buffer to recieve response into
 *  i/o  bufsize          size of buf
 *  i/p  mode             TM_TYPE_ASCII or TM_TYPE_BINARY
 *
 * Returns:
 *   STATUS - OK - if request is sent successfully
 *            OQTP_ESOCK - socket error on failure
*******************************************************************/
 USHORT OqtpSendRequestData(UBYTE  *request, USHORT request_len,
                            struct sockaddr  *remote_addr,
                            BYTE  *buf,
                            ULONG bufsize,
                            USHORT mode,
                            USHORT request_id)
{
    OQTPConnEntryPtr  oqtpConnEntryPtr = NULL;
    OQTPConnEntryPtr pointer  = NULL;
    OQTPConnEntryPtr prev = NULL;
    USHORT status = NOT_OK;
    SHORT size = 0;
    SHORT reqSentBytes = 0;
    OQTP_HEADER *req_packet;
    ULONG timer_id = INVALID_TIMER_ID;
    OQTP_SESSION_DETAILS *session;

#ifdef OQTP_SGW_USED
    UBYTE *pack = NULL;
    ULONG pack_len = 0;
    SGW_STATUS sgw_status = SGW_NOT_OK;
    DIAG_ERROR_INFO error_info = {0};
#endif

    /*   Check for valid parameters:
    *       a. mode is either ascii or binary
    *     If this check fail, return TM_EINVAL.
    */
    if((mode != TM_TYPE_ASCII) && (mode != TM_TYPE_BINARY))
    {
        status = OQTP_EINVAL;
        OIG_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "OqtpSendRequestData", "ERR!!! - Invalid Parameters"));
        goto oqtpRequestSendEnd;
    }
    oqtpConnEntryPtr = (OQTPConnEntryPtr)(APIPseudoMalloc(sizeof(OQTPConnEntry)));

    if(oqtpConnEntryPtr != (OQTPConnEntryPtr)0)
    {
        memset((void *)oqtpConnEntryPtr, 0, sizeof(OQTPConnEntry));
        memcpy((void *)&(oqtpConnEntryPtr->fconRemoteAddress),
        (const void *)remote_addr, sizeof(struct sockaddr_in));

        OIG_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "OqtpSendRequestData", "port: %x addr: %x",
                                                     oqtpConnEntryPtr->fconRemoteAddress.sin_port,
                                                     oqtpConnEntryPtr->fconRemoteAddress.sin_addr));

        oqtpConnEntryPtr->fconBufferPtrTop = (char *)buf;
        oqtpConnEntryPtr->fconBufferPtr = (char *)buf;
        oqtpConnEntryPtr->fconBufferSize = bufsize;
        oqtpConnEntryPtr->fconRecvSize = 0;
        oqtpConnEntryPtr->fconLastpacketFirstflag = 0;
        oqtpConnEntryPtr->fconEndFlag = 0;
        oqtpConnEntryPtr->fconNewline = 0;
        oqtpConnEntryPtr->fconPrevchar = -1;
        oqtpConnEntryPtr->fconLastBlockNo = -1;
        oqtpConnEntryPtr->fconMode = mode;
        oqtpConnEntryPtr->fconBlockNum = 0;
        oqtpConnEntryPtr->fconTimeCount = 0;
        oqtpConnEntryPtr->oqtp_req_id = request_id;
        oqtpConnEntryPtr->next = NULL;

        if(oqtpConnHeadPtr == NULL)
        {
           oqtpConnHeadPtr = oqtpConnEntryPtr;
        }
        else
        {
            pointer = oqtpConnHeadPtr;
            for(; pointer != NULL; pointer = pointer->next)
            {
                prev = pointer;
            }
            prev->next = oqtpConnEntryPtr;
        }

        req_packet = (OQTP_HEADER*)oqtpConnEntryPtr->fconSendBuf;

        size = OqtpMakeRequest(OQTP_BRQ, request, request_len,
                                req_packet, bufsize, request_id);

        oqtpConnEntryPtr->fconSendSize = size;

#ifdef OQTP_SGW_USED
        sgw_status = SGWProcessOutgoingPacket((UBYTE *)req_packet,(ULONG)size,
                                              (UBYTE**)&pack, (ULONG *)&pack_len,
                                              *(struct sockaddr_in *)remote_addr );
        switch(sgw_status)
        {
            case SGW_OK:
            {
                size = pack_len;
                reqSentBytes = sendto(g_oqtp_socket_desc, (char*)pack, pack_len,MSG_DONTWAIT,
                                        (struct sockaddr*)remote_addr,sizeof(struct sockaddr));

                /* Send Buffer was getting modified so we need to revert back to original request payload.*/
                if(oqtpConnEntryPtr->fconSendSize < pack_len)
                {
                    memcpy(oqtpConnEntryPtr->fconSendBuf,
                            pack + (pack_len - oqtpConnEntryPtr->fconSendSize),
                             oqtpConnEntryPtr->fconSendSize);
                    memset(&oqtpConnEntryPtr->fconSendBuf[oqtpConnEntryPtr->fconSendSize],
                           0, pack_len - oqtpConnEntryPtr->fconSendSize);

                }
                if(reqSentBytes < 0)
                {
                    /*
                        Here when sendto fails we just assume that
                        secure gateway is unreachable
                    */
                    error_info.error_code = SGW_UNREACHEABLE;
                    StoreDiagErrorInfo(SGW_COMM, &error_info, 1);
                }
                else
                {
                    error_info.error_code = DIAG_NO_ERROR;
                    StoreDiagErrorInfo(SGW_COMM, &error_info, 1);
                }
                break;
            }
            case SGW_CARD_AUTHENTICATION_FAILED:
            {
                status = (USHORT)OQTP_SGW_ERROR;

                error_info.error_code = SGW_AUTHORISATION_ERROR;
                StoreDiagErrorInfo(SGW_COMM, &error_info, 1);

                break;
            }

            default:
            {
                status = (USHORT)OQTP_SGW_ERROR;

                error_info.error_code = SGW_UNSPECIFIED;
                StoreDiagErrorInfo(SGW_COMM, &error_info, 1);
                OIG_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "OqtpSendRequestData", "SGW ERROR: sgw_status: %d", sgw_status));
                break;
            }

        }
#else
        reqSentBytes = sendto(g_oqtp_socket_desc, (char*)req_packet, size,
                                MSG_DONTWAIT,
                                (struct sockaddr*)remote_addr,
                                 sizeof(struct sockaddr));
#endif /* OQTP_SGW_USED */

        OIG_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "OqtpSendRequestData", "oqtp_request_id: %d Request Sent Size: %d", request_id, reqSentBytes));

        if(reqSentBytes == size)
        {
            f_concurrent_oqtp_requests++;

            session = GetOqtpSessionDetailsByOqtpReqId(request_id);

            if(session != NULL)
            {
                status = TimerSetTimerEx(&timer_id, (ULONG)(session->timeout / RTC_TIMER_UNITS_MS),
                                 OQTP_EV_QUEUE, OSGetTaskID(), OQTP_TASK, OQTP_EV_REQUEST_TIMEOUT);

                if(status == OQTP_ENOERROR)
                {
                    session->timer_id = timer_id;
                    session->socket_desc = g_oqtp_socket_desc;
                    /* request_len required while doing retry as we need to send
                       fresh request to the server */
                    session->request_len = request_len;
                    status = RequestOqtpDataPollTimer();
                }
             }
            else
            {
                status = (USHORT)OQTP_INTERNAL_ERROR;
                OIG_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "OqtpSendRequestData", "ERR!!! - Session Not Found For oqtp_req_id: %d", request_id));
            }
        }
        else
        {
            status = (USHORT)OQTP_ESOCK;
            OIG_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "OqtpSendRequestData", "ERR!!! -  SEND  Failed"));
        }
    }
    else
    {
        status = (USHORT)OQTP_INSUFFICIENT_MEMORY;
        OIG_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "OqtpSendRequestData", "ERR!!! -  Memory Request Failed"));
    }

    if(status != (USHORT)OQTP_ENOERROR)
    {
            /*Remove entry from list (oqtpconnheadptr)*/
            RemoveOqtpRequestFromList(request_id);
    }
oqtpRequestSendEnd:
    OIG_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "OqtpSendRequestData", "STATUS : %d", status));
    return status;
}

/******************************************************************
 * Function Name : OqtpPollTimerCB

 * Description   : This is the CallBack function which gets on poll
                   timer expiration (the poll timer is set 40ms)
                   It posts an event to OQTP Task.
 * Parameters    : alarm_id[IN] - alarm handle
 *
 * Returns       : None
*******************************************************************/
void OqtpPollTimerCB(void* alarm_id)
{
    STATUS status = NOT_OK;

    status = OqtpMessageQueuePost(OQTP_EV_POLL_TIMER, NULL, 0);

    if(status != OK)
    {
        g_oqtp_poll_timer_running = FALSE;
    }

    OIG_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "OqtpPollTimerCB", "OSSQEasyPost ret_val : %d", status));

}

/******************************************************************
 * Function Name : RequestOqtpDataPollTimer

 * Description   : This function set the poll timer(timer is 40ms)
                   if not already set
 * Parameters    : NONE
 * Changes       : g_oqtp_poll_timer_running
 * Returns       : OK/NOT_OK
*******************************************************************/
static STATUS RequestOqtpDataPollTimer(void)
{
    STATUS status = OK;
    TAG handle = NULL;

    OIG_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "RequestOqtpDataPollTimer",
                "g_oqtp_poll_timer_running: %d", g_oqtp_poll_timer_running ));

    if (g_oqtp_poll_timer_running == FALSE)
    {
        handle = SetAlarm(OQTP_RTC_TIMER_TICKS, OqtpPollTimerCB);

        if(handle != NULL)
        {
            g_oqtp_poll_timer_running = TRUE;
            OIG_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "RequestOqtpDataPollTimer",
                        "Poll TImer Is Set--g_oqtp_poll_timer_running: %d", g_oqtp_poll_timer_running ));

        }
        else
        {
            status = NOT_OK;
        }

    }
    return status;
}

/******************************************************************
 * Function Name : CheckPendingSessionAndStartPollTimer

 * Description   : This function checks
                   1.If any session is alive and waiting
                     for response from server.
                   2.If any requests is waiting for response then
                   poll Timer is reset.
 * Parameters    : NONE
 * Changes       : NONE
 * Returns       : NONE
*******************************************************************/
void CheckPendingSessionAndStartPollTimer(void)
{
    USHORT i = 0;

    for(i = 0; i < MAX_NUM_CONCURRENT_OQTP_REQUESTS; i++)
    {
        if(oqtp_session_details[i].state == OQTP_SESSION_USED)
        {
            OIG_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CheckPendingSessionAndStartPollTimer",
                        "Pending session found ..Reset the PollTiemr "));

            if(RequestOqtpDataPollTimer() != OK)
            {
                OIG_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CheckPendingSessionAndStartPollTimer",
                            "Reset PollTimer Failed "));
            }
            break;
        }
    }
}

/******************************************************************
 * Function Name: OqtpRecvfile
 * Description  : Recieves OQTP data and does
 *                appropriate translation (if ASCII) and
                  processing (if error,data packet,etc).
                  If SGW is used, then received paket will be
                  given to SGW module for further processing.
                  Based on the SGW return status, received packet
                  is processed or else reqeust packet is resent
                  to OIG server.
 * Parameters   : socket_fd - listening decriptor
 * Returns      : None
*******************************************************************/
void OqtpRecvFile(USHORT socket_fd)
{
    BYTE c;
    BYTE *p;
    SHORT cnt = 0;
    SHORT size = 0;
    int fromlen = 0;
    USHORT block_no = 0;
    ULONG response_len = 0;
    STATUS status = NOT_OK;
    static UBYTE  buf[OQTP_PKTSIZE];
    USHORT response_message_id =0;
    OQTP_HEADER *rp = NULL;
    OQTPConnEntryPtr tempConnPtr = NULL;
    OQTPConnEntryPtr pointer = NULL;
    OQTPConnEntryPtr prev = NULL;
    UBYTE all_packet_rcvd = (UBYTE)FALSE;
    ULONG packet_index = 0;
    struct sockaddr_in server_addr;
    UBYTE *buf_ptr = buf;
    OQTP_SESSION_DETAILS *session = NULL;
#ifdef OCT_USED
    OCT_SERVER_STATE oig_server_status;
#endif
#ifdef OQTP_SGW_USED
    UBYTE *pack = buf_ptr;
    ULONG pack_len = 0;
    SGW_STATUS sgw_status = SGW_NOT_OK;
    USHORT send_size = 0;
    DIAG_ERROR_INFO error_info = {DIAG_NO_ERROR};
#endif
    LONG last_err = -1;
    UBYTE last_packet_flag = 0;

    fromlen = sizeof(struct sockaddr_in);

    size = recvfrom(socket_fd, (PFCHAR)buf_ptr, OQTP_PKTSIZE, 0,
                     (struct sockaddr *)&server_addr,
                     &fromlen);
    OIG_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "OqtpRecvFile", "Recieved Packet Size: %d", size));

    if(size >= OQTP_HEADER_SIZE)
    {
#ifdef OQTP_SGW_USED

		error_info.error_code = SGW_BASE;

        sgw_status = SGWProcessIncomingPacket((UBYTE*)buf_ptr,(ULONG)size,
                                                (UBYTE **)&pack, (ULONG *)&pack_len,
                                                server_addr);

        OIG_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "OqtpRecvFile", "sgw_status: %d", sgw_status));

        switch(sgw_status)
        {
                case SGW_OK:
                {
                    buf_ptr = pack;
                    size = pack_len;
                    status = OQTP_ENOERROR;

                    error_info.error_code = DIAG_NO_ERROR;

                    break;
                }

                case SGW_RESEND_PACK:   /*MAJOR PROBLEM MAY BE HERE while resending*/
                /* The Server is asking Authentication, you need to RESEND the previously sent */
                /* packet once more to SGWProcessOutgoingPacket() . The Authetication Header will be appended to it after which, */
                /* it can be sent to the server*/
                if(NULL != oqtpConnHeadPtr)
                {
                    tempConnPtr = oqtpConnHeadPtr;

                    session = GetOqtpSessionDetailsByOqtpReqId(tempConnPtr->oqtp_req_id);

                    if(session != NULL)
                    {
                        if(SGWProcessOutgoingPacket((UBYTE *)tempConnPtr->fconSendBuf, tempConnPtr->fconSendSize,
                                                 (UBYTE **)&pack, (ULONG *)&pack_len,(struct sockaddr_in)server_addr) == OK)
                        {
                            send_size = sendto(socket_fd, (char*)pack,
                                                pack_len, MSG_DONTWAIT,
                                                (struct sockaddr*)&tempConnPtr->fconRemoteAddress,
                                                sizeof(struct sockaddr));

                            /* Send Buffer was getting modified so we need to revert back to original request payload.*/
                            if(tempConnPtr->fconSendSize < pack_len)
                            {
                                memcpy(tempConnPtr->fconSendBuf,
                                       pack+(pack_len - tempConnPtr->fconSendSize),
                                       tempConnPtr->fconSendSize);
                                memset(&tempConnPtr->fconSendBuf[tempConnPtr->fconSendSize],
                                        0, pack_len - tempConnPtr->fconSendSize);
                            }

                            if(send_size < tempConnPtr->fconSendSize)
                            {
                                status = OQTP_ESOCK;
                                error_info.error_code = SGW_UNREACHEABLE;
                            }
                            else
                            {
                                status = OQTP_SGW_REQUEST_RESENT;
                            }
                        }
                        else
                        {
                            status = OQTP_SGW_ERROR;
                        }
                    }
                }
                break;
                case SGW_CARD_STATUS_FAIL:
                    status = OQTP_SGW_CARD_STATUS_FAIL;
                    error_info.error_code = SGW_UNSPECIFIED;
                    break;

                case SGW_CARD_IN_PROGRESS:
                    status = OQTP_SGW_CARD_IN_PROGRESS;
                    error_info.error_code = SGW_UNSPECIFIED;
                    break;

                case SGW_CARD_NOT_ENOUGH_BUFFER_SPACE:
                    status = OQTP_SGW_CARD_NOT_ENOUGH_BUFFER_SPACE;
                    error_info.error_code = SGW_UNSPECIFIED;
                    break;

                case SGW_CARD_AUTHENTICATION_FAILED:
                    status = OQTP_SGW_CARD_AUTHENTICATION_FAILED;
                    error_info.error_code = SGW_AUTHORISATION_ERROR;
                    break;

                case SGW_CARD_COMMUNICATION_TIMEOUT:
                    status = OQTP_SGW_CARD_COMMUNICATION_TIMEOUT;
                    error_info.error_code = SGW_UNSPECIFIED;
                    break;

                case SGW_CARD_DATA_INVALID:
                    status = OQTP_SGW_CARD_DATA_INVALID;
                    error_info.error_code = SGW_UNSPECIFIED;
                    break;

                case SGW_CARD_NO_FREE_BUFFER:
                    status = OQTP_SGW_CARD_NO_FREE_BUFFER;
                    error_info.error_code = SGW_UNSPECIFIED;
                    break;

                case SGW_CARD_INVALID_ID:
                    status = OQTP_SGW_CARD_INVALID_ID;
                    error_info.error_code = SGW_UNSPECIFIED;
                    break;

                case SGW_CARD_INVALID_CHALLENGE:
                    status = OQTP_SGW_CARD_INVALID_CHALLENGE;
                    error_info.error_code = SGW_UNSPECIFIED;
                    break;

                case SGW_CARD_BUFFER_OVERFLOW:
                    status = OQTP_SGW_CARD_BUFFER_OVERFLOW;
                    error_info.error_code = SGW_UNSPECIFIED;
                    break;

                case SGW_CARD_SEND_OVERFLOW:
                    status = OQTP_SGW_CARD_SEND_OVERFLOW;
                    error_info.error_code = SGW_UNSPECIFIED;
                    break;

                case SGW_CARD_SEND_FAILURE:
                    status = OQTP_SGW_CARD_SEND_FAILURE;
                    error_info.error_code = SGW_UNSPECIFIED;
                    break;

                case SGW_NOT_OK:
                default:
                {
                    status = OQTP_SGW_ERROR;
                    error_info.error_code = SGW_UNSPECIFIED;
                    break;
                }

            }

        if(error_info.error_code != SGW_BASE)
        {
            StoreDiagErrorInfo(SGW_COMM, &error_info, 1);
        }
#else
        status = OQTP_ENOERROR;
#endif  /* OQTP_SGW_USED */
#ifdef OCT_USED
        oig_server_status = OCT_SERVER_OK;
        DVBSI_UpdateServerAccessInfo(OQTP_SERVER_PROTOCOL, OCT_SERVER_STATUS, (void *)&oig_server_status, (void *)&server_addr);
        DVBSI_UpdateServerAccessInfo(OQTP_SERVER_PROTOCOL, OCT_SERVER_ACCESS_TIME, NULL, (void *)&server_addr);
#endif

        if(status == OQTP_ENOERROR)
        {
            size = size - OQTP_HEADER_SIZE; /* Size of the data is the size of total received bytes minus OQTP header size. */

            rp = (OQTP_HEADER*)buf_ptr;

            rp->th_opcode = ntohs(rp->th_opcode);

            response_message_id = ntohs((rp->th_message_id)) & BIT_MASK_7FFF;

            /* Extract the last packet flag from the OQTP header */
            last_packet_flag = ((ntohs(rp->th_message_id)) >> RIGHT_SHIFT_BY_15) & BIT_MASK_0;

            block_no = ntohs( *((USHORT *)&buf_ptr[4]));

            OIG_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "OqtpRecvFile", "Opcode: %d Response_message_id: %d last_packet_flag: %d block_no: %d",
                                                         rp->th_opcode, response_message_id, last_packet_flag, block_no));

            session = GetOqtpSessionDetailsByOqtpReqId(response_message_id);

            if(session != NULL)
            {

                status = OQTP_ERROR;

                /* last_packet flag is not available in case of ERROR packet..
                    so decrement count when an error packet is recvd    */
                if (last_packet_flag || (rp->th_opcode == OQTP_ERR))
                {
                    if(f_concurrent_oqtp_requests > 0)
                    {
                        /* decrement concurrent oqtp requests counter */
                        f_concurrent_oqtp_requests--;
                    }
                }
                if(oqtpConnHeadPtr != NULL)
                {
                    pointer = oqtpConnHeadPtr;

                    /* If only one node is present*/
                    if(pointer->next == NULL)
                    {
                        tempConnPtr = pointer;
                    }
                    else
                    {
                        /* check for appropriate node */
                        for(; pointer != NULL;  prev = pointer, pointer = pointer->next)
                        {
                            if(pointer->oqtp_req_id == response_message_id)
                            {
                                tempConnPtr = pointer;
                                status = OQTP_ENOERROR;
                                break;
                            }
                        }
                    }
                    if(tempConnPtr != NULL)
                    {
                        if(rp->th_opcode == OQTP_ERR)
                        {
                            status = OQTP_BAD_REQUEST;
                        }
                        else if(rp->th_opcode == OQTP_DATA)
                        {
                            if((ULONG) size > tempConnPtr->fconBufferSize)
                            {
                                status = OQTP_EBUF;
                            }
                            /*  checking if a packet is received with incorrect block_no(some random big number),
                                in that case checking for buffer overflow..
                                say for ex: we received packet with bloc_no's 0,1,2,3,4(bloc_no always starts with 0)
                                and now if we recv packet with bloc_no 50 instead of block_no 5
                                then we need to check whether we have enough memory to store 51 packets
                                so added condition to check - [ (50 * 1466)+ recvd_packt_size > actual_alloted_buffer]
                                obvioulsy buffer overrun happens as enough buffer space will not
                                be available to store rest 50 packets.
                             */
                            else if(((ULONG) size == 0) ||
                                    (((block_no * OQTP_DATA_SIZE)+ size) >
                                    (tempConnPtr->fconBufferSize + tempConnPtr->fconRecvSize)))
                            {
                                status = OQTP_ERROR;
                            }
                            else
                            {
                                if(last_packet_flag)
                                {
                                     /* last_block_no is the block number extracted from the header for the last packet */
                                    tempConnPtr->fconLastBlockNo = block_no;
                                    /* last blocksize */
                                    tempConnPtr->fconLastBlockSize = size;
                                }
                                /* Calculating the index for the first packet as (index =  Size of each packet multiplied by block number of that packet)
                                  and for the subsequent packets.*/

                                /* checking the condition when last packet comes as First Packet */
                                if(last_packet_flag && (!tempConnPtr->fconBlockNum) && (block_no))
                                {
                                  /* flag to indicate last packet is received first */
                                  tempConnPtr->fconLastpacketFirstflag = 1;

                                  /* If the last packer is received first then we copy the last packet at the end of the buffer
                                      as last packet size may be smaller than the rest of the packets. All other packets are always of same size */
                                  packet_index = tempConnPtr->fconBufferSize - size;
                                }
                                else
                                {
                                    /* Calculating the index for the first packet as (index =  Size of each packet multiplied by block number of that packet)
                                    and for the subsequent packets.*/
                                    if((!tempConnPtr->fconBlockNum) || (tempConnPtr->fconLastpacketFirstflag ))
                                    {
                                      packet_index = block_no * size;
                                    }
                                    else
                                    {
                                      packet_index = block_no * (tempConnPtr->fconRecvSize/tempConnPtr->fconBlockNum);
                                    }
                                    if(tempConnPtr->fconEndFlag)
                                    {
                                        tempConnPtr->fconBlockNum ++;
                                    }
                                }

                                if(tempConnPtr->fconMode == TM_TYPE_BINARY)
                                {
                                    if(tempConnPtr->fconBufferPtr != NULL)
                                    {
                                        /* Copy only the response received by skipping the OQTP header of 6 Bytes */
                                        memcpy((void *)&tempConnPtr->fconBufferPtr[packet_index],
                                                      (const void *) &buf_ptr[OQTP_HEADER_SIZE],
                                                        size);
                                        /* Update the size of response received by adding the current received packet size */
                                        if(!last_packet_flag)
                                        {
                                              tempConnPtr->fconRecvSize =
                                                  tempConnPtr->fconRecvSize + size;
                                        }
                                    }
                                }
                                else
                                {
                                    p = (BYTE *)&buf_ptr[OQTP_HEADER_SIZE];
                                    cnt = size;
                                    while(cnt--)
                                    {
                                        c = *p++;
                                        if(tempConnPtr->fconPrevchar == '\r')
                                        {
                                            if(c == '\n')
                                            {
                                                memcpy((void *)&tempConnPtr->fconBufferPtr[packet_index], (const void *)&c, 1);
                                                goto oqtpRecvfileSkip;
                                            }
                                            else
                                            {
                                                if(c == '\0')
                                                {
                                                    memcpy((void *)&tempConnPtr->fconBufferPtr[packet_index], (const void *)&tempConnPtr->fconPrevchar, 1);
                                                    goto oqtpRecvfileSkip;
                                                }
                                                else
                                                {
                                                    memcpy((void *)&tempConnPtr->fconBufferPtr[packet_index], (const void *)&tempConnPtr->fconPrevchar, 1);

                                                }
                                            }
                                        }
                                        if(c != '\r')
                                        {
                                             memcpy((void *)&tempConnPtr->fconBufferPtr[packet_index], (const void *)&c, 1);

                                        }
                        oqtpRecvfileSkip:
                                        tempConnPtr->fconPrevchar = c;
                                        if(!last_packet_flag)
                                        {
                                            tempConnPtr->fconRecvSize = tempConnPtr->fconRecvSize + 1;
                                        }

                                        packet_index++;
                                    }
                                }

                               /* Update the size of the remaining free memory by subtracting the size of response copied */
                                tempConnPtr->fconBufferSize = tempConnPtr->fconBufferSize - size;
                               /* If the number of blocks received is same as the block number of the last packet then we have received complete response  */
                               if(tempConnPtr->fconBlockNum == tempConnPtr->fconLastBlockNo)
                               {
                                    all_packet_rcvd = (int)TRUE;
                                    /* If the last packet is receive first i.e. if reordering is required. */
                                    if(tempConnPtr->fconLastpacketFirstflag)
                                    {
                                        /*Once we have received all the response packets we have to move the last packet from the buffer end  to the correct index. */

                                        /* Parameters in memcpy (1,2,3) are
                                        1. Dest[index] where the index is the size of the total received packets minus the size of the last received packet.
                                        2. Src[index] where the index is calculated as
                                        (( the size of the total received packets plus the size of free buffer ) =	total buffer size ) minus the last packet size.
                                        3. size of the last packet. */

                                        memcpy((void *)&tempConnPtr->fconBufferPtr[(tempConnPtr->fconRecvSize)],
                                                     (const void *)&tempConnPtr->fconBufferPtr[(tempConnPtr->fconBufferSize + tempConnPtr->fconRecvSize)],
                                                       tempConnPtr->fconLastBlockSize);
                                    }
                                }

                               /* Increment the number of response packets received */
                              if((!last_packet_flag) || (tempConnPtr->fconLastpacketFirstflag))
                              {
                                  tempConnPtr->fconBlockNum++;
                              }

                              if(((tempConnPtr->fconBlockNum + 1) == tempConnPtr->fconLastBlockNo) &&
                                                                                             (!tempConnPtr->fconLastpacketFirstflag))
                              {
                                  tempConnPtr->fconEndFlag = 1; /*Flag to note last packet came in middle */
                              }


                              if(all_packet_rcvd)
                              {
                                  response_len = tempConnPtr->fconRecvSize + tempConnPtr->fconLastBlockSize;
                                  status = OQTP_SUCCESS;
                              }
                              else
                              {
                                  status = OQTP_PARTIAL_DATA;/*added by shardaB*/
                              }
                            }
                        }
                        else
                        {
                            if (rp->th_opcode != OQTP_ERR)
                            {
                                OqtpErrorSend(&tempConnPtr->fconRemoteAddress,
                                OQTP_EBADOP, response_message_id);

                                status = OQTP_ERROR;
                            }
                        }
                    }
                }
            }
            else
            {
                OIG_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "OqtpRecvFile",
                         "Matching Request Not Found for request_id: %d -Ignore the response",
                          response_message_id));
            }
        }
    }
    else if(size > 0 && size < OQTP_HEADER_SIZE)
    {
        status = OQTP_PROTOCOL_ERROR;
        OIG_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "OqtpRecvFile", "ERR!! OQTP_PROTOCOL_ERROR"));
    }
    else
    {
        last_err = IpGetLastError();

        /* if socket error is E_WOULDBLOCK means all the data is read from socket,
           if any other errors comes then its socket error occured..inform all clients abt socket error */
        if ((last_err != E_NOERROR) && (last_err != E_WOULDBLOCK) && (last_err != E_INTR))
        {
            status = OQTP_ESOCK;
            OIG_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "OqtpRecvFile", "ERR!! OQTP_ESOCK Error - last_error : 0x%x", last_err));

        }
    }
    OIG_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "OqtpRecvFile", "status: 0x%X ", status));

    if((status >= OQTP_SUCCESS && status <= OQTP_SGW_CARD_SEND_FAILURE))
    {
        if((session != NULL) && (session->timer_id != INVALID_TIMER_ID))
        {
            (void)TimerClearTimerEx(OQTP_TASK, session->timer_id);

            OIG_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "OqtpRecvFile", "Timer Cleared : timer_id: %d for oqtp_request_id: %d",
                        session->timer_id, session->oqtp_req_id));
            session->timer_id = INVALID_TIMER_ID;
        }

        /* send response status to application */
        OqtpSendResponseStatus(status, response_message_id, response_len);
    }
 }

/******************************************************************
* Function Name     : OqtpErrorSend
* Description       : Sends an error packet to the OIG server
* parameters        : RemoteAddress - address of remote server
*                     error         - error code to send to server
                      request_id    - request identifier
*
* Returns           : None
*******************************************************************/
static void OqtpErrorSend(struct sockaddr_in *remote_addr, SHORT error, USHORT request_id)
{
    OQTP_HEADER *tp;
    SHORT length;
    struct errmsg *pe;

    tp = (OQTP_HEADER*)oqtpBuf;
    tp->th_opcode = htons(OQTP_ERR);
    tp->th_message_id = htons((USHORT)request_id);

    *((USHORT *)&oqtpBuf[4]) = htons((USHORT)error);

    for(pe=errmsgs; pe->e_code >= 0; pe++)
        if(pe->e_code == error)
            break;

    if(pe->e_code < 0)
    {
        pe = errmsgs;
        *((USHORT *)&oqtpBuf[4]) = OQTP_EUNDEF;
    }
    strcpy( (char *)(&oqtpBuf[6]), (const char *)(pe->e_msg));

    length =  strlen(pe->e_msg);

    oqtpBuf[6 + length] = '\0';

    length += 7;

   (void)sendto(g_oqtp_socket_desc, (char*)tp, length, MSG_DONTWAIT,
                (struct sockaddr *)remote_addr, sizeof(struct sockaddr));
}


/******************************************************************
 * Function     : OqtpRetrySend
 * Description  : ReSend packet(DATA) to OIG server
 * Parameters   : request_id - request identifier
 * Returns      : status  - OK or NOT_Ok

*******************************************************************/
USHORT OqtpRetrySend(USHORT oqtp_request_id)
{
    OQTPConnEntryPtr tempConnPtr = NULL;
    OQTPConnEntryPtr pointer= NULL;
    SHORT size = 0;
    USHORT status = OQTP_INTERNAL_ERROR;
    OQTP_SESSION_DETAILS *session = NULL;
    ULONG timer_id = 0;
    OQTP_HEADER *req_packet;
    USHORT oqtp_req_id = 0;
    UBYTE *p_request = NULL;

    session = GetOqtpSessionDetailsByOqtpReqId(oqtp_request_id);

    if((session != NULL) && (oqtpConnHeadPtr != NULL))
    {
        pointer = oqtpConnHeadPtr;

        /* If only one node is present*/
        if(pointer->next == NULL)
        {
            tempConnPtr = pointer;
        }
        else
        {
            /* check for appropriate node */
            for(; pointer != NULL; pointer = pointer->next)
            {
                if(pointer->oqtp_req_id == oqtp_request_id)
                {
                    tempConnPtr = pointer;
                    break;
                }
            }
        }
        if(tempConnPtr != NULL)
        {
            /*
                Get new request identifier as we are resending the request ..
                incase if we get the response for the timedout request then we can
                ignore the response ..
            */
            GetOqtpRequestIdentifier(&oqtp_req_id);

            /* get the stored request from memory */
            if(OqtpMemoryLock(session->request_tag, (void**)&p_request) == OK)
            {
                /* clear the buffer which has OIG framed request ..*/
                memset(tempConnPtr->fconSendBuf, 0, OQTP_PKTSIZE);

                req_packet = (OQTP_HEADER*)tempConnPtr->fconSendBuf;

                /* Framing the request agaign as the request identifier is changed..*/
                size = OqtpMakeRequest(OQTP_BRQ,
                                       p_request,
                                       session->request_len,
                                       req_packet,
                                       tempConnPtr->fconBufferSize,
                                       oqtp_req_id);

                size = sendto(g_oqtp_socket_desc, (char*)tempConnPtr->fconSendBuf,
                              tempConnPtr->fconSendSize, MSG_DONTWAIT,
                              (struct sockaddr *)&tempConnPtr->fconRemoteAddress,
                               sizeof(struct sockaddr));

                OIG_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "OqtpRetrySend",
                          "Resend Packet Size: %d for prev_oqtp req_id: %d curr_oqtp_req_id: %d client_req_id: %d ",
                           size, oqtp_request_id, oqtp_req_id, session->request_id));

                if(size != tempConnPtr->fconSendSize)
                {
                    status = OQTP_ESOCK;
                }
                else
                {
                    status = OQTP_ENOERROR;



                    status = TimerSetTimerEx(&timer_id, (ULONG)(session->timeout/RTC_TIMER_UNITS_MS),
                                                OQTP_EV_QUEUE, OSGetTaskID(), OQTP_TASK, OQTP_EV_REQUEST_TIMEOUT);

                    session->timer_id = timer_id;

                    /* updating oqtp session details with new request identifier */
                    session->oqtp_req_id = oqtp_req_id;

                    /* updating oqtp connection details with new request identifier */
                    tempConnPtr->oqtp_req_id = oqtp_req_id;

                    RequestOqtpDataPollTimer();
                }
                OqtpMemoryUnLock(session->request_tag);
            }
        }
    }
    OIG_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "OqtpRetrySend", "status : 0x%x", status));


    return  status;
}


/******************************************************************
 * Function         : OqtpMakeRequest
 *
 * Description      : prepares the request packet to be sent
                      to OIG server
 * Parameters       : req: type of request(send/receive)
 *                    name: filename parameter to request
 *                    tp: request  to be sent to peer.
                      response_size : size of response the client
                                  is expecting to receive.
                      request_id: request identifier
 *
 * Returns:
 *                  size - packet size to be sent to OIG server
*******************************************************************/
static SHORT OqtpMakeRequest(SHORT req, UBYTE *name,  USHORT name_len,
                               OQTP_HEADER *tp,ULONG response_size, USHORT request_id)
{
    char*   cp;
    tp->th_opcode = htons((USHORT)req);

    cp = (char*)&(tp->th_opcode);

    tp->th_message_id = htons((USHORT)request_id);

    tp->th_resp_size = htons((USHORT)response_size);

    cp += 6;

    memcpy(cp, name, name_len);

    cp += name_len;

    return  (SHORT)(cp - (char*)tp);
}


/******************************************************************
 * Function name : OqtpCloseSocket
 * Description   : Closes the socket which was opened for
                   data send/receive
 * Parameters    : socket_fd - listening socket descriptor

 * Returns       : None
 *
*******************************************************************/
void OqtpCloseSocket(USHORT socket_fd)
{
    (void)closesocket(socket_fd);
}


/******************************************************************
 * Function Name    : OQtpSetTimeoutAndRetry
 * Description      : Set  timeout and retry parameters
 * Parameters       : Meaning
 *          timeout - time (in seconds) before resending a packet
 *          retry   - maxmum number of retries
            request_id : oqtp request identifier
 * Returns          : OK - if timeout and retry is set
                      NOT_OK    - on failure
 *
*******************************************************************/
USHORT OqtpSetTimeoutAndRetry(ULONG timeout, USHORT retry, USHORT oqtp_req_id)
{
    USHORT status = NOT_OK;
    USHORT i = 0;

    for(i = 0; i < MAX_NUM_CONCURRENT_OQTP_REQUESTS; i++)
    {
        if(oqtp_session_details[i].oqtp_req_id == oqtp_req_id)
        {
            oqtp_session_details[i].timeout = timeout*1000;
            oqtp_session_details[i].retry = retry;
            oqtp_session_details[i].num_of_retries = 0;

            status = OK;

            OIG_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "OqtpSetTimeoutAndRetry", "oqtpTimeout: %d oqtpRetry: %d",
                                                         timeout, retry));
            break;
        }
    }
    return status;
}

/******************************************************************
 *
 * Function Name    : GetOqtpSessionDetailsByTimerId
 * Description      : Returns oqtp request session details
                      based on timer_id
 * Parameters       : Input/Output - pointer to OQTP_SESSION_DETAILS
 * Returns          : STATUS - OK
                               NOT_OK
*******************************************************************/
OQTP_SESSION_DETAILS *GetOqtpSessionDetailsByTimerId(ULONG timer_id)
{
    USHORT i = 0;
    OQTP_SESSION_DETAILS *session = NULL;

	OIG_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "GetOqtpSessionDetailsByTimerId", "Timer_id: %d ", timer_id));

    for(i = 0; i < MAX_NUM_CONCURRENT_OQTP_REQUESTS; i++)
    {
        if(oqtp_session_details[i].timer_id == timer_id)
        {
            if(oqtp_session_details[i].state == OQTP_SESSION_USED)
            {
                session = &oqtp_session_details[i];
                break;
            }
        }
    }
    return session;
}

/******************************************************************
 *
 * Function Name    :GetOqtpSessionDetailsByRequestIs
 * Description      :Returns oqtp request session details
                     based on Request Identifier
 *
 * Parameters       :Input/output session - pointer to
                      OQTP_SESSION_DETAILS structure

 * Returns          :STATUS - OK
                              NOT_OK
*******************************************************************/
OQTP_SESSION_DETAILS *GetOqtpSessionDetailsByOqtpReqId(USHORT oqtp_req_id)
{
    USHORT i = 0;
    OQTP_SESSION_DETAILS *session = NULL;

    for(i = 0; i < MAX_NUM_CONCURRENT_OQTP_REQUESTS; i++)
    {
        if(oqtp_session_details[i].oqtp_req_id == oqtp_req_id)
        {
            if(oqtp_session_details[i].state == OQTP_SESSION_USED)
            {
                session = &oqtp_session_details[i];
                break;
            }
        }
    }
    return session;
}

/******************************************************************
 * Function Name    : ResetOqtpSessionDetails
 * Description      : Resets the oqtp session detail stucture
 *
 * Parameters       : input - request_id
 * Returns:None
*******************************************************************/
void ResetOqtpSessionDetails(USHORT oqtp_req_id)
{
    int i;

    for(i = 0; i < MAX_NUM_CONCURRENT_OQTP_REQUESTS; i++)
    {
        if(oqtp_session_details[i].oqtp_req_id == oqtp_req_id)
        {
		   OIG_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ResetOqtpSessionDetails","Resetting the session for the request_id =%d", oqtp_req_id));
           oqtp_session_details[i].socket_desc = SAL_INVALID_SOCKET;
           oqtp_session_details[i].request_id = 0;
           oqtp_session_details[i].oqtp_req_id = 0;
           oqtp_session_details[i].response = NULL;
           oqtp_session_details[i].oqtpCBFuncPtr = NULL;
           oqtp_session_details[i].request_tag = NULL;
           oqtp_session_details[i].url_tag = NULL;
           oqtp_session_details[i].timer_id = 0;
           oqtp_session_details[i].num_of_retries = 0;
           oqtp_session_details[i].timeout = 0;
           oqtp_session_details[i].retry = 0;
           oqtp_session_details[i].synch = FALSE;
           oqtp_session_details[i].state = OQTP_SESSION_UNUSED;
           oqtp_session_details[i].synchronous_resp.response_len = NULL;
           oqtp_session_details[i].synchronous_resp.response_status = NULL;
           oqtp_session_details[i].request_len = 0;
           break;
        }
    }
    /* checking for pending session if any*/
    for(i = 0; i < MAX_NUM_CONCURRENT_OQTP_REQUESTS; i++)
    {
        if(oqtp_session_details[i].state == OQTP_SESSION_USED)
        {
            break;
        }
    }
    /* safe check to reset the poll timer in case if we miss OQTP_POLL_TIMER Event */
    if((i == MAX_NUM_CONCURRENT_OQTP_REQUESTS) &&
         (g_oqtp_poll_timer_running == TRUE))
    {
        g_oqtp_poll_timer_running = FALSE;
    }
}

/******************************************************************
 * Function Name: RemoveOqtpRequestFromList
 *
 * Description: removes request entry from list(oqtpConnHeadPtr)
 *
 * Parameters: request_id: request identifier
 *
 * Returns: none
*******************************************************************/

void RemoveOqtpRequestFromList(USHORT request_id)
{
    OQTPConnEntryPtr tempConnPtr = NULL;
    OQTPConnEntryPtr temp = NULL;
    OQTPConnEntryPtr prev = NULL;

    if(oqtpConnHeadPtr != NULL)
    {
        temp = oqtpConnHeadPtr;
        while(temp != NULL)   /* Not the last node */
        {
            if(temp->oqtp_req_id == request_id)
            {
                if(temp == oqtpConnHeadPtr)
                {
                    oqtpConnHeadPtr = temp->next;
                }
                else
                {
                    prev->next = temp->next;
                }

                tempConnPtr = temp;
                break;
            }

            /* Not yet found the node...so move on */
            prev = temp;
            temp = temp->next;
        }
    }
    else
    {
        OIG_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "RemoveOqtpRequestFromList", "request_id: %d..EMPTY LIST",request_id));
    }

    if(tempConnPtr != NULL)
    {
        OIG_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "RemoveOqtpRequestFromList", "request_id: %d..Memory Freed",request_id));
        APIPseudoFree(tempConnPtr);
    }
}

/******************************************************************
 * Function Name    : OqtpSendResponseStatus
 * Description      : Sends oqtp response status to application
 *
 * Parameters       : resposne_status - oqtp response status from OIG server
                      response_message_id - identify the request message
 *                    response_len  - length of resposne
                              recieved from OIG server
 * Returns          : none
*******************************************************************/
void OqtpSendResponseStatus(USHORT response_status, USHORT response_message_id, ULONG response_len)
{
    OIG_RESPONSE_DATA oig_response;
    OQTP_SESSION_DETAILS *session = NULL;
    USHORT i = 0;

    session = GetOqtpSessionDetailsByOqtpReqId(response_message_id);

    if(session != NULL)
    {
        OIG_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                 "OqtpSendResponseStatus", "Notify request status to client :  client_request_id: %d  oqtp_req_id: %d response_len: %d  : resp_status : 0X%x",
                  session->request_id, response_message_id, response_len, response_status));

        if(session->state == OQTP_SESSION_USED)
        {
            oig_response.request_id = session->request_id;
            oig_response.response_len = response_len;
            oig_response.response = session->response;

            ConvertOqtpStatusToApiStatus(response_status, &oig_response.status);

            if((session->synch == FALSE) && (session->oqtpCBFuncPtr != NULL))
            {
                session->oqtpCBFuncPtr(oig_response);
            }
            else if(session->synch == TRUE)
            {
                if(session->synchronous_resp.response_len != NULL &&
                   session->synchronous_resp.response_status != NULL)
                {
                    *session->synchronous_resp.response_len = response_len;
                    *session->synchronous_resp.response_status = oig_response.status;
                }
                OqtpPostSemaphore();
            }

            if((session->request_tag != NULL) && (session->url_tag != NULL))
            {
                OqtpMemoryRelease(&session->request_tag);
                OqtpMemoryRelease(&session->url_tag);
            }

            /*Remove entry from list (oqtpconnheadptr)*/
            RemoveOqtpRequestFromList(response_message_id);

            /* Reset oqtp session details */
            ResetOqtpSessionDetails(response_message_id);
        }
    }
    else
    {
        OIG_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "OqtpSendResponseStatus", "UnMatched Request Identifier ..close all OQTP sessions"));

        for(i = 0; i < MAX_NUM_CONCURRENT_OQTP_REQUESTS; i++)
        {
            if(oqtp_session_details[i].state == OQTP_SESSION_USED)
            {
                oig_response.request_id = oqtp_session_details[i].request_id;
                oig_response.response_len = 0;
                oig_response.response = oqtp_session_details[i].response;
                response_status = OQTP_ERROR;
        	    OIG_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "OqtpSendResponseStatus", "Closing the request: request_id: %d \n", oqtp_session_details[i].request_id));

                if(oqtp_session_details[i].timer_id != INVALID_TIMER_ID)
                {
                    (void)TimerClearTimerEx(OQTP_TASK, oqtp_session_details[i].timer_id);
                    oqtp_session_details[i].timer_id = INVALID_TIMER_ID;
                }

                if(f_concurrent_oqtp_requests > 0)
                {
                    /* decrement concurrent oqtp requests counter */
                    f_concurrent_oqtp_requests--;
                }

                ConvertOqtpStatusToApiStatus(response_status, &oig_response.status);

                if((oqtp_session_details[i].synch == FALSE) && (oqtp_session_details[i].oqtpCBFuncPtr != NULL))
                {
                    oqtp_session_details[i].oqtpCBFuncPtr(oig_response);
                }
                else
                {
                    if(oqtp_session_details->synchronous_resp.response_len != NULL &&
                       oqtp_session_details->synchronous_resp.response_status != NULL)
                    {
                        *oqtp_session_details[i].synchronous_resp.response_len = response_len;
                        *oqtp_session_details[i].synchronous_resp.response_status = oig_response.status;
                    }
                    OqtpPostSemaphore();
                }

                if((oqtp_session_details[i].request_tag != NULL) && (oqtp_session_details[i].url_tag != NULL))
                {
                    OqtpMemoryRelease(&oqtp_session_details[i].request_tag);
                    OqtpMemoryRelease(&oqtp_session_details[i].url_tag);
                }

                /*Remove entry from list (oqtpconnheadptr)*/
                RemoveOqtpRequestFromList(oqtp_session_details[i].oqtp_req_id);

                /* Reset oqtp session details */
                ResetOqtpSessionDetails(oqtp_session_details[i].oqtp_req_id);
            }
        }
    }
}



/******************************************************************
 * Function Name    : ReportOqtpErrorStatus
 * Description      : converts oqtp error to diagnostics error codes
 *                    and reports the same for error logging
 *
 * Parameters       : IN ULONG oqtp_error
 * Returns          : None
 *
*******************************************************************/
static void ReportOqtpErrorStatus(ULONG oqtp_error)
{
    DIAG_ERROR_INFO error_info = {0};

    switch(oqtp_error)
    {
        case  OQTP_PROTOCOL_ERROR:
        case  OQTP_ERROR:
        case  OQTP_EBUF:
        case  OQTP_ESOCK:
        case  OQTP_EINVAL:
             error_info.error_code = OIG_OQTP_ERRORS;
        break;
        case OQTP_TIMEOUT:
             error_info.error_code = OIG_SERVER_UNREACHEABLE;
        break;
        case  OQTP_SUCCESS:
             error_info.error_code = DIAG_NO_ERROR;
        break;
        default:
             error_info.error_code = OIG_UNSPECIFIED;
        break;
    }

    StoreDiagErrorInfo(OIG, &error_info, 1);
}

/******************************************************************
 * Function Name:ConvertOqtpStatusToApiStatus
 *
 * Description:converts oqtp status to api status
 *
 * Parameters: oqtp response_status
 * Returns:oig_request_status
*******************************************************************/
static STATUS ConvertOqtpStatusToApiStatus(USHORT response_status, OIG_SERVER_REQUEST_STATUS *oig_request_status)
{
    STATUS status = OK;

    if(oig_request_status == NULL)
    {
        status = ILLEGAL_PARAMETER;
    }
    else
    {
        ReportOqtpErrorStatus(response_status);

        switch(response_status)
        {
            /* Recvieved size from server is <= 0*/
            case OQTP_PROTOCOL_ERROR:
            /* Recieved packet which is neither DATA or ERROR packet*/
            case OQTP_ERROR:
                *oig_request_status = OIG_RESPONSE_NOT_OK;
				OIG_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ConvertOqtpStatusToApiStatus", "OQTP_ERROR"));
                break;

             /* ERROR Packet as bad request has been sent*/
            case OQTP_BAD_REQUEST:
				OIG_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ConvertOqtpStatusToApiStatus", "OQTP_BAD_REQUEST"));
                *oig_request_status = OIG_BAD_REQUEST;
                break;

            /* Response Buffer allocated by application is nt sufficient to fill response data*/
            case OQTP_EBUF:
				OIG_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ConvertOqtpStatusToApiStatus", "OQTP_EBUF (NO Buffer space)"));
                *oig_request_status = OIG_NO_BUFFER_SPACE;
                break;

            /* Unable to open the socket or send the request*/
            case OQTP_ESOCK:
				OIG_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ConvertOqtpStatusToApiStatus", "OQTP_ESOCK (socket error)"));
                *oig_request_status = OIG_SOCKET_ERROR;
                break;

            /* Got response from OIG server*/
            case OQTP_SUCCESS:
				OIG_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ConvertOqtpStatusToApiStatus", "OQTP_SUCCESS"));
                *oig_request_status = OIG_RESPONSE_OK;
                break;

            /* Timeout Occured */
            case OQTP_TIMEOUT:
				OIG_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ConvertOqtpStatusToApiStatus", "OQTP_TIMEOUT (Request Timed Out)"));
                *oig_request_status = OIG_RECV_TIMEDOUT;
                break;

            /* Ethernet cable plugged out */
            case OQTP_NETWORK_CONNECTIVITY_LOST:
				OIG_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ConvertOqtpStatusToApiStatus", "OQTP_NETWORK_CONNECTIVITY_LOST"));
                *oig_request_status = OIG_NETWORK_CONNECTIVITY_LOST;
                break;

            /* Name resolution failed */
            case OQTP_NAME_RESOLUTION_FAILED:
				OIG_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ConvertOqtpStatusToApiStatus", "OQTP_NAME_RESOLUTION_FAILED"));
                *oig_request_status = OIG_NAME_RESOLUTION_FAILED;
                break;

            case OQTP_INTERNAL_ERROR:
				OIG_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ConvertOqtpStatusToApiStatus", "OQTP_INTERNAL_ERROR"));
                *oig_request_status = OIG_INTERNAL_ERROR;
                break;

            case OQTP_INSUFFICIENT_MEMORY:
				OIG_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ConvertOqtpStatusToApiStatus", "OQTP_INSUFFICIENT_MEMORY"));
                *oig_request_status = OIG_INSUFFICIENT_MEMORY;
                break;

            case OQTP_SGW_CARD_STATUS_FAIL:
                *oig_request_status = OIG_SGW_CARD_STATUS_FAIL;
                break;

            case OQTP_SGW_ERROR:
                *oig_request_status = OIG_SGW_ERROR;
                break;

            case OQTP_SGW_CARD_IN_PROGRESS:
                *oig_request_status = OIG_SGW_CARD_IN_PROGRESS;
                break;

            case OQTP_SGW_CARD_NOT_ENOUGH_BUFFER_SPACE:
                *oig_request_status = OIG_SGW_CARD_NOT_ENOUGH_BUFFER_SPACE;
                break;

            case OQTP_SGW_CARD_AUTHENTICATION_FAILED:
                *oig_request_status = OIG_SGW_CARD_AUTHENTICATION_FAILED;
                break;

            case OQTP_SGW_CARD_COMMUNICATION_TIMEOUT:
                *oig_request_status = OIG_SGW_CARD_COMMUNICATION_TIMEOUT;
                break;

            case OQTP_SGW_CARD_DATA_INVALID:
                *oig_request_status = OIG_SGW_CARD_DATA_INVALID;
                break;

            case OQTP_SGW_CARD_NO_FREE_BUFFER:
                *oig_request_status = OIG_SGW_CARD_NO_FREE_BUFFER;
                break;

            case OQTP_SGW_CARD_INVALID_ID:
                *oig_request_status = OIG_SGW_CARD_INVALID_ID;
                break;

            case OQTP_SGW_CARD_INVALID_CHALLENGE:
                *oig_request_status = OIG_SGW_CARD_INVALID_CHALLENGE;
                break;

            case OQTP_SGW_CARD_BUFFER_OVERFLOW:
                *oig_request_status = OIG_SGW_CARD_BUFFER_OVERFLOW;
                break;

            case OQTP_SGW_CARD_SEND_OVERFLOW:
                *oig_request_status = OIG_SGW_CARD_SEND_OVERFLOW;
                break;

            case OQTP_SGW_CARD_SEND_FAILURE:
                *oig_request_status = OIG_SGW_CARD_SEND_FAILURE;
                break;

            default:
                *oig_request_status = OIG_SERVER_NOT_AVAILABLE;
                break;
        }
    }
    return status;
}

/******************************************************************
 * Function Name:GetServerIPAndPortNumberByRequestID
 *
 * Description      : Retrieve server IP details
                      based on request_id
 * Parameters       : Input - Request Identifier
 * Returns          : Pointer to server IP details
 *
*******************************************************************/
void *GetOQTPServerIPDetailsByRequestID(USHORT request_id)
{
    OQTPConnEntryPtr temp = NULL;
    struct sockaddr_in *temp_server_addr = NULL;

    if(oqtpConnHeadPtr != NULL)
    {
        temp = oqtpConnHeadPtr;
        while(temp != NULL)   /* Not the last node */
        {
            if(temp->oqtp_req_id == request_id)
            {
                temp_server_addr = &(temp->fconRemoteAddress);
                break;
            }
            /* Not yet found the node...so move on */
            temp = temp->next;
        }
    }
    else
    {
        OIG_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "GetServerIPAndPortNumberByRequestID", "request_id: %d..EMPTY LIST",request_id));
    }

    return((void *)temp_server_addr);
}

/******************************************************************
 * Function Name: ClearBufferAndResetOqtpConnEntries
 * Description:   Clears Buffer which has partial data and
                  resets the oqtp connection entry details in
                  case of timeout happens while waiting for response
                  from server.
 * Parameters:    request_id[IN]: request identifier
 *
 * Returns:       OK /NOT_OK
*******************************************************************/
STATUS ClearBufferAndResetOqtpConnEntries(USHORT oqtp_request_id)
{
    OQTPConnEntryPtr temp = NULL;
    STATUS ret_val = NOT_OK;

    if(oqtpConnHeadPtr != NULL)
    {
        temp = oqtpConnHeadPtr;
        while(temp != NULL)   /* Not the last node */
        {
            if(temp->oqtp_req_id == oqtp_request_id)
            {
                temp->fconBufferSize = temp->fconBufferSize + temp->fconRecvSize;

                memset((void *)temp->fconBufferPtr, 0, temp->fconBufferSize);

                temp->fconRecvSize = 0;
                temp->fconEndFlag = 0;
                temp->fconLastpacketFirstflag = 0;
                temp->fconNewline = 0;
                temp->fconPrevchar = -1;
                temp->fconLastBlockNo = -1;
                temp->fconBlockNum = 0;

                ret_val = OK;
                break;
            }

            /* Not yet found the node...so move on */
            temp = temp->next;
        }
    }
    else
    {
        OIG_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ClearBufferAndResetOqtpConnEntries", "oqtp_request_id: %d..Not Found in List", oqtp_request_id));
    }
    return ret_val;
}

/**********************************************************************
 *
 *  Function Name : GetOqtpReqIdByClientReqId
 *
 *  Description   :  This function retrieves the oqtp request id
                     given the client request id
 *  Parameters    : request_id[IN] - client request id
 *                  oqtp_req_id[OUT] - oqtp request id internal to oqtp module
 *  Returns       :
 *                  OK     -   Succes
 *                  NOT_OK -   Failure
 *
 ***********************************************************************/
STATUS GetOqtpReqIdByClientReqId(USHORT request_id, USHORT *oqtp_req_id)
{
    USHORT i;
    STATUS status = NOT_OK;

    if (oqtp_req_id != NULL)
    {
        for(i = 0; i < MAX_NUM_CONCURRENT_OQTP_REQUESTS; i++)
        {
            if(oqtp_session_details[i].request_id == request_id)
            {
                *oqtp_req_id = oqtp_session_details[i].oqtp_req_id;
                status = OK;
                break;
            }
        }
    }
    OIG_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "GetOqtpReqIdByClientReqId", "status: %d", status));

    return status;
}

 /*******************************************************************************
 *
 *  Function Name : GetOqtpRequestIdentifier
 *  Description   : This function returns unique request identifier
 *  Parameters    : Output - oqtp_request_id
 *  Changes       : Increments the oqtp_request_id
 *  Returns       : Returns unique request identifier
 *
 ******************************************************************************/
void GetOqtpRequestIdentifier(USHORT *oqtp_request_id)
{
    static USHORT oqtp_request_identifier = 1;

    /* Request message identifier used to
        track and match request/responses,
        value should be 0 - 32767 */
    if(oqtp_request_identifier > MAX_REQUEST_ID_VALUE)
    {
        oqtp_request_identifier = 1;
    }
    *oqtp_request_id = oqtp_request_identifier++;

}

#else
static char dummy = 0;
#endif

