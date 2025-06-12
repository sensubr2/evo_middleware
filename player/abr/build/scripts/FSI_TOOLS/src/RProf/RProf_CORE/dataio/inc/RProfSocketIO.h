/*
 *     Copyright (c) NDS Limited 2005-2010
 *
 *     P R O P R I E T A R Y  & C O N F I D E N T I A L
 *
 *     The copyright of this code and related documentation together with
 *     any other associated intellectual property rights are vested in
 *     NDS Limited and may not be used except in accordance with the terms
 *     of the licence that you have entered into with NDS Limited.
 *     Use of this material without an express licence from NDS Limited
 *     shall be an infringement of copyright and any other intellectual
 *     property rights that may be incorporated with this material.
 *
 *     @author Mazen Tlais
 *
 *     @date 17/04/2012
 */

#ifndef __RPROF_SOCKETIO_H__
#define __RPROF_SOCKETIO_H__

#include <RProfTools.h>

rprof_status RProf_readFullySocket(int rprof_socket,char *buffer,short length);

//rprof_status RProf_readShortSocket(int rprof_socket, short *val);

rprof_status RProf_writeFullySocket(int rprof_socket, char*buffer, short length);

//rprof_status RProf_writeIntSocket(int rprof_socket,int val);

#endif
