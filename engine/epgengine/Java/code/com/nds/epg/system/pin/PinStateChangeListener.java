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
 *  File Name           :  PinStateChangeListener.java  	                   	*
 *  Author              :  Saravanan KR                                         *
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :                                  						*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************/

package com.nds.epg.system.pin;

/**
 * This interface is a listener for application to get the asynchronous state
 * change events. Application has to explicitly register for this notifications.
 * Application has to implement this interface.
 *
 */
public interface PinStateChangeListener {

	/**
	 * Method to receive the state change notification for a pin
	 *
	 * @param pinType
	 * 			Pin Type for which the notification is given
	 * @param event
	 * 			Pin State Changed Event Information
	 * {@link com.nds.epg.system.pin.PinStateChangeEvent}
 	 */
	public void pinStateChanged(int pinType, PinStateChangeEvent event);
}
