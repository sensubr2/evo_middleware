/**********************************************************************
*
* Copyright (c) Cisco Systems Inc. 2016
*
* P R O P R I E T A R Y  &  C O N F I D E N T I A L
*
* The copyright of this code and related documentation together with any other
* associated intellectual property rights are vested in Cisco Systems and may
* not be used except in accordance with the terms of the license that you have
* entered into with Cisco Systems Inc.. Use of this material without an express
* license from Cisco Systems Inc. shall be an infringement of copyright and any
* other intellectual property rights that may be incorporated with this
* material.
*
***********************************************************************
*
* Project Name     : Evo Jvm Dbus Init
* Task/Module Name :
* File Name        : evojvm_dbus_init.h
* Author           : Nirmala
* Description      :
*
***********************************************************************/
#ifndef APP_ENG_DBUS_INIT_
#define APP_ENG_DBUS_INIT_
#ifdef __cplusplus
extern "C" {
#endif

STATUS Evo_Jvm_DbusInit(void);
void Evo_Jvm_notifyUnhandledBackKey(const char * keycode);
void Evo_Jvm_notifyStatus(const char *reason, const char * status);
void Evo_Jvm_notifyLoadStatus(const char * status);
void Evo_Jvm_notifyShowStatus(const char * status);
void Evo_Jvm_notifyHideStatus(const char * status);
void Evo_Jvm_notifyDestroyStatus(const char * status);

#ifdef __cplusplus
}
#endif
#endif  // APP_ENG_DBUS_INIT_
