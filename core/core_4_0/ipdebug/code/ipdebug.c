/*****************************************************************************
*  Copyright (c) 2000  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Core 4.0
*  Task/Module Name    : test/debug over IP
*  File Name           : ipdebug.c
*  Author              : Abhishek Desai.
*  Originated          : 28 Jan 2009
*
*  Description         :  source file for testing and debugging functionality
*                        using the IP interface.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/

/* ANSI includes */
#include <stdio.h>
#include <string.h>
#include <ctype.h>

/* General includes */
#include "type.h"
#include "ucos.h"

/* API includes */
#include "apitype.h"
#include "apixdbg.h"
#include "socket.h"

/*HDI includes*/
#include "hditype.h"
#include "hdievent.h"

#include "ipdebug.h"
#include "coredbg.h"
#include "coretask.h"

#include "scripto.h"

#ifdef DEBUG_OVER_IP_USED

#define SOCK_INPUT_PORT         (54321)   /* listening port for incomming connections. */
#define SOCK_INPUT_UNDEFINED    (0)   /* Indicates that the socket is not defined. */
#define SOCK_INPUT_BACKLOG      (2)   /* Number of pending incomming connection requests.*/

#define MAX_KEYS_IN_BUFFER      (1)
#define SOCK_HDI_KEY_SIZE       (sizeof(ULONG))
#define KEY_IR_BUF_SIZE         ((SOCK_HDI_KEY_SIZE) * (MAX_KEYS_IN_BUFFER))
#define MIN_KEYPRESS_DELAY_TIME (30)


static LONG servfd = SOCK_INPUT_UNDEFINED;         /* Server socket descriptor for listening for connection requests.*/
static LONG clientfd = SOCK_INPUT_UNDEFINED;       /* Socket descriptor for connected client. */
static LONG maxsockfd = SOCK_INPUT_UNDEFINED;      /* Maximum value of socket descriptor to use with select call.*/
static ULONG *pKeyPayload=NULL;
static ULONG hdiKeyVal;

#ifndef CDI
void IpDebugPostEthSem(void);
void IpDebugPendEthSem(void);
#endif

static void CloseSockFd(LONG *sockfd);
static STATUS processSockInputConnRequest(LONG sockfd);
static STATUS processSockInputKey(LONG sockfd);
static void ManageConnections(void);
static STATUS OpenSockInputDevice(void);
void IPDebugTask(void *pdata);
static LONG GetMaxSockFd(void);
extern HDI_STATUS ReadFDT_Config(void);

BOOLEAN isIpKey = FALSE;

/******************************************************************************
 *
 *  Function Name : IPDebugTask
 *  Description   : Starting point for the ip based testing/debugging task. 
 *                  loops in a main control loop to perform ip tesing and 
 *                  debugging operations.
 *
 *  Parameters    : IN: pdata pointer to user data to pass to the task 
 *                  during task initialization. Can be NULL.
 *  Changes       :
 *  Returns       : void
 *
 *****************************************************************************/
void IPDebugTask(void *pdata)
{
    UBYTE err;

    /* synchronise all tasks */
    OSSemPend(task_sync_sem, 0, &err);

    /* post to next task */
    OSSemPost(task_sync_sem);

#ifndef CDI
    /* Wait for the dhcp notification. Enable this only if treck is used. */
    IPDBG_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "IPDebugTask", "Waiting for ethernet initialization"));
    IpDebugPendEthSem();
    IPDBG_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "IPDebugTask", "Ethernet initialized"));
#endif /* CDI */

    /* Create and initialize the listening server socket.*/
    OpenSockInputDevice();

    while (servfd != SOCK_INPUT_UNDEFINED)
    {
    	ManageConnections();
    }
        
    /* If the loop exits then the server is no longer listening for incomming connections. */
    IPDBG_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "IPDebugTask", "Server socket closed or not initialized"));
    CloseSockFd(&clientfd);
    CloseSockFd(&servfd);
}


static void ManageConnections(void)
{
    fd_set readFdSet;
    /* Add listening socket to the read fdset to check for incomming connections in the select call.*/
    FD_ZERO(&readFdSet);
    FD_SET(servfd, &readFdSet);

    /* If a client has connected and a new client socket is initialized then add it to the read fdset*/
    if (clientfd!=SOCK_INPUT_UNDEFINED) 
    {
        FD_SET(clientfd, &readFdSet);
    }

    if (select(maxsockfd+1, &readFdSet, NULL, NULL, NULL) >= 0) 
    {
        if (FD_ISSET(servfd, &readFdSet) != 0) 
        {
            IPDBG_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ManageConnections", "Recieved Connection request"));
            if ( processSockInputConnRequest(servfd) == ERROR) 
            {
                CloseSockFd(&servfd);
            }
        }
    
        if (FD_ISSET(clientfd, &readFdSet) != 0) 
        {
            IPDBG_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ManageConnections", "Client data recieved"));
            if( processSockInputKey(clientfd) == ERROR ) 
            {
                CloseSockFd(&clientfd);                 
            }
        }
    }
}

#ifndef CDI

/******************************************************************************
 *
 *  Function Name : IpDebugPostEthSem
 *  Description   : Wrapper function to post on semaphore.
 *
 *  Parameters    : void
 *  Changes       :
 *  Returns       : void
 *
 *****************************************************************************/
void IpDebugPostEthSem(void)
{
    OSSemPost(ipdebug_eth_sem);
}

/******************************************************************************
 *
 *  Function Name : IpDebugPostEthSem
 *  Description   : Wrapper function to pend on semaphore.
 *
 *  Parameters    : void
 *  Changes       :
 *  Returns       : void
 *
 *****************************************************************************/
void IpDebugPendEthSem(void)
{
    UBYTE err;
    OSSemPend(ipdebug_eth_sem, 0, &err);
}

#endif

/******************************************************************************
 *
 *  Function Name : OpenSockInputDevice
 *  Description   : Open the server socket initialize it to listen for 
 *                  incomming connections.
 *
 *  Parameters    : void
 *  Changes       :
 *  Returns       : OK/ERROR
 *
 *****************************************************************************/
static STATUS OpenSockInputDevice(void)
{
    struct sockaddr_in boxaddr;
    int status = OK;


    /* Create a new TCP socket. */
    if ((servfd = socket(PF_INET, SOCK_STREAM, IPPROTO_TCP) ) < 0) 
    {
        IPDBG_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "OpenSockInputDevice", "Failed to initialize socket"));
        servfd = SOCK_INPUT_UNDEFINED;
        status = ERROR;
    }

    if(status != ERROR) 
    {
        boxaddr.sin_family = AF_INET;
        boxaddr.sin_port = htons(SOCK_INPUT_PORT);
        boxaddr.sin_addr =  htonl(INADDR_ANY);
        memset(&(boxaddr.sin_zero), 0 , sizeof(boxaddr.sin_zero));

        /* bind the address to the socket. */
        if (bind(servfd, (struct sockaddr *) &boxaddr, sizeof(boxaddr)) < 0 ) 
        {
            IPDBG_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "OpenSockInputDevice", "Failed to bind address"));
            servfd = SOCK_INPUT_UNDEFINED;
            status = ERROR;
        }
    }

    if(status != ERROR) 
    {
        /*Set the maximum pending connection requests.*/
        if (listen(servfd, SOCK_INPUT_BACKLOG) < 0) 
        {
            servfd = SOCK_INPUT_UNDEFINED;
            status = ERROR;
        }
    }

    if(status != ERROR) 
    {
        IPDBG_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "OpenSockInputDevice", "SOCKET_INPUT_INITIALIZED"));
        maxsockfd = servfd;
    }

    return status;
}

/******************************************************************************
 *
 *  Function Name : GetMaxSockFd
 *  Description   : Returns the maximum of value amongst all the socket 
 *                  descripters. 
 *
 *  Parameters    : void
 *  Changes       :
 *  Returns       : Socket file descriptor.
 *
 *****************************************************************************/
static LONG GetMaxSockFd(void)
{
    return ((servfd>clientfd)?servfd:clientfd);
}

/******************************************************************************
 *
 *  Function Name : CloseSockFd
 *  Description   : Close the socket and reset the socket descriptor variable.
 *
 *  Parameters    : IN_OUT : sockfd socket file descritor to close and reset.
 *  Changes       :
 *  Returns       : void
 *
 *****************************************************************************/
static void CloseSockFd(LONG *sockfd)
{
    if (*sockfd != SOCK_INPUT_UNDEFINED) 
    {
        closesocket(*sockfd);
        *sockfd = SOCK_INPUT_UNDEFINED;
        maxsockfd = GetMaxSockFd();
    }
}

/******************************************************************************
 *
 *  Function Name : processSockInputConnRequest
 *  Description   : Process the incomming connection request on the specified 
 *                  socket.
 *
 *  Parameters    : IN : sockfd listening socket.
 *  Changes       :
 *  Returns       : OK / ERROR
 *
 *****************************************************************************/
STATUS processSockInputConnRequest(LONG sockfd)
{
    struct sockaddr_in clientaddr;
    int addr_len = 0;
    int newsock = 0;
    STATUS status = OK;
    int errval;

    addr_len = sizeof(struct sockaddr_in);
    if ((newsock=accept(sockfd, (struct sockaddr *)&clientaddr, &addr_len) ) <0 ) 
    {
        status = ERROR;
        errval = IpGetLastError();
        IPDBG_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "processSockInputConnRequest", "accept call failed. errval = %d", errval));
        IpClearLastError();
    } 
    else 
    {
        if (clientfd==SOCK_INPUT_UNDEFINED) 
        {
            IPDBG_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "processSockInputConnRequest", "Client Connected"));
            clientfd = newsock;
            maxsockfd = GetMaxSockFd();
        } 
        else 
        {
            IPDBG_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "processSockInputConnRequest", "Connections full. Max number clients already connected"));
            closesocket(newsock);
        }
    }

    return status;
}

/******************************************************************************
 *
 *  Function Name : processSockInputKey
 *  Description   : Process the incomming key values data on the specified 
 *                  socket.
 *
 *  Parameters    : IN : sockfd socket from which key values data is to be read.
 *  Changes       :
 *  Returns       : OK / ERROR
 *
 *****************************************************************************/
STATUS processSockInputKey(LONG sockfd)
{
    SHORT rval=0;
    OS_STATUS os_status;
    STATUS status = OK;
    UBYTE buf[KEY_IR_BUF_SIZE];
    void *pBuf = buf;
    SHORT numKeys = 0;
    int errval;

    rval = recv(sockfd, pBuf, KEY_IR_BUF_SIZE, 0);

    /* Check if client disconnected */
    if (rval <= 0) 
    {
        status = ERROR;
        errval = IpGetLastError();
        IPDBG_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "processSockInputKey", "recv() failed, errval = %d", errval));
        IpClearLastError();
    }

    IPDBG_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "processSockInputKey", "rval = %d", rval));

    if (status == OK)
    {
         /* Read operation will return the number of bytes read. Each keyevent is stored in 4 bytes */
        if (rval >= SOCK_HDI_KEY_SIZE) 
        {
            for (numKeys = 0; numKeys < (rval/SOCK_HDI_KEY_SIZE); numKeys ++)
            {
                /* Get the key */
                hdiKeyVal = *(ULONG *)((ULONG*)pBuf+numKeys);

                hdiKeyVal = ntohl(hdiKeyVal);

                /* Valid key press */
                if ((hdiKeyVal > 0))
                {
                    /* handle non-HDI keys(i.e., dummy keys from SCRIPTO tool) */
                    if ( hdiKeyVal >= SCRIPTO_EVENT_BASE )
                    {
                        ScriptoHandleDummyKeys(hdiKeyVal, sockfd);
                    }
                    else
                    {
                        /* Post HDI key to Core */
                        IPDBG_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "processSockInputKey", "IR Key pressed %x",hdiKeyVal));
                        pKeyPayload = &hdiKeyVal;

                        IPDBG_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "processSockInputKey", "KEY_TIME_STAMP %u ticks", OSTimeGet()));

                        IPDBG_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "processSockInputKey", "Posting Key to core"));

						isIpKey = TRUE;
                        os_status = OSQPostToCore(hdiKeyVal, pKeyPayload, (USHORT)sizeof(HDI_EV_KEY_PRESS));
                        if (os_status != OK)
                        {
                            IPDBG_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "processSockInputKey", "OSQPostToCore returned %u", os_status));
                        }
                        /* Mininum delay between key press to avoid key rejections by the core.*/
                        OSTimeDly(MIN_KEYPRESS_DELAY_TIME);
						if(isIpKey == TRUE)
						{
							isIpKey = FALSE;
						}
                    }
                }
            }
        }
    }

    return status;
}
#else
	static int dummy = 0;
#endif /* DEBUG_OVER_IP_USED */

