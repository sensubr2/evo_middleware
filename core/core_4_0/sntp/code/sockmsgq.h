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
*  File Name           : sockmsgq.h
*  Author              : Arjun Kumar B.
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
#ifndef _SOCK_MSG_Q_H
#define _SOCK_MSG_Q_H

#define SOCK_MSG_Q_ERROR (-1)
#define SOCK_MSG_Q_OK    (0)

#define DEFAULT_SOCK_MSG_Q_SIZE (2 * 1024)

/* CQ1473876 */
#ifdef ENABLE_FAST_DEBUG_TRACES
#include "fdtlog.h"
#endif /* ENABLE_FAST_DEBUG_TRACES */

/*
 Description:
   1) Creates a socket message queue and returns the message
      queue identifier, which needs to be passed for subsequent
      operations on the queue.
   2) Message Queue Size is the total number of messages that can
      be accomodated at a time. Set to socket buffer size.
   3) DEFAULT_SOCK_MSG_Q_SIZE will be 2KB. Default will be chosen
      if msg_q_size is mentioned as 0.
*/
int SocketMsgQCreate(int msg_q_size_in_kb);

/*
 Description:
   1) Msg size cannot exceed
     (MTU - ETHERNET_HEADER_SIZE - IP_HEADER - UDP_HEADER_SIZE - 4) bytes
   2) (((msg_size + 4) + ETHERNET_HEADER_SIZE + IP_HEADER + UDP_HEADER_SIZE)
      * num_un_processed_msgs) should not exceed msg_q_size passed in
      SocketMsgQCreate();
   3) Ex. Callers can create events and payloads within an struct like
      typedef struct _msg
      {
          enum event_type
          {
            EV_GET_TIME = 0,
            EV_SERVER_CONFIG,
          };
          union
          {
            PL_EV_GET_TIME pl_get_time;
            PL_EV_SERVER_CONFIG pl_server_config;
          }payload;
      }MSG;
      and pass MSG as a void * pointer.
*/
int SocketMsgQPost(int msg_q_fd,
                   void *msg,
                   int size);


/*
 Description:
    1) Destroy the socket message queue
*/
int SocketMsgQDestroy(int msg_q_fd);

#endif

