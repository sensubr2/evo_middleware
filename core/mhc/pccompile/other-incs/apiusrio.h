/*****************************************************************************
*  Copyright (c) 2002  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Broadcast Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    Phase Three API
*  Task/Module Name    :
*  File Name           :    APIUSRIO.H
*  Author              :    James Wilson
*  Originated          :    HDIUSRIO.H
*
*  Description         :    API calls for user I/O
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   WILSONJ  $$Date:   May 02 2002 14:36:28  $
*
******************************************************************************/

#ifndef _API_USERIO_INCLUDED_
#define _API_USERIO_INCLUDED_

/* Defines to set up the bit field for LED segments. OR these values together to
   build up the required segments. */

/*! \file apiusrio.h
	 *	\brief API for User I/O Module API.
	 *
	 * Provides interfaces for the control of User I/O, including
 	 *         frontpanel button, IR remote control and status LEDs
	*/



/**************
 *  Defines   *
 **************/

/*! \ingroup apiusrio_led_segments
 * @{
 */

#define LED_SEGMENT_A       (0x01)
#define LED_SEGMENT_B       (0x02)
#define LED_SEGMENT_C       (0x04)
#define LED_SEGMENT_D       (0x08)
#define LED_SEGMENT_E       (0x10)
#define LED_SEGMENT_F       (0x20)
#define LED_SEGMENT_G       (0x40)
#define LED_DECIMAL_POINT   (0x80)
/*! @} */


/**************
 *  Protos    *
 **************/

/*! \ingroup apiusrio_functions
 * @{
 */

/*****************************************************************************
*
* Function Name :   APIActivateSevenSegmentDigit
*
 ******************************************************************************/
/*!
* \brief 	   	  	 This function sets the state of one of the seven segment display digits.  Activate specified segments within specified front
*                   	 	  panel LED indicator.this function sets the stage of one of the seven segment display digits.
*
*
* \param[in]       	 digit_number 		 The number of  seven segment digit to set, digit 0 is the
*                                    		        rightmost digit looking at the front of the STB.
* \param[in]         	 segments     		 Bit field of display segments to turn on for the specified digit, where each bit activates
*                                      			 an individual segment, as described below:
*                                        ---A----
*                                        |      |
*                                        F      B
*                                        |      |
*                                        ---G----
*                                        |      |
*                                        E      C
*                                        |      |
*                                        ---D---- .DP
* \return       	      STATUS		      	OK, ERROR, ILLEGAL_PARAMETER.
* 
*****************************************************************************/
extern STATUS APIActivateSevenSegmentDigit (UBYTE digit_number,
                                            UBYTE segments);

/****************************************************************************
 *
 *  Function Name : APISetActiveIRUnit
  *
 ******************************************************************************/
/*!
 *  \brief   		 This API is used to set the active IR unit protocol
 *
 *  \param[in] 	  ir_unit				Active/Default IR protocol to be set
 *
 *  \return      	 	STATUS				 OK if succesful
 *			      						 PROTOCOL_NOT_SUPPORTED
 *	
 ******************************************************************************/
extern STATUS APISetActiveIRUnit (UBYTE ir_unit);

/****************************************************************************
 *
 *  Function Name : APIGetActiveIRUnit
 *
 ******************************************************************************/
/*!
 *
 *  \brief   		 This API is used to get the active IR unit protocol
 *
 *  \param[out]  	  ir_unit_p				Active IR protocol 
 *
 *  \return  	    	 STATUS					OK, ILLEGAL_PARAMETER, ERROR
 *
 ******************************************************************************/
extern STATUS APIGetActiveIRUnit (UBYTE *ir_unit_p);

/****************************************************************************
 *
 *  Function Name : APISetKeyRepeatPeriod
 *
 ******************************************************************************/
/*!
 *
 *  \brief  		This function controls the automatic key repeat characteristics
 *
 *  \param[in]		hold_time			Initial key hold time.
 *  \param[in]	       repeat_period			duration in which key has to repeatedly posted
 *
 *  \return       	STATUS				OK if Successful
 *		              					ILLEGAL_PARAMETER if Invalid Parameter
 *			      					       ILLEGAL_FEATURE if Feature not supported
 *			     					       ERROR
 *
 ******************************************************************************/
STATUS APISetKeyRepeatPeriod (UBYTE hold_time,
								UBYTE repeat_period);
/*! @} */



#endif /* _API_USERIO_INCLUDED_ */
