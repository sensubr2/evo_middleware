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
 *  Task/Module Name    :  com.nds.core.epg.system.persistentstore				*
 *  File Name           :  PersistentStoreManagerImpl.java        				*
 *  Author              :  Ramaraj Bijur                                       	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with persistence module          	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.0  $$Author:   pramodk  $$Date:   Jul 05 2007 20:49:36  $ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.core.epg.system.transportstream;

import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.appbase.JNI;
import com.nds.epg.system.transportstream.UserBandConfig;

public class UserBandConfigImpl implements UserBandConfig {

	private int userbandNumber;

	private int userFrequency;

	/**
	 * Constructs the SATCR configuration object
	 */
	public UserBandConfigImpl() {
		userbandNumber = JNI.ERROR;
		userFrequency = JNI.ERROR;
	}

	/**
	 * @see UserBandConfig for more information
	 */
	public int getuserbandNumber() {
		return userbandNumber;
	}

	/**
	 * @see UserBandConfig for more information
	 */
	public void setuserbandNumber(int userband)
			throws InvalidParameterException {
		if (userband < USERBAND_ONE || userband > USERBAND_EIGHT) {
			throw new InvalidParameterException(0, "Invalid parameter");
		}
		userbandNumber = userband;
	}

	/**
	 * @see UserBandConfig for more information
	 */
	public int getUserbandFrequency() {
		return userFrequency;
	}

	/**
	 * @see UserBandConfig#setUserbandFrequency(int) for more information
	 */
	public void setUserbandFrequency(int frequency)
			throws InvalidParameterException {
		if (frequency < 0) {
			throw new InvalidParameterException(0, "Invalid parameter");
		}
		userFrequency = frequency;
	}

}
