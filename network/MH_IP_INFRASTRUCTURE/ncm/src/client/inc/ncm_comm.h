#ifndef _NCM_COMM_
#define _NCM_COMM_
/*
Copyright (c) NDS Limited 2008-2009

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/

#include <ncm_msg.h>

typedef struct ncm_comm_st ncm_comm_t;

typedef ncm_msg_t * (*ncm_comm_get_message_t)(const void *id);

typedef SYSTEM_STATUS (*ncm_comm_treat_event_t)(
            uint32_t        session_id,
            const ncm_ipc_msg_t   *ipc_msg);

/* this object handles the communication between NCM client and server
    it needs 2 callback functions:
        -get_message_func : retrieves a message thanks to its id
        -treat_event_func : treats an event regarding its session_id
    when a "normal" response message is received, its value is copied in
      the ncm_msg_t and a post is performed 
   this object, once created, is never destroyed since it can be used
    by several users */
SYSTEM_STATUS ncm_comm_create(
    ncm_comm_get_message_t      get_message_func,
    ncm_comm_treat_event_t      treat_event_func    );

/* request the object to send a message to the server
    the function returns when the server has sent the response */
SYSTEM_STATUS ncm_comm_send_msg(
    void                * id,
    ncm_msg_t           * msg );

/* destroy the communication handle only if there is only one reference to this object */
SYSTEM_STATUS ncm_comm_destroy(void);

#endif
