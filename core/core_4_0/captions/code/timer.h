/*
Copyright (c) 2002	: NDS - News Digital Systems
---------------------------------------------------------------------------
P R O P R I E T A R Y	 &	  C O N F I D E N T I A L
---------------------------------------------------------------------------
The copyright of this document is vested in DigiMedia Vision Ltd. without
whose prior written permission its contents must not be published,adapted
or reproduced in any form or disclosed or issued to any third party.
*/

/*
---------------------------------------------------------------------------
File:		Timer
Purpose:	Provides generic timer functionality.
---------------------------------------------------------------------------
Last Modification  (Ref. PVCS for Modification History)
$Revision:   1.2  $$Author:   powerd  $$Date:   Sep 19 2006 17:33:10  $
=========================================================================*/

/*==========================================================================
Conditional compilation directives.
*=========================================================================*/

#ifndef CCM_TIMER_H
#define CCM_TIMER_H

/*==========================================================================
Global 'lint' directives.
*=========================================================================*/

/*==========================================================================
Header files.
=========================================================================*/

/* Implimentation Headers. */

/* Module-scope Headers. */

/*==========================================================================
Constant definitions.
=========================================================================*/

/*==========================================================================
Public macros.
=========================================================================*/

/*==========================================================================
Public error codes.
=========================================================================*/

/*==========================================================================
Public structures/unions & typedef's.
NB. All structures/unions must be typedef'd.
=========================================================================*/

/*==========================================================================
Public function prototypes.
=========================================================================*/

/*--------------------------------------------------------------------------
Function Name: CCM_TimerInitialise
Description:   Initialise timer module.
Parameters:    None.
Returns:       eSuccess                 - Command successfully done.
               eErrorCommandNotDone     - Failed to perform requested command.
*/
CCS_ReturnT CCM_TimerInitialise(void);

/*--------------------------------------------------------------------------
Function Name: CCM_TimerTerminate
Description:   Terminate timer module.
Parameters:    None.
Returns:       eSuccess                 - Command successfully done.
               eErrorCommandNotDone     - Failed to perform requested command.
*/
CCS_ReturnT CCM_TimerTerminate(void);

/*--------------------------------------------------------------------------
Function Name: CCM_TimerCreate
Description:   Requests to setup a new timer. 
               Deletes any existing timer of this event type.
Parameters:    ulTimeOut                - Timeout in ticks.               
               ulTimerEvent             - Event associated with timer.
               pDesitnationEventQueue   - Event queue.
               ubDestinationEventTask   - Event task.
               pubTimerId               - Timer Id.
Returns:       eSuccess                 - Command successfully done.
               eErrorBadParameter       - Invalid parameter.
               eErrorCommandNotDone     - Failed to perform requested command.
*/
CCS_ReturnT CCM_TimerCreate(ULONG    ulTimeOut, 
                                ULONG    ulTimerEvent,
                                OS_EVENT *pDesitnationEventQueue, 
                                UBYTE    ubDestinationEventTask,
                                UBYTE    *pubPublicTimerId);

/*--------------------------------------------------------------------------
Function Name: CCM_TimerDestroy
Description:   Requests to stop a timer.
Parameters:    TimerIndex     - Timer Index to be destroyed.
Returns:       eSuccess             - Command successfully done.
               eErrorCommandNotDone - Failed to perform requested command.
*/
CCS_ReturnT CCM_TimerDestroy(UBYTE TimerIndex);

/*--------------------------------------------------------------------------
Function Name: CCM_TimerAcquireTimerId
Description:   Acquires timer Id associated with event Id.
Parameters:    ulTimerEvent         - Event Id associated with the timer.
               pubTimerId           - Timer Id.
Returns:       eSuccess             - Command successfully done.
               eErrorBadParameter   - Invalid parameter.
               eErrorCommandNotDone - Failed to perform requested command.
*/
CCS_ReturnT CCM_TimerAcquireTimerId(ULONG ulTimerEvent, UBYTE *pubTimerIndex);

/*--------------------------------------------------------------------------
Function Name: CCM_TimerExpired
Description:   Informs when timer is expired.
Parameters:    ubTimerId            - Timer Id.
Returns:       eSuccess             - Command successfully done.
               eErrorCommandNotDone - Failed to perform requested command.
*/
/*CCS_ReturnT CCM_TimerExpired(UBYTE ubTimerId);*/


/****************************************************************************
 *
 *  Function Name : CCM_TimerFired
 *  Description   : Called by the filter task when a timer fires.
 *                  It translates the CORE timer ID into a CC public timer ID
 *                  before posting it to the destination queue.
 *
 *  Arguments In  : payload     The message payload received.
 *                   
 *  Modifies      :
 *  Returns       : 
 *    
 *****************************************************************************/
extern void CCM_TimerFired(void *payload);


/*==========================================================================
End of conditional compilation directive.
==========================================================================*/

#endif  /* CCM_TIMER_H */

/*==========================================================================
End of File.
=========================================================================*/

