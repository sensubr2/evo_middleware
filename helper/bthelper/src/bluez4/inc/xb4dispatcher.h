/*
  Copyright (c) 2016: Cisco Limited

  P R O P R I E T A R Y  & C O N F I D E N T I A L

  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  Cisco Limited and may not be used except in accordance with the terms
  of the licence that you have entered into with Cisco Limited.
  Use of this material without an express licence from Cisco Limited
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.
*/

#ifndef _XB4_DISPATCHER_H_
#define _XB4_DISPATCHER_H_

int32_t xb4_dispatcher_create(DBusConnection  *conn, int priority);
int32_t xb4_dispatcher_terminate(void);


#endif /*!_XB4_DISPATCHER_H_*/

