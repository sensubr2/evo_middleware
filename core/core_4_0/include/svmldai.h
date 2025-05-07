/*****************************************************************************
*  Copyright (c) 2020  : SYNAMEDIA
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in SYNAMEDIA Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  LDAI
*  File Name           :  svmldai.h
*
*  Description         :  This interface provides interface to register callbacks
*                      :  for common xconn and signal status notification
*                      :
*****************************************************************************/


#ifndef __SVM_LDAI_H__
#define __SVM_LDAI_H__

#define SVM_LDAI_INVALID_TMS_PID 0xFFFF
#define SVM_LDAI_TMS_STREAM_TYPE 0x92

typedef enum _SVM_LDAI_SCD_NOTIFICATION
{
    SVM_LDAI_SCD_CONNECTION_NONE                = 0x00000000,
    SVM_LDAI_SCD_CONNECTION_RUNNING             = 0x00000001,
    SVM_LDAI_SCD_CONNECTION_STOPPED             = 0x00000002,
    SVM_LDAI_SCD_CONNECTION_DESTROYED           = 0x00000003,
    SVM_LDAI_SCD_CONNECTION_PMT_UPDATE          = 0x00000004

}SVM_LDAI_SCD_NOTIFICATION;

typedef void (*LDAI_SCD_TMS_NOTIFICATION_LISTENER)(uint32_t xconn,SVM_LDAI_SCD_NOTIFICATION notification_type,uint16_t TMS_Pid);

void APIRegisterSCDCallback(LDAI_SCD_TMS_NOTIFICATION_LISTENER scd_notification_cb);

void SVM_LDAI_UpdateSCDConnectionState(uint32_t xconn, SVM_LDAI_SCD_NOTIFICATION notification_type);

void SVM_LDAI_SCDPMTChanged(uint32_t xconn);

#endif  /* __SVM_LDAI_H__ */

