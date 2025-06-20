/* ******************************************************************************
 *           Copyright (c) 2010       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  VMEngine                                            	*
 *  Task/Module Name    :  com.nds.epg.xtvsi									*
 *  File Name           :  BookingInformationImpl.java       						*
 *  Author              :  Ravi Sarda                                       	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with XTV Event Composit data		*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.9  $$Author:   ravisa  $$Date:   July 26, 2010  				*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.core.epg.xtvsi;

import com.nds.epg.appbase.JNI;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.BookingInformation;
import com.nds.epg.xtvsi.BookingType;

/**
 * <p>
 * <code>BookingInformationImpl</code> is an implementation class.
 * </p>
 * 
 * <p>
 * <code>BookingInformationImpl</code>Implements the
 * <code>BookingInformation</code>interface .
 * </p>
 */
public class BookingInformationImpl implements BookingInformation {
	/**
	 * XTV event record status.
	 */
	private int evtRecordStatus;

	/**
	 * XTV event Booking Type.
	 */
	private int evtBookingType;

	/**
	 * XTV event Reason Code.
	 */
	private int evtReasonCode;

	/**
	 * XTV event View Status.
	 */
	private boolean evtViewedStatus;

	/*
	 * Constructor creating BookingInformationImpl using XTVEventLocator.
	 */
	public BookingInformationImpl(final XTVEventLocatorImpl evtLoc)
			throws BookingException {
		final int ret = natGetBookingInformation(evtLoc, this);
		if (ret == JNI.ERROR) {
			throw new BookingException(BookingException.XTV_FAILED,
					"PVR Services are not supported");
		}

		if ((this.evtBookingType == BookingType.REMIND)
				|| (this.evtBookingType == BookingType.AUTO_TUNE_REMIND)) {
			throw new BookingException(BookingException.INCORRECT_BOOKING_TYPE,
					"Not Record Type Booking");
		}
	}

	public int getEventRecordStatus() {
		return evtRecordStatus;
	}

	public int getEventBookingType() {
		return evtBookingType;
	}

	public boolean getEventViewedStatus() {
		return evtViewedStatus;
	}

	public int getEventRecordReasonCode() {
		return evtReasonCode;
	}

	private static native int natGetBookingInformation(
			XTVEventLocatorImpl locator, BookingInformationImpl thisObject);

}
