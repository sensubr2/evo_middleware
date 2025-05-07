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

typedef enum svm_mhsi_signal_status
{
    SVM_MHSI_SIGNAL_STATUS_SIGNAL_START         = 0x00000000,
    SVM_MHSI_SIGNAL_STATUS_SIGNAL_LOCKED        = 0x00000001,
    SVM_MHSI_SIGNAL_STATUS_SIGNAL_NOT_LOCKED    = 0x00000002,
    SVM_MHSI_SIGNAL_STATUS_SIGNAL_END           = 0xFFFFFFFF
}SVM_MHSI_SIGNAL_STATUS;

void SVM_MHSI_Initialize(void);

STATUS SVM_MHSI_Stop(void);

STATUS SVM_MHSI_Start(void);

STATUS SVM_MHSI_TakeAction(void* payload);

void SVM_MHSI_UpdateCommonXConnection(XCONNECTION common_xconn);

void SVM_MHSI_HandleSignalStatus(XCONNECTION xconn, SVM_MHSI_SIGNAL_STATUS signal_status);

STATUS SVM_MHSI_CommenceTranscation(void);

STATUS SVM_MHSI_FinishTranscation(void);

STATUS SVM_MHSI_AddService(const SERVICE_REF *service_ref);

STATUS SVM_MHSI_RemoveService(const SERVICE_REF *service_ref);

STATUS SVM_MHSI_RemoveAllServices(void);

