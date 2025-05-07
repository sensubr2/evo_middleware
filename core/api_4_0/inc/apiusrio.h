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

typedef enum  _luminosity_level{
    LUMINOSITY_LEVEL_OFF        = 0,
    LUMINOSITY_LEVEL_LOW        = 1,
    LUMINOSITY_LEVEL_NORMAL     = 2,
    LUMINOSITY_LEVEL_HIGH       = 3,
    LUMINOSITY_LEVEL_NONE       = 4
}LUMINOSITY_LEVEL;


/*! \ingroup apiusrio_payload_types
 * @{
 */
typedef enum key_payload_type
{
	KEY_PAYLOAD_TYPE_NONE = 0,
	KEY_PAYLOAD_TYPE_KEY_UNCOLLAPSED = 1,
    KEY_PAYLOAD_TYPE_KEY_FP_GROUP = 2,
	KEY_PAYLOAD_TYPE_KEY_COLLAPSED = 3,
	KEY_PAYLOAD_TYPE_MAX

}KEY_PAYLOAD_TYPE;
/*! @} */


/*! \ingroup apiusrio_key_handling_modes
 * @{
 */
typedef enum key_handling_mode
{
	KEY_HANDLING_MODE_NONE = 0,
	KEY_HANDLING_MODE_UNCOLLAPSED = 1,
	KEY_HANDLING_MODE_COLLAPSED = 2,
	KEY_HANDLING_MODE_MAX = 3

}KEY_HANDLING_MODE;
/*! @} */


/*! \ingroup apiusrio_collapsed_mode_payload
 * @{
 */
typedef struct _pl_key_collapsed
{
    ULONG kq_handle;

}PL_KEY_COLLAPSED;
/*! @} */

/*! \ingroup apiusrio_key_handler_action
 * @{
 */
typedef enum _key_action
{
    KEY_ACTION_NONE    = 0x00,                        // No Action
    KEY_ACTION_REBOOT  = 0x01,                        // Reboots STB
    KEY_ACTION_MAX
}KEY_ACTION;
/*! @} */

/*! \ingroup apiusrio_repeat_key_handler_info
 * @{
 */
typedef struct _long_key_action_info
{
    ULONG key;
    KEY_ACTION action;                                // Configured Action
}LONG_KEY_ACTION_INFO;
/*! @} */

typedef STATUS (*LONG_KEY_ACTION_HANDLER)(void);

/*! \ingroup apiusrio_repeat_key_config_info
 * @{
 */
typedef struct _long_key_config_info
{
    USHORT no_of_keys;                              // Size of configured key list
    ULONG duration;                                 // Duration after which the key press should trigger corresponding action
    LONG_KEY_ACTION_INFO *key_action_info;
}LONG_KEY_CONFIG_INFO;
/*! @} */


/*! \ingroup apiusrio_uncollapsed_mode_payload
 * @{
 */
typedef struct _pl_key_uncollpsed
{
    ULONG key_event;
    KEY_STATE key_state;
    INPUT_SRC input_source;
    ULONG no_of_repeats;
    ULONG time;

} PL_KEY_UNCOLLAPSED;
/*! @} */


/*! \ingroup apiusrio_advance_handling_payload
 * @{
 */
typedef struct
{
	KEY_PAYLOAD_TYPE pl_type;

	union
	{
		PL_KEY_UNCOLLAPSED pl_key_uncollapsed;
		PL_FP_KEY_MULTI pl_key_fp_multi;
		PL_KEY_COLLAPSED pl_key_collapsed;
	}key_info;

} PL_KEY_ADVANCE;
/*! @} */


/*! \ingroup apiusrio_key_qualifier
 * @{
 */
typedef struct _key_qualifier
{
    ULONG keycode;
	ULONG keySource;
	ULONG keyRepeatPending;
	ULONG keyTotalRepeat;
	ULONG keyPressedCount;
	ULONG keyReportTime;
	ULONG keyLastReportTime;
	BOOLEAN isKeyReleased;

}KEY_QUALIFIER;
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


/*****************************************************************************
*
* Function Name :   APIGetKeyInfoFromHandle
*
 ******************************************************************************/
/*!
* \brief 	   	  	 This API gets the key information based on the handle provided earlier in 
*                    the collapsed key payload
*
* \param[in]       	 key_handle 		 Handle of the Key qualifier entry
* \param[in]         pkey_info     		 The output buffer where the key information is to be 
*                                        filled by Core once read from KQ entry. 
* \return       	 STATUS		      	OK: if Successful
*                                       NOT_OK: Handle mismatch or some other internal error. 
* 
*****************************************************************************/
STATUS APIGetKeyInfoFromHandle (
						ULONG key_handle,
						KEY_QUALIFIER* pkey_info);


/*****************************************************************************
*
* Function Name :   APIChangeKeyHandlingMode
*
 ******************************************************************************/
/*!
* \brief 	   	  	 This function changes the mode of key handling from collapsed to 
*                    uncollapsed or vice versa.
*
* \param[in]       	 mode 		 New key handling mode requested by Application.
* 
* \return       	 STATUS		OK: if Successful
*                               NOT_OK: some other internal error. 
* 
*****************************************************************************/
STATUS APIChangeKeyHandlingMode(KEY_HANDLING_MODE mode);


/*****************************************************************************
*
* Function Name :   APIGetCurrentKeyHandlingMode
*
 ******************************************************************************/
/*!
* \brief 	   	  	 This function changes the mode of key handling from collapsed to 
*                    uncollapsed or vice versa.
*
* \param[in]       	 
* 
* \return       	 Current key handling Mode
*                                       
*****************************************************************************/
KEY_HANDLING_MODE APIGetCurrentKeyHandlingMode(void);
/*! @} */
/****************************************************************************
 *
 *  Function Name : APISetLuminosityLevel
 *
 ******************************************************************************/
/*!
 *
 *  \brief       This API is used to set the luminosity of the seven segment display
 *
 *  \param[in]   luminosity   - the level of luminoisty to be set 
 *
 *  \return      STATUS       - OK, ILLEGAL_PARAMETER, ERROR
 *
 ******************************************************************************/

STATUS APISetLuminosityLevel (LUMINOSITY_LEVEL luminosity);

/****************************************************************************
 *
 *  Function Name : APIGetLuminosityLevel
 *
 ******************************************************************************/
/*!
 *
 *  \brief       This API is used to get the luminosity of the seven segment display
 *
 *  \param[out]  luminosity   - the level of luminoisty retreived
 *
 *  \return      STATUS       - OK, ILLEGAL_PARAMETER, ERROR
 *
 ******************************************************************************/

STATUS APIGetLuminosityLevel (LUMINOSITY_LEVEL *luminosity);

/****************************************************************************
 *
 *  Function Name : APISetTimeLastUpnpEvent
 *
 ******************************************************************************/
/*!
 *
 *  \brief       This API is used to update the last key event pressed in ticks in case of 
 *               any upnp event notification.
 *
 *  \param[]     Nothing
 *
 *  \return      Nothing
 *
 ******************************************************************************/

extern void APISetTimeLastUpnpEvent (void);

/****************************************************************************
 *
 *  Function Name : APIUpdateIRKeyPostingStatus
 *
 ******************************************************************************/
/*!
 *
 *  \brief       Update variable to disable/enable IR key posting based on REF request
 *
 *
 *  \param[]     ir_key_status - disable ir key
 *
 *  \return      Nothing
 *
 ******************************************************************************/
void APIUpdateIRKeyPostingStatus (BOOLEAN ir_key_status);

#endif /* _API_USERIO_INCLUDED_ */
