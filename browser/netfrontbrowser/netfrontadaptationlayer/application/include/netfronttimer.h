/*****************************************************************************
*  Copyright (c) 2000  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Netfront Browser
*  Task/Module Name    :
*  File Name           :  netfronttimer.h
*  Author              :  
*
*  Description         :  Netfront Timer Functions
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*
******************************************************************************/

#ifndef NETFRONT_TIMER_H_
#define NETFRONT_TIMER_H_

/*******************************************************************************
* Function Name :   NetFrontTimer_EnableFilter
* Description   :   Sets the timeout filter flag to TRUE
*
* Parameters    :   void
*
* Returns       :   void
*******************************************************************************/
void NetFrontTimer_EnableFilter(void);

/*******************************************************************************
* Function Name :   NetFrontTimer_DisableFilterAndSetTimeout
* Description   :   Sets the timeout filter flag to FALSE and set final timeout.
*
* Parameters    :   void
*
* Returns       :   void
*******************************************************************************/
void NetFrontTimer_DisableFilterAndSetTimeout(void);

/*******************************************************************************
* Function Name :   NetFrontTimer_SetTimeOut
* Description   :   Netfront Engine uses this to set timeout
*
* Parameters    :   IN: arg - 
*                       timeout - value of timeout
*
* Returns       :   void
*******************************************************************************/
void NetFrontTimer_SetTimeOut(void* arg, slim_int timeout);

/*******************************************************************************
* Function Name :   Netfront_BrowserEvent_AlarmCall
* Description   :   The handler for alarm event
*
* Parameters    :   IN: event - event 
*                       payload - event payload
*
* Returns       :   STATUS
*******************************************************************************/
STATUS NetFrontTimer_EventAlarmCall(void);

#endif /* NETFRONT_TIMER_H_ */

