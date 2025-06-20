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
 *  Task/Module Name    :  com.nds.epg.system								    *
 *  File Name           :  PinEntryBlockStatusChangeListener.java  				*
 *  Author              :  Manmohan Dasari	                                    *
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with  Pin Block Timer Expiry       *
 *                      :                                                      	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.epg.system;

/**
 * An object that implements this interface is used by an application to receive
 * Pin Block Timer expiry events like remaining time.
 */
public interface PinEntryBlockStatusChangeListener {

	/**
	 * This notification method needs to be implemented by the application if it
	 * has to recieve the notification from Engine.
	 * 
	 * @param status
	 *            object of {@link #PinEntryBlockStatus)class that contains status
	 *            of the timer running.
	 */
	public void statusChanged(PinEntryBlockStatus status);
}
