/******************************************************************************
*  Copyright (c) 2005 - 2006  : NDS Ltd.
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
*******************************************************************************
*
*  Project Name        :    Sky Mexico
*  Task/Module Name    :    FTM
*  File Name           :    apiftm.h
*  Author              :    Franklin Suvi Jesudhas
*  Originated          :
*
*  Description         :    Frequency Translation Module Middleware API
*
*******************************************************************************
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*  $Revision:   1.0  $$Author:   fjesudha  $$Date:   May 20 2014 10:50:00  $
*
******************************************************************************/

#ifndef FTM_H
#define FTM_H

#ifdef __cplusplus
extern "C" {
#endif
/*
#include <apiftm.h>
*/

/******************************************************************************
                           Structure Definitions
 *****************************************************************************/
/* A structure holding a transponder tuning configuration. */
typedef struct ftm_transponder_config
{
	UBYTE port_id;
	ULONG signal_frequency;
	BOOLEAN tone_control;
	UBYTE polarisation;
    UBYTE core_tuner_id;
    ULONG channel_frequency;
} FTM_TRANSPONDER_CONFIG;

/******************************************************************************
                           Function Prototypes
 *****************************************************************************/
/******************************************************************************
 *  Function Name : FTMGetPortNumber
 *  Description   : Retrieves the port to be used by polarisation and tone.
 *
 *  Arguments In  : Polarisation     Polarisation to be used
 *                  tone_control     tone voltage to be applied
 *
 *  Returns       : Port Number
 *****************************************************************************/
UBYTE FTMGetPortNumber(UBYTE polarisation, BOOLEAN tone_control);

/******************************************************************************
 *  Function Name : FTMRequestTransponder
 *  Description   : Requests FTM to map the designated tuner to a particular transponder
 *
 *  Arguments In  :
 *
 *  Modifies      :
 *
 *  Returns       : FTM_STATUS_OK
 *****************************************************************************/
extern FTM_STATUS FTMRequestTransponder(FTM_TRANSPONDER_CONFIG *ptc);

/******************************************************************************
 *  Function Name : FTMGetFTMRegistered
 *  Description   : Gets the FTM is registered flag
 *
 *  Arguments In  : detected     Boolean to set detected flag to.
 *
 *  Returns       : None
 *****************************************************************************/
extern BOOLEAN FTMGetFTMRegistered(void);

/******************************************************************************
 *  Function Name : FTMCheckFTMSwitchConnection
 *  Description   : Checks the connection to the switch by issueing a GetVersion
 *                  command. This will only be done if the state machine is not
 *                  re-registering and the tuner in question is belived to be
 *                  registered with the FTM. If the connection is not intact,
 *                  this function will place the state machine in the idle
 *                  state
 *
 *  Arguments In  : Tuner ID of the the tuner which you want to check the
 *                  for.
 *
 *  Returns       : None
 *****************************************************************************/
extern void FTMCheckFTMSwitchConnection(DEVICE_NO tuner_id);

/******************************************************************************
 *  Function Name : FTMStopFTMSwitchConnectionCheck
 *  Description   : Stops the periodic check of the connection to the switch
 *
 *  Arguments In  : None.
 *
 *  Returns       : None
 *****************************************************************************/
extern void FTMStopFTMSwitchConnectionCheck(void);

/******************************************************************************
 *  Function Name : FTMTransitionFTMStateRestart
 *  Description   : Restarts the FTM state machine by posting an FTM
 *                  re register event to the state machine. This will
 *                  only work however if the state machine is not already
 *                  in the process of performing a registration
 *
 *  Arguments In  : None
 *
 *  Returns       : None
 *****************************************************************************/
extern void FTMTransitionFTMStateRestart(void);

/******************************************************************************
 *  Function Name : FTM_InitialiseTunerData
 *  Description   : This is called from Service Monitor to inform the FTM task
 *                  that it has completed it's initialisation. This is required
 *                  as the FTM tuner initialisation code requires access to
 *                  ServMon data.
 *
 *  Returns       : void
 *****************************************************************************/
extern void FTM_InitialiseTunerData(void);

/******************************************************************************
 *  Function Name : FTMWaitForTransponderCommandComplete
 *  Description   : Waits for a maximum of 500ms to check if transponder has
 *                  switched as a result of a tuning request
 *
 *  Returns       : FTM_STATUS_OK - if the transponder has switched
 *                  FTM_STATUS_ERROR - if the transponder has not switched
 *                                     before the time out
 *****************************************************************************/
extern FTM_STATUS FTMWaitForTransponderCommandComplete(void);

/******************************************************************************
 *  Function Name : FTMIsTunerRegistered
 *  Description   : Check to see if the given tuner is registered with FTM
 *
 *  Arguments In  : tuner_id    CORE tuner number
 *
 *  Modifies      : None
 *
 *  Returns       : BOOLEAN - true if the tuner was registered, false otherwise
 *****************************************************************************/
extern BOOLEAN FTMIsTunerRegistered(DEVICE_NO tuner_id);

#ifdef __cplusplus
};
#endif

#endif /* FTM_H */

