/*****************************************************************************
*  Copyright (c) 2005  : NDS
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name     : Evolution MOR
*  Task/Module Name : Luminosity
*  File Name        : luminosity.h
*  Author           : Asha Thampi
*  Originated       : 22/02/2013
*
*  Description      : Controls the luminosity of the Seven Segment front panel display
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   0.1  $$Author:     $$Date:   Month Date Year Time  $
*
******************************************************************************/

#ifndef LUMINOSITY_H
#define LUMINOSITY_H

typedef enum _MONITORING_MODE
{
 MONTIRORING_DISABLE = 0,
 MONITORING_TO_INCREASE_LUMINOSITY = 1,
 MONITORING_TO_DECREASE_LUMINOSITY = 2
} MONITORING_MODE;


/******************************************************************************
Function    :   LUMINOSITY_Control

Description :   Set the luminosity of the front panel LEDs. This is now supported
                for seven segment displays.

Parameters  :   None

Returns     :   None
******************************************************************************/  
void LUMINOSITY_Control(void);

/******************************************************************************
Function    :   ENGAPILuminosity_HandleKey

Description :   Set the luminosity of the front panel LEDs in the normal mode.
                If the user became active after a projects specific period of
                inactivity, the luminosity is changed accordingly.

Parameters  :   None

Returns     :   None
******************************************************************************/  
STATUS ENGAPILuminosity_HandleKey(ULONG event);

#endif
