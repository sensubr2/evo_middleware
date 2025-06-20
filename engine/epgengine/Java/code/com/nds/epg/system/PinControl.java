/* ******************************************************************************
 *           Copyright (c) 2006       : NDS - News Digital Systems            		              		*
 *                                                                             			             		           		*		             
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              						*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       			              *
 * without whose prior written permission its contents must not be published, 		              	*
 * adapted or reproduced in any form or disclosed or issued to any third party.		             	*
 ********************************************************************************
 *                                                                             			             		             		*
 *  Project Name        :  VMEngine                                            			    		              *
 *  Task/Module Name    :  com.nds.core.epg.system.PinControl					             	*
 *  File Name           :  PinControl.java        									              *
 *  Author              : Pramod Kumar                                     						              *
 *  Originated          :									                  			              *
 *                                                                             							              *
 *  Description         :  Interface to deal with Pin Entry Control         					              *
 *                      :                                                      									*
 *                                                                             									*
 ********************************************************************************
 *                                                                             									*
 *  Last Modification  (Ref. PVCS for Modification History)                    						*
 *  -------------------------------------------------------                    			*
 *  $Revision:   1.0  $$Author:   pramodk  $$Date:   Jul 05 2007 21:03:48  $ 					*
 *                                                                             									*
 ****************************************************************************** */

package com.nds.epg.system;

import com.nds.epg.appbase.InvalidParameterException;

/**
 * <p>
 * <code>PVRControl</code> is the interface for managing the PIN Control
 * settings.
 * </p>
 */
public interface PinControl {

	/**
	 * Get the default number of pin entry tries left from client config
	 * 
	 * @return default pin tries left
	 */
	public int getDefaultNumPinEntryTriesLeft();

	/**
	 * Get the default lock period from client config
	 * 
	 * @return default lock period in Seconds
	 */
	public int getDefaultPinEntryLockedPeriod();

	/**
	 * Get the number of pin tries left
	 * 
	 * @return number of pin tries left
	 */
	public int getNumPinEntryTriesLeft();

	/**
	 * Sets the number of Pin Entry tries left.
	 * 
	 * @param triesLeft
	 *            number of tries left
	 * 
	 * @throws InvalidParameterException
	 *             for an invalid tries left (i.e. triesLeft < 0)
	 * 
	 */
	public void setNumPinEntryTriesLeft(int triesLeft)
			throws InvalidParameterException;

	/**
	 * Get the Pin Entry lock period
	 * 
	 * @return lock period in Seconds
	 */
	public int getPinEntryLockedPeriod();

	/**
	 * Sets the Pin Entry lock period.
	 * 
	 * @param timeLeft
	 *            lock time left in Seconds
	 * 
	 * @throws InvalidParameterException
	 *             for an invalid lock time (i.e. timeLeft < 0)
	 */
	public void setPinEntryLockedPeriod(int timeLeft)
			throws InvalidParameterException;

}
