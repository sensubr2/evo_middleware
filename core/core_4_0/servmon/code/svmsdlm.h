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
*  Project Name        :  SDLM
*  Task/Module Name    :  Servmon
*  File Name           :  svmsdlm.c
*  Author              :  Sairam G
*  Originated          :  01/06/10
*
*  Description         : This file provides all the interfaces to control SDLM
*
******************************************************************************/
#ifndef SVMSDLM_INCLUDED
#define SVMSDLM_INCLUDED

typedef enum svm_sdlm_signal_status
{
    SVM_SDLM_SIGNAL_STATUS_SIGNAL_START         = 0x00000000,
    SVM_SDLM_SIGNAL_STATUS_SIGNAL_LOCKED        = 0x00000001,
    SVM_SDLM_SIGNAL_STATUS_SIGNAL_NOT_LOCKED    = 0x00000002,
    SVM_SDLM_SIGNAL_STATUS_SIGNAL_END           = 0xFFFFFFFF
}SVM_SDLM_SIGNAL_STATUS;

void SVM_SDLM_Initialize(void);

STATUS SVM_SDLM_Start(void);

STATUS SVM_SDLM_TakeAction(void* payload);

void SVM_SDLM_UpdateCommonXConnection(XCONNECTION common_xconn);

void SVM_SDLM_HandleSignalStatus(XCONNECTION xconn, SVM_SDLM_SIGNAL_STATUS signal_status);

#endif /* SVMSDLM_INCLUDED */

