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
*  File Name           :  LedDisplay.h                                        *
*  Author              :  Tarun Sant                                          *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Module that enables STB to use 7-segment display    *
*                         functionality                                       *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.3  $$Author:   latishg  $$Date:   Jan 23 2007 21:57:48  $  *
*                                                                             *
******************************************************************************/

#ifndef _SEVEN_SEGMENT_DISPLAY_H_
#define _SEVEN_SEGMENT_DISPLAY_H_


/* How to read the display, left-to-right or right-to-left ? 
   Core defines the digit 0 : "the rightmost digit looking at the front of the STB."
   That is, the left-most digit :o !
   -Normally have 4-seven-segment displays- 

   1st          2nd         3rd        4th      segment displays
 ---A----    ---A----    ---A----    ---A----
 |      |    |      |    |      |    |      |
 F      B    F      B    F      B    F      B
 |      |    |      |    |      |    |      |
 ---G----    ---G----    ---G----    ---G----
 |      |    |      |    |      |    |      |
 E      C    E      C    E      C    E      C
 |      |    |      |    |      |    |      |
 ---D----    ---D----    ---D----    ---D----  .DP
  
  digit0      digit1       digit2     digit3

*/

/* Application defines margin from left to right:
   A Channel number will be displayed using digit2, digit1, digit0 since we have 999 channels &
   Time will be displayed as hh:mm, using digit3_digit2:digit1_digit_0
*/

#define SEVEN_SEGMENT_NUM_DIGITS              	4
#define SEVEN_SEGMENT_MAX_DISPLAY_SIZE 	  		5
#define SEVEN_SEGMENT_MAX_ALPHANUMERIC_SIZE		8
#define DECIMAL_MAP_SIZE						8
/*********************External Functions exposed*****************************/

/*******************************************************************************
 *
 *  Function Name : ENGAPILedDisplayInit
 *  Description   : Initialise the display                
 *                  
 *  Parameters    : IN: BOOLEAN
 *  Changes       : N/A
 *  Returns       : None
 ******************************************************************************/
 void SevenSegmentDisplay_Init(_in_ BOOLEAN alignment);

/*******************************************************************************
 *
 *  Function Name : ClearDisplay
 *  Description   : Clears all the seven segmetn display.
 *                  
 *  Parameters    : None
 *  Changes       : N/A
 *  Returns       : None
 ******************************************************************************/
void SevenSegmentDisplay_ClearDisplay(void);

/*******************************************************************************
 *
 *  Function Name : WriteToDisplay
 *  Description   : It displays the string on seven segment display. It handles the alignment also.
 *                  
 *  Parameters    : IN: UBYTE : string to be mapped to seven segment display
 *  Changes       : N/A
 *  Returns       : None
 ******************************************************************************/
 void SevenSegmentDisplay_WriteToDisplay(_in_ UBYTE *display_char);

#endif /* _SEVEN_SEGMENT_DISPLAY_H_ */
