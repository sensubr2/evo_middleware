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
*  File Name           :  LedDisplayController.h                              *
*  Author              :  Tarun Sant                                          *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Module that enables STB to use 7-segment display    *
*                         functionality an dcontrolls the                     *
*						  7- Segment LED Display                              *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*                                                                             *
*                                                                             *
******************************************************************************/
#ifndef _LED_DISPLAY_CONTROLLER_H_
#define _LED_DISPLAY_CONTROLLER_H_


typedef enum
    {
        DISPLAYING_BLANK = 0,
        DISPLAYING_CHANNEL_NUM, 
        DISPLAYING_ALPHANUMERIC_NUM,
        DISPLAYING_CURRENT_TIME,
        INVALID_TRANSITION_STATE
    } LEDDISPLAY_STATE;

/*******************************************************************************
 *
 *  Function Name : ENGAPILedDisplayControllerInit
 *  Description   : Initialise the display                
 *                  
 *  Parameters    : IN: BOOLEAN
 *  Changes       : N/A
 *  Returns       : None
 ******************************************************************************/
void ENGAPILedDisplayControllerInit(_in_ BOOLEAN alignment);

 /*******************************************************************************
  *
  *  Function Name : ENGAPILedDisplayControllerSetTransition
  *  Description   : Set the Time_out and pending transtion
  * 				 
  *  Parameters    : LONG: IN: time_out
  *  Parameters    : USHORT: IN: next_transitoin
  *  Changes	   : This API is newly added
  *  Returns	   : None
  ******************************************************************************/
void ENGAPILedDisplayControllerSetTransition(_in_ LONG time_out_time, _in_ USHORT next_transitoin);

 /*******************************************************************************
  *
  *  Function Name : ENGAPILedSetControllerSetAlphanumeric
  *  Description   : This API is used to set the Alphanumeric string to be 
  *						dispalyed on time out
  *  Parameters    : UBYTE*: IN: diplay_char
  *  Changes	   : This API is newly added
  *  Returns	   : None
  ******************************************************************************/
void ENGAPILedDisplayControllerSetAlphanumeric(_in_ UBYTE *display_char);

 /*******************************************************************************
  *
  *  Function Name : ENGAPILedDisplayControllerAlphaNumeric
  *  Description   : Display Current Resolution Value on LED display screen for the
  * 				 given resolution Value.
  * 				 
  *  Parameters    : UBYTE: IN: diplay_char
  *  Changes	   : Time out is removed from the parameter
  *  Returns	   : None
  ******************************************************************************/
void  ENGAPILedDisplayControllerAlphaNumericString(_in_ UBYTE *display_char);

 /*******************************************************************************
  *
  *  Function Name : ENGAPILedDisplayControllerDisplayTime
  *  Description   : Display Current Time on LED display screen 				 
  *  Parameters    : void
  *  Changes	   : This API is newly added.
  *  Returns	   : None
  ******************************************************************************/
void ENGAPILedDisplayControllerDisplayTime(void);

/*******************************************************************************
 *
 *  Function Name : ENGAPILedDisplayControllerChannelNumber
 *  Description   : Display Current Channel number on LED display screen
 *                  
 *  Parameters    : LOCATOR: IN
 *  Changes       : N/A
 *  Returns       : None
 ******************************************************************************/
void ENGAPILedDisplayControllerDisplayChannelNumber(_in_ LOCATOR *service_locator);

/*******************************************************************************
 *
 *  Function Name : ENGAPILedDisplayControllerPseudoChannel
 *  Description   : Display Current Channel number on LED display screen for the
 *					given pseudo channel number.
 *                  
 *  Parameters    : USHORT: IN
 *  Changes       : N/A
 *  Returns       : None
 ******************************************************************************/
void ENGAPILedDisplayControllerDisplayPseudoChannel(_in_ USHORT pseudo_channel);

/*******************************************************************************
 *
 *  Function Name : ENGAPILedDisplayControllerBlank
 *  Description   : Display nothing in the Seven Segment Dispaly
 *  Parameters    : void
 *  Changes       : This API is newly added
 *  Returns       : None
 ******************************************************************************/
void ENGAPILedDisplayControllerDisplayBlank(void);

 /*******************************************************************************
 *
 *  Function Name : LedDisplayController_Handler
 *  Description   : Callbk function for the event EV_TICK_MINUTE
 *  Parameters    : ULONG : IN
 *  Parameters    : void* : IN 
 *  Changes       : N/A
 *  Returns       : None
 ******************************************************************************/
STATUS LedDisplayController_Handler(_in_ ULONG event,_in_ void *payload);


#endif /* _LED_DISPLAY_CONTROLLER_H_ */
