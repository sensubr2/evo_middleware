/*****************************************************************************
*  Copyright (c) 2008 : NDS Ltd
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Core version 4.0
*  Task/Module Name    : SERVICE MONITOR 
*  File Name           :  svmttxt.h
*  Author              :  Arunagiri PL
*  Originated          :  24/04/2008
*
*  Description         :  Header file for the API functions relating to
*                      :  the teletext module in Service Monitor.
*
******************************************************************************/

#ifndef SVMTTXT_HEADER
#define SVMTTXT_HEADER

STATUS ActionActivateTeletext(void *payload);
STATUS ActionDeactivateTeletext(void *payload);
STATUS ActionSendTeletextKey(void *payload);
STATUS ActionSetTeletextTransparencyLevel(void *payload);
void SuspendTeletext(void);
void ResumeTeletext(void);
void InitSVMTeletextModule(void);
MODULE *GetSVMTeletextModule (UBYTE module_indx);
#endif
