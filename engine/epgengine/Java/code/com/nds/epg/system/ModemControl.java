/* ***************************************************************************
 *  Copyright (c) 2004  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  VMEngine
 *  Task/Module Name    :  com.nds.epg.setup
 *  File Name           :  ModemControl.java
 *  Author              :  sushovan sarkar
 *  Originated          :
 *  Description         :
 *
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:   1.4  $$Author:   satisha  $$Date:   Apr 27 2007 18:06:28  $
 *
 ******************************************************************************/

package com.nds.epg.system;

import com.nds.epg.appbase.InvalidParameterException;

/**
 * <code>ModemControl</code> sets up the Modem device if there is any
 */
public interface ModemControl {

	/**
	 * Type of Dial tone mode - Pulse Mode
	 */
	public static final int DIAL_PULSE = 0;

	/**
	 * Type of Dial tone mode - Tone Mode
	 */
	public static final int DIAL_TONE = 1;

	/**
	 * Type of Dial tone mode - Auto Mode
	 */
	public static final int DIAL_AUTO = 2;

	/**
	 * Max Length of prefix before dialing
	 */
	public static final int MAX_PREFIX_LEN = 2;

	/**
	 * Max Length of phone no
	 */
	public static final int MAX_PHONE_NO_LEN = 20;
	/**
	 * Min Length of phone no
	 */
	public static final int MIN_PHONE_NO_LEN = 1;
	/**
	 * Max Wait Time allowed
	 */
	public static final int MAX_TIME = 255;

	/**
	 * See if there is a modem in the device
	 * 
	 * @return true if modem present false if no modem present
	 */
	public boolean isModemSupported();

	/**
	 * Get the type of dial tone to use - Pulse or tone or auto
	 * 
	 * @return DIAL_PULSE or DIAL_TONE or DIAL_AUTO
	 */
	public int getDialToneMode();

	/**
	 * Set the type of dial tone to use - Pulse or dial or auto. Stores only in
	 * local cache. Manager needs to call setModemControl to save the changes to
	 * NVRAM
	 * 
	 * @param dial_mode -
	 *            one of DIAL_PULSE or DIAL_TONE or DIAL_AUTO
	 * @throws InvalidParameterException
	 * 			If dial tome not between 0-2
	 */
	public void setDialToneMode(int dialMode) throws InvalidParameterException;

	/**
	 * Get the character entered as the number to send before the telephone
	 * number
	 * 
	 * @return The number previously set as the prefix
	 */
	public byte[] getPrefix();

	/**
	 * Set two single digit numbers to send before dialling - to the LOCAL
	 * cache. You must pass digits as character array of size two and for black
	 * you must pass null character ('\0'). Stores only in local cache. Manager
	 * needs to call setModemControl to save the changes to NVRAM
	 * 
	 * @param prefix
	 *            The DIGIT to send before dialling
	 * @throws InvalidParameterException
	 * 			if prefix length is invalid. 
	 */
	public void setPrefix(byte[] prefix) throws InvalidParameterException;

	/**
	 * Get wait time
	 * 
	 * @return wait time in between 0-5
	 */
	public int getWaitTime();

	/**
	 * Set wait time - to the LOCAL cache. Manager needs to call setModemControl
	 * to save the changes to NVRAM
	 * 
	 * @throws InvalidParameterException
	 *			if wait time is less than 0 or  exceeds max wait time
	 */
	public void setWaitTime(int iSec) throws InvalidParameterException;

	/**
	 * Get detect time
	 * 
	 * @return present time
	 */
	public int getDetectTime();

	/**
	 * Set detect time. Stores only in local cache. Manager needs to call
	 * setModemControl to save the changes to NVRAM
	 * 
	 * @throws InvalidParameterException
	 *			if invalid detect time is mentioned
	 */
	public void setDetectTime(int iSec) throws InvalidParameterException;

	/**
	 * Get loss time
	 * 
	 * @return loss time
	 */
	public int getLossTime();

	/**
	 * Set loss time. Stores only in local cache. Manager needs to call
	 * setModemControl to save the changes to NVRAM
	 * 
	 * @throws InvalidParameterException
	 * 			if invalid loss time is mentioned.
	 */
	public void setLossTime(int iSec) throws InvalidParameterException;
	
	/** 
	* Set PhoneNumber . Stores only in local cache. Manager needs to call
	* setModemControl to save the changes to NVRAM
	*
	* @throws InvalidParameterException 
	*			if invalid phone number is mentioned.  
	*
	*/
	public void setPhoneNumber(byte[] phoneNo) throws InvalidParameterException;

	/** 
	* getPhoneNumber . gets the phone number from NVRAM 
	*
	* @return phone number 
	*/	
	public byte[] getPhoneNumber();
}
