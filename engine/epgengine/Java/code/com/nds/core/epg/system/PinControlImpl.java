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
 *  Task/Module Name    :  com.nds.core.epg.system				*
 *  File Name           :  PinControlImpl .java        				*
 *  Author              :  Pramod K                                      	*
 *  Originated          :							*
 *                                                                             	*
 *  Description         :  Interface to deal with Pin Control settings         	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.0  $$Author:   pramodk  $$Date:   Jul 05 2007 20:49:36  $ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.core.epg.system;

import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.appbase.JNI;
import com.nds.epg.system.PinControl;
import com.nds.epg.system.persistentstore.PersistentStoreException;
import com.nds.epg.system.persistentstore.PersistentStoreManager;
import com.nds.core.epg.system.persistentstore.PersistentStoreManagerImpl;

public class PinControlImpl implements PinControl {

	private static final int COMMIT_NONE_MASK = 0x0000;

	private static final int COMMIT_TRIES_LEFT_MASK = 0x0001;

	private static final int COMMIT_LOCKED_PERIOD = 0x0002;

	private int defaultTriesLeft;

	private int defaultTimeLeft;

	private int triesLeft;

	private int timeLeft;

	private int commitMask;

	/**
	 * Constructs the PinControl object
	 */
	public PinControlImpl() throws PersistentStoreException {
		this.defaultTriesLeft = JNI.ERROR;
		this.defaultTimeLeft = JNI.ERROR;
		this.triesLeft = JNI.ERROR;
		this.timeLeft = JNI.ERROR;
		this.commitMask = COMMIT_NONE_MASK;
	}

	/**
	 * Get the default number of pin entry tries left from client config
	 * 
	 */
	public int getDefaultNumPinEntryTriesLeft() {
		return this.defaultTriesLeft;
	}

	/**
	 * Get the default lock period from client config
	 * 
	 */
	public int getDefaultPinEntryLockedPeriod() {
		return this.defaultTimeLeft;
	}

	/**
	 * @see PinControl info for more information
	 */
	public int getNumPinEntryTriesLeft() {
		return this.triesLeft;
	}

	/**
	 * @see PinControl info for more information
	 */
	public void setNumPinEntryTriesLeft(final int triesleft)
			throws InvalidParameterException {
		if (triesLeft < 0) {
			throw new InvalidParameterException(0, "Invalid parameter");
		}
		this.triesLeft = triesleft;
		commitMask |= COMMIT_TRIES_LEFT_MASK;
	}

	/**
	 * @see PinControl info for more information
	 */
	public int getPinEntryLockedPeriod() {
		return this.timeLeft;
	}

	/**
	 * @see PinControl info for more information
	 */
	public void setPinEntryLockedPeriod(final int timeperiod)
			throws InvalidParameterException {
		if (timeperiod < 0) {
			throw new InvalidParameterException(0, "Invalid parameter");
		}
		this.timeLeft = timeperiod;
		commitMask |= COMMIT_LOCKED_PERIOD;
	}

	/**
	 * Used to get the value of commitMask.
	 */
	public int getCommitMask() {
		return this.commitMask;
	}

	/**
	 * Used to clear the commitMask, this method should be called once the
	 * setPinControlInfo method is called.
	 */
	public void clearCommitMask() {
		commitMask = COMMIT_NONE_MASK;
	}

	/**
	 * Saves the PinControl into the PersistentStore (NVRAM)
	 * 
	 */
	public void commit() throws PersistentStoreException {
		((PersistentStoreManagerImpl) PersistentStoreManager.getInstance())
				.setPinControlInfo(this);
		this.clearCommitMask();
	}
}
