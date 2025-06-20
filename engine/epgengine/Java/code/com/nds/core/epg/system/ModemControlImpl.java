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
 *  Task/Module Name    :  com.nds.core.epg.system
 *  File Name           :  SetupModemManager.java
 *  Author              :  sushovan sarkar
 *  Originated          :
 *  Description         :
 *
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:   1.2  $$Author:   raghug  $$Date:   Apr 25 2006 10:27:04  $
 *
 ******************************************************************************/
//[FEATURE_PSTN_CALLBACK_START]//
package com.nds.core.epg.system;

import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.appbase.JNI;
import com.nds.epg.system.ModemControl;

/**
 * <code>ModemControlImpl</code> is an implementation of the
 * <code>ModemControl</code> abstract class
 */
public class ModemControlImpl implements ModemControl {

	/**
	 * Character entered as the number to send before the telephone number
	 */
	public byte[] prefix;
	/**
	 * Modem Phone number
	 */
	public byte[] phoneNumber;
	/**
	 * Wait time
	 */
	public int waitTime;

	/**
	 * Detect time
	 */
	public int lossTime;

	/**
	 * Loss time
	 */
	public int detectTime;

	/**
	 * Is there a modem in the device
	 */
	public int modemSupported;

	/**
	 * Type of dial tone - Pulse or tone or auto
	 */
	public int dialToneMode;

	/**
	 * Constucts a ModemControlImpl Object
	 */
	public ModemControlImpl() {
		/* Initialise attributes to default values */
		modemSupported = JNI.ERROR;
		dialToneMode = JNI.ERROR;
		waitTime = JNI.ERROR;
		detectTime = JNI.ERROR;
		lossTime = JNI.ERROR;
		prefix = new byte[MAX_PREFIX_LEN];
		phoneNumber = new byte[MAX_PHONE_NO_LEN];
	}

	/**
	 * See if there is a modem in the device
	 * 
	 * @return true if modem present false if no modem present
	 */
	public boolean isModemSupported() {

		return (this.modemSupported > 0) ? true : false;

	}

	/**
	 * Get the character entered as the number to send before the telephone
	 * number
	 * 
	 * @return The number previously set as the prefix
	 */
	public byte[] getPrefix() {
		return this.prefix;
	}

	/**
	 * Set two single digit numbers to send before dialling - to the LOCAL
	 * cache. You must pass digits as character array of size two and for blank
	 * you must pass null character ('\0')
	 * 
	 * @param prefix
	 *            The DIGIT to send before dialling
	 * @throws InvalidParameterException
	 * @see com.nds.epg.system.ModemControl#setPrefix(byte[])
	 */
	public void setPrefix(final byte[] prefix) throws InvalidParameterException {
		if (prefix.length != MAX_PREFIX_LEN) {
			throw new InvalidParameterException(0, "Invalid Prefix length");
		}
		System.arraycopy(prefix, 0, this.prefix, 0, prefix.length);
	}

	/**
	 * Get the type of dial tone to use - Pulse or tone or auto
	 * 
	 * @return DIAL_PULSE or DIAL_TONE or DIAL_AUTO
	 */
	public int getDialToneMode() {
		return dialToneMode;
	}

	/**
	 * Set the type of dial tone to use - Pulse or dial or auto - to the LOCAL
	 * cache
	 * 
	 * @param dial_mode
	 *            - one of DIAL_PULSE or DIAL_TONE or DIAL_AUTO
	 * @throws InvalidParameterException
	 * @see com.nds.epg.system.ModemControl#setDialToneMode(byte)
	 */
	public void setDialToneMode(final int dialMode)
			throws InvalidParameterException {
		if (dialMode < DIAL_PULSE || dialMode > DIAL_AUTO) {
			throw new InvalidParameterException(0,
					"Dial_mode must between (0-2)");
		}
		this.dialToneMode = dialMode;
	}

	/**
	 * Get wait time
	 * 
	 * @return wait time
	 */
	public int getWaitTime() {

		return this.waitTime;
	}

	/**
	 * Set wait time - to the LOCAL cache
	 * 
	 * @throws UnableToSetParameterException
	 * @throws InvalidParameterException
	 * @see com.nds.epg.system.ModemControl#setWaitTime(int)
	 */
	public void setWaitTime(final int iSec) throws InvalidParameterException {
		if (iSec < 0 || iSec > MAX_TIME) {
			throw new InvalidParameterException(0, "Invalid Wait time ");
		}
		this.waitTime = iSec;
	}

	/**
	 * Get present time
	 * 
	 * @return present time
	 */
	public int getDetectTime() {

		return this.detectTime;
	}

	/**
	 * Set detect time - to the LOCAL cache
	 * 
	 * @throws UnableToSetParameterException
	 * @throws InvalidParameterException
	 * @see com.nds.epg.system.ModemControl#setDetectTime(int)
	 */
	public void setDetectTime(final int iSec) throws InvalidParameterException {
		if (iSec < 0 || iSec > MAX_TIME) {
			throw new InvalidParameterException(0, "Invalid Detect time ");
		}
		this.detectTime = iSec;

	}

	/**
	 * Get loss time
	 * 
	 * @return loss time
	 */
	public int getLossTime() {

		return this.lossTime;
	}

	/**
	 * Set loss time to local cache
	 * 
	 * @throws UnableToSetParameterException
	 * @throws InvalidParameterException
	 * @see com.nds.epg.system.ModemControl#setLossTime(int)
	 */
	public void setLossTime(final int iSec) throws InvalidParameterException {
		if (iSec < 0 || iSec > MAX_TIME) {
			throw new InvalidParameterException(0, "Invalid Loss time ");
		}
		this.lossTime = iSec;
	}

	/**
	 * Set PSTN Modem Phone number to persistent store
	 * 
	 * @throws UnableToSetParameterException
	 * @throws InvalidParameterException
	 * @see com.nds.epg.system.ModemControl#setPhoneNumber(byte[])
	 **/
	public void setPhoneNumber(final byte[] phoneNo)
			throws InvalidParameterException {
		if (phoneNo.length < MIN_PHONE_NO_LEN
				|| phoneNo.length > MAX_PHONE_NO_LEN) {
			throw new InvalidParameterException(0, "Invalid Phone Number ");
		}
		System.arraycopy(phoneNo, 0, this.phoneNumber, 0, phoneNo.length);

	}

	/**
	 * Get PSTN Modem Phone number from persistent store
	 * 
	 * @Return phoneNumber
	 **/
	public byte[] getPhoneNumber() {
		return this.phoneNumber;
	}
}
//[FEATURE_PSTN_CALLBACK_END]//
