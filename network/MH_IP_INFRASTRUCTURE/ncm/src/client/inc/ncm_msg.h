#ifndef _NCM_MSG_
#define _NCM_MSG_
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

#include <ncm_itc.h>

typedef struct ncm_msg_st ncm_msg_t;


/* a message is an entity that contain data to be echange between a
    client and a server.*/
SYSTEM_STATUS ncm_msg_create(
    ncm_msg_t       **msg);

/* read function wait for a message from server, it read the fifo */
ncm_ipc_msg_t * ncm_msg_read(
    ncm_msg_t       *msg );

/* once created, a message can provide its internal ipc message: this part
    allows to carry IPC data */
ncm_ipc_msg_t * ncm_msg_get(
    ncm_msg_t       *msg );

/* once created, a message can provide its internal fifo */
ncm_itc_t * ncm_msg_fifo(
    ncm_msg_t       *msg );

/* the post function signals that the message has been updated */
SYSTEM_STATUS ncm_msg_post(
    ncm_msg_t       *msg );

/* the wait function waits until the message is updated */
SYSTEM_STATUS ncm_msg_wait(
    ncm_msg_t       *msg );

/* destroys the message */
SYSTEM_STATUS ncm_msg_destroy(
    ncm_msg_t       *msg );

#endif
