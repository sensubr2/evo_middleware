/******************************************************************************
*           Copyright (c) 2009       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  GirgitManager                                       *
*  Task/Module Name    :                                          *
*  File Name           :  girgitmanager.h                                         *
*  Author              :  Pranay J                                            *
*  Originated          :                                                      *
*                                                                             *
*  Description         :                                                      *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:         $$Author:             $$Date:                           *
*                                                                             *
******************************************************************************/

#ifndef _GIRGIT_LOOGER_H_
#define _GIRGIT_LOOGER_H_

UBYTE* GiMLOG_GirgitManagerState(ULONG girgit_state);
UBYTE* GiMLOG_Status(USHORT status);
UBYTE* GiMLOG_RPStatus(ULONG status);
UBYTE* GiMLOG_BooleanStatus(BOOLEAN status);
UBYTE* GiMLOG_UpdateMode(ULONG mode);
UBYTE* GiMLOG_UpdateAction(ULONG action);
UBYTE* GiMLOG_GirgitEvent(ULONG event);
UBYTE* GiMLOG_GiMStatus(ULONG status);
UBYTE* GiMLOG_LoaderType(ULONG loaderType);
UBYTE* GiMLOG_LoaderState(ULONG loaderSate);
UBYTE* GiMLOG_ProjectType(ULONG projectType);
UBYTE* GiMLOG_HouseKeepingActivity(ULONG activity);
UBYTE *GiMLOG_Resolution(ULONG resolution);
UBYTE *GiMLOG_GirgitAction(ULONG action);
UBYTE *GiMLOG_STBOperatingMode(ULONG mode);
UBYTE *GiMLOG_PCNotification(UBYTE notification);
UBYTE *GiMLOG_primaryState(UBYTE state);
UBYTE *GiMLOG_Notification(UBYTE notification);
UBYTE *GiMLOG_LocateMode(UBYTE mode);
UBYTE *GiMLOG_LoaderProperty(ULONG property);
UBYTE *GiMLOG_GirgitContent(UBYTE type);
UBYTE *GiMLOG_EMMActionStatus(UBYTE action_status);
UBYTE *GiMLOG_TDTStatus(UBYTE status);
UBYTE *GiMLOG_SecondaryState(UBYTE state);
#endif

