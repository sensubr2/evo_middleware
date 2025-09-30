/*****************************************************************************
*  Copyright (c) 2013       : NDS/CISCO
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in CISCO/NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
*************************************************************************************
*
*  Project Name         : Service Provider Referemce API notification implementation
*  Task/Module Name     : sp ref notification
*  File Name            : vwss_sp_ref_volume_notification.h
*  Author               : Sourav Dutta
*  Originated           : 24-Oct-2016
*
*  Description          : This file provides the interfaces to provide volume change notifications
*
*************************************************************************************/
#ifndef __VWSS_SP_REF_VOLUME_NOTIFICATION_H__
#define __VWSS_SP_REF_VOLUME_NOTIFICATION_H__

#define REF_VOLUME_NOTIFICATION_NAMESPACE                       "ns:playout"
#define REF_VOLUME_NOTIFICATION_NAMESPACE_URL                   "http://www.cisco.com/playout"
#define REF_VOLUME_NOTIFICATION_NODE_NAME                       "playout-events"
#define REF_VOLUME_NOTIFICATION_EVENTTYPE                       "VolumeChanged"

typedef enum _SP_REF_VOLUME_NOTIFICATION_TYPE_
{
    SP_REF_NOTIFICATION_TYPE_INVALID            = 0x0,
    SP_REF_NOTIFICATION_TYPE_VOLUME_CHANGE      = 0x1,
    SP_REF_NOTIFICATION_TYPE_MUTE_STATE_CHANGE  = 0x2
}SP_REF_VOLUME_NOTIFICATION_TYPE;

typedef struct _SP_REF_VOLUME_NOTIFICATION_INFO_
{
    SP_REF_VOLUME_NOTIFICATION_TYPE     notification_type;
    USHORT                              audio_level_percentage;
    BYTE                                left_level;
    BYTE                                right_level;
    BOOLEAN                             mute_state;
}SP_REF_VOLUME_NOTIFICATION_INFO;

/******************************************************************************
 *  Function Name : VWSS_SP_Ref_NotifyVolumeState
 *****************************************************************************/
 /*!
 *  \brief          An interface to process volume update nitification.
 *
 *  \param[IN]      BYTE left_level, BYTE right_level, BOOLEAN mute_state,
 *                  SP_REF_VOLUME_NOTIFICATION_TYPE notification_type
 *
 *  \return         OK on success, ERROR on failure
 *
 *****************************************************************************/

STATUS VWSS_SP_Ref_NotifyVolumeState(BYTE left_level, BYTE right_level, BOOLEAN mute_state,
                                              SP_REF_VOLUME_NOTIFICATION_TYPE notification_type);

#endif /* __VWSS_SP_REF_VOLUME_NOTIFICATION_H__ */

