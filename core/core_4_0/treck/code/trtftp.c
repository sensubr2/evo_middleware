/*
 * Copyright Notice:
 * Copyright Elmic Systems USA Inc. 1997, 1998, 1999, 2000, 2001.
 * No portions or the complete contents of this file may be copied or
 * distributed in any form (including but not limited to printed or electronic
 * forms) without the expressed written consent of Elmic Systems USA Inc.
 * Copyright laws and International Treaties protect the contents of this
 * file. Unauthorized use is prohibited. All rights reserved.
 *
 * Description: TFTP Client Protocol
 * Filename: trtftp.c
 * Author:
 * Date Created:
 *
 * Modification History
 * Date: $Date:   Feb 10 2003 15:43:04  $
 * Author:
 * Version:  $Revision:   1.7  $
 * Description:
 *
 */

/* ANSI includes */
#include <string.h>

/* Intramodule includes */
#include "trsocket.h"
#include "trmacro.h"
#include "trtype.h"
#include "trproto.h"
#include "trglobal.h"

#define TM_TFTP_PORT tm_const_htons(2000)

#define TM_TFTP_TIMEOUT_VAL 5
#define TM_TFTP_RETRY_TIME  5
#define TM_TFTP_CB_TIMEOUT  0x4000

/* Packet Size */
#define TM_TFTP_SEGSIZE 512
#define TM_TFTP_PKTSIZE (TM_TFTP_SEGSIZE+4)

/*
 * TFTP commands:
 * RRQ, WRQ, DATA, ACK, ERROR
 */

/* TFTP commands (used as index in tlFtpdCmdArray[]) */
#define TM_TFTP_RRQ   1
#define TM_TFTP_WRQ   2
#define TM_TFTP_DATA  3
#define TM_TFTP_ACK   4
#define TM_TFTP_ERR   5

/*
 * Error codes.
 */
#define TM_TFTP_EUNDEF     0       /* not defined */
#define TM_TFTP_ENOTFOUND  1       /* file not found */
#define TM_TFTP_EACCESS    2       /* access violation */
#define TM_TFTP_ENOSPACE   3       /* disk full or allocation exceeded */
#define TM_TFTP_EBADOP     4       /* illegal TFTP operation */
#define TM_TFTP_EBADID     5       /* unknown transfer ID */
#define TM_TFTP_EEXISTS    6       /* file already exists */
#define TM_TFTP_ENOUSER    7       /* no such user */

struct errmsg {
    int e_code;
    char    *e_msg;
};

static struct errmsg errmsgs[] = {
    { TM_TFTP_EUNDEF,   "Undefined error code" },
    { TM_TFTP_ENOTFOUND,    "File not found" },
    { TM_TFTP_EACCESS,  "Access violation" },
    { TM_TFTP_ENOSPACE, "Disk full or allocation exceeded" },
    { TM_TFTP_EBADOP,   "Illegal TFTP operation" },
    { TM_TFTP_EBADID,   "Unknown transfer ID" },
    { TM_TFTP_EEXISTS,  "File already exists" },
    { TM_TFTP_ENOUSER,  "No such user" },
    { -1,       0 }
};

#ifdef TM_LINT
LINT_UNREF_MEMBER_BEGIN
#endif/* TM_LINT */
typedef struct tsTftpConnEntry
{
    ttTimerPtr                      fconTimerPtr;
    ttSockAddrIn                    fconRemoteAddress;
    char TM_FAR *                   fconBufferPtrTop;
    char TM_FAR *                   fconBufferPtr;
    ttVoid                          (*fconFunction)(void);
    ttUser32Bit                     fconBufferSize;
    ttUser32Bit                     fconRecvSize;
    tt32Bit                         fconTimeCount;
    int                             fconSendSize;
    int                             fconCBFlag;
    tt16Bit                         fconEndFlag;
    tt16Bit                         fconBlockNum;
    tt16Bit                         fconMode;
    char                            fconSendBuf[TM_TFTP_PKTSIZE];
    char                            fconPrevchar;
    tt8Bit                          fconNewline;
    tt8Bit                          padding[1];
    ttUser8Bit                      fconnNdsFlags;
} ttTftpConnEntry;
#ifdef TM_LINT
LINT_UNREF_MEMBER_END
#endif/* TM_LINT */

typedef ttTftpConnEntry TM_FAR * ttTftpConnEntryPtr;

/* Indicates whether the TFTP is executing */
static tt8Bit           tlTftpExecuting;
static ttTftpConnEntryPtr   tlTftpConnHeadPtr;
/* Tftp connections Idle timeout */
static tt32Bit          tlTftpIdleTimeout;
/* Tftp Retry Max Time */
static tt32Bit          tlTftpRetry;
/* Tftp listening descriptor */
static int              tlTftpListenDesc;
/* Tftp Recv Pending Num*/
static int              tlTftpPendingRecv;
/* Pend counting semaphore for the FTPD */
static ttPendEntry      tlTftpPendSem;

static int              tlTftpExecut;
static ttUser32Bit      tlTftpRetCode;
static char             tlTftpBuf[TM_TFTP_PKTSIZE];

#if ( (defined(TM_LOCK_NEEDED) || defined(TM_PEND_POST_NEEDED)) )
static ttLockEntry      tlTftpExecuteLockEntry;
/* Tftp blocking or non blocking */
static int              tlTftpBlockingState;
#endif  /* ( (defined(TM_LOCK_NEEDED) || defined(TM_PEND_POST_NEEDED))  */

/*
 * TFTP Packet Formats (RFC 1350):
 *
 * RRQ/WRQ Packet:
 *
 *     2 bytes    string    1 byte     string    1 byte
 *   ----------------------------------------------------
 *   | opcode | filename |    0    |   Mode   |    0    |
 *   ----------------------------------------------------
 *
 * DATA Packet:
 *
 *     2 bytes    2 bytes      n bytes
 *   ------------------------------------
 *   | opcode  |  block #  |  data      |
 *   ------------------------------------
 *
 * ACK Packet:
 *
 *     2 bytes    2 bytes
 *   ----------------------
 *   | opcode  |  block # |
 *   ----------------------
 *
 * ERROR Packet:
 *
 *     2 bytes    2 bytes       string     1 byte
 *   ----------------------------------------------
 *   | opcode  | errorcode |  errormesg  |   0    |
 *   ----------------------------------------------
 *
 */


typedef struct  tsTftpHdr {
    tt16Bit th_opcode;      /* packet type */
    union {
        tt16Bit tu_block;   /* block # */
        tt16Bit tu_code;    /* error code */
        ttUChar tu_stuff[1];    /* request packet stuff */
    } th_u;
    ttUChar th_data[1];     /* data or error string */
} ttTftpHdr;

#define th_block    th_u.tu_block
#define th_code     th_u.tu_code
#define th_stuff    th_u.tu_stuff
#define th_msg      th_data

static void tfTftpXmitfile(void);
static void tfTftpRecvfile(void);
static int  tfTftpMakeRequest(int req, char *name,
                              ttTftpHdr *tp, unsigned short mode);
static int  tfTftpAckSend(int retry);
static int  tfTftpDataSend(int *size);
static void tfTftpCloseListen (void);
static void tfTftpSignalRecvCtrl(int listenDesc, int flags);
static void tfTftpExecute (void);
static void tfTftpTimeout(ttVoidPtr ParamPtr);
static int  tfTftpRetrySend(void);
static void tfTftpErrorSend(ttSockAddrIn RemoteAddress, int error);
static void tfTftpSignalTimeout(ttVoidPtr ParamPtr);

/*
 * tfTftpInit function description:
 * 1. Initialize module variables and the execute lock.
 *
 * Parameters       Meaning
 * None             None
 *
 * Return values    Meaning
 * None             None
 */
void tfTftpInit (void)
{
    tlTftpExecut = 0;
    tlTftpExecuting = TM_8BIT_ZERO;
    tlTftpListenDesc = TM_SOCKET_ERROR;
    tlTftpConnHeadPtr = (ttTftpConnEntryPtr)0;
    tlTftpIdleTimeout = (tt32Bit)((tt32Bit)TM_TFTP_TIMEOUT_VAL*TM_UL(1000));
    tlTftpRetry = TM_TFTP_RETRY_TIME;
/* Initialize the execute lock */
#ifdef TM_LOCK_NEEDED
    tm_bzero((ttVoidPtr)&tlTftpExecuteLockEntry, sizeof(ttLockEntry));
#endif /* TM_LOCK_NEEDED */
}

/*
 * tfTftpGet function description:
 *  1. Make sure that no one else is in the middle of TFTP session
 *  2. Check for valid parameters:
 *       a. mode is either ascii or binary
 *       b. valid blocking mode (on or off)
 *       c. if user wants blocking make sure that pending/posting is enabled
 *     If any of these checks fail, return TM_EINVAL.
 *  3. Lock on TftpExecute.
 *  4. Indicate that we're in the middle of a TFTP session
 *  5. Open and bind to a listening socket, and register recieve callback.

 *  7. If we're in blocking mode, call tfTftpExecute, which will return only
 *     when we're done with this connection.  If in non-blocking mode, return
 *     immediately, and allow the user to call tfTftpUserExecute.
 *  8. Close listening socket.
 *
 * Parameters       Meaning
 * filename         name of file to get from peer
 * remote_addr      address of remote peer
 * tftpbuf          buffer to recieve file into
 * bufsize          size of tftpbuf
 * mode             TM_TYPE_ASCII or TM_TYPE_BINARY
 * blocking         TM_BLOCKING_ON or TM_BLOCKING_OFF
 *
 * Return value
 * amount of data (in bytes) received from peer.
 */
ttUser32Bit tfTftpGet(char TM_FAR *            filename,
                      struct sockaddr TM_FAR * remote_addr,
                      char TM_FAR *            tftpbuf,
                      ttUser32Bit              bufsize,
                      unsigned short           mode,
                      int                      blocking)
{
    return(ExtendedTftpGet(filename,
                           remote_addr,
                           tftpbuf,
                           bufsize,
                           mode,
                           blocking,
                           0));
}

/*
 * ExtendedTftpGet function description:
 *  1. Make sure that no one else is in the middle of TFTP session
 *  2. Check for valid parameters:
 *       a. mode is either ascii or binary
 *       b. valid blocking mode (on or off)
 *       c. if user wants blocking make sure that pending/posting is enabled
 *     If any of these checks fail, return TM_EINVAL.
 *  3. Lock on TftpExecute.
 *  4. Indicate that we're in the middle of a TFTP session
 *  5. Open and bind to a listening socket, and register recieve callback.
 *
 *  7. If we're in blocking mode, call tfTftpExecute, which will return only
 *     when we're done with this connection.  If in non-blocking mode, return
 *     immediately, and allow the user to call tfTftpUserExecute.
 *  8. Close listening socket.
 *
 * Parameters       Meaning
 * filename         name of file to get from peer
 * remote_addr      address of remote peer
 * tftpbuf          buffer to recieve file into
 * bufsize          size of tftpbuf
 * mode             TM_TYPE_ASCII or TM_TYPE_BINARY
 * blocking         TM_BLOCKING_ON or TM_BLOCKING_OFF
 *
 * Return value
 * amount of data (in bytes) received from peer.
 */
ttUser32Bit ExtendedTftpGet(char TM_FAR *filename,
                            struct sockaddr TM_FAR *remote_addr,
                            char TM_FAR *tftpbuf,
                            ttUser32Bit bufsize,
                            unsigned short mode,
                            int blocking,
                            ttUser8Bit nds_flags)
{
    ttTftpConnEntryPtr  tftpConnEntryPtr;
    ttSockAddrIn        sockAddress;
    ttUser32Bit         errorCode;
    int                 addressLength;
    int                 listenDesc;
    int                 tempInt;
    int                 size;
    int                 reqSentBytes;
    ttTftpHdr           *tp;
    ttSockAddrPtrUnion  tempSockAddr;

    tempSockAddr.sockTInPtr = &sockAddress;
    errorCode = TM_ENOERROR;

/*  1. Make sure that no one else is in the middle of a TFTP session */
    if(tlTftpExecut == 1)
    {
        errorCode = TM_TFTP_EXECUT;
        goto tftpGetReturn;
    }

/*  2. Check for valid parameters:
 *       a. mode is either ascii or binary
 *       b. valid blocking mode (on or off)
 *       c. if user wants blocking make sure that pending/posting is enabled
 *     If any of these checks fail, return TM_EINVAL.
 */
    if( ((mode != TM_TYPE_ASCII) && (mode != TM_TYPE_BINARY)) ||
        ((blocking != TM_BLOCKING_ON) && (blocking != TM_BLOCKING_OFF)) ||
        ((blocking == TM_BLOCKING_ON) &&  (tvPendPostEnabled == TM_8BIT_ZERO)))
    {
        errorCode = TM_TFTP_EINVAL;
        goto tftpGetReturn;
    }

/*  3. Lock on TftpExecute. */
    tm_call_lock_wait(&tlTftpExecuteLockEntry);

/*  4. Indicate that we're in the middle of a TFTP session */
    tlTftpExecut = 1;
    tm_bzero(&tlTftpPendSem, sizeof(ttPendEntry));
#ifdef TM_PEND_POST_NEEDED
    tlTftpBlockingState = blocking;
#endif /* TM_PEND_POST_NEEDED */

/*  5. Open and bind to a listening socket, and register recieve callback. */
    listenDesc = socket(AF_INET, SOCK_DGRAM, IP_PROTOUDP);
    if (listenDesc != TM_SOCKET_ERROR)
    {
        tlTftpListenDesc = listenDesc;
/* Non blocking state */
        (void)tfBlockingState(listenDesc, TM_BLOCKING_OFF);
        addressLength = sizeof(struct sockaddr);
        errorCode = (ttUser32Bit) getsockname(listenDesc,
                                    tempSockAddr.sockPtr,
                                    &addressLength);
        if (errorCode == TM_ENOERROR)
        {
            tempInt = 1;
            errorCode = (ttUser32Bit)setsockopt( listenDesc,
                                                 SOL_SOCKET,
                                                 SO_REUSEADDR,
                                                 (const char TM_FAR *)&tempInt,
                                                 sizeof(int) );
            if (errorCode == TM_ENOERROR)
            {
/* TFTP client port */
                sockAddress.ssin_family=AF_INET;
                /* sockAddress.ssin_port = TM_TFTP_PORT; */
/* Bind to client port */
                errorCode = (ttUser32Bit)
                            bind( listenDesc,
                                tempSockAddr.sockPtr,
                                sizeof(struct sockaddr));
                if (errorCode == TM_ENOERROR)
                {
                    tftpConnEntryPtr = (ttTftpConnEntryPtr)
                                (tm_get_raw_buffer(sizeof(ttTftpConnEntry)));
                    if( tftpConnEntryPtr != (ttTftpConnEntryPtr)0)
                    {
                        tm_bzero(tftpConnEntryPtr, sizeof(ttTftpConnEntry));
                        tm_bcopy(remote_addr,
                                 &(tftpConnEntryPtr->fconRemoteAddress),
                                 sizeof(ttSockAddrIn));
                        tftpConnEntryPtr->fconBufferPtrTop = tftpbuf;
                        tftpConnEntryPtr->fconBufferPtr = tftpbuf;
                        tftpConnEntryPtr->fconBufferSize = bufsize;
                        tftpConnEntryPtr->fconRecvSize = 0;
                        tftpConnEntryPtr->fconEndFlag = 0;
                        tftpConnEntryPtr->fconNewline = 0;
                        tftpConnEntryPtr->fconPrevchar = -1;
                        tftpConnEntryPtr->fconCBFlag = 0;
                        tftpConnEntryPtr->fconMode = mode;
                        tftpConnEntryPtr->fconBlockNum = 0;
                        tftpConnEntryPtr->fconFunction = tfTftpRecvfile;
                        tftpConnEntryPtr->fconnNdsFlags = nds_flags;
                        tlTftpConnHeadPtr = tftpConnEntryPtr;
                        tlTftpPendingRecv = 0;
                        tlTftpConnHeadPtr->fconTimeCount = 0;
                        tlTftpConnHeadPtr->fconTimerPtr =
                            tfTimerAdd(
                                tfTftpSignalTimeout,
                                (ttVoidPtr)tlTftpConnHeadPtr,
                                tlTftpIdleTimeout, 0);

                        errorCode = (ttUser32Bit)
                                    tfRegisterSocketCB( listenDesc,
                                        tfTftpSignalRecvCtrl,
                                        TM_CB_RECV);

                       if (errorCode == TM_ENOERROR)
                        {

                            tp = (ttTftpHdr*)tftpConnEntryPtr->fconSendBuf;
                            size = tfTftpMakeRequest(TM_TFTP_RRQ,filename,tp,
                                mode);
                            tftpConnEntryPtr->fconSendSize = size;

/*  6. Send read request (RRQ) to peer. */
                            reqSentBytes = sendto(listenDesc, (char*)tp, size,
                                               MSG_DONTWAIT,
                                               (struct sockaddr*)remote_addr,
                                               sizeof(struct sockaddr));
                            if(reqSentBytes == size)
                            {
                                errorCode = TM_ENOERROR;
/*
 *  7. If we're in blocking mode, call tfTftpExecute, which will return only
 *     when we're done with this connection.  If in non-blocking mode, return
 *     immediately, and allow the user to call tfTftpUserExecute.
 */
#ifdef TM_PEND_POST_NEEDED
                                if (blocking != TM_BLOCKING_OFF)
                                {
                                    tfTftpExecute();
                                    errorCode = tlTftpRetCode;
                                    goto tftpGetUnlock;
                                }
#endif /* TM_PEND_POST_NEEDED */
                            }
                        }
                    }
                }
            }
        }
    }

    if(errorCode != TM_ENOERROR)
    {
        errorCode = TM_TFTP_ESOCK;
/* We unlock, and re-lock in this routine */
        if (listenDesc != TM_SOCKET_ERROR)
        {
/* 8. Close the listening socket */
            (void)tfRegisterSocketCB(tlTftpListenDesc,
                (ttUserSocketCBFuncPtr)0, 0);
            (void)tfClose(tlTftpListenDesc);
            tlTftpListenDesc = TM_SOCKET_ERROR;
        }
    }

#ifdef TM_PEND_POST_NEEDED
tftpGetUnlock:
    tm_call_unlock(&tlTftpExecuteLockEntry);
#endif /* TM_PEND_PORT_NEEDED */

tftpGetReturn:

    return errorCode;
}



/*
 * tfTftpPut function description:
 *  1. Make sure that no one else is in the middle of TFTP session
 *  2. Check for valid parameters:
 *       a. mode is either ascii or binary
 *       b. valid blocking mode (on or off)
 *       c. if user wants blocking make sure that pending/posting is enabled
 *     If any of these checks fail, return TM_EINVAL.
 *  3. Lock on TftpExecute.
 *  4. Indicate that we're in the middle of a TFTP session
 *  5. Open and bind to a listening socket, and register recieve callback.
 *  6. Send write request (WRQ) to peer.
 *  7. If we're in blocking mode, call tfTftpExecute, which will return only
 *     when we're done with this connection.  If in non-blocking mode, return
 *     immediately, and allow the user to call tfTftpUserExecute.
 *  8. Close listening socket.
 *
 * Parameters       Meaning
 *  filename         name of file to send to server
 *  remote_addr      address of remote server
 *  tftpbuf          buffer containing the data to transmit
 *  bufsize          size of tftpbuf (amount of data to send)
 *  mode             TM_TYPE_ASCII or TM_TYPE_BINARY
 *  blocking         TM_BLOCKING_ON or TM_BLOCKING_OFF
 *
 * Return value
 *  amount of data sent to remote server
 */
ttUser32Bit tfTftpPut(char TM_FAR *            filename,
                      struct sockaddr TM_FAR * remote_addr,
                      char TM_FAR *            tftpbuf,
                      ttUser32Bit              bufsize,
                      unsigned short           mode,
                      int                      blocking)
{
    ttTftpConnEntryPtr  tftpConnEntryPtr;
    ttSockAddrIn        sockAddress;
    int                 addressLength;
    ttUser32Bit         errorCode;
    int                 listenDesc;
    int                 tempInt;
    int                 size;
    int                 reqSentBytes;
    ttTftpHdr           *tp;
    ttSockAddrPtrUnion  tempSockAddr;

    tempSockAddr.sockTInPtr = &sockAddress;

    errorCode = TM_ENOERROR;

/*  1. Make sure that no one else is in the middle of TFTP session */
    if(tlTftpExecut == 1)
    {
        errorCode = TM_TFTP_EXECUT;
        goto tftpPutReturn;
    }

/*
 *  2. Check for valid parameters:
 *       a. mode is either ascii or binary
 *       b. valid blocking mode (on or off)
 *       c. if user wants blocking make sure that pending/posting is enabled
 *     If any of these checks fail, return TM_EINVAL.
 */
    if( ((mode != TM_TYPE_ASCII) && (mode != TM_TYPE_BINARY)) ||
        ((blocking != TM_BLOCKING_ON) && (blocking != TM_BLOCKING_OFF)) ||
        ((blocking == TM_BLOCKING_ON) &&  (tvPendPostEnabled == TM_8BIT_ZERO)))
    {
        errorCode = TM_TFTP_EINVAL;
        goto tftpPutReturn;
    }

/*  3. Lock on TftpExecute. */
    tm_call_lock_wait(&tlTftpExecuteLockEntry);

/*  4. Indicate that we're in the middle of a TFTP session  */
    tlTftpExecut = 1;
    tm_bzero(&tlTftpPendSem, sizeof(ttPendEntry));
#ifdef TM_PEND_POST_NEEDED
    tlTftpBlockingState = blocking;
#endif /* TM_PEND_POST_NEEDED */

/*  5. Open and bind to a listening socket, and register recieve callback. */

    listenDesc = socket(AF_INET, SOCK_DGRAM, IP_PROTOUDP);
    if (listenDesc != TM_SOCKET_ERROR)
    {
        tlTftpListenDesc = listenDesc;
/* Non blocking state */
        (void)tfBlockingState(listenDesc, TM_BLOCKING_OFF);
        addressLength = sizeof(struct sockaddr);
        errorCode = (ttUser32Bit) getsockname(listenDesc,
                                    tempSockAddr.sockPtr,
                                    &addressLength);
        if (errorCode == TM_ENOERROR)
        {
            tempInt = 1;
            errorCode = (ttUser32Bit) setsockopt(
                listenDesc,
                SOL_SOCKET,
                SO_REUSEADDR,
                (const char TM_FAR *)&tempInt,
                sizeof(int) );
            if (errorCode == TM_ENOERROR)
            {
/* TFTP client port */
                sockAddress.ssin_family=AF_INET;
                /* sockAddress.ssin_port = TM_TFTP_PORT; */
/* Bind to client port */
                errorCode = (ttUser32Bit)
                            bind( listenDesc,
                                tempSockAddr.sockPtr,
                                sizeof(struct sockaddr));
                if (errorCode == TM_ENOERROR)
                {
                    tftpConnEntryPtr = (ttTftpConnEntryPtr)
                                   tm_get_raw_buffer(sizeof(ttTftpConnEntry));
                    if( tftpConnEntryPtr != (ttTftpConnEntryPtr)0)
                    {
                        tm_bzero(tftpConnEntryPtr, sizeof(ttTftpConnEntry));
                        tm_bcopy(remote_addr,
                                 &tftpConnEntryPtr->fconRemoteAddress,
                                 sizeof(ttSockAddrIn));
                        tftpConnEntryPtr->fconBufferPtr = tftpbuf;
                        tftpConnEntryPtr->fconBufferSize = bufsize;
                        tftpConnEntryPtr->fconEndFlag = 0;
                        tftpConnEntryPtr->fconNewline = 0;
                        tftpConnEntryPtr->fconPrevchar = -1;
                        tftpConnEntryPtr->fconCBFlag = 0;
                        tftpConnEntryPtr->fconMode = mode;
                        tftpConnEntryPtr->fconBlockNum = 0;
                        tftpConnEntryPtr->fconFunction = tfTftpXmitfile;
                        tlTftpConnHeadPtr = tftpConnEntryPtr;
                        tlTftpPendingRecv = 0;
                        tlTftpConnHeadPtr->fconTimeCount = 0;

                        tlTftpConnHeadPtr->fconTimerPtr =
                            tfTimerAdd(tfTftpSignalTimeout,
                            (ttVoidPtr)tlTftpConnHeadPtr, tlTftpIdleTimeout,0);
                        errorCode = (ttUser32Bit)
                                    tfRegisterSocketCB(listenDesc,
                                        tfTftpSignalRecvCtrl,
                                        TM_CB_RECV);
                        if (errorCode == TM_ENOERROR)
                        {

/*  6. Send write request (WRQ) to peer. */
                            tp = (ttTftpHdr*)tftpConnEntryPtr->fconSendBuf;
                            size = tfTftpMakeRequest(TM_TFTP_WRQ, filename,
                                                        tp, mode);
                            tftpConnEntryPtr->fconSendSize = size;
                            reqSentBytes = sendto(listenDesc, (char*)tp,
                                                    size, MSG_DONTWAIT,
                                            (struct sockaddr*)remote_addr,
                                            sizeof(struct sockaddr));
                            if(reqSentBytes == size)
                            {
                                errorCode = TM_ENOERROR;
/*
 *  7. If we're in blocking mode, call tfTftpExecute, which will return only
 *     when we're done with this connection.  If in non-blocking mode, return
 *     immediately, and allow the user to call tfTftpUserExecute.
 */
#ifdef TM_PEND_POST_NEEDED
                                if (blocking != TM_BLOCKING_OFF)
                                {
                                    tfTftpExecute();
                                    errorCode = tlTftpRetCode;
                                    goto tftpPutUnlock;
                                }
#endif /* TM_PEND_POST_NEEDED */
                            }
                        }
                    }
                }
            }
        }
    }
    if(errorCode != TM_ENOERROR)
    {
        errorCode = TM_TFTP_ESOCK;
        if (listenDesc != TM_SOCKET_ERROR)
        {
/*  8. Close listening socket. */
            (void)tfRegisterSocketCB(tlTftpListenDesc,
                (ttUserSocketCBFuncPtr)0, 0);
            (void)tfClose(tlTftpListenDesc);
            tlTftpListenDesc = TM_SOCKET_ERROR;
        }
    }

#ifdef TM_PEND_POST_NEEDED
tftpPutUnlock:
    tm_call_unlock(&tlTftpExecuteLockEntry);
#endif /* TM_PEND_POST_NEEDED */

tftpPutReturn:
    return errorCode;
}

/*
 * tfTftpSignalRecvCtrl function description:
 *  This routine is called when data is recieved.
 *  1. Lock executeLockEntry.
 *  2. If we're in blocking state, post to wake up recieve processing
 *     task.
 *  3. Unlock executeLockEntry.
 *
 * Parameters       Meaning
 *  listenDesc       listening socket corresponding to this signal
 *  flags            what the hell does this do?
 *
 * Return values    Meaning
 * None             None
 */
static void tfTftpSignalRecvCtrl(int listenDesc, int flags)
{
    flags = flags;
    tm_call_lock_wait(&tlTftpExecuteLockEntry);

    if(tlTftpListenDesc == listenDesc)
    {
        tlTftpPendingRecv++;
#ifdef TM_PEND_POST_NEEDED
        if (tlTftpBlockingState != TM_BLOCKING_OFF)
        {
/* Post */
            tm_post( &tlTftpPendSem,
                           &tlTftpExecuteLockEntry,
                           TM_ENOERROR );
        }
#endif /* TM_PEND_POST_NEEDED */
    }
    tm_call_unlock(&tlTftpExecuteLockEntry);
}


/*
 * tfTftpUserExecute function description:
 *  Execute the TFTP client main loop. Call valid only if tfTftpUserStart had
 *  been called in non blocking mode, and nobody is currently executing the
 *  TFTP client code main loop.
 *
 * Parameters       Meaning
 * None             None
 *
 * Return value
 *  error code
 */
ttUser32Bit tfTftpUserExecute (void)
{
    ttUser32Bit errorCode;

    tm_call_lock_wait(&tlTftpExecuteLockEntry);
    if(tlTftpExecut == 1)
    {
        if ( (tlTftpListenDesc != TM_SOCKET_ERROR)
            && (tlTftpExecuting == TM_8BIT_ZERO) )
        {
            tfTftpExecute();
            errorCode = TM_TFTP_EXECUT;
        }
        else
        {
            errorCode = TM_TFTP_ERROR;
        }
    }
    else
    {
        errorCode = tlTftpRetCode;
    }
    tm_call_unlock(&tlTftpExecuteLockEntry);
    return errorCode;
}

/*
 * tfTftpExecute function description:
 *  Performs all TFTP processing.  If in blocking mode, this routine will exit
 *  only when we're done with the current transfer.  If in non-blocking mode,
 *  we'll return immediately.
 *
 * Parameters       Meaning
 * None             None
 *
 * Return values    Meaning
 * None             None
 */
static void tfTftpExecute (void)
{

    tlTftpExecuting = TM_8BIT_YES;
    do
    {
        while (tlTftpPendingRecv != 0)
        {
            tm_call_unlock(&tlTftpExecuteLockEntry);
            tlTftpConnHeadPtr->fconFunction();
            tm_call_lock_wait(&tlTftpExecuteLockEntry);
            tlTftpPendingRecv--;
        }

        if(tlTftpConnHeadPtr->fconCBFlag == TM_TFTP_CB_TIMEOUT)
        {
            tlTftpConnHeadPtr->fconCBFlag = 0;
            tfTftpTimeout(tlTftpConnHeadPtr);
        }

/* No more work to do. Check whether the user has stopped the TFTP client */
        if (tlTftpListenDesc == TM_SOCKET_ERROR)
        {
/* User stopped the TFTP client */
            tlTftpExecuting = TM_8BIT_ZERO;
        }
        else
/* No more work to do, and TFTP client still up, pend if allowed */
        {
#ifdef TM_PEND_POST_NEEDED
            if (tlTftpBlockingState != TM_BLOCKING_OFF)
            {
                (void)tm_pend(&tlTftpPendSem, &tlTftpExecuteLockEntry);
            }
            else
#endif /* TM_PEND_POST_NEEDED */
            {
/* otherwise, exit the loop */
                tlTftpExecuting = TM_8BIT_ZERO;
            }
        }
    } while ( tlTftpExecuting != TM_8BIT_ZERO );
}

/*
 * tfTftpSetTimeout function description:
 *  Set TFTP timeout and retry parameters.
 *
 * Parameters       Meaning
 *  timeout          time (in seconds) before resending a packet
 *  retry            maximum amount of time (in seconds) to wait for a packet
 *
 * Return value
 *  error code
 */
int tfTftpSetTimeout(int timeout, int retry)
{
    int errorCode;

    if(tlTftpExecut == 0)
    {
        tlTftpIdleTimeout = (tt32Bit)((tt32Bit)timeout*TM_UL(1000));
        tlTftpRetry = (tt32Bit)retry;
        errorCode = TM_TFTP_SUCCESS;
        goto tftpSetTimeoutReturn;
    }
    else
    {
        errorCode = (int) TM_TFTP_EXECUT;
        goto tftpSetTimeoutReturn;
    }

tftpSetTimeoutReturn:
    return errorCode;
}


/*
 * tfTftpRecvfile function description:
 *  Called from TFTP main execution loop.  Recieves TFTP data and does
 *  appropriate translation (if ASCII) and processing (if error,xRQ,etc).
 *
 *
 * Parameters       Meaning
 * None             None
 *
 * Return values    Meaning
 * None             None
 */
static void tfTftpRecvfile(void)
{
    int                 fromlen;
    int                 size;
    int                 retry;
    int                 cnt;
    int                 errorCode = TM_SOCKET_ERROR;
    char                c;
    char                *p;
    static char         buf[TM_TFTP_PKTSIZE];
    ttTftpHdr           *rp;
    ttTimerPtr          timerPtr;
    ttSockAddrPtrUnion  tempSockAddr;
    tt16Bit     block_no;  /* RMAC */

    tempSockAddr.sockTInPtr = &tlTftpConnHeadPtr->fconRemoteAddress;

    tm_lock_wait(&tlTftpExecuteLockEntry);
    fromlen = sizeof(struct sockaddr);
    size = recvfrom(tlTftpListenDesc, buf, sizeof(buf), 0,
                     tempSockAddr.sockPtr,
                     &fromlen);
    timerPtr = tlTftpConnHeadPtr->fconTimerPtr;
    tm_timer_remove(timerPtr);
    tlTftpConnHeadPtr->fconTimerPtr = TM_TMR_NULL_PTR;
    if(size <= 0)
    {
        tlTftpExecut = 0;
        tlTftpRetCode = TM_TFTP_PROTOCOL_ERROR;
        tfTftpCloseListen();
        tm_free_raw_buffer((ttRawBufferPtr)tlTftpConnHeadPtr);
        goto tftpRecvUnlock;
    }
    size = size - 4;
    rp = (ttTftpHdr*)buf;
    rp->th_opcode = ntohs(rp->th_opcode);
 /* rp->th_block = ntohs(rp->th_block);           RMAC */
    block_no = ntohs( *((tt16Bit *)&buf[2]) ); /* RMAC */
    if(rp->th_opcode == TM_TFTP_ERR)
    {
        tlTftpExecut = 0;
        tlTftpRetCode = TM_TFTP_ERROR;
        tfTftpCloseListen();
        tm_free_raw_buffer((ttRawBufferPtr)tlTftpConnHeadPtr);
        goto tftpRecvUnlock;
    }
    if( (rp->th_opcode == TM_TFTP_DATA) &&
            (block_no == ((tlTftpConnHeadPtr->fconBlockNum + 1)&0xFFFF)) )  /* RMAC */
         /* (rp->th_block == ((tlTftpConnHeadPtr->fconBlockNum + 1)&0xFFFF)) ) RMAC */
    {
        tlTftpConnHeadPtr->fconBlockNum =
            (unsigned short) ((tlTftpConnHeadPtr->fconBlockNum+1) & 0xFFFF);
        if((ttUser32Bit) size > tlTftpConnHeadPtr->fconBufferSize)
        {
            tlTftpExecut = 0;
            tlTftpRetCode = TM_TFTP_EBUF;
            goto tfTftpRecvfileEnd;
        }

        if(tlTftpConnHeadPtr->fconMode == TM_TYPE_BINARY)
        {
         /* tm_bcopy(rp->th_data, tlTftpConnHeadPtr->fconBufferPtr, size);     RMAC */
            tm_bcopy(&buf[4], tlTftpConnHeadPtr->fconBufferPtr, size);      /* RMAC */
            tlTftpConnHeadPtr->fconBufferSize =
                tlTftpConnHeadPtr->fconBufferSize - (ttUser32Bit)size;
            tlTftpConnHeadPtr->fconBufferPtr =
                tlTftpConnHeadPtr->fconBufferPtr + size;
            tlTftpConnHeadPtr->fconRecvSize =
                tlTftpConnHeadPtr->fconRecvSize + (ttUser32Bit)size;
        }
        else
        {
         /* p = (char*)rp->th_data;    RMAC */
            p = &buf[4];            /* RMAC */
            cnt = size;
            while(cnt--)
            {
                c = *p++;
                if(tlTftpConnHeadPtr->fconPrevchar == '\r')
                {
                    if(c == '\n')
                    {
                        tm_bcopy((char TM_FAR*)&c,
                            tlTftpConnHeadPtr->fconBufferPtr,1);
                        tlTftpConnHeadPtr->fconBufferSize =
                            tlTftpConnHeadPtr->fconBufferSize - 1;
                        tlTftpConnHeadPtr->fconBufferPtr =
                            tlTftpConnHeadPtr->fconBufferPtr + 1;
                        tlTftpConnHeadPtr->fconRecvSize =
                            tlTftpConnHeadPtr->fconRecvSize + 1;
                        goto tfTftpRecvfileSkip;
                    }
                    else
                    {
                        if(c == '\0')
                        {
                            tm_bcopy((char TM_FAR*)
                                &tlTftpConnHeadPtr->fconPrevchar,
                                tlTftpConnHeadPtr->fconBufferPtr,1);
                            tlTftpConnHeadPtr->fconBufferSize =
                                tlTftpConnHeadPtr->fconBufferSize - 1;
                            tlTftpConnHeadPtr->fconBufferPtr =
                                tlTftpConnHeadPtr->fconBufferPtr + 1;
                            tlTftpConnHeadPtr->fconRecvSize =
                                tlTftpConnHeadPtr->fconRecvSize + 1;
                            goto tfTftpRecvfileSkip;
                        }
                        else
                        {
                            tm_bcopy((char TM_FAR*)
                                &tlTftpConnHeadPtr->fconPrevchar,
                                tlTftpConnHeadPtr->fconBufferPtr, 1);
                            tlTftpConnHeadPtr->fconBufferSize =
                                tlTftpConnHeadPtr->fconBufferSize - 1;
                            tlTftpConnHeadPtr->fconBufferPtr =
                                tlTftpConnHeadPtr->fconBufferPtr + 1;
                            tlTftpConnHeadPtr->fconRecvSize =
                                tlTftpConnHeadPtr->fconRecvSize + 1;
                        }
                    }
                }
                if(c != '\r'){
                    tm_bcopy(
                        (char TM_FAR*)&c, tlTftpConnHeadPtr->fconBufferPtr, 1);
                    tlTftpConnHeadPtr->fconBufferSize =
                        tlTftpConnHeadPtr->fconBufferSize - 1;
                    tlTftpConnHeadPtr->fconBufferPtr =
                        tlTftpConnHeadPtr->fconBufferPtr + 1;
                    tlTftpConnHeadPtr->fconRecvSize =
                        tlTftpConnHeadPtr->fconRecvSize + 1;
                }
tfTftpRecvfileSkip:
                tlTftpConnHeadPtr->fconPrevchar = c;
            }
        }
        if(size == TM_TFTP_SEGSIZE)
        {
            retry = 1;
        }
        else
        {
            retry = 0;
        }
/*
 *  If the nds_flags field specifies no ACK on transfers less than 512 bytes
 *  donot send the ACK.
 */
        if(!(tlTftpConnHeadPtr->fconnNdsFlags & NDS_TRECK_TFTP_ALLOW_NO_ACK) ||
           (size == TM_TFTP_SEGSIZE))
        {
            errorCode = tfTftpAckSend(retry);
        }

        if( (size < TM_TFTP_SEGSIZE) || (errorCode != TM_ENOERROR) )
        {
            tlTftpExecut = 0;
            tlTftpRetCode = tlTftpConnHeadPtr->fconRecvSize;

tfTftpRecvfileEnd:
            tfTftpCloseListen();
            tm_free_raw_buffer((ttRawBufferPtr)tlTftpConnHeadPtr);
        }
    }
    else
    {
        if( (rp->th_opcode == TM_TFTP_DATA) &&
            (tlTftpConnHeadPtr->fconBlockNum == block_no) )     /* RMAC */
        /*  (tlTftpConnHeadPtr->fconBlockNum == rp->th_block) )    RMAC */
        {
            errorCode = tfTftpRetrySend();
            if(errorCode != TM_ENOERROR )
            {
                tlTftpExecut = 0;
                tlTftpRetCode = TM_TFTP_ERROR;
                tfTftpCloseListen();
                tm_free_raw_buffer((ttRawBufferPtr)tlTftpConnHeadPtr);
            }
        }
        else
        {
            if (rp->th_opcode != TM_TFTP_ERR)
            {
                tfTftpErrorSend(tlTftpConnHeadPtr->fconRemoteAddress,
                    TM_TFTP_EBADOP);
            }
            tlTftpExecut = 0;
            tlTftpRetCode = TM_TFTP_ERROR;
            tfTftpCloseListen();
            tm_free_raw_buffer((ttRawBufferPtr)tlTftpConnHeadPtr);
        }
    }

tftpRecvUnlock:
    tm_unlock(&tlTftpExecuteLockEntry);
}

/*
 * tfTftpXmitfile function description:
 *  Called from TFTP main execution loop.  Transmits data to TFTP server.
 *
 * Parameters       Meaning
 * None             None
 *
 * Return values    Meaning
 * None             None
 */
static void tfTftpXmitfile(void)
{
    ttTimerPtr          timerPtr;
    ttTftpHdr           *tp;
    int                 fromlen;
    int                 size;
    int                 errorCode;
    static char         buf[TM_TFTP_PKTSIZE];
    ttSockAddrPtrUnion  tempSockAddr;
    tt16Bit             block_no;  /* RMAC */

    tempSockAddr.sockTInPtr = &tlTftpConnHeadPtr->fconRemoteAddress;

    tm_lock_wait(&tlTftpExecuteLockEntry);
    fromlen = sizeof(struct sockaddr);
    size = recvfrom(tlTftpListenDesc, buf, sizeof(buf), 0,
                     tempSockAddr.sockPtr,
                     &fromlen);
    if(size <= 0)
    {
        tlTftpExecut = 0;
        tlTftpRetCode = TM_TFTP_ERROR;
        tfTftpCloseListen();
        tm_free_raw_buffer((ttRawBufferPtr)tlTftpConnHeadPtr);
        goto tftpXmitUnlock;
    }
    timerPtr = tlTftpConnHeadPtr->fconTimerPtr;
    tm_timer_remove(timerPtr);
    tlTftpConnHeadPtr->fconTimerPtr = TM_TMR_NULL_PTR;
    tp = (ttTftpHdr*)buf;
    tp->th_opcode = ntohs(tp->th_opcode);
 /* tp->th_block = ntohs(tp->th_block);         RMAC */
    block_no = ntohs(*((tt16Bit *)&buf[2])); /* RMAC */

    if( (tp->th_opcode == TM_TFTP_ACK) &&
        (tlTftpConnHeadPtr->fconBlockNum == block_no) )  /* RMAC */
 /*     (tlTftpConnHeadPtr->fconBlockNum == tp->th_block) ) RMAC */
    {
        if(tlTftpConnHeadPtr->fconEndFlag != 1)
        {
            tlTftpConnHeadPtr->fconBlockNum =
                (unsigned short)
                ((tlTftpConnHeadPtr->fconBlockNum + 1) & 0xFFFF);

            errorCode = tfTftpDataSend(&size);
            if( (size < TM_TFTP_SEGSIZE) || (errorCode != TM_ENOERROR) )
            {
                tlTftpConnHeadPtr->fconEndFlag = 1;
            }
        }
        else
        {
            tlTftpExecut = 0;
            tlTftpRetCode = TM_TFTP_SUCCESS;
            tfTftpCloseListen();
            tm_free_raw_buffer((ttRawBufferPtr)tlTftpConnHeadPtr);
        }
    }
    else
    {
        if( (tp->th_opcode == TM_TFTP_ACK) &&
                 ((tlTftpConnHeadPtr->fconBlockNum - 1) == block_no) )  /* RMAC */
              /* ((tlTftpConnHeadPtr->fconBlockNum - 1) == tp->th_block) ) RMAC */
        {
            (void)tfTftpRetrySend();
        }
        else
        {
            if (tp->th_opcode != TM_TFTP_ERR)
            {
                tfTftpErrorSend(tlTftpConnHeadPtr->fconRemoteAddress,
                    TM_TFTP_EBADOP);
            }
            tlTftpExecut = 0;
            tlTftpRetCode = TM_TFTP_ERROR;
            tfTftpCloseListen();
            tm_free_raw_buffer((ttRawBufferPtr)tlTftpConnHeadPtr);
        }
    }

tftpXmitUnlock:
    tm_unlock(&tlTftpExecuteLockEntry);
    return;
}




/*
 * tfTftpAckSend function description:
 *  Send a ACK to TFTP server - will retransmit if necessary.
 *
 * Parameters       Meaning
 *  retry            boolean value indicating whether this is a retransmission
 *
 * Return values    Meaning
 * None             None
 */
static int tfTftpAckSend(int retry)
{
    ttTftpHdr*  tp;
    int         retCode;
    int         errorCode;
    ttSockAddrPtrUnion  tempSockAddr;

    tempSockAddr.sockTInPtr = &tlTftpConnHeadPtr->fconRemoteAddress;

    errorCode = TM_ENOERROR;
    tp = (ttTftpHdr*)tlTftpConnHeadPtr->fconSendBuf;
    tp->th_opcode = htons(TM_TFTP_ACK);
 /* tp->th_block = htons(tlTftpConnHeadPtr->fconBlockNum);    RMAC */
    *((tt16Bit *)&tlTftpConnHeadPtr->fconSendBuf[2]) =
                   htons(tlTftpConnHeadPtr->fconBlockNum); /* RMAC */
    retCode = sendto(tlTftpListenDesc, (char*)tp, 4, MSG_DONTWAIT,
                 tempSockAddr.sockPtr,
                 sizeof(struct sockaddr));
    if(retCode != 4)
    {
        if (retCode == TM_SOCKET_ERROR)
        {
            errorCode = tfGetSocketError(tlTftpListenDesc);
            if (errorCode == TM_EIO)
            {
/* allow TFTP retries to occur, if device driver send failed */
                errorCode = TM_ENOERROR;
            }
        }
        else
        {
            errorCode = TM_EWOULDBLOCK;
        }
    }

    if (errorCode == TM_ENOERROR)
    {
        if(retry == 1)
        {
            tlTftpConnHeadPtr->fconSendSize = 4;
            tlTftpConnHeadPtr->fconTimeCount = 0;
            tlTftpConnHeadPtr->fconTimerPtr = tfTimerAdd(
                tfTftpSignalTimeout,
                (ttVoidPtr)tlTftpConnHeadPtr, tlTftpIdleTimeout, 0);
        }
    }
    return errorCode;
}

/*
 * tfTftpDataSend function description:
 *  Sends raw data to TFTP server, doing translation if necessary (ASCII).
 *
 * Parameters       Meaning
 *  size             returns the size of data sent (<=512)
 *
 * Return value
 *  error code
 *
 */
static int tfTftpDataSend(int *size)
{
    ttTftpHdr*          tp;
    int                 i;
    char                c;
    char                *p;
    int                 retCode;
    int                 errorCode;
    ttSockAddrPtrUnion  tempSockAddr;

    tempSockAddr.sockTInPtr = &tlTftpConnHeadPtr->fconRemoteAddress;

    errorCode = TM_ENOERROR;
    tp = (ttTftpHdr*)tlTftpConnHeadPtr->fconSendBuf;
    tp->th_opcode = htons(TM_TFTP_DATA);
 /* tp->th_block = htons(tlTftpConnHeadPtr->fconBlockNum);    RMAC */
    *((tt16Bit *)&tlTftpConnHeadPtr->fconSendBuf[2]) =
                   htons(tlTftpConnHeadPtr->fconBlockNum); /* RMAC */
    if(tlTftpConnHeadPtr->fconMode == TM_TYPE_BINARY)
    {
        if(tlTftpConnHeadPtr->fconBufferSize >= TM_TFTP_SEGSIZE)
        {
            *size = TM_TFTP_SEGSIZE;
        }
        else
        {
            *size = (int)tlTftpConnHeadPtr->fconBufferSize;
        }
 /*     tm_bcopy(tlTftpConnHeadPtr->fconBufferPtr, tp->th_data, *size);  RMAC */
        tm_bcopy(tlTftpConnHeadPtr->fconBufferPtr,
                 &tlTftpConnHeadPtr->fconSendBuf[4],
                 *size);                                              /* RMAC */
        tlTftpConnHeadPtr->fconBufferPtr =
                    tlTftpConnHeadPtr->fconBufferPtr + *size;
        tlTftpConnHeadPtr->fconBufferSize =
                    tlTftpConnHeadPtr->fconBufferSize - (ttUser32Bit)*size;
    }
    else
    {
 /*     p = (char*)tp->th_data;                                          RMAC */
        p = &tlTftpConnHeadPtr->fconSendBuf[4];                       /* RMAC */
        for(i=0; i<TM_TFTP_SEGSIZE; i++)
        {
            if(tlTftpConnHeadPtr->fconNewline)
            {
                if(tlTftpConnHeadPtr->fconPrevchar == '\n')
                    c = '\n';
                else
                    c = '\0';
                tlTftpConnHeadPtr->fconNewline = 0;
            }
            else
            {
                if(tlTftpConnHeadPtr->fconBufferSize == 0)
                {
                    *size = 0;
                    break;
                }
                else
                {
                    if(*size == 0)
                        break;
                    tm_bcopy(tlTftpConnHeadPtr->fconBufferPtr, &c, 1);
                    tlTftpConnHeadPtr->fconBufferPtr =
                        tlTftpConnHeadPtr->fconBufferPtr + 1;
                    tlTftpConnHeadPtr->fconBufferSize =
                        tlTftpConnHeadPtr->fconBufferSize - 1;
                }
                if( (c == '\n') || (c == '\r') )
                {
                    tlTftpConnHeadPtr->fconPrevchar = c;
                    c = '\r';
                    tlTftpConnHeadPtr->fconNewline = 1;
                }
            }
            *p++ = c;
        }
 /*     *size = (int)(p - (char*)tp->th_data);                    RMAC */
        *size = (int)(p - &tlTftpConnHeadPtr->fconSendBuf[4]); /* RMAC */
    }
    retCode = sendto(tlTftpListenDesc, (char*)tp, (*size+4), MSG_DONTWAIT,
                tempSockAddr.sockPtr,
                sizeof(struct sockaddr));
    if(retCode != (*size+4))
    {
        if (retCode == TM_SOCKET_ERROR)
        {
            errorCode = tfGetSocketError(tlTftpListenDesc);
            if (errorCode == TM_EIO)
            {
/* allow TFTP retries to occur, if device driver send failed */
                errorCode = TM_ENOERROR;
            }
        }
        else
        {
            errorCode = TM_EWOULDBLOCK;
        }
    }

    if (errorCode == TM_ENOERROR)
    {
        tlTftpConnHeadPtr->fconSendSize = *size + 4;
        tlTftpConnHeadPtr->fconTimeCount = 0;
        tlTftpConnHeadPtr->fconTimerPtr = tfTimerAdd(tfTftpSignalTimeout,
            (ttVoidPtr)tlTftpConnHeadPtr,tlTftpIdleTimeout, 0);
    }
    return errorCode;
}

/*
 * tfTftpErrorSend function description:
 *  Sends an error packet to the TFTP server.
 *
 * Parameters       Meaning
 *  RemoteAddress    address of remote server
 *  error            error code to send to server
 *
 * Return values    Meaning
 * None             None
 */
static void tfTftpErrorSend(ttSockAddrIn RemoteAddress, int error)
{
    ttTftpHdr*          tp;
    int                 length;
    struct errmsg*      pe;
    ttSockAddrPtrUnion  tempSockAddr;

    tempSockAddr.sockTInPtr = &RemoteAddress;

    tp = (ttTftpHdr*)tlTftpBuf;
    tp->th_opcode = htons(TM_TFTP_ERR);
 /* tp->th_code = htons((tt16Bit)error);                    RMAC */
    *((tt16Bit *)&tlTftpBuf[2]) = htons((tt16Bit)error); /* RMAC */
    for(pe=errmsgs; pe->e_code >= 0; pe++)
        if(pe->e_code == error)
            break;
    if(pe->e_code < 0)
    {
        pe = errmsgs;
 /*     tp->th_code = TM_TFTP_EUNDEF;                    RMAC */
        *((tt16Bit *)&tlTftpBuf[2]) = TM_TFTP_EUNDEF; /* RMAC */
    }
 /* tm_strcpy(tp->th_msg, pe->e_msg);       RMAC */
    tm_strcpy(&tlTftpBuf[4], pe->e_msg); /* RMAC */
    length = (int)tm_strlen(pe->e_msg);
 /* tp->th_msg[length] = '\0';              RMAC */
    tlTftpBuf[4 + length] = '\0';        /* RMAC */
    length += 5;
    (void)sendto(tlTftpListenDesc, (char*)tp, length, MSG_DONTWAIT,
                tempSockAddr.sockPtr, sizeof(struct sockaddr));
}

/*
 * tfTftpRetrySend function description:
 *  Retries transmitting a previously sent packet.
 *
 * Parameters       Meaning
 * None             None
 *
 * Return values    Meaning
 * None             None
 */
static int tfTftpRetrySend(void)
{
    int                 retCode;
    int                 errorCode;
    ttSockAddrPtrUnion  tempSockAddr;

    tempSockAddr.sockTInPtr = &tlTftpConnHeadPtr->fconRemoteAddress;

    errorCode = TM_ENOERROR;
    retCode = sendto(tlTftpListenDesc, (char*)tlTftpConnHeadPtr->fconSendBuf,
            tlTftpConnHeadPtr->fconSendSize, MSG_DONTWAIT,
            tempSockAddr.sockPtr,
            sizeof(struct sockaddr));
    if(retCode != tlTftpConnHeadPtr->fconSendSize)
    {
        if (retCode == TM_SOCKET_ERROR)
        {
            errorCode = tfGetSocketError(tlTftpListenDesc);
            if (errorCode == TM_EIO)
            {
/* allow TFTP retries to occur, if device driver send failed */
                errorCode = TM_ENOERROR;
            }
        }
        else
        {
            errorCode = TM_EWOULDBLOCK;
        }
    }

    if (errorCode == TM_ENOERROR)
    {
        tlTftpConnHeadPtr->fconTimerPtr = tfTimerAdd(tfTftpSignalTimeout,
                    (ttVoidPtr)tlTftpConnHeadPtr, tlTftpIdleTimeout, 0);
    }
    return  errorCode;
}

/*
 * tfTftpSignalTimeout function description:
 *
 * Parameters       Meaning
 *  ParamPtr
 *
 * Return values    Meaning
 * None             None
 */
static void tfTftpSignalTimeout(ttVoidPtr ParamPtr)
{
    if (ParamPtr != (ttTftpConnEntryPtr)0)
    {
        tm_lock_wait(&tlTftpExecuteLockEntry);
        ((ttTftpConnEntryPtr)ParamPtr)->fconCBFlag = TM_TFTP_CB_TIMEOUT;
#ifdef TM_PEND_POST_NEEDED
        if (tlTftpBlockingState != TM_BLOCKING_OFF)
        {
/* Post */
            tm_post( &tlTftpPendSem,&tlTftpExecuteLockEntry,TM_ENOERROR);
        }
#endif /* TM_PEND_POST_NEEDED */
        tm_unlock(&tlTftpExecuteLockEntry);
    }
}

/*
 * tfTftpTimeout function description:
 *
 * Parameters       Meaning
 *  ParamPtr
 *
 * Return values    Meaning
 * None             None
 */
static void tfTftpTimeout(ttVoidPtr ParamPtr)
{
    ttTftpConnEntryPtr  p;
    ttTimerPtr          timerPtr;
    int                 errorCode;

    p = (ttTftpConnEntryPtr)ParamPtr;
    p->fconTimeCount++;
    if(p->fconTimeCount > tlTftpRetry)  /* time out  */
    {
        tlTftpExecut = 0;
        tlTftpRetCode = TM_TFTP_TIMEOUT;
        tfTftpCloseListen();
        tm_free_raw_buffer((ttRawBufferPtr)p);
    }
    else
    {                                           /* retry */
        timerPtr = p->fconTimerPtr;
        tm_timer_remove(timerPtr);
        p->fconTimerPtr = TM_TMR_NULL_PTR;
        errorCode = tfTftpRetrySend();
        if(errorCode != TM_ENOERROR )
        {
            tlTftpExecut = 0;
            tlTftpRetCode = TM_TFTP_ERROR;
            tfTftpCloseListen();
            tm_free_raw_buffer((ttRawBufferPtr)p);
        }
    }
}


/*
 * tfTftpMakeRequest function description:
 *
 * Parameters       Meaning
 *  req             type of request (send, receive)
 *  name            filename parameter to request
 *  tp              ?????
 *  mode            TM_TYPE_ASCII or TM_TYPE_BINARY
 *
 * Return values    Meaning
 * None             None
 */
static int  tfTftpMakeRequest(int req, char* name,
                            ttTftpHdr* tp, unsigned short mode)
{
    char*   cp;

    tp->th_opcode = htons((tt16Bit)req);
 /* cp = (char*)tp->th_stuff;  RMAC */
    /* RMAC BEGIN */
    cp = (char*)&(tp->th_opcode);
    cp += 2;
    /* RMAC END */
    tm_strcpy(cp, name);
    cp += tm_strlen(name);

    cp++;

    if(mode == TM_TYPE_ASCII)
    {
        tm_strcpy(cp, "NETASCII");
        cp += tm_strlen("NETASCII");
    }
    else
    {
        tm_strcpy(cp, "OCTET");
        cp += tm_strlen("OCTET");
    }

    cp++;

    return  (int)(cp - (char*)tp);
}




/*
 * tfTftpCloseListen function description:
 *
 * Parameters       Meaning
 * None             None
 *
 * Return values    Meaning
 * None             None
 */
static void tfTftpCloseListen (void)
{
     tm_call_unlock(&tlTftpExecuteLockEntry);
     (void)tfRegisterSocketCB(tlTftpListenDesc, (ttUserSocketCBFuncPtr)0, 0);
     (void)tfClose(tlTftpListenDesc);
     tlTftpListenDesc = TM_SOCKET_ERROR;
     tm_call_lock_wait(&tlTftpExecuteLockEntry);
}
