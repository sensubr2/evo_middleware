/*****************************************************************************
*  Copyright (c) 2016  : Cisco
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  SVM Captrans
*  Task/Module Name    :  Servmon
*  File Name           :  svmcaptrans.h
*  Author              :  Pooja S
*  Originated          :
*
*  Description         : This file is having the interfaces to invoke calls to captrans
*                        module for initiating the subtitle transcoding
*
******************************************************************************/

#ifndef SVMCAPTRANS_H
#define SVMCAPTRANS_H

/*NOTE: Always keep the below Macro in sync with HNSM_REMOTE_DEVICE_IP_MAX_LENGTH */
#define SVM_CAPTRANS_REMOTE_DEVICE_IP_MAX_LENGTH         46

/******************************************************************************
Function    :   SVM_CAPTRANS_Initialise

Description :  Initailise the Captrans

Parameters  :   None

Returns     :   Void
******************************************************************************/

void SVM_CAPTRANS_Initialise(void);

/******************************************************************************
Function    :   SVM_CAPTRANS_ConfigureCaptionData

Description :  Configures the Subtitle/Caption data, the decoder and starts the processing of data

Parameters  :   XC_CONSUMER *pcons : Xconnection Consumer
                       USHORT            elementary_pid: Subtitle PID

Returns     :   STATUS: OK if successful in configuring the Caption Data
                                : NOT_OK if failed.
******************************************************************************/
STATUS SVM_CAPTRANS_ConfigureCaptionData(XC_CONSUMER *pcons, USHORT elementary_pid);

/******************************************************************************
Function    :   SVM_CAPTRANS_DisableCaptionData

Description :  Disable the processing of Subtitle/Caption Data

Parameters  :   XC_CONSUMER *pcons

Returns     :  STATUS: OK if successful in stopping the processing of Caption Data
                                : NOT_OK if failed.
******************************************************************************/
STATUS SVM_CAPTRANS_DisableCaptionData(XC_CONSUMER *pcons);

/******************************************************************************
Function    :   SVM_CAPTRANS_InitiateTransfer

Description :  Start sutitle transfer process

Parameters  :   XC_CONSUMER *pcons

Returns     :  STATUS: OK if subtitle transfer is initiated properly
                                : NOT_OK if failed.
******************************************************************************/
uint32_t SVM_CAPTRANS_InitiateTransfer(CORE_CONNECTION *pcc);

/******************************************************************************
Function    :   SVM_CAPTRANS_TerminateTransfer

Description :  Stop subtitle transfer process and disconnect the socket

Parameters  :   XC_CONSUMER *pcons

Returns     :  STATUS: OK if successful in stopping the transfer of Caption Data
                                : NOT_OK if failed.
******************************************************************************/
uint32_t SVM_CAPTRANS_TerminateTransfer(CORE_CONNECTION *pcc);

#endif
