/*****************************************************************************
*  Copyright (c) 2001  : NDS Ltd
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  AppEngine
*  Task/Module Name    :  Storage Stub
*  File Name           :
*  Author              :  Rajendrak
*  Originated          :
*
*  Description         :  I/f between the client(EPG/ITV/BROWSER/NF)
*                         and server for storage.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:     $$Author:     $$Date:   May 06 2013 16:26:10  $
*
******************************************************************************/

#ifndef _STORAGE_SERVER_H_
#define _STORAGE_SERVER_H_

/*******************************************************************************
 *  Function    : ENGAPIStorageResetSettings_Stub
 *  Description : Stub
 *
 *  Parameters  : Set volume
 *  Returns     : SYSTEM_STATUS_OK on success, Other STATUS value if an sending failed
 ******************************************************************************/
SYSTEM_STATUS ENGAPIStorageResetSettings_Stub(uint32_t msg_id,
                                          uint8_t *pl,
                                          uint32_t pl_sz,
                                          IPCUtil_Message *msg);

/*******************************************************************************
 *  Function    : ENGAPIStorageSetAudioVolume_Stub
 *  Description : Stub
 *
 *  Parameters  : Set volume
 *  Returns     : SYSTEM_STATUS_OK on success, Other STATUS value if an sending failed
 ******************************************************************************/
SYSTEM_STATUS ENGAPIStorageSetAudioVolume_Stub(uint32_t msg_id,
                                               uint8_t *pl,
                                               uint32_t pl_sz,
                                               IPCUtil_Message *msg);

/*******************************************************************************
 *  Function    : ENGAPIStorageGetAudioVolume_Stub
 *  Description : Stub
 *
 *  Parameters  : Get Volume
 *  Returns     : SYSTEM_STATUS_OK on success, Other STATUS value if an sending failed
 ******************************************************************************/
SYSTEM_STATUS ENGAPIStorageGetAudioVolume_Stub(uint32_t msg_id,
                                               uint8_t *pl,
                                               uint32_t pl_sz,
                                               IPCUtil_Message *msg);

/*******************************************************************************
 *  Function    : ENGAPIStorageGetVideoGuardControl_Stub
 *  Description : Stub
 *
 *  Parameters  :
 *  Returns     : SYSTEM_STATUS_OK on success, Other STATUS value if an sending failed
 ******************************************************************************/
SYSTEM_STATUS ENGAPIStorageGetVideoGuardControl_Stub(uint32_t msg_id,
                                                     uint8_t *pl,
                                                     uint32_t pl_sz,
                                                     IPCUtil_Message *msg);

/*******************************************************************************
 *  Function    : ENGAPIStorageSetReminderAttributes_Stub
 *  Description : Stub
 *
 *  Parameters  : Set Reminder Attributes
 *  Returns     : SYSTEM_STATUS_OK on success, Other STATUS value if an sending failed
 ******************************************************************************/
SYSTEM_STATUS ENGAPIStorageSetReminderAttributes_Stub(uint32_t msg_id,
                                               uint8_t *pl,
                                               uint32_t pl_sz,
                                               IPCUtil_Message *msg);

/*******************************************************************************
 *  Function    : ENGAPIStorageGetReminderAttributes_Stub
 *  Description : Stub
 *
 *  Parameters  : Get Reminder Attributes
 *  Returns     : SYSTEM_STATUS_OK on success, Other STATUS value if an sending failed
 ******************************************************************************/
SYSTEM_STATUS ENGAPIStorageGetReminderAttributes_Stub(uint32_t msg_id,
                                               uint8_t *pl,
                                               uint32_t pl_sz,
                                               IPCUtil_Message *msg);
/*******************************************************************************
 *  Function    : ENGAPIStorageGetAudioControl_Stub
 *  Description : Stub
 *
 *  Parameters  : Get Audio Control
 *  Returns     : SYSTEM_STATUS_OK on success, Other STATUS value if an sending failed
 ******************************************************************************/
SYSTEM_STATUS ENGAPIStorageGetAudioControl_Stub(uint32_t msg_id,
                                            uint8_t *pl,
                                            uint32_t pl_sz,
                                            IPCUtil_Message *msg);


/*******************************************************************************
 *  Function    : ENGAPIStorageSetAudioControl_Stub
 *  Description : Stub
 *
 *  Parameters  : Set Audio Control
 *  Returns     : SYSTEM_STATUS_OK on success, Other STATUS value if an sending failed
 ******************************************************************************/
SYSTEM_STATUS ENGAPIStorageSetAudioControl_Stub(uint32_t msg_id,
                                            uint8_t *pl,
                                            uint32_t pl_sz,
                                            IPCUtil_Message *msg);


/*******************************************************************************
 *  Function    : ENGAPIStorageGetAudioControl_Stub
 *  Description : Stub
 *
 *  Parameters  : Get OSD Control
 *  Returns     : SYSTEM_STATUS_OK on success, Other STATUS value if an sending failed
 ******************************************************************************/
SYSTEM_STATUS ENGAPIStorageGetOSDControl_Stub(uint32_t msg_id,
                                            uint8_t *pl,
                                            uint32_t pl_sz,
                                            IPCUtil_Message *msg);


/*******************************************************************************
 *  Function    : ENGAPIStorageSetOSDControl_Stub
 *  Description : Stub
 *
 *  Parameters  : Set OSD Control
 *  Returns     : SYSTEM_STATUS_OK on success, Other STATUS value if an sending failed
 ******************************************************************************/
SYSTEM_STATUS ENGAPIStorageSetOSDControl_Stub(uint32_t msg_id,
                                            uint8_t *pl,
                                            uint32_t pl_sz,
                                            IPCUtil_Message *msg);


/*******************************************************************************
 *  Function    : ENGAPIStorageGetReturnPathConfiguration_Stub
 *  Description : Stub
 *
 *  Parameters  : Get Return Path Configuration
 *  Returns     : SYSTEM_STATUS_OK on success, Other STATUS value if an sending failed
 ******************************************************************************/
SYSTEM_STATUS ENGAPIStorageGetReturnPathConfiguration_Stub(uint32_t msg_id,
                                            uint8_t *pl,
                                            uint32_t pl_sz,
                                            IPCUtil_Message *msg);


/*******************************************************************************
 *  Function    : ENGAPIStorageSetReturnPathConfiguration_Stub
 *  Description : Stub
 *
 *  Parameters  : Set Return Path Configuration
 *  Returns     : SYSTEM_STATUS_OK on success, Other STATUS value if an sending failed
 ******************************************************************************/
SYSTEM_STATUS ENGAPIStorageSetReturnPathConfiguration_Stub(uint32_t msg_id,
                                            uint8_t *pl,
                                            uint32_t pl_sz,
                                            IPCUtil_Message *msg);

/*******************************************************************************
*  Function    : ENGAPIStorageSetLastTunedChannel_Stub
*  Description : Refer ENGAPIStorageSetLastTunedChannel
*
*  Parameters  :Handler arguments
*  Returns     : SYSTEM_STATUS
******************************************************************************/
SYSTEM_STATUS ENGAPIStorageSetLastTunedChannel_Stub(uint32_t msg_id,
                                               uint8_t *pl,
                                               uint32_t pl_sz,
                                               IPCUtil_Message *msg);


/*******************************************************************************
*  Function    : ENGAPIStorageGetLastTunedChannel_Stub
*  Description : Refer ENGAPIStorageGetLastTunedChannel
*
*  Parameters  :Handler arguments
*  Returns     : SYSTEM_STATUS
******************************************************************************/
SYSTEM_STATUS ENGAPIStorageGetLastTunedChannel_Stub(uint32_t msg_id,
                                               uint8_t *pl,
                                               uint32_t pl_sz,
                                               IPCUtil_Message *msg);


/*******************************************************************************
*  Function    : ENGAPIStorageSetIPConfigControl_Stub
*  Description : Refer ENGAPIStorageSetIPConfigControl
*
*  Parameters  :Handler arguments
*  Returns     : SYSTEM_STATUS
******************************************************************************/
SYSTEM_STATUS ENGAPIStorageSetIPConfigControl_Stub(uint32_t msg_id,
                                               uint8_t *pl,
                                               uint32_t pl_sz,
                                               IPCUtil_Message *msg);


/*******************************************************************************
*  Function    : ENGAPIStorageGetIPConfigControl_Stub
*  Description : Refer ENGAPIStorageGetIPConfigControl
*
*  Parameters  :Handler arguments
*  Returns     : SYSTEM_STATUS
******************************************************************************/
SYSTEM_STATUS ENGAPIStorageGetIPConfigControl_Stub(uint32_t msg_id,
                                               uint8_t *pl,
                                               uint32_t pl_sz,
                                               IPCUtil_Message *msg);

/*******************************************************************************
 *  Function    : ENGAPIStorageGetStartupEntryPointIndex_Stub
 *  Description : Stub
 *
 *  Parameters  : _out_ USHORT* entry_point_index/_in_ ULONG front_end_type
 *  Returns     : SYSTEM_STATUS_OK on success, Other STATUS value if an sending failed
 ******************************************************************************/
SYSTEM_STATUS ENGAPIStorageGetStartupEntryPointIndex_Stub(uint32_t msg_id,
                                               uint8_t *pl,
                                               uint32_t pl_sz,
                                               IPCUtil_Message *msg);

/*******************************************************************************
 *  Function    : ENGAPIStorageGetDeliveryDescriptor_Stub
 *  Description : Stub
 *
 *  Parameters  : _in_ USHORT nvram_index
                        _out_ DELIVERY_DESC *delivery_descriptor
                        _in_ ULONG front_end_type
 *  Returns     : SYSTEM_STATUS_OK on success, Other STATUS value if an sending failed
 ******************************************************************************/
SYSTEM_STATUS ENGAPIStorageGetDeliveryDescriptor_Stub(uint32_t msg_id,
                                               uint8_t *pl,
                                               uint32_t pl_sz,
                                               IPCUtil_Message *msg) ;

/*******************************************************************************
 *  Function    : ENGAPIStorageGetPreferenceLanguage_Stub
 *  Description : Stub
 *
 *  Parameters  : Get Volume
 *  Returns     : SYSTEM_STATUS_OK on success, Other STATUS value if an sending failed
 ******************************************************************************/
SYSTEM_STATUS ENGAPIStorageGetPreferenceLanguage_Stub(uint32_t msg_id,
                                               uint8_t *pl,
                                               uint32_t pl_sz,
                                               IPCUtil_Message *msg);

/*******************************************************************************
 *  Function    : ENGAPIStorageGetBookedProgramAlertTime_Stub
 *  Description : Get booked program alert time
 *
 *  Parameters  : Get Volume
 *  Returns     : SYSTEM_STATUS_OK on success, Other STATUS value if an sending failed
 ******************************************************************************/
SYSTEM_STATUS ENGAPIStorageGetBookedProgramAlertTime_Stub(uint32_t msg_id,
                                               uint8_t *pl,
                                               uint32_t pl_sz,
                                               IPCUtil_Message *msg);

/*******************************************************************************
 *  Function    : ENGAPIStorageSetBookedProgramAlertTime_Stub
 *  Description : Set booked program alert time
 *
 *  Parameters  : Get Volume
 *  Returns     : SYSTEM_STATUS_OK on success, Other STATUS value if an sending failed
 ******************************************************************************/
SYSTEM_STATUS ENGAPIStorageSetBookedProgramAlertTime_Stub(uint32_t msg_id,
                                               uint8_t *pl,
                                               uint32_t pl_sz,
                                               IPCUtil_Message *msg);

/*******************************************************************************
 *  Function    : ENGAPIStorageSetAudioDeviceOutputPref_Stub
 *  Description : Stub
 *
 *  Parameters  : Set Device Output Prefereence
 *  Returns     : SYSTEM_STATUS_OK on success, Other STATUS value if an sending failed
 ******************************************************************************/
SYSTEM_STATUS ENGAPIStorageSetAudioDeviceOutputPref_Stub(uint32_t msg_id,
                                               uint8_t *pl,
                                               uint32_t pl_sz,
                                               IPCUtil_Message *msg);
/*******************************************************************************
 *  Function    : ENGAPIStorageGetAudioDeviceOutputPref_Stub
 *  Description : Stub
 *
 *  Parameters  : Get Device Output Prefereence
 *  Returns     : SYSTEM_STATUS_OK on success, Other STATUS value if an sending failed
 ******************************************************************************/
SYSTEM_STATUS ENGAPIStorageGetAudioDeviceOutputPref_Stub(uint32_t msg_id,
                                               uint8_t *pl,
                                               uint32_t pl_sz,
                                               IPCUtil_Message *msg);
/*******************************************************************************
 *  Function    : ENGAPIStorageSetAudioRouting_Stub
 *  Description : Stub
 *
 *  Parameters  : Set Routing
 *  Returns     : SYSTEM_STATUS_OK on success, Other STATUS value if an sending failed
 ******************************************************************************/
SYSTEM_STATUS ENGAPIStorageSetAudioRouting_Stub(uint32_t msg_id,
                                               uint8_t *pl,
                                               uint32_t pl_sz,
                                               IPCUtil_Message *msg);
/*******************************************************************************
 *  Function    : ENGAPIStorageGetAudioRouting_Stub
 *  Description : Stub
 *
 *  Parameters  : Get Routing
 *  Returns     : SYSTEM_STATUS_OK on success, Other STATUS value if an sending failed
 ******************************************************************************/
SYSTEM_STATUS ENGAPIStorageGetAudioRouting_Stub(uint32_t msg_id,
                                               uint8_t *pl,
                                               uint32_t pl_sz,
                                               IPCUtil_Message *msg);


/*******************************************************************************
 *  Function    : ENGAPIStorageSetVideoOutputGroupSettings_Stub
 *  Description : Stub
 *
 *  Parameters  : Get Routing
 *  Returns     : SYSTEM_STATUS_OK on success, Other STATUS value if an sending failed
 ******************************************************************************/
SYSTEM_STATUS ENGAPIStorageSetVideoOutputGroupSettings_Stub(uint32_t msg_id,
                                               uint8_t *pl,
                                               uint32_t pl_sz,
                                               IPCUtil_Message *msg);

/*******************************************************************************
 *  Function    : ENGAPIStorageGetHDPort_Stub
 *  Description : Stub
 *
 *  Parameters  : Get Routing
 *  Returns     : SYSTEM_STATUS_OK on success, Other STATUS value if an sending failed
 ******************************************************************************/
SYSTEM_STATUS ENGAPIStorageGetHDPort_Stub(uint32_t msg_id,
                                               uint8_t *pl,
                                               uint32_t pl_sz,
                                               IPCUtil_Message *msg);
/*******************************************************************************
 *  Function    : ENGAPIStorageSetHDPort_Stub
 *  Description : Stub
 *
 *  Parameters  : Get Routing
 *  Returns     : SYSTEM_STATUS_OK on success, Other STATUS value if an sending failed
 ******************************************************************************/
SYSTEM_STATUS ENGAPIStorageSetHDPort_Stub(uint32_t msg_id,
                                               uint8_t *pl,
                                               uint32_t pl_sz,
                                               IPCUtil_Message *msg);
/*******************************************************************************
 *  Function    : ENGAPIStorageSetVideoControl_Stub
 *  Description : Stub
 *
 *  Parameters  : Get Routing
 *  Returns     : SYSTEM_STATUS_OK on success, Other STATUS value if an sending failed
 ******************************************************************************/
SYSTEM_STATUS ENGAPIStorageSetVideoControl_Stub(uint32_t msg_id,
                                               uint8_t *pl,
                                               uint32_t pl_sz,
                                               IPCUtil_Message *msg);
/*******************************************************************************
 *  Function    : ENGAPIStorageGetVideoControl_Stub
 *  Description : Stub
 *
 *  Parameters  : Get Routing
 *  Returns     : SYSTEM_STATUS_OK on success, Other STATUS value if an sending failed
 ******************************************************************************/
SYSTEM_STATUS ENGAPIStorageGetVideoControl_Stub(uint32_t msg_id,
                                               uint8_t *pl,
                                               uint32_t pl_sz,
                                               IPCUtil_Message *msg);

SYSTEM_STATUS ENGAPIStorageSetVideoGuardControl_Stub(uint32_t msg_id,
                                            uint8_t *pl,
                                            uint32_t pl_sz,
                                            IPCUtil_Message *msg);

#ifdef FEATURE_EPGE_UPNP_DEVICE_SETTINGS
/*******************************************************************************
 *  Function    : ENGAPIStorageGetUpnpDeviceSettings_Stub
 *  Description : Stub
 *
 *  Parameters  : Handler arguments
 *  Returns     : SYSTEM_STATUS_OK on success, Other STATUS value if an sending failed
 ******************************************************************************/
SYSTEM_STATUS ENGAPIStorageGetUpnpDeviceSettings_Stub(uint32_t msg_id,
                                               uint8_t *pl,
                                               uint32_t pl_sz,
                                               IPCUtil_Message *msg);
#endif /* FEATURE_EPGE_UPNP_DEVICE_SETTINGS */

/*******************************************************************************
 *  Function    : ENGAPIStorageGetActiveUser_Stub
 *  Description : Stub
 *
 *  Parameters  : Handler arguments
 *  Returns     : SYSTEM_STATUS_OK on success, Other STATUS value if an sending failed
 ******************************************************************************/
SYSTEM_STATUS ENGAPIStorageGetActiveUser_Stub(uint32_t msg_id,
                                               uint8_t *pl,
                                               uint32_t pl_sz,
                                               IPCUtil_Message *msg);

/*******************************************************************************
 *  Function    : ENGAPIStorageGetActiveVideoOutputPorts_Stub
 *  Description : Stub
 *
 *  Parameters  : Handler arguments
 *  Returns     : SYSTEM_STATUS_OK on success, Other STATUS value if an sending failed
 ******************************************************************************/
SYSTEM_STATUS ENGAPIStorageGetActiveVideoOutputPorts_Stub(uint32_t msg_id,
                                               uint8_t *pl,
                                               uint32_t pl_sz,
                                               IPCUtil_Message *msg);


/*******************************************************************************
 *  Function    : ENGAPIStorageSetActiveVideoOutputPorts_Stub
 *  Description : Stub
 *
 *  Parameters  : Handler arguments
 *  Returns     : SYSTEM_STATUS_OK on success, Other STATUS value if an sending failed
 ******************************************************************************/
SYSTEM_STATUS ENGAPIStorageSetActiveVideoOutputPorts_Stub(uint32_t msg_id,
                                               uint8_t *pl,
                                               uint32_t pl_sz,
                                               IPCUtil_Message *msg);

/*******************************************************************************
 *  Function    : ENGAPIStorageSetAudVolBasedOnCurrentVol_Stub
 *  Description : Stub
 *
 *  Parameters  : Set volume based on the current volume
 *  Returns     : SYSTEM_STATUS_OK on success, Other STATUS value if an sending failed
 ******************************************************************************/
SYSTEM_STATUS ENGAPIStorageSetAudVolBasedOnCurrentVol_Stub(uint32_t msg_id,
                                               uint8_t *pl,
                                               uint32_t pl_sz,
                                               IPCUtil_Message *msg);

/*******************************************************************************
 *  Function    : ENGAPIStorageGetLocaleControl_Stub
 *  Description : Get the Locale Control from NVRAM Stub
 *
 *  Parameters  : Handler arguments
 *  Returns     : SYSTEM_STATUS_OK on success, Other STATUS value if an sending failed
 ******************************************************************************/
SYSTEM_STATUS ENGAPIStorageGetLocaleControl_Stub(uint32_t msg_id,
                                               uint8_t *pl,
                                               uint32_t pl_sz,
                                               IPCUtil_Message *msg);

/*******************************************************************************
 *  Function    : ENGAPIStorageSetLocaleControl_Stub
 *  Description : Set the Locale Control from NVRAM Stub
 *
 *  Parameters  : Handler arguments
 *  Returns     : SYSTEM_STATUS_OK on success, Other STATUS value if an sending failed
 ******************************************************************************/
SYSTEM_STATUS ENGAPIStorageSetLocaleControl_Stub(uint32_t msg_id,
                                               uint8_t *pl,
                                               uint32_t pl_sz,
                                               IPCUtil_Message *msg);

#endif /* _STORAGE_SERVER_H_ */

