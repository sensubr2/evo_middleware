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
 *  Task/Module Name    :  com.nds.epg.si										*
 *  File Name           :  XTVEventListener.java                   				*
 *  Author              :  Ramaraj Bijur                                       	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with various xtv system	     	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.1  $$Author:   satisha  $$Date:   Apr 27 2007 17:35:22  $ 	*
 *                                                                             	*
 ****************************************************************************** */
package com.nds.epg.xtvsi;

import com.nds.epg.si.event.EventLocator;

/**
 * Listener interface for the xtv event notification.
 */
public interface XTVEventListener {

	/**
	 * Method will be triggered by the XTV manager Event Sub System to indicate
	 * the change in the Event system like Event added, Event cancelled or Event
	 * updated.
	 * 
	 * @param eventLocator
	 *            It holds the xtvEventLocator of the event that has added or
	 *            deleted or modified when <br>
	 *            the notify_type received as
	 *            {@link XTVEventNotificationType#BOOKED} or <br>
	 *            {@link XTVEventNotificationType#CANCELED} or <br>
	 *            {@link XTVEventNotificationType#UPDATED} <br>
	 * 
	 *            It holds the source locator (dvbEventLocator/xtvEventLocator)
	 *            passed on <br>
	 *            {@link XTVManager#addEventBooking(com.nds.core.content.Content, BookingOptions)}
	 *            when the notify_type received as
	 *            {@link XTVEventNotificationType#BOOKED_ON_HOME_NETWORK} or
	 *            <br>
	 *            {@link XTVEventNotificationType#BOOKING_FAILED_ON_HOME_NETWORK}
	 *            or <br>
	 *            {@link XTVEventNotificationType#CANCELED_ON_HOME_NETWORK} or
	 *            <br>
	 *            {@link XTVEventNotificationType#CANCELLATION_FAILED_ON_HOME_NETWORK}
	 * 
	 * @param notify_type
	 *            it takes values of {@link XTVEventNotificationType}
	 * 
	 * @param extra_data
	 *            <p>
	 *            it takes the value of {@link BookingType} of the event when
	 *            notify_type received is
	 *            {@link XTVEventNotificationType#BOOKED} or <br>
	 *            {@link XTVEventNotificationType#CANCELED} or <br>
	 *            {@link XTVEventNotificationType#BOOKED_ON_HOME_NETWORK} or
	 *            <br>
	 *            {@link XTVEventNotificationType#CANCELED_ON_HOME_NETWORK}
	 *            </p>
	 *            <p>
	 *            it takes the value of {@link XTVEventPropertyType} of the
	 *            event when notify_type received is
	 *            {@link XTVEventNotificationType#UPDATED}.
	 *            </p>
	 *            <p>
	 *            it takes the value of {@link BookingFailureReasonCode} when
	 *            notify_type received as
	 *            {@link XTVEventNotificationType#BOOKING_FAILED_ON_HOME_NETWORK}
	 *            or
	 *            {@link XTVEventNotificationType#CANCELLATION_FAILED_ON_HOME_NETWORK}
	 *            </p>
	 * 
	 * @see more for com.nds.epg.xtvsi.BookingType
	 * @see more for com.nds.epg.xtvsi.XTVEventPropertyType
	 * @see more for com.nds.epg.xtvsi.BookingFailureReasonCode
	 */
	public void xtvEventNotification(EventLocator eventLocator, int notify_type, int extra_data);
}
