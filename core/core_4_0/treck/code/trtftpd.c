/*
 * Copyright Notice:
 * Copyright Elmic Systems USA Inc. 1997, 1998, 1999, 2000, 2001.
 * No portions or the complete contents of this file may be copied or 
 * distributed in any form (including but not limited to printed or electronic
 * forms) without the expressed written consent of Elmic Systems USA Inc.
 * Copyright laws and International Treaties protect the contents of this
 * file. Unauthorized use is prohibited. All rights reserved.
 *
 * Description: TFTP server Protocol
 * Filename: trtftpd.c
 * Author: 
 * Date Created: 10/27/98
 *
 * Modification History
 * Date: $Date:   Sep 19 2002 16:03:26  $
 * Author:
 * Version:  $Revision:   1.3  $
 * Description:
 *
 */ 

#include "trsocket.h"
#include "trmacro.h"
#include "trtype.h"
#include "trproto.h"
#include "trglobal.h"

/* Suppress PC-LINT compile error for unreferenced macros */
#ifdef TM_LINT
LINT_UNREF_MACRO(TM_TFTP_TIMEOUT_VAL)
LINT_UNREF_MACRO(TM_TFTP_RETRY_TIME)
#endif/* TM_LINT */

#define TM_TFTPD_PORT tm_const_htons(69)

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
    int         e_code;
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

/* Tftp Work Buffer */
static char             tlTftpdBuf[TM_TFTP_PKTSIZE];
/* Indicates whether the TFTPD is executing */
static tt8Bit           tlTftpdExecuting;
/* Indicates whether the TFTPD is shutdown */
static tt8Bit           tlTftpdShutdown;
/* Tftp connections Idle timeout */
static tt32Bit          tlTftpdIdleTimeout;
/* Tftp Retry Max Time */
static tt32Bit          tlTftpdMaxTimeout;
/* Keep track of number of open connections */
static int              tlTftpdOpenConnections;
/* Max Connections */
static int              tlTftpdMaxConnections;
/* Pend counting semaphore for the FTPD */
static ttPendEntry      tlTftpdPendSem;
/* Queue head */
static ttServerQueue    tlTftpdConQHead;
/* Pointer to queue head */
static ttServerQueuePtr tlTftpdConQHeadPtr;
/* TFTPD blocking or non blocking */
static int              tlTftpdBlockingState;
/* TFTPD listening descriptor */
static int              tlTftpdListenDesc;

static int              tlTftpdPendingRecv;

#if ( (defined(TM_LOCK_NEEDED) || defined(TM_PEND_POST_NEEDED)) )
static ttLockEntry      tlTftpdExecuteLockEntry;
#endif  /* ( (defined(TM_LOCK_NEEDED) || defined(TM_PEND_POST_NEEDED))  */





typedef struct  tsTftpHdr {
    tt16Bit th_opcode;      /* packet type */
    union {
        tt16Bit tu_block;   /* block # */
        tt16Bit tu_code;    /* error code */
        ttUChar tu_stuff[1];    /* request packet stuff */
    } th_u;
    ttUChar th_data[1];     /* data or error string */
}ttTftpHdr;

#define th_block    th_u.tu_block
#define th_code     th_u.tu_code
#define th_stuff    th_u.tu_stuff
#define th_msg      th_data

#ifdef TM_LINT
LINT_UNREF_MEMBER_BEGIN
#endif/* TM_LINT */
typedef struct tsTftpdConnEntry
{
#define fconNextQEntryPtr(qIndex)     \
  fconQueueEntry.servQEntry[qIndex].qNextEntryPtr
#define fconPrevQEntryPtr(qIndex)     \
  fconQueueEntry.servQEntry[qIndex].qPrevEntryPtr
/* Run q, and open connection list */
    struct tsServerQueue            fconQueueEntry;

/*
 * One timer on the control connection, and one timer on the data
 * connection
 */
    ttTimerPtr                      fconTimerPtr;
    ttSockAddrIn                    fconFromAddress;
    ttVoid*                         fconFilePtr;
    ttVoid                          (*fconFunction)(struct tsTftpdConnEntry*, 
                                                        ttTftpHdr*, int);
    tt32Bit                         fconTimeCount;
    int                             fconSendSize; 
    tt16Bit                         fconCBFlag;
    tt16Bit                         fconEndFlag;
    tt16Bit                         fconBlockNum;
    tt16Bit                         fconMode;
    tt8Bit                          fconNewline;
    char                            fconBuf[TM_TFTP_PKTSIZE];
    char                            fconPrevchar;
    tt8Bit                                                      fconPadding[1];

}ttTftpdConnEntry;
#ifdef TM_LINT
LINT_UNREF_MEMBER_END
#endif/* TM_LINT */

static void tfTftpdExecute (void);
static void tfTftpdCloseListen (void);
static void tfTftpdCloseSocket (int socketDesc);
static void tfTftpdSignalRecvCtrl(int listenDesc, int flags);
static void tfTftpdRecvCtrl(void);
static void tfTftpXmitfile(ttTftpdConnEntry* ConnEntryPtr, 
                           ttTftpHdr* tp, 
                           int size);
static void tfTftpRecvfile(ttTftpdConnEntry* ConnEntryPtr, 
                           ttTftpHdr* tp, 
                           int size);
static int  tfTftpAckSend(ttTftpdConnEntry* ConnEntryPtr, int retry);
static int  tfTftpDataSend(ttTftpdConnEntry* ConnEntryPtr, int* size);
static void tfTftpErrorSend(ttSockAddrIn FromAddress, int error);
static int  tfTftpRetrySend(ttTftpdConnEntry* ConnEntryPtr);

typedef ttTftpdConnEntry TM_FAR * ttTftpdConnEntryPtr;

void tfTftpdSignalTimeout(ttVoidPtr ParamPtr);
void tfTftpdTimeout(ttVoidPtr ParamPtr);

/*
 * tfTftpdInit function description:
 *
 * Parameters       Meaning
 *  none             none
 *
 * Return values    Meaning
 *  none             none
 */
void tfTftpdInit (void)
{
    int i;
    tlTftpdExecuting = TM_8BIT_ZERO; /* Server not executing */
/* No ftp server listening socket yet */
    tlTftpdListenDesc = TM_SOCKET_ERROR;
/* Pointer to queue head: RunQ, and List of FTPD open connection entries */
    tlTftpdConQHeadPtr = &tlTftpdConQHead;
/* Initialize Run Q, and List of open connections so they be both empty */
    for (i = 0; i < 2; i++)
    {
        tlTftpdConQHeadPtr->servNextQEntryPtr(i) = tlTftpdConQHeadPtr;
        tlTftpdConQHeadPtr->servPrevQEntryPtr(i) = tlTftpdConQHeadPtr;
    }
/* Initialize the execute lock */
#ifdef TM_LOCK_NEEDED
    tm_bzero((ttVoidPtr)&tlTftpdExecuteLockEntry, sizeof(ttLockEntry));
#endif /* TM_LOCK_NEEDED */
}


/*
 * tfTftpdUserStart function description:
 *  Starts the TFTP server.  Called by the user.
 *
 * Parameters       Meaning
 *  maxConnections   maximum number of TFTP connections
 *  sendTimeout      transmit timeout
 *  timeoutTime      recieve timeout
 *  blockingState    TM_BLOCKING_ON or TM_BLOCKING_OFF
 *
 * Return values
 *  error code
 */
int tfTftpdUserStart (  int maxConnections, 
                        int sendTimeout,
                        int timeoutTime,
                        int blockingState)
{
    ttSockAddrIn        sockAddress;
    int                 addressLength;
    int                 errorCode;
    int                 listenDesc;
    int                 tempInt;
    ttSockAddrPtrUnion  tempSockAddr;

    tempSockAddr.sockTInPtr = &sockAddress;
    if( (maxConnections <= 0) ||
        ((blockingState != TM_BLOCKING_ON) && 
        (blockingState != TM_BLOCKING_OFF)) ||
        ((blockingState == TM_BLOCKING_ON) &&  
        (tvPendPostEnabled == TM_8BIT_ZERO)) )
    {
        errorCode = TM_EINVAL;
    }
    else
    {
        tm_call_lock_wait(&tlTftpdExecuteLockEntry);
        tlTftpdShutdown = 0;
/* In milliseconds */
        tlTftpdIdleTimeout = (tt32Bit)((tt32Bit)sendTimeout*TM_UL(1000));
        tlTftpdMaxTimeout = (tt32Bit)timeoutTime;
/* Blocking state */
        tlTftpdBlockingState = blockingState;
/* Initialize pending sempahore */
        tm_bzero(&tlTftpdPendSem, sizeof(ttPendEntry));
/* No connections yet */
        tlTftpdMaxConnections = maxConnections;
        tlTftpdOpenConnections = 0;
        tlTftpdPendingRecv = 0;
        listenDesc = socket(AF_INET, SOCK_DGRAM, IP_PROTOUDP);
        if (listenDesc == TM_SOCKET_ERROR)
                {
                errorCode = TM_SOCKET_ERROR;
                }
        else
        {        
            tlTftpdListenDesc = listenDesc;
/* Non blocking state */
            (void)tfBlockingState(listenDesc, TM_BLOCKING_OFF);
            addressLength = sizeof(struct sockaddr);
            errorCode = getsockname(listenDesc,
                                    tempSockAddr.sockPtr,
                                    &addressLength);
            if (errorCode == TM_ENOERROR)
            {
/*
 * Need to set SO_REUSEADDR in case there is still an accept socket from a
 * previous server session that is still in time wait state.
 */
                tempInt = 1;
                errorCode = setsockopt( listenDesc,
                                        SOL_SOCKET,
                                        SO_REUSEADDR,
                                        (const char TM_FAR *)&tempInt,
                                        sizeof(int) );
                if (errorCode == TM_ENOERROR)
                {
/* TTFTP server port */
                    sockAddress.ssin_family=AF_INET;
                    sockAddress.ssin_port = TM_TFTPD_PORT;
/* Bind to server port */
                    errorCode = bind( listenDesc,
                                    tempSockAddr.sockPtr,
                                    sizeof(struct sockaddr));
                    if (errorCode == TM_ENOERROR)
                    {
/* Note: order of calls does not matter, since we own the execute lock */
/* Register CB_RECV */
                        errorCode = tfRegisterSocketCB( listenDesc,
                                                tfTftpdSignalRecvCtrl,
                                                TM_CB_RECV);
                        if (errorCode == TM_ENOERROR)
                        {
#ifdef TM_PEND_POST_NEEDED
                            if (blockingState != TM_BLOCKING_OFF)
                            {
                                tfTftpdExecute();
                            }
#endif /* TM_PEND_POST_NEEDED */
                        }
                    }
                }
            }
        }
        
        if(errorCode != TM_ENOERROR)
        {
            errorCode = tfGetSocketError(listenDesc);
/* We unlock, and re-lock in this routine */
            if (listenDesc != TM_SOCKET_ERROR)
            {
                tfTftpdCloseListen();
            }
        }
        tm_call_unlock(&tlTftpdExecuteLockEntry);
    }
    
    return errorCode;
}



/*
 * tfTftpdUserStop function description:
 *  Begins shutdown of TFTP server.  Called by the user.
 *
 * Parameters       Meaning
 *  none             none
 *
 * Return values    Meaning
 *  none             none
 */
int tfTftpdUserStop (void)
{
    int errorCode;

    tm_call_lock_wait(&tlTftpdExecuteLockEntry);
    if (tlTftpdListenDesc == TM_SOCKET_ERROR)
    {
        errorCode = TM_EALREADY;
    }
    else
    {
        tlTftpdShutdown = 1;
        if (tlTftpdBlockingState == TM_BLOCKING_OFF)
        {
/* clean up */
            tfTftpdExecute();
        }
#ifdef TM_PEND_POST_NEEDED
        else
        {
/*
 * Post in case there is no ftp connections (they would post on
 * TM_CB_RESET)
 */
            tm_post( &tlTftpdPendSem,
                            &tlTftpdExecuteLockEntry,
                            TM_ENOERROR );
        }
#endif /* TM_PEND_POST_NEEDED */
        errorCode = TM_ENOERROR;
    }
    tm_call_unlock(&tlTftpdExecuteLockEntry);
    return errorCode;
}


/*
 * tfTftpdUserExecute function description:
 *  Called by the user in non-blocking mode in main line loop.  Locks, and 
 *  then calls tfTftpdExecute.
 *
 * Parameters       Meaning
 *  none             none
 *
 * Return values    Meaning
 *  none             none
 */
int tfTftpdUserExecute (void)
{
    int errorCode;

    tm_call_lock_wait(&tlTftpdExecuteLockEntry);
    if ( (tlTftpdListenDesc != TM_SOCKET_ERROR)
        && (tlTftpdExecuting == TM_8BIT_ZERO) )
    {
/*
 * tfTftpdUserStart has been called, and nobody is executing the server main
 * loop
 */
        tfTftpdExecute();
        errorCode = TM_ENOERROR;
    }
    else
    {
/* tfTftpdUserStart has not been called, or tfTftpdExecute is running */
        errorCode = TM_EPERM;
    }
    tm_call_unlock(&tlTftpdExecuteLockEntry);
    return errorCode;
}


/*
 * tfTftpdExecute function description:
 *  We continue executing this loop until tlTftpExecuting is reset.
 *  1. Check if we are in the middle of a shutdown.  If so, close the listening
 *     socket, and close all files.
 *  2. Wait to recieve and process some data.
 *  3. If timeout occurs check to see if the server is still up.
 *  4. If TFTP server is still up, and non-blocking mode, then pend.
 *  5. Otherwise, return to user.
 *
 * Parameters       Meaning
 *  none             none
 *
 * Return values    Meaning
 *  none             none
 */
static void tfTftpdExecute (void)
{
    ttTftpdConnEntryPtr tftpdConnEntryPtr;
    ttTftpdConnEntryPtr nextConnEntryPtr;

    tlTftpdExecuting = TM_8BIT_YES;
    do
    {
/* Check if there is any TFTPD work queued in */
        if (tlTftpdShutdown != TM_8BIT_ZERO)
        {
/* Close the listening socket */
            tfTftpdCloseListen();
            tlTftpdPendingRecv = 0;
            tftpdConnEntryPtr = (ttTftpdConnEntryPtr)
                                (tlTftpdConQHeadPtr->servNextQEntryPtr(0));
            while (tftpdConnEntryPtr
                   != (ttTftpdConnEntryPtr)tlTftpdConQHeadPtr)
            {
                tm_call_unlock(&tlTftpdExecuteLockEntry);
                (void)tfFSCloseFile( (void TM_FAR*)0, 
                                     tftpdConnEntryPtr->fconFilePtr );
                tm_call_lock_wait(&tlTftpdExecuteLockEntry);
                tftpdConnEntryPtr = (ttTftpdConnEntryPtr)
                                    (tlTftpdConQHeadPtr->servNextQEntryPtr(0));
            }
            tlTftpdShutdown = 0;
        }

        while (tlTftpdPendingRecv != 0)
        {
            tm_call_unlock(&tlTftpdExecuteLockEntry);
            tfTftpdRecvCtrl();
            tm_call_lock_wait(&tlTftpdExecuteLockEntry);
            tlTftpdPendingRecv--;
        }

        tftpdConnEntryPtr = (ttTftpdConnEntryPtr)
                            (tlTftpdConQHeadPtr->servNextQEntryPtr(0));

        while( tftpdConnEntryPtr != (ttTftpdConnEntryPtr)tlTftpdConQHeadPtr )
        {
            nextConnEntryPtr = (ttTftpdConnEntryPtr)
                               (tftpdConnEntryPtr->fconNextQEntryPtr(0));

            if(tftpdConnEntryPtr->fconCBFlag == TM_TFTP_CB_TIMEOUT)
            {
                tftpdConnEntryPtr->fconCBFlag = 0;
                tfTftpdTimeout(tftpdConnEntryPtr);
            }

            tftpdConnEntryPtr = nextConnEntryPtr;
        }

/* No more work to do. Check whether the user has stopped the TFTP server */
        if (tlTftpdListenDesc == TM_SOCKET_ERROR)
        {
/* User stopped the TFTP server. */
            tlTftpdExecuting = TM_8BIT_ZERO;
        }
        else
/* No more work to do, and TFTP server still up, pend if allowed */
        {
#ifdef TM_PEND_POST_NEEDED
            if (tlTftpdBlockingState != TM_BLOCKING_OFF)
            {
                (void)tm_pend(&tlTftpdPendSem, &tlTftpdExecuteLockEntry);
            }
            else
#endif /* TM_PEND_POST_NEEDED */
            {
/* otherwise, exit the loop */
                tlTftpdExecuting = TM_8BIT_ZERO;
            }
        }
    }
    while ( tlTftpdExecuting != TM_8BIT_ZERO );
}


/*
 * tfTftpdCloseListen function description:
 *  1. Unlock executeLock (since we are locked when called).
 *  2. Close the socket.
 *  3. Lock executeLock.
 *
 * Parameters       Meaning
 *  none             none
 *
 * Return values    Meaning
 *  none             none
 */
static void tfTftpdCloseListen (void)
{
    int    socketDesc;

    tm_trace_func_entry(tfTftpdCloseListen);
    
    socketDesc = tlTftpdListenDesc;
    tlTftpdListenDesc = TM_SOCKET_ERROR;
    tm_call_unlock(&tlTftpdExecuteLockEntry);
    tfTftpdCloseSocket(socketDesc);
    tm_call_lock_wait(&tlTftpdExecuteLockEntry);
    
    tm_trace_func_exit(tfTftpdCloseListen);
}

/*
 * tfTftpdCloseSocket function description:
 *  1. Removes socket callback.
 *  2. Close socket.
 *
 * Parameters       Meaning
 *  socketDesc
 *
 * Return values    Meaning
 *  none             none
 */
static void tfTftpdCloseSocket (int socketDesc)
{
    tm_trace_func_entry(tfTftpdCloseSocket);

    (void)tfRegisterSocketCB(socketDesc, (ttUserSocketCBFuncPtr)0, 0);
    (void)tfClose(socketDesc);
     
    tm_trace_func_exit(tfTftpdCloseSocket);
}


struct  formats;

#ifdef TM_LINT
LINT_UNREF_MEMBER_BEGIN
#endif/* TM_LINT */
struct  formats {
    char    *f_mode;
    void    (*f_send)(ttTftpdConnEntry* ent, ttTftpHdr* pt, int size);
    void    (*f_recv)(ttTftpdConnEntry* ent, ttTftpHdr* pt, int size);
    int     f_convert;
} formats[] = {
    { "NETASCII",   tfTftpXmitfile, tfTftpRecvfile, 1 },
    { "OCTET",      tfTftpXmitfile, tfTftpRecvfile, 0 },
    { 0 }
};
#ifdef TM_LINT
LINT_UNREF_MEMBER_END
#endif/* TM_LINT */

/*
 * tfTftpdSignalRecvCtrl function description:
 *  Signals the receieve semaphore that there is data available.
 *
 * Parameters       Meaning
 *  listenDesc       listen descriptor corresponding to this receieve 
 *  flags            not used
 *
 * Return values    Meaning
 *  none             none
 */
static void tfTftpdSignalRecvCtrl(int listenDesc, int flags)
{
    tm_trace_func_entry(tfTftpdSignalRecvCtrl);

    flags = flags;
    tm_call_lock_wait(&tlTftpdExecuteLockEntry);
    if ( (tlTftpdShutdown == 0) && (tlTftpdListenDesc == listenDesc) )
    {
        tlTftpdPendingRecv++;
#ifdef TM_PEND_POST_NEEDED
        if (tlTftpdBlockingState != TM_BLOCKING_OFF)
        {
/* Post */
            tm_post( &tlTftpdPendSem,
                           &tlTftpdExecuteLockEntry,
                           TM_ENOERROR );
        }
#endif /* TM_PEND_POST_NEEDED */
    }
    tm_call_unlock(&tlTftpdExecuteLockEntry);

    tm_trace_func_exit(tfTftpdSignalRecvCtrl);
}


/*
 * tfTftpdRecvCtrl function description:
 *  Recieve callback function.
 *
 * Parameters       Meaning
 *  none             none
 *
 * Return values    Meaning
 *  none             none
 */
#ifdef TM_LINT
LINT_NULL_PTR_BEGIN(cp)
#endif/* TM_LINT */
static void tfTftpdRecvCtrl(void)
{
    ttTftpdConnEntryPtr tftpdConnEntryPtr;
    ttSockAddrIn        fromAddress;
    ttTftpHdr           *tp;
    int                 fromlen;
    int                 size;
    int                 flg, first;
    int                 errorCode;
    static char         buf[TM_TFTP_PKTSIZE];
    char                *cp, *filename, *mode;
    struct formats      *pf;
    void                *file;
    ttSockAddrPtrUnion  tempSockAddr;

    tm_trace_func_entry(tfTftpdRecvCtrl);

    tempSockAddr.sockTInPtr = &fromAddress;

    tm_lock_wait(&tlTftpdExecuteLockEntry);
    if(tlTftpdShutdown == 0)
    {
        fromlen = sizeof(struct sockaddr);
        size = recvfrom(tlTftpdListenDesc, buf, sizeof(buf), 0,
                         tempSockAddr.sockPtr, &fromlen);
        if(size <= 0)
        {                         
            goto tftpdRecvCtrlExit;
        }
        tftpdConnEntryPtr = (ttTftpdConnEntryPtr)
                    (tlTftpdConQHeadPtr->servNextQEntryPtr(0));
        flg = 0;

        while( tftpdConnEntryPtr != (ttTftpdConnEntryPtr)tlTftpdConQHeadPtr )
        {
            if( (tftpdConnEntryPtr->fconFromAddress.ssin_addr.s_addr 
                                           == fromAddress.ssin_addr.s_addr) &&
                (tftpdConnEntryPtr->fconFromAddress.ssin_port
                                                == fromAddress.ssin_port) )
            {
                flg = 1;
                break;
            }
            tftpdConnEntryPtr = (ttTftpdConnEntryPtr)
                                (tftpdConnEntryPtr->fconNextQEntryPtr(0));
        }
        if(flg == 0)
        {
            tp = (ttTftpHdr*)buf;
            tp->th_opcode = ntohs(tp->th_opcode);
            if( (tp->th_opcode == TM_TFTP_RRQ) || 
                (tp->th_opcode == TM_TFTP_WRQ) )
            {
/* Avoid warnings by some compilers */                        
                mode = (char*)0;                 
                
                first = 1;
                filename = cp = (char*)tp->th_stuff;
again:
                while(cp < buf + size)
                {
                    if(*cp == 0)
                    {
                        break;
                    }
                    cp++;
                }
                if(*cp != 0)
                {
                    tfTftpErrorSend(fromAddress, TM_TFTP_EBADOP);
                    goto tftpdRecvCtrlExit;
                }
                if( first)
                {
                    mode = ++cp;
                    first = 0;
                    goto again;
                }
                for(cp = mode ; *cp; cp++)
                {
                    if(tm_islower(*cp))
                    {
                        *cp = tm_toupper(*cp);
                    }
                }
                for(pf = formats; pf->f_mode; pf++)
                {
                    if(tm_strcmp(pf->f_mode, mode) == 0)
                    {
                        break;
                    }
                }
                if(pf->f_mode == 0)
                {
                    tfTftpErrorSend(fromAddress, TM_TFTP_EBADOP);
                    goto tftpdRecvCtrlExit;
                }
                if(tp->th_opcode == TM_TFTP_RRQ){
                    if(tm_strcmp(pf->f_mode, "NETASCII") == 0)
                    {
                        file = tfFSOpenFile((void TM_FAR*)0, filename, 
                            TM_FS_READ, TM_TYPE_ASCII, TM_STRU_STREAM );
                    }
                    else
                    {
                        file = tfFSOpenFile((void TM_FAR*)0, filename, 
                            TM_FS_READ, TM_TYPE_BINARY, TM_STRU_STREAM );
                    }
                    if(file == 0)   /* file open error */
                    {
                        tfTftpErrorSend(fromAddress, TM_TFTP_ENOTFOUND);
                    }
                }
                else
                {
                    /*  exists check open */
                    file = tfFSOpenFile((void TM_FAR*)0, filename, 
                        TM_FS_READ, TM_TYPE_BINARY, TM_STRU_STREAM );
                    if(file != 0)   /* file exists error */
                    {
                        tfTftpErrorSend(fromAddress, TM_TFTP_EEXISTS);
                        (void)tfFSCloseFile((void TM_FAR*)0, file);
                        file = (void*)0;
                    }
                    else
                    {
                        if(tm_strcmp(pf->f_mode, "NETASCII") == 0)
                        {
                            file = tfFSOpenFile((void TM_FAR*)0, filename, 
                                TM_FS_WRITE, TM_TYPE_ASCII, TM_STRU_STREAM );
                        }
                        else
                        {
                            file = tfFSOpenFile((void TM_FAR*)0, filename, 
                                TM_FS_WRITE, TM_TYPE_BINARY, TM_STRU_STREAM );
                        }
                        if(file == 0)   /* file allocation error */
                        {
                            tfTftpErrorSend(fromAddress, TM_TFTP_ENOSPACE);
                        }
                    }
                }

                if(file != 0)
                {
                    if(tlTftpdOpenConnections <= tlTftpdMaxConnections)
                    {
                        tftpdConnEntryPtr = (ttTftpdConnEntryPtr)
                                 tm_get_raw_buffer(sizeof(ttTftpdConnEntry));
                        if ( tftpdConnEntryPtr != (ttTftpdConnEntryPtr)0 )
                        {
                            tlTftpdOpenConnections++;
                            tm_bzero( tftpdConnEntryPtr,
                                      sizeof(ttTftpdConnEntry) );
                            tfServerAppendToQueue( tlTftpdConQHeadPtr,
                                    (ttServerQueuePtr)tftpdConnEntryPtr, 0 );
                            tftpdConnEntryPtr->fconFromAddress = fromAddress;
                            tftpdConnEntryPtr->fconFilePtr = file;
                            tftpdConnEntryPtr->fconEndFlag = 0;
                            tftpdConnEntryPtr->fconNewline = 0;
                            tftpdConnEntryPtr->fconPrevchar = -1;
                            tftpdConnEntryPtr->fconCBFlag = 0;
                            if(tm_strcmp(pf->f_mode, "NETASCII") == 0)
                            {
                                tftpdConnEntryPtr->fconMode = 0;
                            }
                            else
                            {
                                tftpdConnEntryPtr->fconMode = 1;
                            }
                            if(tp->th_opcode == TM_TFTP_RRQ)
                            {
                                tftpdConnEntryPtr->fconBlockNum = 1;
                                tftpdConnEntryPtr->fconFunction = pf->f_send;
                                errorCode = tfTftpDataSend(tftpdConnEntryPtr, 
                                    &size);
                                if( ( size < TM_TFTP_SEGSIZE) || 
                                    (errorCode != TM_ENOERROR) )
                                {
                                    tftpdConnEntryPtr->fconEndFlag = 1;
                                }
                            }
                            else
                            {
                                tftpdConnEntryPtr->fconBlockNum = 0;
                                tftpdConnEntryPtr->fconFunction = pf->f_recv;
                                (void)tfTftpAckSend(tftpdConnEntryPtr, 1);
                            }
                        }
                        else
                        {
                            tfTftpErrorSend(fromAddress, TM_TFTP_EUNDEF);
                        }
                    }
                    else
                    {
                        tfTftpErrorSend(fromAddress, TM_TFTP_EUNDEF);
                    }
                }
            }
            else
            {
                tfTftpErrorSend(fromAddress, TM_TFTP_EBADOP);
            }
        }
        else
        {
            (tftpdConnEntryPtr->fconFunction)(tftpdConnEntryPtr, 
                                (ttTftpHdr*)buf, size);
        }
    }

tftpdRecvCtrlExit:

    tm_unlock(&tlTftpdExecuteLockEntry);

    tm_trace_func_exit(tfTftpdRecvCtrl);
}
#ifdef TM_LINT
LINT_NULL_PTR_END(cp)
#endif/* TM_LINT */


/*
 * tfTftpXmitfile function description:
 *
 * Parameters       Meaning
 *  connEntryPtr     ptr to connection structure
 *  tp               ptr to packet header
 *  s                not used
 *
 * Return values    Meaning
 * None             None
 */
static void tfTftpXmitfile(
    ttTftpdConnEntry* ConnEntryPtr, ttTftpHdr* tp, int s)
{
    int         size;
    int         errorCode;
    ttTimerPtr  timerPtr;

    tm_trace_func_entry(tfTftpdXmitfile);

    s = s;  /* no use */
    tp->th_opcode = ntohs(tp->th_opcode);
    tp->th_block = ntohs(tp->th_block);

    timerPtr = ConnEntryPtr->fconTimerPtr;
    tm_timer_remove(timerPtr);
    ConnEntryPtr->fconTimerPtr = TM_TMR_NULL_PTR;

    if((tp->th_opcode==TM_TFTP_ACK) && 
        (ConnEntryPtr->fconBlockNum == tp->th_block))
    {
        if(ConnEntryPtr->fconEndFlag == 1)
        {
            tlTftpdOpenConnections--;
            (void)tfFSCloseFile((void TM_FAR*)0, ConnEntryPtr->fconFilePtr);
            tfServerRemoveFromQueue( (ttServerQueuePtr)ConnEntryPtr, 0);

            tm_free_raw_buffer((ttRawBufferPtr)ConnEntryPtr);

        }
        else
        {
            ConnEntryPtr->fconBlockNum = 
                (tt16Bit)((ConnEntryPtr->fconBlockNum + 1) & 0xFFFF);
            errorCode = tfTftpDataSend(ConnEntryPtr, &size);
            if( (size < TM_TFTP_SEGSIZE) || (errorCode != TM_ENOERROR) )
            {
                ConnEntryPtr->fconEndFlag = 1;
            }
        }
    }
    else
    {
        if( (tp->th_opcode == TM_TFTP_ACK) &&
                 ((ConnEntryPtr->fconBlockNum - 1) == tp->th_block) )
        {
            errorCode = tfTftpRetrySend(ConnEntryPtr);
            if(errorCode != TM_ENOERROR )
            {
                tlTftpdOpenConnections--;
                (void)tfFSCloseFile((void TM_FAR*)0, ConnEntryPtr->fconFilePtr);
                tfServerRemoveFromQueue( (ttServerQueuePtr)ConnEntryPtr, 0);

                tm_free_raw_buffer((ttRawBufferPtr)ConnEntryPtr);
        
            }
        }
        else
        {
            tlTftpdOpenConnections--;
            tfTftpErrorSend(ConnEntryPtr->fconFromAddress, TM_TFTP_EBADOP);
            (void)tfFSCloseFile((void TM_FAR*)0, ConnEntryPtr->fconFilePtr);
            tfServerRemoveFromQueue( (ttServerQueuePtr)ConnEntryPtr, 0);

            tm_free_raw_buffer((ttRawBufferPtr)ConnEntryPtr);

        }
    }
    
    tm_trace_func_exit(tfTftpdXmitfile);
}


/*
 * tfTftpRecvfile function description:
 *  Recieves file from client and writes it to the filesystem.
 *
 * Parameters       Meaning
 *  connEntryPtr     ptr to connection structure
 *  tp               ptr to packet header
 *  size             length of data to receieve
 *
 * Return values    Meaning
 *  none             none
 */
static void tfTftpRecvfile(ttTftpdConnEntry* ConnEntryPtr, 
                           ttTftpHdr* tp, int size)
{
    int         cnt, w_rslt, retryFlag;
    char        c;
    char        *p;
    int         errorCode;
    ttTimerPtr  timerPtr;

    tm_trace_func_entry(tfTftpdRecvfile);

    tp->th_opcode = ntohs(tp->th_opcode);
    tp->th_block = ntohs(tp->th_block);
    size = size - 4;
    retryFlag = 1;

    timerPtr = ConnEntryPtr->fconTimerPtr;
    tm_timer_remove(timerPtr);
    ConnEntryPtr->fconTimerPtr = TM_TMR_NULL_PTR;

    if( (tp->th_opcode == TM_TFTP_DATA) && 
            (((ConnEntryPtr->fconBlockNum + 1) & 0xFFFF) == tp->th_block) )
    {
        ConnEntryPtr->fconBlockNum = 
                (tt16Bit)((ConnEntryPtr->fconBlockNum + 1) & 0xFFFF);

        if(ConnEntryPtr->fconMode == 1)
        {
            if(size != 0)
            {
                w_rslt = tfFSWriteFile((void TM_FAR*)0,
                        (void TM_FAR*) ConnEntryPtr->fconFilePtr, 
                        (char TM_FAR*)tp->th_data, size);

                if(w_rslt != 0)
                {
                    tfTftpErrorSend(ConnEntryPtr->fconFromAddress, 
                        TM_TFTP_ENOSPACE);
                    goto tfTftpRecvfileEnd;
                }
            }
        }
        else
        {
            p = (char*)tp->th_data;
            cnt = size;
            while(cnt--)
            {
                c = *p++;
                if(ConnEntryPtr->fconPrevchar == '\r')
                {
                    if(c == '\n')
                    {
                        w_rslt = tfFSWriteFile((void TM_FAR*)0, 
                                (void TM_FAR*)ConnEntryPtr->fconFilePtr,
                                    (char TM_FAR*)&c, 1);
                        if(w_rslt != 0)
                        {
                            tfTftpErrorSend(ConnEntryPtr->fconFromAddress, 
                                TM_TFTP_ENOSPACE);
                            goto tfTftpRecvfileEnd;
                        }
                        goto tfTftpRecvfileSkip;
                    }
                    else
                    {
                        if(c == '\0')
                        {
                            w_rslt = tfFSWriteFile((void TM_FAR*)0, 
                                (void TM_FAR*)ConnEntryPtr->fconFilePtr, 
                                (char TM_FAR*)&ConnEntryPtr->fconPrevchar,1);
                            if(w_rslt != 0)
                            {
                                tfTftpErrorSend(ConnEntryPtr->fconFromAddress, 
                                    TM_TFTP_ENOSPACE);
                                goto tfTftpRecvfileEnd;
                            }
                            goto tfTftpRecvfileSkip;
                        }
                        else
                        {
                            w_rslt = tfFSWriteFile(
                                (void TM_FAR*)0, 
                                (void TM_FAR*)ConnEntryPtr->fconFilePtr, 
                                (char TM_FAR*)&ConnEntryPtr->fconPrevchar, 1);
                            if(w_rslt != 0)
                            {
                                tfTftpErrorSend(ConnEntryPtr->fconFromAddress, 
                                    TM_TFTP_ENOSPACE);
                                goto tfTftpRecvfileEnd;
                            }
                        
                        }
                    }
                }
                if(c != '\r'){
                    w_rslt = tfFSWriteFile((void TM_FAR*)0, 
                                    (void TM_FAR*)ConnEntryPtr->fconFilePtr, 
                                    (char TM_FAR*)&c, 1);
                    if(w_rslt != 0)
                    {
                        tfTftpErrorSend(ConnEntryPtr->fconFromAddress, 
                            TM_TFTP_ENOSPACE);
                        goto tfTftpRecvfileEnd;
                    }
                }
tfTftpRecvfileSkip:
                ConnEntryPtr->fconPrevchar = c;
            }
        }
        if(size < TM_TFTP_SEGSIZE)
        {
            retryFlag = 0;
        }
        errorCode = tfTftpAckSend(ConnEntryPtr, retryFlag);
        if( (size < TM_TFTP_SEGSIZE) || (errorCode != TM_ENOERROR) )
        {
tfTftpRecvfileEnd:
            tlTftpdOpenConnections--;
            (void)tfFSCloseFile((void TM_FAR*)0, ConnEntryPtr->fconFilePtr);
            tfServerRemoveFromQueue( (ttServerQueuePtr)ConnEntryPtr, 0);

            tm_free_raw_buffer((ttRawBufferPtr)ConnEntryPtr);

        }
    }
    else
    {
        if( (tp->th_opcode == TM_TFTP_DATA) && 
            (ConnEntryPtr->fconBlockNum == tp->th_block) )
        {
            errorCode = tfTftpRetrySend(ConnEntryPtr);
            if(errorCode != TM_ENOERROR )
            {
                tlTftpdOpenConnections--;
                (void)tfFSCloseFile((void TM_FAR*)0, ConnEntryPtr->fconFilePtr);
                tfServerRemoveFromQueue( (ttServerQueuePtr)ConnEntryPtr, 0);
                tm_free_raw_buffer((ttRawBufferPtr)ConnEntryPtr);
            }
        }
        else
        {
            tfTftpErrorSend(ConnEntryPtr->fconFromAddress, TM_TFTP_EBADOP);
            tlTftpdOpenConnections--;
            (void)tfFSCloseFile((void TM_FAR*)0, ConnEntryPtr->fconFilePtr);
            tfServerRemoveFromQueue( (ttServerQueuePtr)ConnEntryPtr, 0);
            tm_free_raw_buffer((ttRawBufferPtr)ConnEntryPtr);
        }
    }
    
    tm_trace_func_exit(tfTftpdRecvfile);
}


/*
 * tfTftpAckSend function description:
 *  Send ACK to client.
 *
 * Parameters       Meaning
 *  ConnEntryPtr     ptr to connection structure
 *  retry            boolean value indicating whether this is a retransmission
 *
 * Return values    Meaning
 * None             None
 */
static int tfTftpAckSend(ttTftpdConnEntry* ConnEntryPtr, int retry)
{
    ttTftpHdr*          tp;
    int                 retCode;
    int                 errorCode;
    ttSockAddrPtrUnion  tempSockAddr;

    tm_trace_func_entry(tfTftpdAckSend);

    tempSockAddr.sockTInPtr = &ConnEntryPtr->fconFromAddress;

    errorCode = TM_ENOERROR;
    tp = (ttTftpHdr*)ConnEntryPtr->fconBuf;
    tp->th_opcode = htons(TM_TFTP_ACK);
    tp->th_block = htons(ConnEntryPtr->fconBlockNum);
    retCode = sendto(tlTftpdListenDesc, (char*)tp, 4, MSG_DONTWAIT, 
            tempSockAddr.sockPtr,
                 sizeof(struct sockaddr));
    if(retCode != 4)
    {
        if (retCode == TM_SOCKET_ERROR)
        {
            errorCode = tfGetSocketError(tlTftpdListenDesc);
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
            ConnEntryPtr->fconSendSize = 4;
            ConnEntryPtr->fconTimeCount = 0;
            ConnEntryPtr->fconTimerPtr = tfTimerAdd(tfTftpdSignalTimeout, 
                            (ttVoidPtr)ConnEntryPtr, tlTftpdIdleTimeout, 0);
        }
    }
    
    tm_trace_func_exit_rc(tfTftpdAckSend, errorCode);
    return errorCode;
}


/*
 * tfTftpDataSend function description:
 *  Reads file from file system and transmits it to the client.
 *
 * Parameters       Meaning
 *  connEntryPtr     ptr to connection structure
 *  size             length of data to send
 *
 * Return values    Meaning
 * None             None
 */
static int tfTftpDataSend(ttTftpdConnEntry* ConnEntryPtr, int *size)
{
    ttTftpHdr*          tp;
    int                 i;
    char                c;
    char                *p;
    int                 retCode;
    int                 errorCode;
    ttSockAddrPtrUnion  tempSockAddr;

    tm_trace_func_entry(tfTftpdDataSend);

    tempSockAddr.sockTInPtr = &ConnEntryPtr->fconFromAddress;

    errorCode = TM_ENOERROR;
    tp = (ttTftpHdr*)ConnEntryPtr->fconBuf;
    tp->th_opcode = htons(TM_TFTP_DATA);
    tp->th_block = htons(ConnEntryPtr->fconBlockNum);
    if(ConnEntryPtr->fconMode == 1)
    {
        *size = tfFSReadFile((void TM_FAR*)0, 
                            (void TM_FAR*)ConnEntryPtr->fconFilePtr, 
                                (char TM_FAR*)tp->th_data, TM_TFTP_SEGSIZE);
    }
    else
    {
        p = (char*)tp->th_data;
        for(i=0; i<TM_TFTP_SEGSIZE; i++)
        {
            if(ConnEntryPtr->fconNewline)
            {
                if(ConnEntryPtr->fconPrevchar == '\n')
                    c = '\n';
                else
                    c = '\0';
                ConnEntryPtr->fconNewline = 0;
            }
            else
            {
                *size = tfFSReadFile((void TM_FAR*)0, 
                            (void TM_FAR*)ConnEntryPtr->fconFilePtr, 
                                (char TM_FAR*)&c, 1);
                if(*size == 0)
                    break;
                if( (c == '\n') || (c == '\r') )
                {
                    ConnEntryPtr->fconPrevchar = c;
                    c = '\r';
                    ConnEntryPtr->fconNewline = 1;
                } 
            }
            *p++ = c;
        }
        *size = (int)(p - (char*)tp->th_data);
    }
    retCode = sendto(tlTftpdListenDesc, (char*)tp, (*size+4), MSG_DONTWAIT, 
            tempSockAddr.sockPtr, 
                sizeof(struct sockaddr));
    if(retCode != (*size+4))
    {
        if (retCode == TM_SOCKET_ERROR)
        {
            errorCode = tfGetSocketError(tlTftpdListenDesc);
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
        ConnEntryPtr->fconSendSize = *size + 4;
        ConnEntryPtr->fconTimeCount = 0;
        ConnEntryPtr->fconTimerPtr = tfTimerAdd(tfTftpdSignalTimeout, 
           (ttVoidPtr)ConnEntryPtr, tlTftpdIdleTimeout, 0);
    }

    tm_trace_func_exit_rc(tfTftpdDataSend, errorCode);
    return errorCode;
}

/*
 * tfTftpErrorSend function description:
 *  Sends error packet to client.
 *
 * Parameters       Meaning
 *  FromAddress      client address
 *  error            error number to send to client
 *
 * Return values    Meaning
 * None             None
 */
static void tfTftpErrorSend(ttSockAddrIn FromAddress, int error)
{
    ttTftpHdr*          tp;
    int                 length;
    struct errmsg*      pe;
    ttSockAddrPtrUnion  tempSockAddr;

    tm_trace_func_entry(tfTftpdErrorSend);

    tempSockAddr.sockTInPtr = &FromAddress;

    tp = (ttTftpHdr*)tlTftpdBuf;
    tp->th_opcode = htons(TM_TFTP_ERR);
    tp->th_code = htons((unsigned)error);
    for(pe=errmsgs; pe->e_code >= 0; pe++)
        if(pe->e_code == error)
            break;
    if(pe->e_code < 0)
    {
        pe = errmsgs;
        tp->th_code = TM_TFTP_EUNDEF;
    }
    tm_strcpy(tp->th_msg, pe->e_msg);
    length = (int)tm_strlen(pe->e_msg);
    tp->th_msg[length] = '\0';
    length += 5;
    (void)sendto(tlTftpdListenDesc, (char*)tp, length, MSG_DONTWAIT, 
                tempSockAddr.sockPtr, sizeof(struct sockaddr));
    
    tm_trace_func_exit(tfTftpdErrorSend);
}


/*
 * tfTftpRetrySend function description:
 *  Retransmits last packet sent, called from tfTftpdTimeout.
 *
 * Parameters       Meaning
 *  ConnEntryPtr     ptr to connection structure
 *
 * Return values    Meaning
 * None             None
 */
static int tfTftpRetrySend(ttTftpdConnEntry* ConnEntryPtr)
{
    int     retCode;
    int     errorCode;
    ttSockAddrPtrUnion  tempSockAddr;

    tm_trace_func_entry(tfTftpdRetrySend);

    tempSockAddr.sockTInPtr = &ConnEntryPtr->fconFromAddress;
    errorCode = TM_ENOERROR;
    retCode = sendto(tlTftpdListenDesc, (char*)ConnEntryPtr->fconBuf, 
            ConnEntryPtr->fconSendSize, MSG_DONTWAIT, 
            tempSockAddr.sockPtr, 
            sizeof(struct sockaddr));
    if(retCode != ConnEntryPtr->fconSendSize)
    {
        if (retCode == TM_SOCKET_ERROR)
        {
            errorCode = tfGetSocketError(tlTftpdListenDesc);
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
        ConnEntryPtr->fconTimerPtr = tfTimerAdd(tfTftpdSignalTimeout, 
                    (ttVoidPtr)ConnEntryPtr, tlTftpdIdleTimeout, 0);
    }
    
    tm_trace_func_exit_rc(tfTftpdRetrySend, errorCode);
    return  errorCode;
}


/*
 * tfTftpdSignalTimeout function description:
 *
 * Parameters       Meaning
 *  ParamPtr         ptr to connection structure
 *
 * Return values    Meaning
 * None             None
 */
void tfTftpdSignalTimeout(ttVoidPtr ParamPtr)
{
    tm_trace_func_entry(tfTftpdSignalTimeout);

    if (ParamPtr != (ttTftpdConnEntryPtr)0)
    {
        tm_lock_wait(&tlTftpdExecuteLockEntry);
        if (tlTftpdShutdown == 0)
        {
            ((ttTftpdConnEntryPtr)ParamPtr)->fconCBFlag = TM_TFTP_CB_TIMEOUT;
#ifdef TM_PEND_POST_NEEDED
            if (tlTftpdBlockingState != TM_BLOCKING_OFF)
            {
/* Post */
                tm_post( &tlTftpdPendSem, &tlTftpdExecuteLockEntry, 
                    TM_ENOERROR);
            }
#endif /* TM_PEND_POST_NEEDED */
        }
        tm_unlock(&tlTftpdExecuteLockEntry);
    }
    
    tm_trace_func_exit(tfTftpdSignalTimeout);
}


/*
 * tfTftpdTimeout function description:
 *  Called when TFTP timeout or retry timer fires.  If timeout, close
 *  connection.  If retry, retransmit last packet.
 * 
 * Parameters       Meaning
 *  ParamPtr         ptr to connection structure
 *
 * Return values    Meaning
 *  none             none
 */
void tfTftpdTimeout(ttVoidPtr ParamPtr)
{
    ttTftpdConnEntryPtr p;
    ttTimerPtr          timerPtr;
    int                 errorCode;

    tm_trace_func_entry(tfTftpdTimeout);

    p = (ttTftpdConnEntryPtr)ParamPtr;
    p->fconTimeCount++;
    tm_debug_log1("fconTimeCount=%d", p->fconTimeCount);
    if(p->fconTimeCount >= tlTftpdMaxTimeout)   /* time out  */
    {
        tm_debug_log0("time out");
        tlTftpdOpenConnections--;
        (void)tfFSCloseFile((void TM_FAR*)0, p->fconFilePtr);
        tfServerRemoveFromQueue( (ttServerQueuePtr)p, 0);
        tm_free_raw_buffer((ttRawBufferPtr)p);
    }
    else
    {                                           /* retry */
        tm_debug_log0("retry");
        timerPtr = p->fconTimerPtr;
        tm_timer_remove(timerPtr);
        p->fconTimerPtr = TM_TMR_NULL_PTR;
        errorCode = tfTftpRetrySend(p);
        if(errorCode != TM_ENOERROR )
        {
            tlTftpdOpenConnections--;
            (void)tfFSCloseFile((void TM_FAR*)0, p->fconFilePtr);
            tfServerRemoveFromQueue( (ttServerQueuePtr)p, 0);
            tm_free_raw_buffer((ttRawBufferPtr)p);
        }
    }
    
    tm_trace_func_exit(tfTftpdTimeout);
}
