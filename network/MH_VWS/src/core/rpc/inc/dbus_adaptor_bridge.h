/*
  Copyright (c) Synamedia Limited.-

  P R O P R I E T A R Y & C O N F I D E N T I A L

  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  Cisco and may not be used except in accordance with the terms
  of the licence that you have entered into with Cisco.
  Use of this material without an express licence from Cisco
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.

  File :        dbus_adaptor_bridge.h
  Description : bridge for vws and dbus.
*/
#ifndef DBUS_ADAPTOR_BRIDGE_H
#define DBUS_ADAPTOR_BRIDGE_H


/******************************************************************************
 *  Function Name : VWS_Dbus_Init
 *****************************************************************************/
 /*!
 *  \brief          Creates thread for vws dbus
 *
 *  \param[IN]      void
 *
 *  \param[OUT]     SYSTEM_STATUS
 *
 *****************************************************************************/
SYSTEM_STATUS VWS_Dbus_Init(void);
#endif   /* DBUS_ADAPTOR_BRIDGE_H */
