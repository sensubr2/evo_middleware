/*****************************************************************************
*  Copyright (c) 2015  : Cisco Systems.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in Cisco Systems. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  IBSI Notification Adaptor
*  Task/Module Name    :
*  File Name           :  adaptor_bridge.h
*  Author              :
*  Originated          :
*
*  Description         : Bridge between the NS Client process and DBus Adaptor for IBSI updates
*
*                      :
*
******************************************************************************/

#ifndef ADAPTOR_BRIDGE_H
#define ADAPTOR_BRIDGE_H

#ifdef __cplusplus
extern "C" {
#endif
void Adaptor_bridge_init(void);
void Adaptor_bridge_term(void);
void Create_dbus_object(void);
void Create_Dbus_Thread(void);
#ifdef __cplusplus
};
#endif

#endif // ADAPTOR_BRIDGE_H

