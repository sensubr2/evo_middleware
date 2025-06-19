/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :                                                      *
*  File Name           :  ledfrontpanel.h                                     *
*  Author              :  Kalyanasundaram G                                   *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Module that enables STB to use 7-segment display    *
*                         functionality an dcontrolls the                     *
*                         7- Segment LED Display                              *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*                                                                             *
*                                                                             *
******************************************************************************/

#ifndef _LED_FRONT_PANEL_H_
#define _LED_FRONT_PANEL_H_

typedef struct led_front_panel_dev_info
{
    UBYTE alignment;
    UBYTE time_format;
    USHORT next_string[SEVEN_SEGMENT_MAX_ALPHANUMERIC_SIZE + 1];
    UBYTE str_len;
    FRONT_PANEL_STATE cur_state;
    FRONT_PANEL_STATE next_state;
    TIMEUTIL_TIMER led_timer;
} LED_FRONT_PANEL_DEV_INFO;

/*******************************************************************************
 *
 *  Function Name   : ENGAPILedDisplayTransitionStateListenerHandler
 *  Description     :                 
 *
 *  Parameters      : IN: FRONT_PANEL_FP
 *  Changes         : N/A
 *  Returns         : None
 ******************************************************************************/
void ENGAPILedDisplayTransitionStateListenerHandler(
    _in_ fpDisplayTransitionListenerCallBk clbkFunc);


/*******************************************************************************
 *
 *  Function Name : LEDFrontPanel_Init
 *  Description   : Initialise the display                
 *                  
 *  Parameters    : IN: FRONT_PANEL_FP
 *  Changes       : N/A
 *  Returns       : None
 ******************************************************************************/
STATUS LEDFrontPanel_Init(_out_ FRONT_PANEL_FP *led_fp);

/*******************************************************************************
 *
 *  Function Name : LEDFrontPanel_DisplayBlank
 *  Description   : blank the display and set device state to FP_STATE_BLANK               
 *                  
 *  Parameters    : void
 *  Changes       : N/A
 *  Returns       : None
 ******************************************************************************/
STATUS LEDFrontPanel_DisplayBlank(void);

/*******************************************************************************
*
*  Function Name : LEDFrontPanel_Handler
*  Description   : Callbk function for the event EV_TICK_MINUTE
*  Parameters    : ULONG : IN
*  Parameters    : void* : IN
*  Changes       : N/A
*  Returns       : None
******************************************************************************/
STATUS LEDFrontPanel_Handler(_in_ ULONG event,_in_ void *payload);

/*******************************************************************************
*
*  Function Name : LEDFrontPanel_DisplayTimeOnBootup
*  Description   : Display current time on bootup, if defined in client.cfg
*  Parameters    : N/A
*  Parameters    : N/A
*  Changes       : N/A
*  Returns       : None
******************************************************************************/
STATUS LEDFrontPanel_DisplayTimeOnBootup(void);

#endif /* _LED_FRONT_PANEL_H_ */

