/* ******************************************************************************
 *           Copyright (c) 2014       : CISCO             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  VMEngine                                            	*
 *  Task/Module Name    :  com.nds.core.iXTV.xtvsi									*
 *  File Name           :  iXTVManagerImpl.java                               	*
 *  Author              :                                        	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with various SI module	          	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  
 *                                                                             	*
 ****************************************************************************** */

package com.nds.core.iXTV.xtvsi.internal;

//[FEATURE_IXTV_START]//
import com.nds.core.iXTV.xtvsi.IBookingException;
import com.nds.core.iXTV.xtvsi.IBookingNativeErrorCode;
import com.nds.core.iXTV.xtvsi.IBookingOptions;
import com.nds.core.iXTV.xtvsi.IXTVManager;
import com.nds.core.si.ISIManager;
import com.nds.core.si.event.IEvent;
import com.nds.core.si.event.IEventFilter;
import com.nds.core.si.event.IEventList;
import com.nds.core.si.event.IEventLocator;
import com.nds.core.si.event.IEventNotFoundException;
import com.nds.core.si.event.internal.IDVBEventImpl;
import com.nds.core.util.InvalidLocatorException;
import com.nds.core.util.Locator;
import com.nds.core.util.internal.IJNI;

/**
 * <p>
 * <code>IXTVManagerImpl</code> is the Mangerial implementation class for the
 * SI information stored in the PVR database(HDD).
 * </p>
 *
 * @see IXTVManager <code>IXTVManager</code> for more information.
 */
public class IXTVManagerImpl extends IXTVManager {

	/**
	 * @see IXTVManager <code>IXTVManager</code> for more information.
	 */
	public IEventList getXTVEventList(IEventFilter eventFilter, int sortType)
			throws IBookingException {
		IXTVEventListImpl xtvEventList = null;
		xtvEventList = new IXTVEventListImpl(eventFilter, sortType);
		return xtvEventList;
	}

	public int isEventBooked(final IEventLocator eventLocator)
			throws InvalidLocatorException {
		if ((eventLocator == null)
				|| (eventLocator.getType() != Locator.LOCATOR_TYPE_DVB_EVENT)) {
			throw new InvalidLocatorException(0, "Invalid locator");
		}
		return natIsEventBooked(eventLocator, 0);
	}

	public void bookEvent(final IEventLocator eventLocator,
			final IBookingOptions eventBookingopt)
			throws IBookingException, InvalidLocatorException, IEventNotFoundException {
		int ret =  IJNI.ERROR;
		int locType = Locator.LOCATOR_TYPE_UNKNOWN;
		IEvent iEvent = null;
		
		if ((eventLocator == null) || (eventBookingopt == null)) {
			throw new IllegalArgumentException(" Null Parameter");
		} else {
			locType = eventLocator.getType();
		}

		if (locType !=Locator.LOCATOR_TYPE_DVB_EVENT) {
			 throw new InvalidLocatorException(0, "Invalid locator");
		}
			
		iEvent = ISIManager.getInstance().getEvent(
				eventLocator);

		ret = natBookEvent((IDVBEventImpl) iEvent, eventBookingopt);
		
		if (ret != IJNI.OK) {
			throwBookingExceptionFromReturnStatus(ret);
		}
		
	}

	private void throwBookingExceptionFromReturnStatus(final int ret)
			throws IBookingException {
		switch (ret) {
		case IBookingNativeErrorCode.ERROR:
			throw new IBookingException(IBookingException.BOOKING_FAILED);

		case IBookingNativeErrorCode.PARAM_ERROR:
			throw new IBookingException(IBookingException.INVALID_PARAMETER);

		case IBookingNativeErrorCode.ALREADY_BOOKED:
			throw new IBookingException(IBookingException.ALREADY_BOOKED);

		case IBookingNativeErrorCode.EXCEEDS_MAXIMUM_BOOKING:
			throw new IBookingException(IBookingException.EXCEEDS_MAX_BOOKINGS);

		case IBookingNativeErrorCode.EXCEEDS_MAXIMUM_COLLECTION_BOOKING:
			throw new IBookingException(
					IBookingException.EXCEEDS_MAX_COLLECTION_BOOKINGS);

		case IBookingNativeErrorCode.SYSTEM_TIME_NOT_AVAILABLE:
			throw new IBookingException(
					IBookingException.SYSTEM_TIME_NOT_AVAILABLE);

		case IBookingNativeErrorCode.XTV_NOT_SUPPORTED:
			throw new IBookingException(IBookingException.XTV_NOT_SUPPORTED);

		case IBookingNativeErrorCode.CARD_NOT_INSERTED:
			throw new IBookingException(IBookingException.CARD_NOT_INSERTED);

		case IBookingNativeErrorCode.CARD_NOT_PAIRED:
			throw new IBookingException(IBookingException.CARD_NOT_PAIRED);
		default:
			break;
		}
	}

	/**
	 * Native method to check whether this event has been booked or not. If it
	 * is booked then corresponding booking type will be returned
	 * 
	 * @param dvbEventLocator
	 *            - This is DVBEventLocator , to check whether it is booked or
	 *            not
	 * @param eventStartTime
	 *            - The start time of the event in the UTC format (number of
	 *            seconds since 01-JAN-1970). If it is 0, it indicate that
	 *            Engine need to fetch from CORE.
	 * @return int
	 */
	private static native int natIsEventBooked(IEventLocator dvbEventLocator,
			int eventStartTime);

	/**
	 * Native method to book the scheduler event.
	 * 
	 * @param schedulerEventLoc
	 * @param bookingOption
	 * @param bookedXtvEventLoc
	 * @return int
	 */
	private static native int natBookEvent(IDVBEventImpl schedulerEvent,
			IBookingOptions bookingOption);

	
}
//[FEATURE_IXTV_END]//
