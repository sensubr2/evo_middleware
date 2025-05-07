/*****************************************************************************
*  Copyright (c) 1996-1999  : NDS Ltd.
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  CORE
*  Task/Module Name    :  ASR 
*  File Name           :  voicerf4ceevent.h
*  Author              :  Vasundhara Kamat
*  Originated          :  Feb 17, 2017
*
*  Description         :  Header file for all Events and interfaces
*                           that enter the voice recognition task
*
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*  $Revision:   1.0  $$Author:   vasundhara  $$Date:   Feb 17 2017 11:41:34  $
*
******************************************************************************/
#ifndef VOICERF4CEEVENT_HEADER
#define VOICERF4CEEVENT_HEADER

/* Reference base for RF4CE generic RW events */
#define EV_RF4CE_GENERIC_RW_OFFSET          (VOICE_EV_OFFSET + 0x100)

/* RF4CE related events */
#define EV_RF4CE_GENERIC_RW_DATA            (EV_RF4CE_GENERIC_RW_OFFSET + 0x00)

#define EV_RF4CE_GENERIC_RW_DATA_CONFIRM    (EV_RF4CE_GENERIC_RW_OFFSET + 0x01)

#define EV_RF4CE_GENERIC_RW_DATA_WRITE      (EV_RF4CE_GENERIC_RW_OFFSET + 0x02)

#define EV_RF4CE_GENERIC_RW_DATA_AUDIO      (EV_RF4CE_GENERIC_RW_OFFSET + 0x03)

typedef struct voice_pl_data
{
     USHORT     length;
     MEMORY_TAG tag;
}VOICE_PL_DATA;

#define EV_RF4CE_GENERIC_RW_DATA_STOP       (EV_RF4CE_GENERIC_RW_OFFSET + 0x04)

HDI_STATUS CoreRF4CEGenericRWData(HDISHIM_RF4CE_GENERICRW_DATA *rf4ce_genrw_data);

#endif /* #ifndef VOICERF4CEEVENT_HEADER */
