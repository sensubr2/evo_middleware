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
*  Project Name        : Core
*  Task/Module Name    : Socket Message Queue
*  File Name           : sockmsgq.c
*  Author              : Felix J
*  Originated          : 01 Febraury 2008
*
*  Description         : Implementation of message queues using the standard
*                        socket interface.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*  $Revision:   1.0  $$Author:   felixj  $$Date:   Jan 21 2008 15:12:10  $
*
******************************************************************************/
#if _WINDOWS
#include <winsock2.h>
#endif /* _WINDOWS */

#include <stdio.h>
#include "type.h"
#include "apitype.h"
#include "sockmsgq.h"
#include "sntpcpor.h"
#include "coresal.h"
#include "coredbg.h"

#define SOCK_MSGQ_DBG_LEVEL_1

#ifdef SOCK_MSGQ_DBG_LEVEL_0
#define SOCK_MSGQ_ERR(a) CoreDebug a
#define SOCK_MSGQ_MSG(a)
#elif defined SOCK_MSGQ_DBG_LEVEL_1
#define SOCK_MSGQ_ERR(a) CoreDebug a
#define SOCK_MSGQ_MSG(a) CoreDebug a
#else
#define SOCK_MSGQ_MSG(a)
#define SOCK_MSGQ_ERR(a)
#endif

/*******************************************************************************
 *
 *  Function Name : SocketMsgQCreate
 *  Description   : Creates a message queue using network sockets.
 *
 *  Parameters    : Input : int msg_q_size_in_kb - size of the quque.
 *
 *  Changes       :
 *  Returns       : control fd of the queue created, -1 if error occurs.
 *
 ******************************************************************************/
int SocketMsgQCreate(int msg_q_size_in_kb)
{
    int msg_q_fd = SOCK_MSG_Q_ERROR, ret_val = -1;
    unsigned long non_blocking = 1;
    struct sal_sockaddr_in local_addr;

#if _WINDOWS
    WSADATA wsaData;
    ret_val = WSAStartup(MAKEWORD(2,2), &wsaData);
    if (ret_val != 0)
    {
        SOCK_MSGQ_ERR(("SocketMsgQCreate() - WSAStartup failed: %d", ret_val));
        return ret_val;
    }
#endif /*  _WINDOWS */

    if(0 == msg_q_size_in_kb)
    {
        msg_q_size_in_kb = DEFAULT_SOCK_MSG_Q_SIZE;
    }

    msg_q_fd = sal_socket(SAL_AF_INET, SAL_SOCK_DGRAM, SAL_IP_PROTOUDP);

    if(msg_q_fd != -1)
    {
        SOCK_MSGQ_MSG(("SocketMsgQCreate() - Socket is created with sockdescriptor = %d", msg_q_fd));

        ret_val = sal_setsockopt(msg_q_fd,
                                 SAL_SOL_SOCKET,
                                 SAL_SO_RCVBUF,
                                 (char *)&msg_q_size_in_kb,
                                 sizeof(msg_q_size_in_kb));

        if(0 == ret_val)
        {
            SOCK_MSGQ_MSG(("SocketMsgQCreate() - setsockopt() success - Trying to set to non-blocking "));

            ret_val = sal_ioctlsocket(msg_q_fd,
                                      SAL_FIONBIO,
                                      &non_blocking);
        }

        if(0 == ret_val)
        {
            SOCK_MSGQ_MSG(("SocketMsgQCreate() - ioctlsocket() success - Trying to bind "));

            local_addr.sin_family = SAL_AF_INET;
            local_addr.sin_addr = sal_inet_addr("127.0.0.1");

            ret_val = sal_bind(msg_q_fd,
                               (SAL_PCSOCKADDR)&local_addr,
                               sizeof(local_addr));

        }

        if(ret_val != 0) /* If bind() fails */
        {
            sal_closesocket(msg_q_fd);
            msg_q_fd = SOCK_MSG_Q_ERROR;

            SOCK_MSGQ_ERR(("SocketMsgQCreate() - bind() or setsockopt() or ioctl() failed - Error = %d ", sal_getlasterror()));
        }
    }
    else
    {
        SOCK_MSGQ_ERR(("SocketMsgQCreate() - Socket creation error = %d ", sal_getlasterror()));
    }

    return msg_q_fd;
}

/*******************************************************************************
 *
 *  Function Name : SocketMsgQPost
 *  Description   : Posts the message into queue.
 *
 *  Parameters    : Input : int msg_q_fd,
 *                          void *msg, message posted on to queue.
 *                          int size size of the message.
 *
 *  Changes       :
 *  Returns       : 0 on success
 *                  -1 on error
 *
 ******************************************************************************/
int SocketMsgQPost(int msg_q_fd,
                   void *msg,
                   int size)
{
    int ret_val = SOCK_MSG_Q_ERROR, local_address_len = 0;
    struct sal_sockaddr local_address;

    if((msg_q_fd != -1) && /* Invalid FD */
       (msg != NULL) && /* Is Valid Msg pointer? */
       (size > 0)) /* Non-zero message size */
    {
        local_address_len = sizeof(local_address);

        ret_val = sal_getsockname(msg_q_fd,
                                  &local_address,
                                  &local_address_len);

        if(0 == ret_val)
        {
            ret_val = sal_sendto(msg_q_fd,
                                 msg,
                                 size,
                                 0,
                                 &local_address,
                                 local_address_len);

            SOCK_MSGQ_MSG(("SocketMsgQPost() - sent %d bytes", ret_val));

            if(ret_val > 0)
            {
               ret_val = SOCK_MSG_Q_OK;
               SOCK_MSGQ_MSG(("SocketMsgQPost() - Message posted successfully "));
            }
            else
            {
               SOCK_MSGQ_ERR(("SocketMsgQPost() - ERROR !! sal_sendto() failed Error = %d ", sal_getlasterror()));
            }
        }
        else
        {
           SOCK_MSGQ_ERR((" SocketMsgQPost() - ERROR!! sal_getsockname() failed - %d ", sal_getlasterror()));
        }
    }
    else
    {
        SOCK_MSGQ_ERR(("SocketMsgQPost() - ERROR!! Invalid parameter "));
    }

    return ret_val;
}

/*******************************************************************************
 *
 *  Function Name : SocketMsgQDestroy
 *  Description   : Destroys the message queue specified.
 *
 *  Parameters    : Input : int msg_q_fd - descriptor of the queue.
 *
 *  Changes       :
 *  Returns       : 0 on success
 *                  -1 on error
 *
 ******************************************************************************/
int SocketMsgQDestroy(int msg_q_fd)
{
    int ret_val = -1;

    if(msg_q_fd != -1)
    {
        ret_val = sal_closesocket(msg_q_fd);

        if(ret_val != -1)
        {
            SOCK_MSGQ_MSG(("SocketMsgQDestroy() - Queue %d closed successfully ", msg_q_fd));
        }
        else
        {
            SOCK_MSGQ_ERR(("SocketMsgQDestroy() - ERROR !!! closesocket() failed %d ", sal_getlasterror()));
        }
    }
    else
    {
        SOCK_MSGQ_ERR(("SocketMsgQDestroy() - ERROR !!! Invalid msgq fd passed "));
    }

    return ret_val;
}


