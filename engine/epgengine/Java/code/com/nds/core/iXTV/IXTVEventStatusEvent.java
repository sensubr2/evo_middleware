/****************************************************************************
 *  Copyright (c) 2013  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  com.nds.core.iXTV
 *  File Name           :  IXTVEventStatusEvent.java
 *  Author              :  Praveen Kaliaperumal
 *  Originated          :  
 *
 ******************************************************************************/
package com.nds.core.iXTV;
//[FEATURE_IXTV_START]//
import com.nds.core.util.Locator;

/**
 * Event object for the status of the event obtained from
 * {@link#IXTVEventStatusListener}
 */
public interface IXTVEventStatusEvent {
	/**
	 * Method to get the locator on which this event has occured.
	 * 
	 * @return Locator object for which the notification is arrived
	 */
	public Locator getEventLocator();

	/**
	 * Method to get the reason for this event. Reason for this response, which
	 * holds any of {@link IXTVEventNotificationType}
	 * 
	 * @return Reason for this event.
	 */
	public int getReason();

	/**
	 * Method to get the booking type for which the event is booked. It would be
	 * any of {@link com.nds.core.iXTV.xtvsi.IBookingType}
	 * 
	 * @return returns the booking type of the event
	 */
	public int getBookingType();
}
//[FEATURE_IXTV_END]//
