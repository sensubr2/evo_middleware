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
 *  Task/Module Name    :  com.nds.core.epg.si									*
 *  File Name           :  XTVManagerImpl.java                               	*
 *  Author              :  Ramaraj Bijur                                       	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with various SI module	          	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.2.1.1  $$Author:   dipankard  $$Date:   Jun 04 2007 23:15:36  $ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.core.epg.xtvsi;

import java.util.Vector;
import com.nds.core.FeatureNotSupportedException;
import com.nds.epg.si.event.GroupContent;
import com.nds.core.content.Content;
import com.nds.core.content.ContentSourceType;
import com.nds.core.epg.si.event.DVBEventImpl;
import com.nds.core.epg.si.event.GroupContentImpl;
import com.nds.core.util.AbstractListener;
import com.nds.core.util.AbstractListenerUtil;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.appbase.JNI;
import com.nds.epg.appbase.Locator;
import com.nds.epg.appbase.SortType;
import com.nds.epg.si.event.Event;
import com.nds.epg.si.event.EventFilter;
import com.nds.epg.si.event.EventList;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.si.offer.PPVOffer;
import com.nds.epg.si.service.ServiceLocator;
import com.nds.epg.videoguard.Purchase;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.BookingOptions;
import com.nds.epg.xtvsi.BookingPriority;
import com.nds.epg.xtvsi.BookingType;
import com.nds.epg.xtvsi.DiskEvent;
//[FEATURE_HEADEND_PURCHASE_HISTORY_START]//
import com.nds.epg.xtvsi.HEPHistoryInfoFilter;
//[FEATURE_HEADEND_PURCHASE_HISTORY_END]//
import com.nds.epg.xtvsi.CancelOption;
import com.nds.epg.xtvsi.DiskStoreOption;
import com.nds.epg.xtvsi.HistoryException;
import com.nds.epg.xtvsi.HistoryInfoFilter;
import com.nds.epg.xtvsi.HistoryInfoList;
import com.nds.epg.xtvsi.IPEvent;
import com.nds.epg.xtvsi.ManualRecordFrequency;
import com.nds.epg.xtvsi.PurchaseHistoryEvent;
import com.nds.epg.xtvsi.PurchaseHistoryListener;
import com.nds.epg.xtvsi.PurchaseHistoryStatus;
import com.nds.epg.xtvsi.RecordListener;
import com.nds.epg.xtvsi.ReminderListener;
import com.nds.epg.xtvsi.XTVCollectionFilter;
import com.nds.epg.xtvsi.XTVCollectionInfo;
import com.nds.epg.xtvsi.XTVCollectionInfoList;
import com.nds.epg.xtvsi.XTVEventListener;
import com.nds.epg.xtvsi.XTVEventLocator;
import com.nds.epg.xtvsi.XTVEventNotificationType;
import com.nds.epg.xtvsi.XTVManager;
import com.nds.epg.xtvsi.GroupEventCancelNotificationListener;
import com.nds.core.epg.appbase.LocatorImpl;
import com.nds.core.epg.si.event.DVBEventLocatorImpl;
import com.nds.epg.xtvsi.GroupCancelNotificationEvent;

/**
 * <p>
 * <code>XTVManagerImpl</code> is the Mangerial implementation class for the SI
 * information stored in the PVR database(HDD).
 * </p>
 *
 * @see XTVManager <code>XTVManager</code> for more information.
 */
public class XTVManagerImpl extends XTVManager {

    /**
     * None Mask.
     */
    private static final int XTV_NOTIFY_MASK_NONE = 0X0000;

    /**
     * Native callback listener handler for xtv event notification.
     */
    private XTVEventStatusListenerHandler xtvEventStatusListenerHandler = null;

    private XTVEventReminderListenerHandler xtvEventReminderListenerHandler = null;

    private XTVEventRecordListenerHandler xtvEventRecordListenerHandler = null;

//[FEATURE_HEADEND_PURCHASE_HISTORY_START]//
    private PurchaseHistoryEventHandler purchaseHistoryEventHandler = null;
//[FEATURE_HEADEND_PURCHASE_HISTORY_END]//

    private GroupEventCancelListenerHandler groupEventCancelListenerHandler = null;

    /* This member variables are storing the current booking session information */
    private int bookingState = 0;
    private int bookingType = BookingType.SCHEDULER_RECORD;
    private int originalBookingType = 0;

    public static final boolean featureEnabled = true;

    public DiskEvent convertEvent(final Locator fromEventLocator,
            final Locator toEventLocator, final int bookingType)
            throws BookingException, InvalidLocatorException,
            IllegalArgumentException {
        if (fromEventLocator == null) {
            throw new IllegalArgumentException();
        }

        if (fromEventLocator.getType() != Locator.LOCATOR_TYPE_XTV_EVENT) {
            throw new InvalidLocatorException(0, "Invalid Locator Type.");
        }

        if ((toEventLocator != null)
                && (toEventLocator.getType() != Locator.LOCATOR_TYPE_IP_EVENT)) {
            throw new IllegalArgumentException();
        }

        if (BookingType.CONTENT_DOWNLOAD != bookingType) {
            throw new IllegalArgumentException();
        }

        final XTVEventLocator convertedLocator = new XTVEventLocatorImpl();

        final int ret = natConvertEvent((EventLocator) fromEventLocator,
                (EventLocator) toEventLocator, bookingType, convertedLocator);
        if (ret <= JNI.ERROR) {
            throwBookingExceptionFromReturnStatus(ret);
        }

        final DiskEvent event = new PDLEventImpl(convertedLocator);

        return event;
    }

    /**
     * Default constructor of the XTV SI Manager Implementation class.
     */
    public XTVManagerImpl() {
        xtvEventStatusListenerHandler = new XTVEventStatusListenerHandler();
        xtvEventReminderListenerHandler = new XTVEventReminderListenerHandler();
        xtvEventRecordListenerHandler = new XTVEventRecordListenerHandler();
//[FEATURE_HEADEND_PURCHASE_HISTORY_START]//
        purchaseHistoryEventHandler = new PurchaseHistoryEventHandler();
//[FEATURE_HEADEND_PURCHASE_HISTORY_END]//
        groupEventCancelListenerHandler = new GroupEventCancelListenerHandler();
    }

    /**
     * @see XTVManager <code>XTVManager</code> for more information.
     */
    public void registerXTVListener(final int xtvNotificatioGroupMask,
            final XTVEventListener listener) throws InvalidParameterException {
        xtvEventStatusListenerHandler.registerEventStatusListener(
                xtvNotificatioGroupMask, null, listener);
    }

    /**
     * @see XTVManager <code>XTVManager</code> for more information.
     */
    public void deRegisterXTVListener(final int xtvNotificatioGroupMask,
            final XTVEventListener listener) throws InvalidParameterException {
        xtvEventStatusListenerHandler.deRegisterEventStatusListener(
                xtvNotificatioGroupMask, null, listener);
    }

    /**
     * @see XTVManager <code>XTVManager</code> for more information.
     */
    public void registerReminderListener(final ReminderListener listener)
            throws InvalidParameterException {
        xtvEventReminderListenerHandler.registerReminderListener(listener);
    }

    /**
     * @see XTVManager <code>XTVManager</code> for more information.
     */
    public void deRegisterReminderListener(final ReminderListener listener)
            throws InvalidParameterException {
        xtvEventReminderListenerHandler.deRegisterReminderListener(listener);
    }

    public void registerRecordListener(final RecordListener listener)
            throws InvalidParameterException {
        xtvEventRecordListenerHandler.registerRecordListener(listener);
    }

    /**
     * @see XTVSIManager <code>XTVSIManager</code> for more information.
     */
    public void deRegisterRecordListener(final RecordListener listener)
            throws InvalidParameterException {
        xtvEventRecordListenerHandler.deRegisterRecordListener(listener);

    }

    /**
     * @see XTVManager <code>XTVManager</code> for more information.
     */
    public void monitorEventListener(final EventLocator eventLocator,
            final XTVEventListener listener) throws InvalidParameterException {
        xtvEventStatusListenerHandler.registerEventStatusListener(
                XTV_NOTIFY_MASK_NONE, eventLocator, listener);

    }

    /**
     * @see XTVManager <code>XTVManager</code> for more information.
     */
    public void clearEventListener(final EventLocator eventLocator,
            final XTVEventListener listener) throws InvalidParameterException {
        xtvEventStatusListenerHandler.registerEventStatusListener(
                XTV_NOTIFY_MASK_NONE, eventLocator, listener);

    }

    /**
     * @see XTVManager <code>XTVManager</code> for more information.
     */
    public EventLocator addEventBooking(final Content contentToBeBooked,
            final BookingOptions contentBookingOptions)
            throws InvalidParameterException, BookingException {
        int ret = JNI.ERROR;
        int locType = 0;
        Locator locator = null;
        Integer previousBookingType = null;

        if ((contentToBeBooked == null) || (contentBookingOptions == null)) {
            throw new InvalidParameterException(0, " Null Parameter");
        }

        if (contentToBeBooked.getSource() == ContentSourceType.TYPE_GROUP) {
            if (contentToBeBooked instanceof GroupContentImpl) {
                locator = ((GroupContent) contentToBeBooked).getLocator();
            }
        } else {
            locator = ((Event) contentToBeBooked).getEventLocator();
        }

        if (locator == null) {
            throw new InvalidParameterException(0, " Null Parameter");
        } else {
            locType = locator.getType();
        }

        XTVEventLocatorImpl bookedEventLoc = new XTVEventLocatorImpl();

        if (contentBookingOptions.getBookingType() == BookingType.SERIES_RECORD) {
            if (contentBookingOptions.getpriority() != BookingPriority.COLLECTION_EVENT_MIN
                    || contentBookingOptions.getpriority() != BookingPriority.COLLECTION_EVENT_MAX) {
                contentBookingOptions
                        .setpriority(BookingPriority.COLLECTION_EVENT_MIN);
            }
        }

        if (contentBookingOptions.getBookingType() != BookingType.BOOK_FOR_HISTORY) {
            previousBookingType = new Integer(BookingType.NONE);
            /*currently BOOK_FOR_HISTORY not supported for XTV/DVB Events*/
            switch(locType){
                case Locator.LOCATOR_TYPE_DVB_EVENT    :
                case Locator.LOCATOR_TYPE_DVB_TS_EVENT :
                case Locator.LOCATOR_TYPE_XTV_EVENT    :
                ret = natBookEvent((DVBEventImpl) contentToBeBooked,
                        contentBookingOptions, bookedEventLoc, previousBookingType);
                     break;
                case Locator.LOCATOR_TYPE_IP_EVENT :
                ret = natBookIPEvent((Event) contentToBeBooked,
                        contentBookingOptions, bookedEventLoc);
                     break;
                default:
                    throw new BookingException(BookingException.BOOKING_FAILED);
            }
            /*
             * Updating the current booking session info which will be used in
             * commit
             */
            bookingType = contentBookingOptions.getBookingType();
            bookingState = ret;
            originalBookingType = previousBookingType.intValue();
        } else if ((locType == Locator.LOCATOR_TYPE_IP_EVENT)
                || (locType == Locator.LOCATOR_TYPE_GROUP_CONTENT)){
            /* Book for History. Right now this case is supported for VOD*/
            ret = natSetPPVHistoryInfo(locType, contentToBeBooked,
                    contentBookingOptions.getPPVData(), contentBookingOptions.getOfferType());
        }
        throwBookingExceptionFromReturnStatus(ret);

        return bookedEventLoc;
    }

    public EventLocator addManualBooking(final ServiceLocator serviceLocator,
            final BookingOptions bookingOptions) throws InvalidParameterException,
            BookingException {
        XTVEventLocatorImpl bookedEventLoc = null;
        int ret = JNI.ERROR;
        if ((serviceLocator == null) || (bookingOptions == null)) {
            throw new InvalidParameterException(0, "Null Parameter");
        }

        bookedEventLoc = new XTVEventLocatorImpl();
        if ((serviceLocator.getType() == Locator.LOCATOR_TYPE_DVB_SERVICE)
                && (bookingOptions.getBookingType() == BookingType.MANUAL_RECORD)
                && (((BookingOptionsImpl) bookingOptions)
                        .getManualRecordFrequency() == ManualRecordFrequency.ONCE)) {
            ret = natBookOnceManualRecord(serviceLocator, bookingOptions,
                    bookedEventLoc);
            /*
             * Updating the current booking session info which will be used in
             * commit
             */
            bookingType = bookingOptions.getBookingType();
            bookingState = ret;
        }
        throwBookingExceptionFromReturnStatus(ret);

        return bookedEventLoc;
    }

    public XTVCollectionInfo addManualRecurrenceBooking(
            final ServiceLocator serviceLocator, final BookingOptions bookingOptions)
            throws InvalidParameterException, BookingException {
        int ret = JNI.ERROR;
        XTVCollectionInfoImpl xtvcollectionInfo = null;
        if ((serviceLocator == null) || (bookingOptions == null)) {
            throw new InvalidParameterException(0, "Null Parameter");
        }

        xtvcollectionInfo = new XTVCollectionInfoImpl();
        if ((serviceLocator.getType() == Locator.LOCATOR_TYPE_DVB_SERVICE)
                && (bookingOptions.getBookingType() == BookingType.MANUAL_RECORD)
                && (((BookingOptionsImpl) bookingOptions)
                        .getManualRecordFrequency() >= ManualRecordFrequency.WEEKLY)
                && (((BookingOptionsImpl) bookingOptions)
                        .getManualRecordFrequency() <= ManualRecordFrequency.SELECT_DAYS)) {
            ret = natBookRecurranceManualRecord(serviceLocator, bookingOptions,
                    xtvcollectionInfo);
        }
        throwBookingExceptionFromReturnStatus(ret);
        return xtvcollectionInfo;
    }

    public XTVCollectionInfo addPrimeTimeBooking(
            ServiceLocator serviceLocator, BookingOptions bookingOptions)
            throws IllegalArgumentException, BookingException {
        int ret = JNI.ERROR;
        XTVCollectionInfoImpl xtvcollectionInfo = null;
        if ((serviceLocator == null) || (bookingOptions == null)) {
            throw new IllegalArgumentException();
        }

        if ((serviceLocator.getType() == Locator.LOCATOR_TYPE_DVB_SERVICE)
                && (bookingOptions.getBookingType() == BookingType.PRIME_TIME)) {
            xtvcollectionInfo = new XTVCollectionInfoImpl();
            ret = natBookPrimeTimeRecording(serviceLocator, bookingOptions,
                    xtvcollectionInfo);
        }
        throwBookingExceptionFromReturnStatus(ret);
        return xtvcollectionInfo;
    }

    private void throwBookingExceptionFromReturnStatus(final int ret)
            throws BookingException {
        switch (ret) {
        case JNI.ERROR:
            throw new BookingException(BookingException.BOOKING_FAILED);

        case BookingNativeErrorCode.ALREADY_BOOKED:
            throw new BookingException(BookingException.ALREADY_BOOKED);

        case BookingNativeErrorCode.EXCEEDS_MAXIMUM_BOOKING:
            throw new BookingException(BookingException.EXCEEDS_MAX_BOOKINGS);

        case BookingNativeErrorCode.EXCEEDS_MAXIMUM_COLLECTION_BOOKING:
            throw new BookingException(
                    BookingException.EXCEEDS_MAX_COLLECTION_BOOKINGS);

        case BookingNativeErrorCode.SYSTEM_TIME_NOT_AVAILABLE:
            throw new BookingException(
                    BookingException.SYSTEM_TIME_NOT_AVAILABLE);

        case BookingNativeErrorCode.XTV_NOT_SUPPORTED:
            throw new BookingException(BookingException.XTV_NOT_SUPPORTED);

        case BookingNativeErrorCode.CARD_NOT_INSERTED:
            throw new BookingException(BookingException.CARD_NOT_INSERTED);

        case BookingNativeErrorCode.CARD_NOT_PAIRED:
            throw new BookingException(BookingException.CARD_NOT_PAIRED);

        case BookingNativeErrorCode.BOOKING_SERVER_NOT_PRESENT:
            throw new BookingException(BookingException.BOOKING_SERVER_NOT_PRESENT);

        default:
            break;
        }
    }

    /**
     * Method to temporary add an RB recording event to XTV database.
     *
     * @param xtvEventLocator
     * @throws InvalidParameterException
     * @throws BookingException
     */
    public EventLocator saveRBRecordinging(final EventLocator xtvEventLocator)
            throws InvalidParameterException, BookingException {
        int ret = JNI.ERROR;
        XTVEventLocatorImpl bookedEventLoc = null;

        if ((xtvEventLocator == null)
                || (xtvEventLocator.getType() != Locator.LOCATOR_TYPE_XTV_EVENT)) {
            throw new InvalidParameterException(0, "Invalid Parameter");
        }

        bookedEventLoc = new XTVEventLocatorImpl();
        ret = natSaveRBRecordingEvent(xtvEventLocator, bookedEventLoc);

        throwBookingExceptionFromReturnStatus(ret);

        return bookedEventLoc;
    }

    /**
     * @see XTVManager <code>XTVManager</code> for more information.
     */
    public void commitEventBooking(final EventLocator bookedXtvEventLoc,
            final int bookingCommitOption) throws InvalidParameterException,
            BookingException {
        int ret = JNI.ERROR;

        if ((bookedXtvEventLoc == null)
                || (bookedXtvEventLoc.getType() != Locator.LOCATOR_TYPE_XTV_EVENT)) {

            throw new InvalidParameterException(0, "Invalid Parameter");
        }

        ret = natCommitBookedXTVEvent(bookedXtvEventLoc, bookingCommitOption,
                bookingType, bookingState, originalBookingType);
        /*
         * Clear the current booking session info
         */
        bookingState = 0;
        originalBookingType = BookingType.NONE;

        if (ret == JNI.ERROR) {
            throw new BookingException(BookingException.BOOKING_FAILED,
                    "Commit of Booking is Failed");
        }
    }

    /**
     * @see XTVManager <code>XTVManager</code> for more information.
     */
    public EventList getXTVEventList(final EventFilter eventFilter, final int sortType)
            throws InvalidParameterException, BookingException {
        XTVEventListImpl xtvEventList = null;
        xtvEventList = new XTVEventListImpl(eventFilter, sortType);
        return xtvEventList;
    }

    /**
     * Gets HistoryInfolist with the given HistoryInfo filter & sort type. Used
     * for the get the HistoryInfo from NVRAM for PPV events.
     *
     * @param HistoryInfoFilter
     *            takes HistoryInfoFilter object
     *            com.nds.epg.xtvsi.HistoryInfoFilter
     * @param sortType
     *            takes the values of com.nds.epg.xtvsi.XTVSortType At present
     *            SortType.EVENT_PURCHASE_DATE is supported.
     *
     * @return HistoryInfo List corresponding to given filter.
     *
     * @throws BookingException
     *             if LIST CREATION FAILED
     * @throws InvalidParameterException
     *             If Invalid HsitoryInfoFilter
     */
    public HistoryInfoList getHistoryInfoList(final HistoryInfoFilter filter,
            final int sortType) throws InvalidParameterException, BookingException {

        if(filter == null){
            throw new InvalidParameterException(0, "Invalid filter");
        }
        else if((sortType != SortType.EVENT_PURCHASE_DATE) && (sortType != SortType.EVENT_PURCHASE_DATE_REVERSE)){
        throw new InvalidParameterException(0,
                    "wrong Sort Type for History Info List");
        } else {
            return new HistoryInfoListImpl(filter, sortType);
        }
    }

    /**
     * @see XTVManager#getXTVCollectionInfoList() <code>XTVManager</code> for
     *      more information.
     */
    public XTVCollectionInfoList getXTVCollectionInfoList(final int collectionType)
            throws BookingException {
        // By default sortType should be of type name
        final int sortType = XTVCollectionInfo.COLLECTION_SORT_TYPE_NAME;
        final XTVCollectionFilter filter = XTVCollectionFilter
                .getXTVCollectionFilter();
        filter.setCollectionType(collectionType);
        filter.setSortType(sortType);
        return new XTVCollectionInfoListImpl(filter);
    }

    /**
     * @see XTVManager#getXTVCollectionInfoList() <code>XTVManager</code> for
     *      more information.
     */
    public XTVCollectionInfoList getXTVCollectionInfoList(final int collectionType,
            final int sortType) throws BookingException, InvalidParameterException {
        if ((sortType < XTVCollectionInfo.COLLECTION_SORT_TYPE_PRIORITY)
                || (sortType > XTVCollectionInfo.COLLECTION_SORT_TYPE_BOOKING_TIME)) {
            throw new InvalidParameterException(0,
                    "Wrong Sort Type for Collection Info List");
        }
        final XTVCollectionFilter filter = XTVCollectionFilter
                .getXTVCollectionFilter();
        filter.setCollectionType(collectionType);
        filter.setSortType(sortType);
        return new XTVCollectionInfoListImpl(filter);
    }

    /* Method to get the XTVCollectionInfoList */
    public XTVCollectionInfoList getXTVCollectionInfoList(
            final XTVCollectionFilter filter) throws BookingException,
            IllegalArgumentException {
        if ((filter == null)
                || (filter.getCollectionType() == XTVCollectionInfo.COLLECTION_TYPE_UNKNOWN)) {
            throw new IllegalArgumentException();
        }
        return new XTVCollectionInfoListImpl(filter);
    }

    /**
     * @see XTVManager#isInSeries(EventLocator) <code>XTVManager </code> for
     *      more information.
     */
    public XTVCollectionInfo getXTVCollectionInfo(final EventLocator eventLocator)
            throws BookingException {
        /* this method is only called for collection type series */
        final XTVCollectionInfoImpl xtvcollectionInfo = new XTVCollectionInfoImpl(
                XTVCollectionInfo.COLLECTION_TYPE_SERIES);
        if (natCheckIsInCollection(eventLocator, xtvcollectionInfo) == JNI.ERROR) {
            throw new BookingException(
                    BookingException.EVENT_NOT_FOUND_IN_COLLECTION);
        }
        return xtvcollectionInfo;
    }

    /**
     * @see XTVManager#isInSeries(EventLocator) <code>XTVManager </code> for
     *      more information.
     */
    public XTVCollectionInfo getXTVCollectionInfo(final EventLocator eventLocator,
            final int collectionType) throws BookingException {
        final XTVCollectionInfoImpl xtvcollectionInfo = new XTVCollectionInfoImpl(
                collectionType);
        if (natCheckIsInCollection(eventLocator, xtvcollectionInfo) == JNI.ERROR) {
            throw new BookingException(
                    BookingException.EVENT_NOT_FOUND_IN_COLLECTION);
        }
        return xtvcollectionInfo;
    }

    /*
     * (non-Javadoc)
     * @see com.nds.epg.xtvsi.XTVManager#getXTVCollectionInfo(com.nds.epg.appbase.Locator, int)
     */
    public XTVCollectionInfo getXTVCollectionInfo(final Locator locator,
            final int collectionType) throws BookingException {
        if (locator == null) {
            throw new IllegalArgumentException();
        }
        final XTVCollectionInfoImpl xtvcollectionInfo = new XTVCollectionInfoImpl(
                collectionType);

        if (natCheckIsInCollection(locator, xtvcollectionInfo) == JNI.ERROR) {
            throw new BookingException(
                    BookingException.EVENT_NOT_FOUND_IN_COLLECTION);
        }
        return xtvcollectionInfo;
    }

    /**
     * @see XTVManager <code>XTVManager</code> for more information.
     */
    public Event getXTVEvent(final EventLocator eventLocator)
            throws InvalidLocatorException, BookingException {
        Event event;

//[FEATURE_IP_PDL_START]//
        if (natIsDownloadEvent(eventLocator) == true) {
            event = new PDLEventImpl(eventLocator);
        } else
//[FEATURE_IP_PDL_END]//
        {
            event = new XTVEventImpl(eventLocator);
        }
        return event;
    }

    public IPEvent getIPEvent(final int ipEventCatID, final int ipEventProgID) {

        return new IPEventImpl(ipEventCatID, ipEventProgID);
    }

    /**
     * @see XTVManager <code>XTVManager</code> for more information.
     */
    public void cancelXTVEvent(final EventLocator xtvEventLocator,
            final int xtvEventCancelOption) throws InvalidParameterException,
            BookingException {
        int ret = JNI.ERROR;
        if ((xtvEventLocator == null)
                || (xtvEventLocator.getType() != Locator.LOCATOR_TYPE_XTV_EVENT)) {
            throw new InvalidParameterException(0,
                    "Invalid parameter cancel option");
        }
        CancelOption option = new CancelOptionImpl();
        option.setDeleteType(xtvEventCancelOption);

        ret = natCancelXTVEvent(xtvEventLocator, option);
        if (ret == JNI.ERROR) {
            throw new BookingException(BookingException.CANCEL_FAILED);
        } else if (ret == BookingNativeErrorCode.BOOKING_SERVER_NOT_PRESENT) {
            throw new BookingException(BookingException.BOOKING_SERVER_NOT_PRESENT);
        }
    }

    public void cancelXTVEvent(final EventLocator xtvEventLocator,
            final CancelOption option) throws BookingException {
        int ret = JNI.ERROR;
        if ((xtvEventLocator == null)
                || (xtvEventLocator.getType() != Locator.LOCATOR_TYPE_XTV_EVENT)
                || (option == null)) {
            throw new IllegalArgumentException();
        }
        ret = natCancelXTVEvent(xtvEventLocator, option);
        if (ret == JNI.ERROR) {
            throw new BookingException(BookingException.CANCEL_FAILED);
        } else if (ret == BookingNativeErrorCode.BOOKING_SERVER_NOT_PRESENT) {
            throw new BookingException(BookingException.BOOKING_SERVER_NOT_PRESENT);
        }
    }

    /*
     * (non-Javadoc)
     *
     * @see com.nds.epg.xtvsi.XTVManager#cancelGroupEvent()
     */
    public void cancelGroupEvent(final Locator locator,
            final CancelOption cancelOption,
            final GroupEventCancelNotificationListener listener)
            throws IllegalArgumentException, BookingException
    {
        int ret = JNI.ERROR;

        if ((null == locator)
                || (null == cancelOption)
                || (null == listener)
                || (locator.getType() != Locator.LOCATOR_TYPE_GROUP_CONTENT)
                || ((cancelOption.getDeleteType() < CancelOption.DELETE_ALL_EPISODES) || (cancelOption
                        .getDeleteType() > CancelOption.DELETE_ALL_EPISODES_RETAIN_RECORDED_AND_SIGNUP))) {
            throw new IllegalArgumentException();
        }
        groupEventCancelListenerHandler.registerGroupEventCancelListener(listener);
        ret = natCancelGroupEvent(locator, cancelOption);

        if (ret == JNI.ERROR) {
            throw new BookingException(BookingException.CANCEL_FAILED);
        } else if (ret == BookingNativeErrorCode.BOOKING_SERVER_NOT_PRESENT) {
            throw new BookingException(BookingException.BOOKING_SERVER_NOT_PRESENT);
        }
    }

    public void setDiskStoreTypeForGroup(final Locator locator,
            final int preference, final DiskStoreOption diskStoreOption)
            throws BookingException
    {
            int ret = JNI.ERROR;

        if ((null == locator) || (diskStoreOption == null)
                || (locator.getType() != Locator.LOCATOR_TYPE_GROUP_CONTENT)) {
                throw new IllegalArgumentException();
            }

            ret = natSetDiskStoreTypeForGroup(locator, preference, diskStoreOption);

            if (JNI.ERROR == ret){
                throw new BookingException(BookingException.UNABLE_TO_SET_COLLECTION_PROPERTY);
            }

    }

    /*
     * (non-Javadoc)
     *
     * @see com.nds.epg.xtvsi.XTVManager#getCancelOption()
     */
    public CancelOption getCancelOption() {
        return new CancelOptionImpl();
    }

    public DiskStoreOption getDiskStoreOption(){
        return new DiskStoreOptionImpl();
    }

    public int isEventBooked(final EventLocator dvbEventLocator)
            throws InvalidParameterException {
        if ((dvbEventLocator != null)
                && (dvbEventLocator.getType() != Locator.LOCATOR_TYPE_DVB_EVENT)
                && (dvbEventLocator.getType() != Locator.LOCATOR_TYPE_IP_EVENT)) {
            throw new InvalidParameterException(0, "Invalid locator");
        }
        return natIsEventBooked(dvbEventLocator, 0);
    }

    public int isEventBooked(final EventLocator dvbEventLocator, final int eventStartTime)
            throws IllegalArgumentException {
        if (dvbEventLocator == null) {
            throw new IllegalArgumentException("Null locator");
        } else if ((dvbEventLocator.getType() != Locator.LOCATOR_TYPE_DVB_EVENT)
                && (dvbEventLocator.getType() != Locator.LOCATOR_TYPE_IP_EVENT)) {
            throw new IllegalArgumentException("Invalid locator");
        }
        return natIsEventBooked(dvbEventLocator, eventStartTime);
    }

    public void mergeXTVEventToSeries(final XTVEventLocator xtvEventLocator)
            throws BookingException {
        if (xtvEventLocator != null
                && xtvEventLocator.getType() == Locator.LOCATOR_TYPE_XTV_EVENT) {
            final int ret = natMergeXTVEventToSeries((XTVEventLocatorImpl) xtvEventLocator);
            switch (ret) {
            case JNI.ERROR:
                throw new BookingException(
                        BookingException.UNABLE_TO_MEARGE_EVENT_WITH_COLLECTION);

            case BookingNativeErrorCode.EXCEEDS_MAXIMUM_COLLECTION_BOOKING:
                throw new BookingException(
                        BookingException.EXCEEDS_MAX_COLLECTION_BOOKINGS);

            case BookingNativeErrorCode.BOOKING_SERVER_NOT_PRESENT:
                throw new BookingException(
                        BookingException.BOOKING_SERVER_NOT_PRESENT);

            default:
                break;

            }
        } else {
            throw new BookingException(BookingException.INVALID_PARAMETER);
        }
    }

    public boolean isDownloadEvent(final EventLocator xtvEventLocator) {
        boolean downloadEvent = false;
//[FEATURE_IP_PDL_START]//
        if (natIsDownloadEvent(xtvEventLocator) == true) {
            downloadEvent = true;
        }
//[FEATURE_IP_PDL_END]//
        return downloadEvent;
    }

    /**
     * @see XTVManager <code>XTVManager</code> for more information.
     */
    public boolean isPushContentBlocked() {
//[FEATURE_XPUSH_START]//
        if (featureEnabled) {
            return natIsPushContentBlocked();
        } else
//[FEATURE_XPUSH_END]//
        {
            throw new FeatureNotSupportedException(
                    FeatureNotSupportedException.FEATURE_XPUSH);
        }
    }

    /**
     * @see XTVManager <code>XTVManager</code> for more information.
     */
    public byte getPushBlockedMessageID() {
//[FEATURE_XPUSH_START]//
        if (featureEnabled) {
            return natGetPushBlockedMessageID();
        } else
//[FEATURE_XPUSH_END]//
        {
            throw new FeatureNotSupportedException(
                    FeatureNotSupportedException.FEATURE_XPUSH);
        }
    }

    public void setOfferPPVHistoryInfo(final PPVOffer offerInfo, final Purchase purchaseInfo)
            throws InvalidParameterException, BookingException {

        if ((offerInfo == null) || (purchaseInfo == null)) {
            throw new InvalidParameterException(0, "Null Parameter");
        }

        final IPEvent event = new IPEventImpl(0, offerInfo.getOfferId());
        final int locType = event.getEventLocator().getType();

        event.setEventName(offerInfo.getOfferName());
        /* hack-sk */

        final int ret = natSetPPVHistoryInfo(locType ,event, purchaseInfo, BookingOptions.PURCHASED_OFFER_TYPE_NONE);
        throwBookingExceptionFromReturnStatus(ret);
    }

    /**
     * @see XTVManager <code>XTVManager</code> for more information.
     */
    public boolean isUserRecordingScheduled(final int timeDuration)
            throws InvalidParameterException, BookingException {
        boolean recordingScheduled = false;
        if (timeDuration < 0) {
            throw new InvalidParameterException(0, "invalid parameter");
        }
        final int ret = natIsUserRecordingScheduled(timeDuration);
        if (ret <= JNI.ERROR) {
            throwBookingExceptionFromReturnStatus(ret);
        }
        recordingScheduled = (ret == 1);
        return recordingScheduled;
    }

    public int requestHistory(final HistoryInfoFilter filter) throws HistoryException {
        //[FEATURE_HEADEND_PURCHASE_HISTORY_START]//
        if (FeatureNotSupportedException.featureEnabled)
        {
            if (filter == null) {
                throw new NullPointerException();
            }

            /* Supported history only HEP. So expecting HEPHistoryInfoFilter */
            if (filter instanceof HEPHistoryInfoFilter == false) {
                throw new IllegalArgumentException();
            }

            final Integer handle = new Integer(0);
            final int ret = natRequestHistory(filter, handle);
            if (ret == JNI.ERROR) {
                throw new HistoryException();
            }

            return handle.intValue();
        }
        else
        //[FEATURE_HEADEND_PURCHASE_HISTORY_END]//
        {
            throw new FeatureNotSupportedException(
                    FeatureNotSupportedException.FEATURE_HEADEND_PURCHASE_HISTORY);
        }
    }

    public void addPurchaseHistoryListener(final PurchaseHistoryListener listener) {
        //[FEATURE_HEADEND_PURCHASE_HISTORY_START]//
        if (FeatureNotSupportedException.featureEnabled)
        {
            if (listener == null) {
                throw new NullPointerException();
            }
            purchaseHistoryEventHandler.addPurchaseHistoryListener(listener);
        }
        else
        //[FEATURE_HEADEND_PURCHASE_HISTORY_END]//
        {
            throw new FeatureNotSupportedException(
                    FeatureNotSupportedException.FEATURE_HEADEND_PURCHASE_HISTORY);
        }
    }

    public void removePurchaseHistoryListener(final PurchaseHistoryListener listener) {
        //[FEATURE_HEADEND_PURCHASE_HISTORY_START]//
        if (FeatureNotSupportedException.featureEnabled)
        {
            if (listener == null) {
                throw new NullPointerException();
            }
            purchaseHistoryEventHandler.removePurchaseHistoryListener(listener);
        }
        else
        //[FEATURE_HEADEND_PURCHASE_HISTORY_END]//
        {
            throw new FeatureNotSupportedException(
                FeatureNotSupportedException.FEATURE_HEADEND_PURCHASE_HISTORY);
        }
    }

    public void destroyHistoryResponse(final int historyHandle) throws HistoryException {
        //[FEATURE_HEADEND_PURCHASE_HISTORY_START]//
        if (FeatureNotSupportedException.featureEnabled)
        {
            final int ret = natDestroyHistoryResponse(historyHandle);
            if (ret == JNI.ERROR) {
                throw new HistoryException();
            }
        }
        else
        //[FEATURE_HEADEND_PURCHASE_HISTORY_END]//
        {
            throw new FeatureNotSupportedException(
                FeatureNotSupportedException.FEATURE_HEADEND_PURCHASE_HISTORY);
        }
    }


    /**
     * XTV Event monitoring listener class.
     */
    private class XTVEventStatusListener {

        private int xtvEventStatusNotifyMask = XTV_NOTIFY_MASK_NONE;

        private EventLocator xtvEventLocator = null;

        private XTVEventListener xtvEventListener = null;

        /**
         *
         * @param xtvNotificatioGroupMask
         * @param eventLocator
         * @param objListener
         */
        public XTVEventStatusListener(final int xtvNotificatioGroupMask,
                final EventLocator eventLocator, final XTVEventListener objListener) {
            xtvEventStatusNotifyMask = xtvNotificatioGroupMask;
            xtvEventLocator = eventLocator;
            xtvEventListener = objListener;
        }

    }

    private class XTVEventReminderListenerHandler {

        /**
         * XTV Event Reminder listener Vector.
         */
        private Vector notifyXtvEventReminderListenerList = null;

        public void XTVEventStatusEvent(final int xtvProgramId, final int reminderType) {
            int i = 0;
            ReminderListener listener = null;
            for (i = 0; i < notifyXtvEventReminderListenerList.size(); i++) {
                listener = (ReminderListener) notifyXtvEventReminderListenerList
                        .elementAt(i);
                if (listener != null) {
                    final XTVEventLocatorImpl evtLoc = new XTVEventLocatorImpl(
                            xtvProgramId);
                    listener.reminderNotification(evtLoc, reminderType);
                }
            }
        }

        /**
         * CallBack function for native XTV Event Reminder.
         */
        public XTVEventReminderListenerHandler() {
            notifyXtvEventReminderListenerList = new Vector(0, 5);
        }

        public void registerReminderListener(final ReminderListener listener)
                throws InvalidParameterException {
            if (listener == null) {
                throw new InvalidParameterException(0, "Invalid listner");
            }
            if (notifyXtvEventReminderListenerList.size() == 0) {
                natSetReminderListenerHandlerCallBack(xtvEventReminderListenerHandler);
            }
            if (notifyXtvEventReminderListenerList.contains(listener) == false) {
                notifyXtvEventReminderListenerList.addElement(listener);
            }
        }

        public void deRegisterReminderListener(final ReminderListener listener)
                throws InvalidParameterException {
            if (listener == null) {
                throw new InvalidParameterException(0, "Invalid listner");
            }
            notifyXtvEventReminderListenerList.removeElement(listener);
            if (notifyXtvEventReminderListenerList.size() == 0) {
                natSetReminderListenerHandlerCallBack(null);
            }
        }
    }

    private class XTVEventStatusListenerHandler {
        /**
         * XTV Event status listener Vector.
         */
        private Vector notifyXtvEventStatusListenerList = null;

        /**
         * XTV Event status listener native callback method.
         */
        public void XTVEventStatusNotify(final int eventType, final int xtvProgramId,
                final int propertyId) {
            int i = 0;
            int eventStatusNotifyMask = 0;
            XTVEventStatusListener listener = null;
            EventLocator evtLoc = null;

            if ((eventType == XTVEventNotificationType.BOOKED_ON_HOME_NETWORK) ||
                (eventType == XTVEventNotificationType.BOOKING_FAILED_ON_HOME_NETWORK)) {
                // Fill the source locator used for booking
                evtLoc = new DVBEventLocatorImpl();
                natGetBookingLocator(evtLoc, xtvProgramId);
            } else if ((eventType == XTVEventNotificationType.CANCELED_ON_HOME_NETWORK) ||
                (eventType == XTVEventNotificationType.CANCELLATION_FAILED_ON_HOME_NETWORK)) {
                evtLoc = new XTVEventLocatorImpl();
                natGetBookingLocator(evtLoc, xtvProgramId);
            } else {
                evtLoc = new XTVEventLocatorImpl(xtvProgramId);
            }

            eventStatusNotifyMask = getEventStatusNotifyMask(eventType);

            for (i = 0; i < notifyXtvEventStatusListenerList.size(); i++) {
                listener = (XTVEventStatusListener) (notifyXtvEventStatusListenerList
                        .elementAt(i));
                if (listener.xtvEventLocator == null) {
                    if ((listener.xtvEventStatusNotifyMask & eventStatusNotifyMask) != eventStatusNotifyMask) {
                        continue;
                    }

                } else if (((XTVEventLocator) (listener.xtvEventLocator))
                        .getXTVEventId() != xtvProgramId) {
                    continue;
                }
                listener.xtvEventListener.xtvEventNotification(evtLoc,
                        eventType, propertyId);
            }
        }

        /**
         * CallBack function for native XTV Event status change event.
         */
        public XTVEventStatusListenerHandler() {
            notifyXtvEventStatusListenerList = new Vector(0, 5);
        }

        /**
         *
         * @param xtvNotificatioGroupMask
         * @param eventLocator
         * @param listener
         * @throws InvalidParameterException
         */
        public void registerEventStatusListener(final int xtvNotificatioGroupMask,
                final EventLocator eventLocator, final XTVEventListener listener)
                throws InvalidParameterException {
            XTVEventStatusListener listenerObject = null;

            if (listener == null) {
                throw new InvalidParameterException(0, "Invalid ");
            }
            if (notifyXtvEventStatusListenerList.size() == 0) {
                natSetXTVEventStatusListenerHandlerCallBack(xtvEventStatusListenerHandler);
            }
            try {
                listenerObject = getListenerFromAppListener(listener);
                if (listenerObject == null) {
                    listenerObject = new XTVEventStatusListener(
                            xtvNotificatioGroupMask, eventLocator, listener);
                    notifyXtvEventStatusListenerList.addElement(listenerObject);
                } else if (listenerObject.xtvEventLocator == null) {
                    listenerObject.xtvEventStatusNotifyMask |= xtvNotificatioGroupMask;
                } else if (listenerObject.xtvEventLocator.equal(eventLocator) == false) {
                    listenerObject = new XTVEventStatusListener(
                            xtvNotificatioGroupMask, eventLocator, listener);
                    notifyXtvEventStatusListenerList.addElement(listenerObject);
                }
            } catch (InvalidLocatorException e) {
                throw new InvalidParameterException(0, "Invalid locator");
            }
        }

        /**
         *
         * @param xtvNotificatioGroupMask
         * @param eventLocator
         * @param listener
         */
        public void deRegisterEventStatusListener(final int xtvNotificatioGroupMask,
                final EventLocator eventLocator, final XTVEventListener listener)
                throws InvalidParameterException {
            if (listener == null) {
                throw new InvalidParameterException(0, "Invalid listner");
            }
            XTVEventStatusListener listenerObject = getListenerFromAppListener(listener);
            if (listenerObject != null) {
                if (listenerObject.xtvEventLocator != null) {
                    notifyXtvEventStatusListenerList
                            .removeElement(listenerObject);
                } else {
                    listenerObject.xtvEventStatusNotifyMask &= ~xtvNotificatioGroupMask;
                    if (listenerObject.xtvEventStatusNotifyMask == 0) {
                        notifyXtvEventStatusListenerList
                                .removeElement(listenerObject);
                    }
                }
            }

            if (notifyXtvEventStatusListenerList.size() == 0) {
                natSetXTVEventStatusListenerHandlerCallBack(null);
            }
        }

        int getEventStatusNotifyMask(final int eventType) {
            int mask = XTV_NOTIFY_ALL_MASK;
            switch (eventType) {
            case XTVEventNotificationType.BOOKED:
                mask = XTV_NOTIFY_BOOKED_MASK;
                break;
            case XTVEventNotificationType.CANCELED:
                mask = XTV_NOTIFY_CANCELED_MASK;
                break;
            case XTVEventNotificationType.UPDATED:
                mask = XTV_NOTIFY_UPDATED_MASK;
                break;
            case XTVEventNotificationType.BOOKED_ON_HOME_NETWORK:
                mask = XTV_NOTIFY_BOOKED_ON_HOME_NETWORK_MASK;
                break;
            case XTVEventNotificationType.BOOKING_FAILED_ON_HOME_NETWORK:
                mask = XTV_NOTIFY_BOOKING_FAILED_ON_HOME_NETWORK_MASK;
                break;
            case XTVEventNotificationType.CANCELED_ON_HOME_NETWORK:
                mask = XTV_NOTIFY_CANCELED_ON_HOME_NETWORK_MASK;
                break;
            case XTVEventNotificationType.CANCELLATION_FAILED_ON_HOME_NETWORK:
                mask = XTV_NOTIFY_CANCELLATION_FAILED_ON_HOME_NETWORK_MASK;
                break;
            default:
                break;
            }
            return mask;
        }

        /**
         *
         * @param listener
         * @return
         */
        private XTVEventStatusListener getListenerFromAppListener(
                final XTVEventListener listener) {
            XTVEventStatusListener listenerObject = null;
            for (int i = 0; i < notifyXtvEventStatusListenerList.size(); i++) {
                listenerObject = (XTVEventStatusListener) (notifyXtvEventStatusListenerList
                        .elementAt(i));
                if (listenerObject.xtvEventListener == listener) {
                    break;
                }
                listenerObject = null;
            }
            return listenerObject;
        }
    }

//[FEATURE_HEADEND_PURCHASE_HISTORY_START]//
    /* private internal class for purchase History notification */
    private class PurchaseHistoryEventHandler {
        /* Vector that maintains the notifications for Purchase History listener */
        private Vector purchaseHistoryListenerList = null;

        /* Variable that maintains the state of the handler */
        private int handlerState = AbstractListenerUtil.STATE_INACTIVE;

        /* call back method for the native layer */
        public void event(final int handle, final int status, final int reasonCode,
                final int numRecords, final int totalRecordCount, final boolean isFirstPage, final boolean isLastPage ) {
            final PurchaseHistoryEvent purchaseHistoryEvent = new PurchaseHistoryEventImpl(
                    handle, numRecords, totalRecordCount, isFirstPage, isLastPage);
            final PurchaseHistoryStatus requestStatus = new PurchaseHistoryStatusImpl(
                    status, reasonCode);

            handlerState = AbstractListenerUtil.STATE_ACTIVE;
            for (int i = 0; i < purchaseHistoryListenerList.size(); i++) {
                /* Notify the EPG only if the listener state is STATE_ALIVE */
                if (((AbstractListener) (purchaseHistoryListenerList
                        .elementAt(i))).getState() == AbstractListener.STATE_ALIVE) {
                    /*
                     * Notification to state that the stream state has been
                     * changed
                     */
                    ((PurchaseHistoryListener) ((AbstractListener) purchaseHistoryListenerList
                            .elementAt(i)).getListener()).notifyHistoryEvent(
                            requestStatus, purchaseHistoryEvent);
                }
            }
            if (handlerState == AbstractListenerUtil.STATE_DIRTY) {
                AbstractListenerUtil.synchronize(purchaseHistoryListenerList);
                if (purchaseHistoryListenerList.size() == 0) {
                    natSetPurchaseHistoryCallback(null);
                }
            }
            handlerState = AbstractListenerUtil.STATE_INACTIVE;
        }

        /* Default constructor */
        public PurchaseHistoryEventHandler() {
            purchaseHistoryListenerList = new Vector(0, 5);
        }

        /* Method to register the listener for handling purchase history notify */
        public void addPurchaseHistoryListener(final PurchaseHistoryListener listener) {
            AbstractListener abstractListenerObj = null;

            if (purchaseHistoryListenerList.contains(listener) == false) {
                if (purchaseHistoryListenerList.size() == 0) {
                    natSetPurchaseHistoryCallback(purchaseHistoryEventHandler);
                }
                if ((this.handlerState == AbstractListenerUtil.STATE_ACTIVE)
                        || (this.handlerState == AbstractListenerUtil.STATE_DIRTY)) {
                    /*
                     * If a listener is added in same notification callback
                     * contest mark the sate as STATE_TO_ADD
                     */
                    abstractListenerObj = new AbstractListener(listener,
                            AbstractListener.STATE_TO_ADD);
                    this.handlerState = AbstractListenerUtil.STATE_DIRTY;
                } else {
                    abstractListenerObj = new AbstractListener(listener,
                            AbstractListener.STATE_ALIVE);
                }

                if (null == (AbstractListenerUtil.getAbstractListener(
                        purchaseHistoryListenerList, listener))) {
                    purchaseHistoryListenerList.addElement(abstractListenerObj);
                }
            }
        }

        /*
         * Method to de-register the listener for handling purchase history
         * status notify.
         */
        public void removePurchaseHistoryListener(
                final PurchaseHistoryListener listener) {
            if (purchaseHistoryListenerList.size() > 0) {
                final AbstractListener obj = AbstractListenerUtil
                        .getAbstractListener(purchaseHistoryListenerList,
                                listener);
                if (obj != null) {
                    if ((this.handlerState == AbstractListenerUtil.STATE_ACTIVE)
                            || (this.handlerState == AbstractListenerUtil.STATE_DIRTY)) {
                        /*
                         * If a should not be removed in same notification
                         * callback contest. It will be removed only after the
                         * notification is over
                         */
                        obj.setState(AbstractListener.STATE_TO_REMOVE);
                        this.handlerState = AbstractListenerUtil.STATE_DIRTY;
                    } else {
                        /*
                         * remove listener object from the list of listeners
                         * registered
                         */
                        purchaseHistoryListenerList.removeElement(obj);
                    }
                }

                if (purchaseHistoryListenerList.size() == 0) {
                    natSetPurchaseHistoryCallback(null);
                }
            }
        }
    }
//[FEATURE_HEADEND_PURCHASE_HISTORY_END]//

    private class XTVEventRecordListenerHandler {
        /**
         * XTV Event Record listener Vector.
         */
        private Vector notifyXtvEventRecordListenerList = null;

        /**
         * Variable that maintains the state of the handler.
         */
        private int handlerState = AbstractListenerUtil.STATE_INACTIVE;


        public void XTVEventStatusEvent(final int xtvProgramId, final int recordType,final int recordReason) {
            handlerState = AbstractListenerUtil.STATE_ACTIVE;

            for (int i = 0; i < notifyXtvEventRecordListenerList.size(); i++) {
                // Notify the listeners only if the state is STATE_ALIVE
                if (((AbstractListener) (notifyXtvEventRecordListenerList
                        .elementAt(i))).getState() == AbstractListener.STATE_ALIVE) {

                    final XTVEventLocatorImpl evtLoc = new XTVEventLocatorImpl(
                        xtvProgramId);

                    // Notification to state that the record state has been
                    // changed
                    (((RecordListener) ((AbstractListener) (notifyXtvEventRecordListenerList
                           .elementAt(i))).getListener())).recordNotification(
                            evtLoc, recordType, recordReason);
                }
            }

            if (handlerState == AbstractListenerUtil.STATE_DIRTY) {

                AbstractListenerUtil.synchronize(notifyXtvEventRecordListenerList);

                if (notifyXtvEventRecordListenerList.size() == 0) {
                    natSetRecordListenerHandlerCallBack(null);
                }
            }

            handlerState = AbstractListenerUtil.STATE_INACTIVE;
        }

        /**
         * CallBack function for native XTV Event Record.
         */
        public XTVEventRecordListenerHandler() {
            notifyXtvEventRecordListenerList = new Vector(0, 5);
        }

        public void registerRecordListener(final RecordListener listener)
                throws InvalidParameterException {

            AbstractListener abstractListenerObj = null;

            if (listener == null) {
                throw new InvalidParameterException(0, "Invalid listener");
            }

            if (notifyXtvEventRecordListenerList.size() == 0) {
                natSetRecordListenerHandlerCallBack(xtvEventRecordListenerHandler);
            }

            if ((this.handlerState == AbstractListenerUtil.STATE_ACTIVE)
                || (this.handlerState == AbstractListenerUtil.STATE_DIRTY)) {
                // If a listener is added in same notification callback contest
                // mark the sate as STATE_TO_ADD
                abstractListenerObj = new AbstractListener(listener,
                    AbstractListener.STATE_TO_ADD);
                this.handlerState = AbstractListenerUtil.STATE_DIRTY;
            } else {
                abstractListenerObj = new AbstractListener(listener,
                    AbstractListener.STATE_ALIVE);
            }

            // add abstract listener object to the list of listeners registered
            if (null == (AbstractListenerUtil.getAbstractListener(
                notifyXtvEventRecordListenerList, listener))) {
                    notifyXtvEventRecordListenerList.addElement(abstractListenerObj);
            }
        }

        public void deRegisterRecordListener(final RecordListener listener)
                throws InvalidParameterException {
            if (listener == null) {
                throw new InvalidParameterException(0, "Invalid listner");
            }

            if (notifyXtvEventRecordListenerList.size() > 0) {

                final AbstractListener obj = AbstractListenerUtil
                        .getAbstractListener(notifyXtvEventRecordListenerList,
                        listener);
                if (obj != null) {
                    if ((this.handlerState == AbstractListenerUtil.STATE_ACTIVE)
                            || (this.handlerState == AbstractListenerUtil.STATE_DIRTY)) {
                        // If a should not be removed in same notification
                        // callback contest. It will be removed only after the
                        // notification is over
                        obj.setState(AbstractListener.STATE_TO_REMOVE);
                        this.handlerState = AbstractListenerUtil.STATE_DIRTY;
                    } else {
                        // remove listener object from the list of listeners
                        // registered
                        notifyXtvEventRecordListenerList.removeElement(obj);
                    }
                }

                if (notifyXtvEventRecordListenerList.size() == 0) {
                    natSetRecordListenerHandlerCallBack(null);
                }
            }
        }
    }

    private class GroupEventCancelListenerHandler {
        /**
         * Group Event cancel listener Vector.
         */
        private Vector notifyGroupEventCancelListenerList = null;

        /**
         * Variable that maintains the state of the handler.
         */
        private int handlerState = AbstractListenerUtil.STATE_INACTIVE;

        public void groupEventCancelEvent(final String contentIdentifier,
                final int locType, final int originType) {
            handlerState = AbstractListenerUtil.STATE_ACTIVE;
            GroupEventCancelNotificationListener groupEventCancelNotificationListener = null;

            final LocatorImpl locator = new LocatorImpl(
                    contentIdentifier, locType, originType);

            final GroupCancelNotificationEvent groupCancelNotificationEvent = new GroupCancelNotificationEventImpl(
                    locator);

            for (int i = 0; i < notifyGroupEventCancelListenerList.size(); i++) {
                // Notify the listeners only if the state is STATE_ALIVE
                if (((AbstractListener) (notifyGroupEventCancelListenerList
                        .elementAt(i))).getState() == AbstractListener.STATE_ALIVE) {
                    // Notify the application
                    groupEventCancelNotificationListener = (GroupEventCancelNotificationListener) ((AbstractListener) (notifyGroupEventCancelListenerList
                            .elementAt(i))).getListener();
                    groupEventCancelNotificationListener.handleGroupEventCancelNotification(groupCancelNotificationEvent);
                }
            }

            if (handlerState == AbstractListenerUtil.STATE_DIRTY) {

                AbstractListenerUtil
                        .synchronize(notifyGroupEventCancelListenerList);

                if (notifyGroupEventCancelListenerList.isEmpty()) {
                    natSetGroupEventCancelListener(null);
                }
                handlerState = AbstractListenerUtil.STATE_INACTIVE;
            }
            else {
                // We need to remove the listener from the vector if the state is
                // not dirty so setting the handlerState to INACTIVE
                handlerState = AbstractListenerUtil.STATE_INACTIVE;
                deregisterGroupEventCancelListener(groupEventCancelNotificationListener);
            }
        }

        /**
         * CallBack function for native XTV Event Record.
         */
        public GroupEventCancelListenerHandler() {
            notifyGroupEventCancelListenerList = new Vector(0, 5);
        }

        public void registerGroupEventCancelListener(final GroupEventCancelNotificationListener listener)
                throws IllegalArgumentException {

            AbstractListener abstractListenerObj = null;

            if (notifyGroupEventCancelListenerList.isEmpty()) {
                natSetGroupEventCancelListener(groupEventCancelListenerHandler);
            }

            if ((this.handlerState == AbstractListenerUtil.STATE_ACTIVE)
                    || (this.handlerState == AbstractListenerUtil.STATE_DIRTY)) {
                // If a listener is added in same notification callback contest
                // mark the sate as STATE_TO_ADD
                abstractListenerObj = new AbstractListener(listener,
                        AbstractListener.STATE_TO_ADD);
                this.handlerState = AbstractListenerUtil.STATE_DIRTY;
            } else {
                abstractListenerObj = new AbstractListener(listener,
                        AbstractListener.STATE_ALIVE);
            }

            // add abstract listener object to the list of listeners registered
            if (null == (AbstractListenerUtil.getAbstractListener(
                    notifyGroupEventCancelListenerList, listener))) {
                notifyGroupEventCancelListenerList
                        .addElement(abstractListenerObj);
            }
        }

        public void deregisterGroupEventCancelListener(
                final GroupEventCancelNotificationListener listener) {
            if (!notifyGroupEventCancelListenerList.isEmpty()) {
                final AbstractListener obj = AbstractListenerUtil
                        .getAbstractListener(
                                notifyGroupEventCancelListenerList, listener);
                if (obj != null) {
                    if ((this.handlerState == AbstractListenerUtil.STATE_ACTIVE)
                            || (this.handlerState == AbstractListenerUtil.STATE_DIRTY)) {
                        obj.setState(AbstractListener.STATE_TO_REMOVE);
                        this.handlerState = AbstractListenerUtil.STATE_DIRTY;
                    } else {
                        notifyGroupEventCancelListenerList.removeElement(obj);
                    }
                }
                if (notifyGroupEventCancelListenerList.isEmpty()) {
                    natSetGroupEventCancelListener(null);
                }
            }
        }
    }
    /** *******Native calls ********* */

    /**
     * Native method to register the engine xtv event listener class.
     *
     * @param listener
     *            of engine xtv event status notification.
     */
    private static native void natSetXTVEventStatusListenerHandlerCallBack(
            XTVEventStatusListenerHandler listener);

    /**
     * Native method to register the reminder listener class.
     *
     * @param listener
     *            of engine xtv event status notification.
     */
    private static native void natSetReminderListenerHandlerCallBack(
            XTVEventReminderListenerHandler listener);

    /**
     * Native method to register the engine xtv record event listener class.
     *
     * @param listener
     *            of engine xtv event status notification.
     */
    private static native void natSetRecordListenerHandlerCallBack(
            XTVEventRecordListenerHandler listener);

    /**
     * Native method to book the scheduler event.
     *
     * @param schedulerEventLoc
     * @param bookingOption
     * @param bookedXtvEventLoc
     * @return
     */
     private static native int natBookEvent(
            DVBEventImpl schedulerEvent, BookingOptions bookingOption,
            EventLocator bookedXtvEventLoc, Integer previousBookingType);

    /**
     * Native method to book the IP event.
     *
     * @param IPEvent
     * @param bookingOption
     * @param bookedxtveventLoc
     * @return
     */
     private static native int natBookIPEvent(
            Event eventToBeBooked, BookingOptions eventBookingOptions,
            EventLocator bookedEventLoc);

    /**
     * Native method to Store the purchase History For IP Events.
     *
     * @param IPEvent
     * @param purchase
     *            object
     * @return
     */
     private static native int natSetPPVHistoryInfo(
            int locType,
            Content contentToBeBooked, Purchase purchaseObj, int offerType);

    /**
     * Native method to do the Once Manual booking.
     *
     * @param serviceLocator
     * @param bookingOption
     * @param bookedXtvEventLoc
     * @return
     */
    private static native int natBookOnceManualRecord(
            ServiceLocator serviceLocator, BookingOptions bookingOptions,
            EventLocator bookedXtvEventLoc);

    /**
     * Native method to book the RB event.
     *
     * @param xtvEventLocator
     * @return
     */
    private static native int natSaveRBRecordingEvent(
            EventLocator xtvEventLocator, EventLocator bookedEventLoc);

    /**
     * Native method to commit the booked event.
     *
     * @param bookedXtvEventLoc
     * @param bookingCommitOption
     * @return
     */
    private static native int natCommitBookedXTVEvent(
            EventLocator bookedXtvEventLoc, int bookingCommitOption,
                            int booking_type, int booking_state,
                            int originalBookingType);

    /**
     * Native method to cancel the xtv event.
     *
     * @param xtvEventLocator
     * @param eventCancelOption
     */
     private static native int natCancelXTVEvent(
            EventLocator xtvEventLocator, CancelOption option);

    /**
     * Native method to cancel the group event.
     *
     * @param locator
     * @param eventCancelOption
     */
    private static native int natCancelGroupEvent(Locator locator,
            CancelOption eventCancelOption);

    /**
     * Native method to check whether this event has been booked as collection
     * or not. If it is part of any collection then corresponding
     * XTVCollectionInfo object will be returned.
     *
     * @param locator
     *            - This can be either of GroupContentLocator DVBEventLocator or XTVEventLocator, to
     *            check whether booked as collection or not
     * @param xtvcollectionInfo
     *            - this will be having the proper collection information if the
     *            event is booked as collection.
     * @return JNI#OK if operation is successfull, JNI.ERROR
     */
    private static native int natCheckIsInCollection(Locator locator,
            XTVCollectionInfoImpl xtvcollectionInfo);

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
     * @return BookingType
     */
    private static native int natIsEventBooked(EventLocator dvbEventLocator,
            int eventStartTime);

    /**
     * Native method to merge an explictly booked event to the collection where
     * it belongs.
     *
     * @param loc
     *            - XTVEventLocator to be merged.
     * @return JNI#OK if operation is successfull, JNI.ERROR
     */
    private static native int natMergeXTVEventToSeries(XTVEventLocatorImpl loc);

    /**
     * Native method to determine whether the given event is Download event
     * (PDLEvent) or not
     *
     * @param loc -
     *            XTVEventLocator to be queried.
     * @return JNI#TRUE if event is a download event, JNI.FALSE otherwise.
     */
     private static native boolean natIsDownloadEvent(
            EventLocator eventLocator);


     private static native int natBookRecurranceManualRecord(
            ServiceLocator serviceLocator, BookingOptions bookingOptions, XTVCollectionInfoImpl xtvcollectionInfo);

    private static native int natBookPrimeTimeRecording(
            ServiceLocator serviceLocator, BookingOptions bookingOptions, XTVCollectionInfoImpl xtvcollectionInfo);

//[FEATURE_XPUSH_START]//
    private static native boolean natIsPushContentBlocked();

    private static native byte natGetPushBlockedMessageID();
//[FEATURE_XPUSH_END]//
     private static native int natIsUserRecordingScheduled(
                    int timeDuration);

//[FEATURE_HEADEND_PURCHASE_HISTORY_START]//
    private static native void natSetPurchaseHistoryCallback(
            PurchaseHistoryEventHandler handlerObject);

    private static native int natRequestHistory(HistoryInfoFilter filter, Integer handle);

    private static native int natDestroyHistoryResponse(int historyHandle);
//[FEATURE_HEADEND_PURCHASE_HISTORY_END]//

    private static native int natConvertEvent(EventLocator fromEventLocator, EventLocator toEventLocator, int bookingType, XTVEventLocator convertedLocator);

    private static native int natSetDiskStoreTypeForGroup(Locator locator,
                            int preference, DiskStoreOption diskStoreOption);

    /**
     * Native method to register for group event deletion.
     */
    private static native void natSetGroupEventCancelListener(
            GroupEventCancelListenerHandler listener);

    private static native void natGetBookingLocator(EventLocator evtLoc, int userCtx);
}

