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
*  File Name           :  voicepluginevent.h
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
#ifndef VOICEPLUGINEVENT_HEADER
#define VOICEPLUGINEVENT_HEADER

/* Reference base for VR plugin events */
#define VOICE_EV_VR_PLUGIN_OFFSET           (VOICE_EV_OFFSET + 0x400)

/* VR plugin related events */
#define VOICE_EV_VR_RESPONSE                (VOICE_EV_VR_PLUGIN_OFFSET + 0x00)

#define VOICE_EV_VR_FINAL_RESPONSE          (VOICE_EV_VR_PLUGIN_OFFSET + 0x01)

#define VOICE_EV_VR_CONNECTION_STATUS       (VOICE_EV_VR_PLUGIN_OFFSET + 0x02)

#endif /* #ifndef VOICEPLUGINEVENT_HEADER */
