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
 *  File Name           :  PinStateChangeEvent.java  	                   	*
 *  Author              :  Saravanan KR                                         *
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :                                  						*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************/
package com.nds.epg.system.pin;

/**
 * This interface contains the state change information of the pin and it will
 * be notified whenever there is a state change.
 */
public interface PinStateChangeEvent {

	/**
	 * State Change - Interval Expired but pin is in locked state. Interval will
	 * be by default 1 minute.
	 * <br>
	 * NOTE: New States will be added later based on requirement, Application
	 * has to handle all the states explicity, should not add if else condition.
	 */
	public static final int INTERVAL_EXPIRED = 1;

	/**
	 * State Change - Unlocked Pin for further validation
	 * <br>
	 * NOTE: New States will be added later based on requirement, Application
	 * has to handle all the states explicity, should not add if else condition.
	 */
	public static final int UNLOCKED = 2;

	/**
	 * Method to get the current state of the pin
	 *
	 * @return State of the pin
	 */
	public int getState();

	/**
	 * Method to get the pin type for which the notification is received
	 *
	 * @return Pin Type
	 * {@link com.nds.epg.system.pin.PinType}
	 */
	public int getPinType();
}
