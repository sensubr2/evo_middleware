/*****************************************************************************
*  Copyright (c) 2001  : NDS
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  MHSI
*  Task/Module Name    :  SERVICE MONITOR
*  File Name           :  svmrmd.h
*  Author              :  Akash
*  Originated          :  12/05/17
*
*  Description         : This file provides all the interfaces to control MHSI
*
******************************************************************************/
#ifndef SVMRMD_HEADER
#define SVMRMD_HEADER

typedef enum _SVM_RMD_SIGNAL_STATUS_
{
    SVM_RMD_SIGNAL_STATUS_START             = 0x00000000,
    SVM_RMD_SIGNAL_STATUS_LOCKED            = 0x00000001,
    SVM_RMD_SIGNAL_STATUS_NOT_LOCKED        = 0x00000002,
    SVM_RMD_SIGNAL_STATUS_END               = 0xFFFFFFFF
}SVM_RMD_SIGNAL_STATUS;

typedef void (*RMD_SIGNAL_STATUS_LISTENER)(uint32_t xconn, SVM_RMD_SIGNAL_STATUS signal_status);
typedef void (*RMD_CONNECTION_CHANGE_LISTENER)(uint32_t xconn);

/* function prototypes */
void APIRegisterRMDCallback(RMD_SIGNAL_STATUS_LISTENER state_cb_fn,
                            RMD_CONNECTION_CHANGE_LISTENER connection_cb_fn);

void SVM_RMD_UpdateCommonXConnection(uint32_t common_xconn);
void SVM_RMD_HandleSignalStatus(uint32_t xconn, SVM_RMD_SIGNAL_STATUS signal_status);

#endif /* SVMRMD_HEADER */

