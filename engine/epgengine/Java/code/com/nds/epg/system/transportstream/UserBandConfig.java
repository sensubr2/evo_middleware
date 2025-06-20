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
 *  $Revision:   1.0  $$Author:   pramodk  $$Date:   Jul 05 2007 21:03:48  $ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.epg.system.transportstream;

import com.nds.epg.appbase.InvalidParameterException;

/**
 * Interface for userband config.
 */
public interface UserBandConfig {

	/**
	 * User band number one
	 */
	public static final int USERBAND_ONE = 0;

	/**
	 * User band number two
	 */
	public static final int USERBAND_TWO = 1;

	/**
	 * User band number three
	 */
	public static final int USERBAND_THREE = 2;

	/**
	 * User band number four
	 */
	public static final int USERBAND_FOUR = 3;

	/**
	 * User band number five
	 */
	public static final int USERBAND_FIVE = 4;

	/**
	 * User band number six
	 */
	public static final int USERBAND_SIX = 5;

	/**
	 * User band number seven
	 */
	public static final int USERBAND_SEVEN = 6;

	/**
	 * User band number eight
	 */
	public static final int USERBAND_EIGHT = 7;

	/**
	 * Get the UserBand Number
	 * 
	 * @return the userband number in range USERBAND_ONE to USERBAND_EIGHT
	 */
	public int getuserbandNumber();

	/**
	 * Set the UserBand Number
	 * 
	 * @param userband
	 * 
	 * @throws InvalidParameterException
	 *             if userbandNumber is invalid
	 */
	public void setuserbandNumber(int userbandNumber)
			throws InvalidParameterException;

	/**
	 * Gets the userband frequency
	 * 
	 * @return
	 */
	public int getUserbandFrequency();

	/**
	 * Sets the userband frequency
	 * 
	 * @param frequency
	 * @throws InvalidParameterException
	 */
	public void setUserbandFrequency(int frequency)
			throws InvalidParameterException;

}
