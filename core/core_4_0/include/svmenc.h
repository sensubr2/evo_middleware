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
*  Task/Module Name    :  Servmon
*  File Name           :  svmmhsi.c
*  Author              :  Sairam G
*  Originated          :  01/06/10
*
*  Description         : This file provides all the interfaces to control MHSI
*
******************************************************************************/

#ifndef __SVM_ENC_H__
#define __SVM_ENC_H__

typedef enum _SVM_ENC_SIGNAL_STATUS_
{
    SVM_ENC_SIGNAL_STATUS_START               = 0x00000000,
    SVM_ENC_SIGNAL_STATUS_LOCKED            = 0x00000001,
    SVM_ENC_SIGNAL_STATUS_NOT_LOCKED    = 0x00000002,
    SVM_ENC_SIGNAL_STATUS_END                  = 0xFFFFFFFF
}SVM_ENC_SIGNAL_STATUS;

typedef void (*ENC_SIGNAL_STATUS_LISTENER)(uint32_t xconn, SVM_ENC_SIGNAL_STATUS signal_status);
typedef void (*ENC_CONNECTION_CHANGE_LISTENER)(uint32_t xconn);

void SVM_ENC_UpdateCommonXConnection(uint32_t common_xconn);

void SVM_ENC_HandleSignalStatus(uint32_t xconn, SVM_ENC_SIGNAL_STATUS signal_status);

void APIRegisterENCCallback( ENC_SIGNAL_STATUS_LISTENER state_cb_fn,
                                             ENC_CONNECTION_CHANGE_LISTENER connection_cb_fn);

                                             
#endif

