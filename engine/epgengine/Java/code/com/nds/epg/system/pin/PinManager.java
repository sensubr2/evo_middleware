/* ******************************************************************************
 *           Copyright (c) 2006       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  VMEngine                                            	*
 *  Task/Module Name    :  com.nds.epg.system.pin								*
 *  File Name           :  PinManager.java  	                   				*
 *  Author              :  Saravanan KR                                         *
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :                                  						*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************/

package com.nds.epg.system.pin;

import java.util.Hashtable;

import com.nds.core.epg.system.pin.PinManagerImpl;

/**
 * This abstract class provides the pin management functionality to the
 * application.
 */
public abstract class PinManager {

	private static PinManager _instance;
	/*
	 * Constant to specify EPG Pin Use Case Type as INVALID.
	 */
	public static final int PIN_USE_CASE_VALUE_INVALID = -1;

	/*
	 * Constant to specify EPG Use Case Type as VOD PIN.
	 */
	public static final int VOD_PIN = 0;

	/*
	 * Constant to specify EPG Use Case Type as SECONDARY PIN.
	 */
	public static final int SECONDARY_PIN = 1;

	/*
	 * Constant to specify EPG Use Case Type as MAX.
	 */
	public static final int MAX_PIN_USE_CASE_TYPES = 2;

	/**
	 * Method to create and get the Pin Manager instance
	 *
	 * @return An object of PinManager class
	 */
	public static PinManager getInstance() {
		if (_instance == null) {
			_instance = new PinManagerImpl();
		}
		return _instance;
	}

	/**
	 * Method to verify the whether the given pin is correct or wrong
	 *
	 * @param pin
	 *            Pin Value
	 * @param pinType
	 *            Pin Type to be verified
	 * @param enableLock
	 *            true if the lock (reducing retry count on wrong entry and
	 *            exception thown if pin is locked) should be considered for
	 *            verify else false
	 * @return true - correct password [or] false - wrong password
	 * @throws PinException
	 *             If the given pin type is not supported or the pin is locked
	 *             or any error. Following exception id are applicable:
	 *             PinException.PIN_LOCKED
	 *             PinException.PIN_TYPE_NOT_SUPPORTED
	 *             PinException.PIN_STATUS_WRONG_PIN
	 *             PinException.PIN_UNKNOWN_FAILURE
	 *
	 */
	public abstract boolean verify(byte[] pin, int pinType, boolean enableLock)
			throws PinException;

	/**
	 * Method to get whether the pin is locked for verification because multiple
	 * wrong entries
	 *
	 * @param pinType
	 *            Pin Type to be checked
	 * @return true - pin is locked [or] false - pin is not locked
	 * @throws PinException
	 *             If the given pin type is not supported or any error.
	 *             Following exception id are applicable:
	 *              PinException.PIN_TYPE_NOT_SUPPORTED
	 *              PinException.PIN_LOCK_NOT_SUPPORTED
	 *              PinException.PIN_UNKNOWN_FAILURE
	 */
	public abstract boolean isLocked(int pinType) throws PinException;

	/**
	 * Method to get the number of tries left for the pin verification
	 *
	 * @param pinType
	 *            Pin Type
	 * @return number of tries left out
	 * @throws PinException
	 *             If the given pin type is not supported or any error.
	 *             Following exception id are applicable:
	 *              PinException.PIN_TYPE_NOT_SUPPORTED
	 *              PinException.PIN_LOCK_NOT_SUPPORTED
	 *              PinException.PIN_UNKNOWN_FAILURE
	 */
	public abstract int getTriesLeft(int pinType) throws PinException;

	/**
	 * Method to get the time left for the pin verification to get unlocked in
	 * minutes
	 *
	 * @param pinType
	 *            Pin Type
	 * @return number of minutes left for pin to unlock
	 * @throws PinException
	 *             If the given pin type is not supported or any error.
	 *             Following exception id are applicable:
	 *              PinException.PIN_TYPE_NOT_SUPPORTED
	 *              PinException.PIN_LOCK_NOT_SUPPORTED
	 *              PinException.PIN_UNKNOWN_FAILURE
	 */
	public abstract int getTimeLeft(int pinType) throws PinException;

	/**
	 * Method to change the pin
	 *
	 * @param pin
	 *            New Pin
	 * @param pinType
	 *            Pin Type
	 * @throws PinException
	 *             If the given pin type is not supported or any error.
	 *             Following exception id are applicable:
	 *              PinException.PIN_TYPE_NOT_SUPPORTED
	 *              PinException.PIN_UNKNOWN_FAILURE
	 */
	public abstract void change(byte[] pin, int pinType) throws PinException;

	/**
	 * Method to set the pin enable/disable state
	 *
	 * @param pinType
	 *            Pin Type
	 * @param state
	 *            true - Enable [or] false - Disable
	 * @throws PinException
	 *             If the given pin type is not supported or any error.
	 *             Following exception id are applicable:
	 *              PinException.PIN_TYPE_NOT_SUPPORTED
	 *              PinException.PIN_UNKNOWN_FAILURE
	 */
	public abstract void setEnable(int pinType, boolean state)
			throws PinException;

	/**
	 * Method to set the pin pop up state for a use case.
	 *
	 * @param state
	 *            true - Enable [or] false - Disable
	 * @param useCaseType
	 *            use case type for which state need to be set.<br>
	 *            possible values: 0 <= useCaseType <= 7
	 * @throws PinException
	 *             If the given use case is not supported or any error.
	 *             Following exception id are applicable:
	 *             PinException.PIN_UNKNOWN_FAILURE
	 *             PinException.PIN_UNKNOWN_USE_CASE_TYPE
	 */
	public abstract void setPinState(boolean state, int useCaseType)
			throws PinException;

	/**
	 * Method to set the PIN UseCaseType values corresponding to EPG
	 * UseCaseTypes.
	 *
	 * Currently EPG is maintaining PIN UseCaseTypes such as VOD_PIN,
	 * SECONDARY_PIN internally.
	 *
	 * Based on the config done from this API, MW can read/write VOD_PIN,
	 * SECONDARY_PIN whenever required.
	 *
	 * @param pinUseCaseTable
	 *            pinUseCaseTable contains key that can be {@link #VOD_PIN} or
	 *            {@link #SECONDARY_PIN}
	 *
	 *            Corresponding value for the key can be set based on project
	 *            requirement Possible values 0 to 7
	 *
	 * @throws IllegalArgumentException
	 *             pinUseCaseTable passed null or empty or key value pair passed
	 *             wrong throws
	 *
	 * @note Any new addition of Pin UseCaseType has to be added in PinManager
	 *       and EPG has to configure via this method. <br>
	 *
	 *       <pre>
	 * <b>Example:</b>
	 *       Hashtable pinUseCaseTable = new Hashtable();
	 *       pinUseCaseTable.put(new Integer(PinManager.VOD_PIN), new
	 *       Integer(0); pinUseCaseTable.put(new
	 *       Integer(PinManager.SECONDARY_PIN), new Integer(1);
	 *       PinManager.getInstance().setPinUseCaseTypeConfig(pinUseCaseTable)
	 *       </pre>
	 */
	public abstract void setPinUseCaseTypeConfig(Hashtable pinUseCaseTable);

	/**
	 * Method to check if the given pin is enabled or disabled
	 *
	 * @param pinType
	 *            Pin Type
	 * @return true - Enable [or] false - Disable
	 * @throws PinException
	 *             If the given pin type is not supported or any error
	 */
	public abstract boolean isEnabled(int pinType) throws PinException;

	/**
	 * Method to check if pin pop up is enabled for the use case.
	 *
	 * @param useCaseType
	 *            use case type for which state need to be checked.<br>
	 *            possible values: 0 <= useCaseType <= 7
	 * @return true - Enable [or] false - Disable
	 * @throws PinException
	 *             If the given use case type is not supported or any error
	 *             Following exception id are applicable:
	 *             PinException.PIN_UNKNOWN_FAILURE
	 *             PinException.PIN_UNKNOWN_USE_CASE_TYPE
	 */
	public abstract boolean isPinEnabled(int useCaseType) throws PinException;

	/**
	 * Method to check if the given pin has the default password or it has been
	 * changed
	 * <p>
	 * Applicable only for secondary pins and not applicable for card pin and
	 * auto generated pins.
	 *
	 * @param pinType
	 *            Pin Type
	 * @return true - Pin has Default Password [or] false - Changed
	 * @throws PinException
	 *             If the given pin type is not supported or any error.
	 *             Following exception id are applicable:
	 *              PinException.PIN_TYPE_NOT_SUPPORTED
	 *              PinException.PIN_UNKNOWN_FAILURE
	 */
	public abstract boolean isDefaultPasswordChanged(int pinType)
			throws PinException;

	/**
	 * Method to add the listener object to get pin state change notifications
	 *
	 * @param listener
	 *            Listener Object
	 * {@link com.nds.epg.system.pin.PinStateChangeEvent}
	 */
	public abstract void addPinStateChangeListener(
			PinStateChangeListener listener);

	/**
	 * Method to remove the listener object from getting the pin state change
	 * notifications
	 *
	 * @param listener
	 *            Listener Object
	 */
	public abstract void removePinStateChangeListener(
			PinStateChangeListener listener);
}
