/************************************************************************************
 *  Copyright (c)  : CISCO  Video technologies India Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in CISCO  Video technologies India Ltd.
 *  without whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ************************************************************************************
 *
 *  Project Name        :  AppEngine
 *  Task/Module Name    :  Engine interface for MoCA
 *  File Name           :  moca.h
 *  Author              :  lshama
 *  Originated          :
 *
 *************************************************************************************/

#ifndef _MOCA_H_
#define _MOCA_H_

#ifndef _in_
#define _in_
#endif

#ifndef _out_
#define _out_
#endif

#ifndef _in_out_
#define _in_out_
#endif

/* MOCA SETTINGS MASK */
#define MOCA_SETTINGS_MASK_NONE 0x0000
#define MOCA_SETTINGS_MASK_BRIDGE_STATUS 0x0001
#define MOCA_SETTINGS_MASK_ENCRYPTION_STATUS 0x0002
#define MOCA_SETTINGS_MASK_PASSWORD 0x0004
#define MOCA_SETTINGS_MASK_ACTIVATION_STATUS 0x0008

/*Enum to hold the MoCA Encryotion Status*/
typedef enum _MOCA_ENCRYPTION_MODE
{
    MOCA_ENCRYPTION_STATUS_DISABLED,
    MOCA_ENCRYPTION_STATUS_ENABLED
}MOCA_ENCRYPTION_MODE;

/*Enum to hold the MoCA Encryotion Status*/
typedef enum _MOCA_PASSWORD_STATE
{
    MOCA_PASSWORD_INVALID,
    MOCA_PASSWORD_VALID
}MOCA_PASSWORD_STATE;

/* MoCA struct for holding MoCA Settings */
typedef struct _MOCA_SETTINGS
{
    ULONG                       moca_settings_mask;
    MOCA_BRIDGING_SETTINGS      bridge_status;
    MOCA_ACTIVATION_SETTINGS    activation_status;  /* Holds activation_status, MOCA_ACTIVATION_STATUS_ENABLED if MoCA is activated */
    MOCA_ENCRYPTION_MODE        encryption_mode;    /* Holds encryption_mode , encryption_mode MOCA_ENCRYPTION_STATUS_ENABLED if password/encryption feature is enabled in moca.cfg */
    MOCA_PASSWORD_STATE         password_state;     /* Holds Password_status, password_status is set to MOCA_PASSWORD_INVALID if Memory holds 0xFF first time box boot*/
    UBYTE                       password_length;
    UBYTE                       password[MOCA_PASSWORD_LENGTH_MAX];
}MOCA_SETTINGS;

/*! \brief Function pointer for the moca event callback
  *  \param response     event :MOCA Network Event
                         payload: MOCA Event Payload
  */
typedef void ( *MOCA_EventListenerCb) (ULONG event,void*payload);


/***************************************************************************
 * Function:        ENGAPIMoCAGetSettings
 *
 * Description:     Gets the MOCA Settings from FDCA and NVRAM
 *
 * Returns:
 *   OK             on successful completion
 *   ERROR          otherwise.
 *
 * Parameters:     _out_  MOCA_SETTINGS *moca_status: MOCA Settings read
 *
 ***************************************************************************/
STATUS ENGAPIMoCAGetSettings(_out_ MOCA_SETTINGS *moca_settings);

/****************************************************************************
 * Function:        ENGAPIMoCASetSettings
 *
 * Description:     Sets the MOCA Settings to FDCA and NVRAM
 *
 * Returns:
 *   OK             on successful completion
 *   ERROR          otherwise.
 *
 * Parameters:     _in_  MOCA_SETTINGS *moca_status: 
                                                MOCA Settings to be written
 *
 ****************************************************************************/
STATUS ENGAPIMoCASetSettings(_in_ MOCA_SETTINGS moca_settings);

/****************************************************************************
 * Function:        ENGAPIGetMoCADeviceInfo
 *
 * Description:     Gets MOCA device information from MoCA helper
 *
 * Returns:
 *   OK             on successful completion
 *   ERROR          otherwise.
 *
 * Parameters:     _out_ MOCA_DEVICE_INFO *dev_info: 
                                MOCA device info to be read from MoCA Helper
 *
 ****************************************************************************/
STATUS ENGAPIMoCAGetDeviceInfo(_out_ MOCA_DEVICE_INFO *dev_info);

/****************************************************************************
 * Function:        ENGAPIGetMoCANetworkInfo
 *
 * Description:     Gets MOCA Network information from MoCA helper
 *
 * Returns:
 *   OK             on successful completion
 *   ERROR          otherwise.
 *
 * Parameters:     _out_ MOCA_NETWORK_INFO *network_info: 
                                MOCA Network info to be read from MoCA Helper
 *
 ****************************************************************************/
STATUS ENGAPIMoCAGetNetworkInfo(_out_ MOCA_NETWORK_INFO *network_info);

/****************************************************************************
 * Function:        ENGAPIGetMoCAInterfaceInfo
 *
 * Description:     Gets MOCA Interface information from MoCA helper
 *
 * Returns:
 *   OK             on successful completion
 *   ERROR          otherwise.
 *
 * Parameters:     _out_ MOCA_INTERFACE_INFO *interface_info: 
                                MOCA Interface info to be read from MoCA Helper
 *
 *****************************************************************************/
STATUS ENGAPIMoCAGetInterfaceInfo(_out_ MOCA_INTERFACE_INFO *interface_info);

/****************************************************************************
 * Function:        ENGAPIMoCAActivate
 *
 * Description:     Activate MOCA 
 *
 * Returns:
 *   OK             on successful completion
 *   ERROR          otherwise.
 *
 * Parameters:     
 *
 *****************************************************************************/
STATUS ENGAPIMoCAActivate(void);

/****************************************************************************
 * Function:        ENGAPIMoCADeActivate
 *
 * Description:     Diable MOCA
 *
 * Returns:
 *   OK             on successful completion
 *   ERROR          otherwise.
 *
 * Parameters:     
 *
 *****************************************************************************/
STATUS ENGAPIMoCADeActivate(void);

/****************************************************************************
 * Function:        ENGAPIMoCAResetNetwork
 *
 * Description:     Resets the MoCA network 
 * Returns:         STATUS: OK- For pass, NOT_OK for Fail
 * Parameters:      NONE
 *
 *****************************************************************************/
STATUS ENGAPIMoCAResetNetwork(void);

/****************************************************************************
 * Function:        ENGAPIMOCARegisterEventCallback
 *
 * Description:     Register MOCA event callback
 *
 * Returns:
 *   NONE
 * Parameters:     handler: MOCA Event Handler
 *
 *****************************************************************************/
void ENGAPIMoCARegisterEventCallback(_in_ MOCA_EventListenerCb handler,_in_ ULONG mask);

/****************************************************************************
 * Function:        MOCA_Handler
 *
 * Description:     MOCA Status handler callback
 *
 * Returns:
 *   NONE
 *
 * Parameters:     event: APPSTATE event
                   payload: MOCA_EVENT_HANLDER
 *
 *****************************************************************************/
void MoCA_Handler(_in_ ULONG event,_in_ void *payload);

/***************************************************************************
 * Function:         MoCA_Init
 *
 * Description:      Initializes the MoCA based on the activation_status set and persisted in previous MoCA settings 
 *
 * Returns:
 *   void
 * Parameters:     void
 *
 ***************************************************************************/
void MoCA_Init(void);

/****************************************************************************
 * Function:        MoCA_ResetSettings
 *
 * Description:     Resets the MoCA Settings stored in FDCA on Restoring the 
 *                      Factory defaults Default values are read from MoCA helper
 * Returns:
 *   OK               on successful completion
 *   ERROR          otherwise.
 *
 * Parameters:     
 *
 *****************************************************************************/

STATUS MoCA_ResetSettings(void);

#endif /*_MOCA_H_*/

