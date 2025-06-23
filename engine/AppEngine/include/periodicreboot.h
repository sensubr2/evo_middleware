/*****************************************************************************
*  Copyright (c) 2024  : SYNAMEDIA
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in SYNAMEDIA Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name       : 
*  Task/Module Name   :
*  File Name          :  Periodicreboot.h
*  Author               : Saurabh Tak
*  Originated         :
*  Description        : 
*
********************************************************************************/
#ifndef _PERIODICREBOOT_H_
#define _PERIODICREBOOT_H_

typedef enum _PERIODIC_REBOOT_PERIOD
{
    PERIODIC_REBOOT_PERIOD_NONE,
    PERIODIC_REBOOT_PERIOD_WARNING,        /*Minimum Periodic Rebot Time crossed*/
    PERIODIC_REBOOT_PERIOD_THRESHOLD
}PERIODIC_REBOOT_PERIOD;

typedef void (*PeriodicRebootStatusHandler)(PERIODIC_REBOOT_PERIOD reboot_period);

/******************************************************************************
*   Function        :   ENGAPIPeriodicRebootRegisterStatusHandler
*
* Description       :   API registers the notification handler to the EPG Periodic reboot listener
*
* Parameters        :   handler - pointer to function which will be called to notify the listener
*
*   Returns     :   None
******************************************************************************/
void ENGAPIPeriodicRebootRegisterStatusHandler( PeriodicRebootStatusHandler handler);

/******************************************************************************
*   Function        :   ENGAPISetPeriodicRebootControlStatus
*
* Description       :   API receives Periodic reboot control status from EPG when user presses any
*                              key on reboot confirmaton OSD
*
* Parameters        :  acknowlegment status from EPG
*
*   Returns     :   None
******************************************************************************/
void ENGAPISetPeriodicRebootControlStatus(_in_ USHORT ack);

/*****************************************************************************
*
* Function Name :   PeriodicReboot_Init
*  Description      : This function will read the all the configuation from client file and 
*                            store it in variable

* Parameters      :   None
* Changes          :
* Returns            :   OK on success, Other STATUS value if an error occurred .
*
*****************************************************************************/
void PeriodicReboot_Init(void);

/*******************************************************************************
 *  Function Name : PeriodicReboot_GetCachedRebootReason
 *
 *  Description   : If the periodic reboot reason is Automatic, returns the periodic reboot reason in RAM
 *
 *  Arguments In  : VOID
 *
 *  Returns       : PERIODIC_REBOOT_REASON
 *
 *******************************************************************************/
PERIODIC_REBOOT_REASON  PeriodicReboot_GetCachedRebootReason(void);

/*******************************************************************************
 *  Function Name : PeriodicReboot_CachePseudoTunedChannel
 *
 *  Description   : Cache the Channel Number which is presently tuned.
 *
 *  Arguments In  : service channel number
 *
 *  Returns       : void
 *
 *******************************************************************************/
void PeriodicReboot_CachePseudoTunedChannel(_in_ SERVICE_CHANNEL_NUM pseudo_ch);

/*********************************************************************
  *  Function Name : PeriodicReboot_HandleStandbyMode
 *
 *    Description   : This function handles capturing standby mode time when STB enters standby
 *                          or clear the standby inactivity timer if STB is in normal mode.
 *
 *   Parameters  : STB operating mode
 *
 *    Returns		: VOID
 *
 ********************************************************************/
void  PeriodicReboot_HandleStandbyMode(_in_ OPERATING_MODES mode);

/*********************************************************************
  *  Function Name : PeriodicReboot_Handler
 *
 *    Description   : This function checks periodic reboot conditions
 *
 *   Parameters  : STB operating mode
 *
 *    Returns		: VOID
 *
 ********************************************************************/
void PeriodicReboot_Handler(_in_ ULONG time_from_bootup);

/*********************************************************************
  *  Function Name : PeriodicReboot_UpdateSettings
 *
 *    Description   : This function to update periodic reboot settings
 *    Parameters    : periodic_reboot_settings
 *                  : settings_len length of settings data
 *
 *    Returns       : VOID
 *
 ********************************************************************/
void PeriodicReboot_UpdateSettings(_in_ PERIODIC_REBOOT_SETTINGS *periodic_reboot_settings, 
                                              _in_ USHORT settings_len);

/*********************************************************************
 *    Function Name : PeriodicReboot_GetReasonCodeForITVExit
 *
 *    Description   : This function returns itv exit reason code based on PERIODIC_REBOOT_PERIOD
 *    Parameters    : void
 *
 *    Returns       : ITV_EXIT_REASON_CODE
 *
 ********************************************************************/
ITV_EXIT_REASON_CODE PeriodicReboot_GetReasonCodeForITVExit(void);

#endif

