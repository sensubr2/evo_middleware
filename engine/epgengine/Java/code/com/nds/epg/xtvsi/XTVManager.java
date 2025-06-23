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
 *  Task/Module Name    :  com.nds.epg.xtvsi									*
 *  File Name           :  XTVManager.java                                   	*
 *  Author              :  Ramaraj Bijur                                       	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with Xtv SI module		          	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.0.1.4  $$Author:   dipankard  $$Date:   Jun 04 2007 23:11:16  $ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.epg.xtvsi;

import com.nds.core.epg.xtvsi.XTVManagerImpl;
import com.nds.core.content.Content;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.appbase.Locator;
import com.nds.epg.si.event.DVBEventLocator;
import com.nds.epg.si.event.Event;
import com.nds.epg.si.event.EventFilter;
import com.nds.epg.si.event.EventList;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.si.event.IPEventLocator;
import com.nds.epg.si.offer.PPVOffer;
import com.nds.epg.si.service.ServiceLocator;
import com.nds.epg.videoguard.Purchase;

/**
 * <p>
 * <code>XTVManager</code> is the singleton class for managing the SI
 * service/event database stored in the PVR database(HDD).
 * </p>
 *
 * <p>
 * <code>XTVManager</code> will provide the functionality to access the SI
 * database which consists of XTV SI event information.
 * <p>
 * <code>XTVManager</code> will provide the functionalities
 * </p>
 * The system will have only one instance of the <code>XTVManager</code>
 * </p>
 *
 * <p>
 * Synchronisation Timing:
 * </p>
 * <p>
 * From the Java Application view <code>XTVManager</code> is synchronous in
 * operation. If the requested operation via the interface is inherently
 * asynchronous then the appropriate Listener method must be created to trap any
 * future related event.
 * </p>
 */
public abstract class XTVManager {

	/**
	 * Mask for getting event booking notification.
	 */
	public static final int XTV_NOTIFY_BOOKED_MASK = 0X0001;

	/**
	 * Mask for getting event cancellation notification.
	 */
	public static final int XTV_NOTIFY_CANCELED_MASK = 0X0002;

	/**
	 * Mask for getting event Update(property) notification.
	 */
	public static final int XTV_NOTIFY_UPDATED_MASK = 0X0004;

	/**
	 * Mask for getting event booking notification, booked on Home Network.
	 */
	public static final int XTV_NOTIFY_BOOKED_ON_HOME_NETWORK_MASK = 0X0008;

	/**
	 * Mask for getting event booking notification, booking failed on Home
	 * Network.
	 */
	public static final int XTV_NOTIFY_BOOKING_FAILED_ON_HOME_NETWORK_MASK = 0X0010;

	/**
	 * Mask for getting event cancellation notification, canceled on Home
	 * Network.
	 */
	public static final int XTV_NOTIFY_CANCELED_ON_HOME_NETWORK_MASK = 0X0020;

	/**
	 * Mask for getting event cancellation failed notification on Home Network.
	 */
	public static final int XTV_NOTIFY_CANCELLATION_FAILED_ON_HOME_NETWORK_MASK = 0X0040;

	/**
	 * Mask for getting all event notification.
	 */
	public static final int XTV_NOTIFY_ALL_MASK = 0XFFFF;
	
	/**
	 * Booking target is local hard disk or esata/USB device.
	 */
	public static final int TARGET_TYPE_LOCAL_PVR = 1;

	/**
	 * Booking target is home network PVR. (i.e. Disk of other STB with in
	 * home network)
	 */
	public static final int TARGET_TYPE_HOME_NETWORK_PVR = 2;
	
	/**
	 * Private static instance of the SI manager.
	 */
	private static XTVManager _Instance = null;

	/**
	 * Method returns Singleton XTVManager handle for the application.
	 * Application can perform SI operation(PVR Event reterieval, listenr
	 * registration... etc) using this.
	 *
	 * @return an Instance of the XTV SI Manager.
	 */
	public static XTVManager getInstance() {
		if (_Instance == null) {
			_Instance = new XTVManagerImpl();
		}
		return _Instance;
	}

	/**
	 * Has to register for the Xtv event notifications.
	 *
	 * @param xtvNotificationMask
	 *            can be any of {@link #XTV_NOTIFY_BOOKED_MASK} or
	 *            {@link #XTV_NOTIFY_CANCELED_MASK} or
	 *            {@link #XTV_NOTIFY_UPDATED_MASK} or
	 *            {@link #XTV_NOTIFY_BOOKED_ON_HOME_NETWORK_MASK} or
	 *            {@link #XTV_NOTIFY_BOOKING_FAILED_ON_HOME_NETWORK_MASK} or
	 *            {@link #XTV_NOTIFY_CANCELED_ON_HOME_NETWORK_MASK} or
	 *            {@link #XTV_NOTIFY_CANCELLATION_FAILED_ON_HOME_NETWORK_MASK}
	 *            or {@link #XTV_NOTIFY_ALL_MASK}
	 * 
	 * @param listener
	 * 
	 * @throws InvalidParameterException
	 *             Invalid Mask or Listener.
	 */
	public abstract void registerXTVListener(int xtvNotificationMask, XTVEventListener listener)
			throws InvalidParameterException;

	/**
	 * De registering the listener when it is no more required.
	 *
	 * @param xtvNotificationMask
	 *            can be any of {@link #XTV_NOTIFY_BOOKED_MASK} or
	 *            {@link #XTV_NOTIFY_CANCELED_MASK} or
	 *            {@link #XTV_NOTIFY_UPDATED_MASK} or
	 *            {@link #XTV_NOTIFY_BOOKED_ON_HOME_NETWORK_MASK} or
	 *            {@link #XTV_NOTIFY_BOOKING_FAILED_ON_HOME_NETWORK_MASK} or
	 *            {@link #XTV_NOTIFY_CANCELED_ON_HOME_NETWORK_MASK} or
	 *            {@link #XTV_NOTIFY_CANCELLATION_FAILED_ON_HOME_NETWORK_MASK}
	 *            or {@link #XTV_NOTIFY_ALL_MASK}
	 *            
	 * @param listener
	 * 
	 * @throws InvalidParameterException
	 *             Invalid Mask or Listener
	 */
	public abstract void deRegisterXTVListener(int xtvNotificationMask,
			XTVEventListener listener) throws InvalidParameterException;

	/**
	 * Has to register for the Xtv reminder event notifications.
	 *
	 * @param listener
	 * @throws InvalidParameterException
	 *             Invalid Listener
	 */
	public abstract void registerReminderListener(ReminderListener listener)
			throws InvalidParameterException;

	/**
	 * De registering the reminder listener when it is no more required.
	 *
	 * @param listener
	 * @throws InvalidParameterException
	 *             Invalid Listener
	 */
	public abstract void deRegisterReminderListener(ReminderListener listener)
			throws InvalidParameterException;

	/**
	 * Has to register for the Xtv record event notifications.
	 *
	 * @param listener
	 * @throws InvalidParameterException
	 *             Invalid Listener
	 */
	public abstract void registerRecordListener(RecordListener listener)
			throws InvalidParameterException;

	/**
	 * De registering the reminder listener when it is no more required.
	 *
	 * @param listener
	 * @throws InvalidParameterException
	 *             Invalid Listener
	 */
	public abstract void deRegisterRecordListener(RecordListener listener)
			throws InvalidParameterException;

	/**
	 * Method registers the listener for xtv catalog operation(w.r.t to xtv
	 * events) like program added, deleted, updated,... etc.
	 *
	 * @param EventLocator
	 *            Object of EventLocator
	 * @param listener
	 * @throws InvalidParameterException
	 *             Invalid EventLocator
	 */
	public abstract void monitorEventListener(EventLocator eventLocator,
			XTVEventListener listener) throws InvalidParameterException;

	/**
	 * Method registers the listener for xtv catalog operation(w.r.t to xtv
	 * events) like program added, deleted, updated,... etc.
	 *
	 * @param eventlocator
	 *            Object of EventLocator.
	 * @param listener
	 * @throws InvalidParameterException
	 *             Invalid EventLocator
	 */
	public abstract void clearEventListener(EventLocator eventLocator,
			XTVEventListener listener) throws InvalidParameterException;

	/**
	 * Method to temporary add an event to XTV database using booking session.
	 * 
	 * <p>
	 * When contentBookingOptions.getTargetType() has the value of
	 * {@link XTVManager#TARGET_TYPE_HOME_NETWORK_PVR} then application can
	 * register for
	 * {@link #registerXTVListener(XTVManager#XTV_NOTIFY_BOOKED_ON_HOME_NETWORK_MASK
	 * | XTVManager#XTV_NOTIFY_BOOKING_FAILED_ON_HOME_NETWORK_MASK,
	 * XTVEventListener)} and get notified on booking done.
	 * </p>
	 * 
	 * <p>
	 * <strong>NOTE:</strong> FOR <b><i>VOD/GROUP</i></b> APPLICATION NEED TO
	 * CALL THIS METHOD TO SET THE PURCHASE HISTORY IN NVRAM by passing the
	 * Content with booking TYPE as BOOK FOR HISTORY.
	 * </p>
	 * 
	 * @param contentToBeBooked
	 *            The {@link Content}, which is to be booked
	 * @param contentBookingOptions
	 *            An object of BookingOptions which defines the booking options
	 *            related to the event.
	 * 
	 * @return XtvEventLocator of the event that has booked successfully
	 * 
	 * @throws InvalidParameterException
	 *             if Locator type unknown
	 * @throws BookingException
	 *             If booking failed OR already booked for same booking type OR
	 *             Exceeds maximum bookings OR If event is already expired.<br>
	 *             For Cardless feature BookingException will be thrown if card
	 *             is not inserted OR if card is not paired OR if XTV bit on
	 *             card is not set
	 */
	public abstract EventLocator addEventBooking(Content contentToBeBooked, BookingOptions contentBookingOptions)
			throws InvalidParameterException, BookingException;

	/**
	 * Method to temporarily add a Once-Only Manual Record Booking to XTV
	 * database using Service Locator and booking options.
	 *
	 * The allowed booking type BookingType.MANUAL_RECORD
	 *
	 * @param serviceLocator
	 *            The SI Locator of the Service for which the recording should
	 *            be done
	 * @param bookingOptions
	 *            An object of BookingOptions which defines the booking options
	 *            related to Manual Record.
	 *
	 * @return XtvEventLocator of the Manual Record booking.
	 *
	 * @throws InvalidParameterException
	 *             if serviceLocator or bookingOptions is null
	 * @throws BookingException
	 *             If booking failed OR already booked for same booking type OR
	 *             Exceeds maximum bookings.
	 */
	public abstract EventLocator addManualBooking(
			ServiceLocator serviceLocator, BookingOptions bookingOptions)
			throws InvalidParameterException, BookingException;

	/**
	 * Method to add a Manual Record Booking, which has an associated recurrence
	 * and is not a Once_Only Booking, to XTV database using Service Locator and
	 * booking options.This will commit the recurrence booking to the XTV
	 * Database, and no explicit commit is required and will return
	 * <code>XTVCollectionInfo</code>.
	 *
	 * The allowed booking type BookingType.MANUAL_RECORD
	 *
	 * @param serviceLocator
	 *            The SI Locator of the Service for which the recording should
	 *            be done.
	 * @param bookingOptions
	 *            An object of BookingOptions which defines the booking options
	 *            related to Manual Record.
	 *
	 * @return XTVCollectionInfo An instance of XTVCollectionInfo
	 *
	 * @throws InvalidParameterException
	 *             if serviceLocator or bookingOptions is null
	 * @throws BookingException
	 *             If booking failed OR already booked for same booking type OR
	 *             Exceeds maximum bookings.
	 */
	public abstract XTVCollectionInfo addManualRecurrenceBooking(
			ServiceLocator serviceLocator, BookingOptions bookingOptions)
			throws InvalidParameterException, BookingException;

	/**
	 * Method to add a Prime Time Record Booking. Events within the Primetime window 
	 * would be scheduled for recording as a recurrence. By default the recurrency frequency is 
	 * Daily. No other frequencies are implemented currently.
	 * 
	 * This has an associated recurrence to XTV database using Service Locator and
	 * booking options.This will commit the recurrence booking to the XTV
	 * Database, and no explicit commit is required and will return
	 * <code>XTVCollectionInfo</code>.
	 *
	 * The allowed booking type is BookingType.PRIME_TIME. Exception would be thrown
	 * if called with other booking types.
	 * .
	 * @param serviceLocator
	 *            The SI Locator of the Service for which the recording should
	 *            be done.
	 * @param bookingOptions
	 *            An object of BookingOptions which defines the booking options
	 *            related to Prime Time Record.
	 *
	 * @return XTVCollectionInfo An instance of XTVCollectionInfo
	 *
	 * @throws IllegalArgumentException
	 *             if serviceLocator or bookingOptions is null
	 * @throws BookingException
	 *             If booking failed OR already booked for same booking type OR
	 *             Exceeds maximum bookings.
	 */
	public abstract XTVCollectionInfo addPrimeTimeBooking(
			ServiceLocator serviceLocator, BookingOptions bookingOptions)
			throws IllegalArgumentException, BookingException;

	/**
	 * Method to save an RB recording event to XTV database.
	 *
	 * @param xtvEventLocator
	 *            the xtvEventLocator of the event which has to be saved
	 *            <p>
	 *            This Event should present in RB
	 *            </p>
	 *
	 * @return XtvEventLocator new xtvEventLocator of the event that has saved
	 *         to the Disk
	 *         <p>
	 *         xtvEventLocator might have changed after it is saved to disk
	 *         </p>
	 *
	 * @throws InvalidParameterException
	 *             if locator type is not LOCATOR_TYPE_XTV_EVENT
	 * @throws BookingException
	 *             if the event is already saved to disk
	 */
	public abstract EventLocator saveRBRecordinging(EventLocator xtvEventLocator)
			throws InvalidParameterException, BookingException;

	/**
	 * Commit the temporary add an event to XTV database using opened booking
	 * session with the appropriate commit options.
	 *
	 * @param xtvEventLocator
	 *            Xtv event locator of the event that has to be commited
	 * @param commitBookingOptions
	 *            takes the values of com.nds.epg.xtvsi.BookingCommitOptions
	 *
	 * @throws InvalidParameterException
	 *             if locator type is not LOCATOR_TYPE_XTV_EVENT
	 * @throws BookingException
	 *             If commit of booking is failed or If event is already
	 *             expired.
	 */
	public abstract void commitEventBooking(EventLocator xtvEventLocator,
			int commitBookingOptions) throws InvalidParameterException,
			BookingException;

	/**
	 * Gets Xtv Event list with the given event filter & sort type. Used for the
	 * Content display purpose.
	 *
	 * @param eventFilter
	 *            takes XTVEventFilter object
	 * @param sortType
	 *            takes the values of com.nds.epg.xtvsi.XTVSortType
	 *
	 * @return XTV EventList corresponding to given event filter.
	 *
	 * @throws BookingException
	 *             if LIST CREATION FAILED
	 * @throws InvalidParameterException
	 *             If Invalid EventFilter
	 */
	public abstract EventList getXTVEventList(EventFilter eventFilter,
			int sortType) throws InvalidParameterException, BookingException;

	/**
	 * Gets HistoryInfolist with the given HistoryInfo filter & sort type. Used
	 * for the get the HistoryInfo from NVRAM for PPV events.
	 *
	 * @param HistoryInfoFilter
	 *            takes HistoryInfoFilter object
	 *            com.nds.epg.xtvsi.HistoryInfoFilter
	 * @param sortType
	 *            takes the values of com.nds.epg.xtvsi.XTVSortType
	 *
	 * @return HistoryInfo List corresponding to given filter.
	 *
	 * @throws BookingException
	 *             if LIST CREATION FAILED
	 * @throws InvalidParameterException
	 *             If Invalid HsitoryInfoFilter
	 */
	public abstract HistoryInfoList getHistoryInfoList(
			HistoryInfoFilter filter, int sortType)
			throws InvalidParameterException, BookingException;

	/**
	 * Request to collect card purchase history or Head End purchase history.
	 * This is an asynchronous API. Application has to add a purchase history
	 * listener using
	 * {@link com.nds.epg.xtvsi.XTVManager#addPurchaseHistoryListener(PurchaseHistoryListener)}
	 * before requesting purchase history and the listener should be removed
	 * using
	 * {@link com.nds.epg.xtvsi.XTVManager#removePurchaseHistoryListener(PurchaseHistoryListener)}
	 * when it is not required. This method immediately returns historyHandle.
	 * On request completion (both in success and failure case) the status will
	 * be informed through
	 * {@link com.nds.epg.xtvsi.PurchaseHistoryListener#notifyHistoryEvent(PurchaseHistoryStatus, PurchaseHistoryEvent)}
	 * .<br>
	 * NOTE: collecting card purchase history implementation is not supported as
	 * of now
	 * 
	 * @param filter
	 *            the filter object
	 * 
	 * @return the historyHandle
	 * 
	 * @throws NullPointerException
	 *             if filter is null
	 * @throws HistoryException
	 *             the history exception in case this request fails to reach HE.
	 * @throws IllegalArgumentException
	 *             the illegal argument exception if filter passed other than
	 *             HEPHistoryInfoFilter
	 * @throws FeatureNotSupportedException
	 *             if FEATURE_HEADEND_PURCHASE_HISTORY is not enabled
	 */
	public abstract int requestHistory(HistoryInfoFilter filter)
			throws HistoryException;

	/**
	 * Adds the purchase history listener.
	 * 
	 * @param listener
	 *            Object of PurchaseHistoryListener
	 * 
	 * @throws NullPointerException
	 *             if listener is null
	 * 
	 * @throws FeatureNotSupportedException
	 *             if FEATURE_HEADEND_PURCHASE_HISTORY is not enabled
	 */
	public abstract void addPurchaseHistoryListener(
			PurchaseHistoryListener listener);

	/**
	 * Purchase listener remove function.
	 * 
	 * @param listener
	 *            Object of PurchaseHistoryListener
	 * 
	 * @throws NullPointerException
	 *             if listener is null.
	 * @throws FeatureNotSupportedException
	 *             if FEATURE_HEADEND_PURCHASE_HISTORY is not enabled
	 */
	public abstract void removePurchaseHistoryListener(
			PurchaseHistoryListener listener);

	/**
	 * Destroy the history request (requested using
	 * {@link com.nds.epg.xtvsi.XTVManager#requestHistory(HistoryInfoFilter)})
	 * and free up all the memory. EPG need to call this method once EPG does
	 * not required the history anymore. This method internally free up the
	 * memory which was allocated for history.
	 * 
	 * @param historyHandle
	 *            the historyHandle which need to be destroy.
	 * 
	 * @throws HistoryException
	 *             the history exception in case the history handle is not
	 *             exists.
	 * @throws FeatureNotSupportedException
	 *             if FEATURE_HEADEND_PURCHASE_HISTORY is not enabled
	 */
	public abstract void destroyHistoryResponse(int historyHandle)
			throws HistoryException;

	/**
	 * Method to get Collection Info list with the given collection type. Note:
	 * The Collection info list returned is sorted based on name i.e.
	 * COLLECTION_SORT_TYPE_NAME by default.
	 *
	 * @param collectionType
	 *            --- Collection type can be Series collection list or XPUSH
	 *            collection list or manual recorded recurrence collection list
	 * @see XTVCollectionInfo#COLLECTION_TYPE_SERIES
	 * @see XTVCollectionInfo#COLLECTION_TYPE_XPUSH
	 * @see XTVCollectionInfo#COLLECTION_TYPE_MANUAL_RECORD_RECURRENCE
	 * @see XTVCollectionInfo#COLLECTION_TYPE_SERIES_AND_MANUAL_RECORD_RECURRENCE
	 * @return XTVCollectionInfoList --- XTV collection info list
	 * @throws BookingException
	 *             if collectioninfolist creation fails
	 */
	public abstract XTVCollectionInfoList getXTVCollectionInfoList(
			int collectionType) throws BookingException;

	/**
	 * Method to get Collection Info list with the given collection type and
	 * sort type.
	 *
	 * @param collectionType
	 *            --- Collection type can be Series collection list or XPUSH
	 *            collection list or manual recorded recurrence collection list
	 * @see XTVCollectionInfo#COLLECTION_TYPE_SERIES
	 * @see XTVCollectionInfo#COLLECTION_TYPE_XPUSH
	 * @see XTVCollectionInfo#COLLECTION_TYPE_MANUAL_RECORD_RECURRENCE
	 * @see XTVCollectionInfo#COLLECTION_TYPE_SERIES_AND_MANUAL_RECORD_RECURRENCE
	 * @param sortType
	 *            --- Sort type can be based on signup name or signup booking
	 *            time or signup priority
	 * @see XTVCollectionInfo#COLLECTION_SORT_TYPE_PRIORITY
	 * @see XTVCollectionInfo#COLLECTION_SORT_TYPE_NAME
	 * @see XTVCollectionInfo#COLLECTION_SORT_TYPE_BOOKING_TIME
	 * @return XTVCollectionInfoList --- XTV collection info list
	 * @throws BookingException
	 *             if collectioninfolist creation fails
	 * @throws InvalidParameterException
	 *             if invalid sort type is passed
	 */
	public abstract XTVCollectionInfoList getXTVCollectionInfoList(
			int collectionType, int sortType) throws BookingException,
			InvalidParameterException;

	/**
	 * Method to get Collection Info list with the given XTVCollectionFilter
	 *
	 * @param XTVCollectionInfoFilter
	 *            {@link com.nds.epg.xtvsi.XTVCollectionFilter}
	 *
	 * @return - XTV collection info list
	 *         {@link com.nds.epg.xtvsi.XTVCollectionInfoList}
	 * @throws BookingException
	 *             if collectioninfolist creation fails
	 * @throws IllegalArgumentException
	 *             if invalid Collection type is passed or if Collection Type is
	 *             not set at all for this filter.
	 */
	public abstract XTVCollectionInfoList getXTVCollectionInfoList(
			XTVCollectionFilter filter) throws BookingException,
			IllegalArgumentException;

	/**
	 * Method to checks whether this event(can be DVBEvent or XTVEvent) is
	 * belongs to the series or not and then returns the corresponding
	 * XTVCollectionInfo object.
	 *
	 * @param xtvEventLocator
	 *            EventLocator of the XTVEvent to check.
	 * @return If the event is part of a series then returns the
	 *         XTVCollectionInfo corresponding to the series otherwise throws
	 *         BookingException.
	 */
	public abstract XTVCollectionInfo getXTVCollectionInfo(
			EventLocator eventLocator) throws BookingException;

	/**
	 * Method to checks whether this event(can be DVBEvent or XTVEvent) is
	 * belongs to the given Collection type or not and then returns the
	 * corresponding XTVCollectionInfo object.
	 *
	 * @param xtvEventLocator
	 *            EventLocator of the XTVEvent to check.
	 * @param xtvEventLocator
	 *            collectionType - can be COLLECTION_TYPE_SERIES,
	 *            COLLECTION_TYPE_XPUSH.
	 * @see XTVCollectionInfo#COLLECTION_TYPE_SERIES,
	 * @see XTVCollectionInfo#COLLECTION_TYPE_XPUSH
	 * @return If the event is part of a series then returns the
	 *         XTVCollectionInfo corresponding to the series otherwise throws
	 *         BookingException.
	 */
	public abstract XTVCollectionInfo getXTVCollectionInfo(
			EventLocator eventLocator, int collectionType)
			throws BookingException;

	/**
	 * Method to checks whether the locator (can be DVB or XTV or Group content)
	 * belongs to the given Collection type or not and then returns the
	 * corresponding XTVCollectionInfo object.
	 * 
	 * @param locator
	 *            Locator for fetching XTVCollectionInfo Object.
	 * @param collectionType
	 *            collectionType - can be
	 *            {@link XTVCollectionInfo#COLLECTION_TYPE_SERIES},
	 *            {@link XTVCollectionInfo#COLLECTION_TYPE_XPUSH}
	 * @return If the event is part of a series then returns the
	 *         XTVCollectionInfo corresponding to the series otherwise throws
	 *         BookingException.
	 */
	public abstract XTVCollectionInfo getXTVCollectionInfo(Locator locator,
			int collectionType) throws BookingException;

	/**
	 * Gets the XTV event of the corresponding event if it is found else throws
	 * the exception.
	 *
	 * @param xtvEventLocator
	 *            takes the xtvEventLocator of an event for which the XTVEvent
	 *            object has to prepared
	 *
	 * @return XTVEvent corresponding to the event passed
	 *
	 * @throws InvalidLocatorException
	 *             if locator is NULL or not equal to LOCATOR_TYPE_XTV_EVENT
	 * @throws BookingException
	 *             If invalid event like locator is NULL or if locator type is
	 *             not equal to LOCATOR_TYPE_XTV_EVEN
	 */
	public abstract Event getXTVEvent(EventLocator xtvEventLocator)
			throws InvalidLocatorException, BookingException;

	/**
	 * Method to get IP event.
	 *
	 * @param ipEventCatID,
	 *            ipEventProgID, ipEventGroupID Asset Catalog ID, Asset Program
	 *            ID, Group Programme ID.
	 * @return IPEventObj IPEventObj of type IPEvent.
	 */
	public abstract IPEvent getIPEvent(int ipEventCatID, int ipEventProgID);

	/**
	 * Cancel or delete the XTV event.
	 *
	 * @param xtvEventLocator
	 *            the event which has to be cancelled
	 * @param xtvEventCancelOption
	 *            takes the values of com.nds.epg.xtvsi.CancelOption
	 *
	 * @throws InvalidParameterException
	 *             if locator is NULL or locator type not equal to
	 *             LOCATOR_TYPE_XTV_EVENT
	 * @throws BookingException
	 *             if booking cancellation is failed
	 */
	public abstract void cancelXTVEvent(EventLocator xtvEventLocator,
			int xtvEventCancelOption) throws InvalidParameterException,
			BookingException;

	/**
	 * Cancel or delete the XTV event.
	 *
	 * <p>
	 * When contentBookingOptions.getTargetType() has the value of
	 * {@link XTVManager#TARGET_TYPE_HOME_NETWORK_PVR} then application can
	 * register for
	 * {@link #registerXTVListener(XTVManager#XTV_NOTIFY_CANCELED_ON_HOME_NETWORK_MASK
	 * | XTVManager#XTV_NOTIFY_CANCELLATION_FAILED_ON_HOME_NETWORK_MASK,
	 * XTVEventListener)} and get notified on booking done.
	 * </p>
	 * 
	 * @param locator
	 *            the event which has to be cancelled
	 * @param option
	 *            takes the values of com.nds.epg.xtvsi.CancelOption
	 *
	 * @throws IllegalArgumentException
	 *             if locator is NULL or locator type not equal to
	 *             LOCATOR_TYPE_XTV_EVENT
	 * @throws BookingException
	 *             if booking cancellation is failed
	 */
	public abstract void cancelXTVEvent(final EventLocator xtvEventLocator,
			final CancelOption option) throws BookingException;

	/**
	 * Deletes the group content. This API is asynchronous. Once the group
	 * content is deleted EPG will be notified with the registered listener.
	 *
	 * <p>
	 * When contentBookingOptions.getTargetType() has the value of
	 * {@link XTVManager#TARGET_TYPE_HOME_NETWORK_PVR} then application can
	 * register for
	 * {@link #registerXTVListener(XTVManager#XTV_NOTIFY_BOOKED_ON_HOME_NETWORK_MASK
	 * | XTVManager#XTV_NOTIFY_BOOKING_FAILED_ON_HOME_NETWORK_MASK,
	 * XTVEventListener)} and get notified on completion of cancellation.
	 * </p>
	 *
	 * @param locator
	 *            the locator which has to be deleted. Locator type should be
	 *            {@link Locator#LOCATOR_TYPE_GROUP_CONTENT}
	 * @param CancelOption
	 *            {@link CancelOption}
	 * @param listener
	 *            Listener to notify after group event deletion when
	 *            contentBookingOptions.getTargetType() has the value of
	 *            {@link XTVManager#TARGET_TYPE_LOCAL_PVR}
	 *            {@link GroupEventCancelNotificationListener}. Else
	 *            XTVEventListener will be notified.
	 *
	 * @throws IllegalArgumentException
	 *             if locator or cancelOption or listener is NULL or when the
	 *             locator type is not equal to
	 *             {@link Locator#LOCATOR_TYPE_GROUP_CONTENT} or when the cancel
	 *             option is other than {@link CancelOption#DELETE_ALL_EPISODES}
	 *             {@link CancelOption#DELETE_ALL_EPISODES_RETAIN_RECORDED}
	 *             {@link CancelOption#DELETE_ALL_RECORDED_RETAIN_EPISODES}
	 *
	 * @throws BookingException
	 *             if booking cancellation is failed.
	 */
	public abstract void cancelGroupEvent(Locator locator,
			CancelOption cancelOption, GroupEventCancelNotificationListener listener)
			throws IllegalArgumentException, BookingException;

	/**
	 * Locks the Group, based on the locator and other options set in
	 * DiskStoreOptions provided in {@link DiskStoreOption}.
	 *
	 * @param locator
	 *            Locator type should be
	 *            {@link Locator#LOCATOR_TYPE_GROUP_CONTENT}
	 *
	 * @param preference
	 *            This includes whether to use series id/signup id during
	 *            locking
	 *
	 * @param DiskStoreOption
	 *            {@link DiskStoreOption}
	 *
	 * @throws IllegalArgumentException
	 *             if locator or diskStoreOption is NULL or when the locator
	 *             type is not equal to
	 *             {@link Locator#LOCATOR_TYPE_GROUP_CONTENT}
	 * @throws BookingException
	 *             if pin protection setting fails
	 */
	public abstract void setDiskStoreTypeForGroup(Locator locator,
			int preference, DiskStoreOption diskStoreOption)
			throws IllegalArgumentException, BookingException;
	/**
	 * Method can be used to check whether the DVBEvent has been booked or not.
	 * If this API find any occurrence of this locator in catalog then it will
	 * return the appropriate booking type.
	 *
	 * @param dvbEventLocator
	 *            --- The referance of the DVBEventLocator which needs to
	 *            checked for booking status.
	 * @return The appropriate booking type of the event. If the event is not
	 *         booked then it will return BookingType.NONE.
	 * @see BookingType
	 * @throws InvalidParameterException
	 *             This exception will be thrown if the passed locator is
	 *             invalid or not an XTVEventLocator
	 */
	public abstract int isEventBooked(EventLocator dvbEventLocator)
			throws InvalidParameterException;

	/**
	 * Method can be used to check whether the DVBEvent has been booked or not.
	 * If this API find any occurrence of this locator in catalog then it will
	 * return the appropriate booking type.
	 * <p>
	 * <code>Note:</code> In case of IP platform JEPG call to
	 * {@link #isEventBooked(EventLocator)} results in query to OIG server for
	 * fetching the Event Duration, thus adding delay in loading the GUIDE
	 * screen. As this information is already available with JEPG, they can pass
	 * it as a parameter to this overridden function.
	 * </p>
	 *
	 * @param dvbEventLocator
	 *            -- The reference of the DVBEventLocator which needs to checked
	 *            for booking status.
	 * @param eventStartTime
	 *            -- The start time of the event in the UTC format (number of
	 *            seconds since 01-JAN-1970).
	 * @return The appropriate {@link BookingType} of the event. If the event is
	 *         not booked then it will return {@link BookingType#NONE}.
	 * @see BookingType
	 * @throws IllegalArgumentException
	 *             This exception will be thrown if the passed locator is
	 *             invalid or not a {@link DVBEventLocator} or
	 *             {@link IPEventLocator}
	 */
	public abstract int isEventBooked(EventLocator dvbEventLocator,
			int eventStartTime) throws IllegalArgumentException;

	/**
	 * Method to merge an explicitly booked event to series
	 *
	 * <p>
	 * When contentBookingOptions.getTargetType() has the value of
	 * {@link XTVManager#TARGET_TYPE_HOME_NETWORK_PVR} then application can
	 * register for
	 * {@link #registerXTVListener(XTVManager#XTV_NOTIFY_BOOKED_ON_HOME_NETWORK_MASK
	 * | XTVManager#XTV_NOTIFY_BOOKING_FAILED_ON_HOME_NETWORK_MASK,
	 * XTVEventListener)} and get notified on booking done.
	 * </p>
	 *
	 * @param xtvEventLocator
	 *            xtvEventLocator of the event to be merged to the series
	 *
	 * @throws BookingException
	 */
	public abstract void mergeXTVEventToSeries(XTVEventLocator xtvEventLocator)
			throws BookingException;

	/**
	 * Method to get xPUSH preview/purchase blocked status
	 *
	 * @return
	 *		<code>TRUE</code>
	 *			If purchase/preview is blocked
	 * 		 <code>FALSE</code>
 	 *			If purchase/preview is not blocked
	 */
	public abstract boolean isPushContentBlocked();

	/**
	 * Method to get messageID if xPUSH preview/purchase is blocked
	 *
	 * @return messageID
	 */
	public abstract byte getPushBlockedMessageID();

	/**
	 * Method to set the history information for Multi Offer
	 *
	 * @param PPVOffer
	 *            Offer info which is to be added
	 * @param Purchase
	 *            Purchase information
	 *
	 * @throws InvalidParameterException
	 * @throws BookingException
	 */
	public abstract void setOfferPPVHistoryInfo(PPVOffer offerInfo , Purchase purchaseInfo)
			throws InvalidParameterException,BookingException;

	/**
	 * Method to see is there any recording scheduled to happen within next X seconds.
	 *
	 * @param timeDuration
	 * 		Seconds that needs to be taken from the current time to see is there any
	 * 		event scheduled to happen in the given time window.
	 * @return
	 * 		is there any scheduled event record in the given time duration.
	 *
	 * @throws InvalidParameterException
	 * 		This exception is thrown if the given time is not valid.
	 * @throws BookingException
	 *		This exception is thrown if booking info couldn't be got.
	 */
	public abstract boolean isUserRecordingScheduled (int timeDuration)
			throws InvalidParameterException, BookingException;

	/**
	 * Method to convert an event from one type to another type. For example
	 * application can convert PUSH event to PDL event.
	 *
	 * <b>NOTE:</b> Currently, the conversion from XPUSH to PVOD is only
	 * supported. And in case of non connected scenario, toEventLocator
	 * passed will be null from Application.
	 *
	 * @param fromEventLocator
	 *            the source locator to convert.
	 * @param toEventLocator
	 *            the destination locator for conversion.
	 *            <code>toEventLocator</code> has to be passed as null,
	 *            in case of non connected.
	 * @param bookingType
	 *            the booking type of the converted event. @see BookingType
	 *
	 * @return DiskEvent
	 *            The disk event corresponding to the destination event.
	 *
	 * @throws IllegalArgumentException
	 *            This exception is thrown if invalid locator/booking type
	 *            passed is other than {@link BookingType#CONTENT_DOWNLOAD}.
	 * @throws InvalidLocatorException
	 *             Throws Invalid Locator Exception, If
	 *             <code>fromEventLocator</code> locator type is other
	 *             than {@link Locator#LOCATOR_TYPE_XTV_EVENT}
	 * @throws BookingException
	 *             This exception is thrown if convert fails.
	 */
	public abstract DiskEvent convertEvent(Locator fromEventLocator,
			Locator toEventLocator, int bookingType)
			throws InvalidLocatorException, BookingException,
			IllegalArgumentException;

	/**
	 * Method to get the <code>CancelOption</code> object using which
	 * application can set the Cancel options for an Event
	 *
	 * @return the {@link CancelOption} object.
	 */
	public abstract CancelOption getCancelOption();

	/**
	 * Method to get the <code>DiskStoreOption</code> object using which
	 * application can set the Disk Storage options for an Event
	 *
	 * @return the {@link DiskStoreOption} object.
	 */
	public abstract DiskStoreOption getDiskStoreOption();
}
