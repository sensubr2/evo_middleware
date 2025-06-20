/****************************************************************************
 *  Copyright (c) 2011  : NDS Ltd.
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
 *  File Name           :  IXTVEventStatusEventImpl.java
 *  Author              :  Praveen Kaliaperumal
 *  Originated          :  
 *
 ******************************************************************************/
 
package com.nds.core.iXTV;
//[FEATURE_IXTV_START]//
import com.nds.core.util.Locator;
import com.nds.core.iXTV.xtvsi.IXTVEventLocator;
import com.nds.core.iXTV.xtvsi.internal.IXTVEventLocatorImpl;

/**
 * Implements the event object {@link#IXTVEventStatusEvent} which will be
 * created on the notification for an XTV event}
 */
public class IXTVEventStatusEventImpl implements IXTVEventStatusEvent {

	private IXTVEventLocator locator = null;

	private int reason;

	private int bookingType;

	public IXTVEventStatusEventImpl() {
		locator = new IXTVEventLocatorImpl();
		reason = 0;
		bookingType = 0;
	}

	public IXTVEventStatusEventImpl(final int eventId, final int reason,
			final int bookingType) {
		locator = new IXTVEventLocatorImpl(eventId);
		this.reason = reason;
		this.bookingType = bookingType;
	}

	/**
	 * Method to get the locator on which this event has occured.
	 * 
	 * @return Locator object for which the notification is arrived
	 */
	public Locator getEventLocator() {
		return locator;
	}

	/**
	 * Method to get the reason for this event. Reason for this response, which
	 * holds any of {@link IXTVEventNotificationType}
	 * 
	 * @return Reason for this event.
	 */
	public int getReason() {
		return reason;
	}

	/**
	 * Method to get the booking type for which the event is booked. It would be
	 * any of {@link com.nds.core.iXTV.xtvsi.IBookingType}
	 * 
	 * @return returns the booking type of the event
	 */
	public int getBookingType() {
		return bookingType;
	}
}
//[FEATURE_IXTV_END]//

