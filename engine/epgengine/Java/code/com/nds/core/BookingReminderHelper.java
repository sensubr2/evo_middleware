/* ***************************************************************************
 *  Copyright (c) 2005  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  Krakatoa 2
 *  Task/Module Name    :  com.nds.core.BookingReminderHelper object implementation
 *  File Name           :  BookingReminderHelper.java
 *  Author              :  Chris Jones
 *  Description         :  Handles booking reminders for the Service Enquiry Class
 *                         The Service Enquiry Class can't do it itself because the
 *                         native code assumes a particular layout of Service 
 *                         Enquiry Class so we can't make changes to it now.
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:   1.0  $$Author:   jonesch  $$Date:   Dec 07 2005 10:15:26  $
 *
 ******************************************************************************/

package com.nds.core;

import java.util.*;

class BookingReminderHelper {
	private static native void setBookingCallback(BookingReminderHandler e);

	private static native java.lang.String getStringFromRef(int stringRef);

	/*
	 * Note the lack of access control specifier. This is accessed from
	 * ServiceEnquiry
	 */
	static BookingReminderListener bookingListener = null;

	private static BookingReminderHandler bookingHandler = null;

	static class BookingReminderHandler {
		/*
		 * The bookingReminderEvent() method must be the first method in this
		 * class to enable the event handling mechanism to work. DO NOT CHANGE -
		 * or suffer the consequences!
		 */
		void bookingReminderEvent(int nameRef, int descriptionRef, long date,
				int rating, int content, int seconds, int pseudoChannelNumber,
				int eventID, int flags) {
			/* Use the listener that has been installed */
			if (bookingListener != null) {
				final ServiceEvent bookedEvent = new ServiceEvent();
				final java.lang.String name = getStringFromRef(nameRef);
				final java.lang.String description = getStringFromRef(descriptionRef);

				bookedEvent.name = name;
				bookedEvent.description = description;
				bookedEvent.rating = rating;
				bookedEvent.content = content;
				bookedEvent.seconds = seconds;
				// Date constructor takes long as milliseconds since epoch.
				bookedEvent.date = new Date(date * 1000);
				bookedEvent.pseudoChannelNumber = pseudoChannelNumber;
				bookedEvent.eventID = eventID;

				bookingListener.bookingEventReceived(bookedEvent, flags);
			}
		}

		/*
		 * Empty constructor just to keep the magic event handling mechanism
		 * working - otherwise we cannot invoke the method above from native
		 */
		BookingReminderHandler() {
			/* Default Constructor */
		}
	}

	static boolean setBookingListener(BookingReminderListener listener) {
		boolean retVal = false;

		if (listener == null) {
			/* Remove the Handler from Native */
			setBookingCallback(null);
			bookingHandler = null;
		} else {
			/* Register the Handler in Native */
			if (bookingHandler == null) {
				bookingHandler = new BookingReminderHandler();
				setBookingCallback(bookingHandler);
			}
		}

		if (bookingListener != null) {
			retVal = true;
		}

		bookingListener = listener;
		return retVal;
	}
}
