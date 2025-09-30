/*****************************************************************************
*  Copyright (c) 2018  : Cisco Systems.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in Cisco Systems. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  RF4CE OTA
*  Task/Module Name    :
*  File Name           :  rf4ce_event.h
*  Author              :
*  Originated          :
*
*  Description         : Header file for rf4ce event related declarations
*
*                      :
*
******************************************************************************/
#ifndef _RF4CEAPP_EVENT_H_
#define _RF4CEAPP_EVENT_H_

#ifdef __cplusplus
extern "C"{
#endif

#define EV_RF4CE_DATA_NOTIFY                (0X00000001)
#define EV_RF4CE_SWUPGRADE_TIMER_EXPIRED    (0X00000002)

void RF4CEInternalThread (void);
void Rf4ceappPostEvent(void *payload, uint32_t event, uint32_t payload_Size);

#ifdef __cplusplus
}
#endif

#endif /*_RF4CEAPP_EVENT_H_*/
