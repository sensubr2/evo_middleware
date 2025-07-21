/*****************************************************************************
 *  Copyright (c) 2009  :  Cisco Video Technologies 
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 *  Project Name            :  Engine DROID
 *  Task/Module Name   		:  RecordAndRemind
 *  File Name               :  RecordAndRemindHelper.java
 *  Author                  :  Asif Kamal
 *
 ****************************************************************************/

package com.nds.droid.app.testcases.RecordAndRemind;

import com.nds.core.content.Content;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.EPGTime;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.appbase.Locator;
import com.nds.epg.si.event.DVBEventFilter;
import com.nds.epg.si.event.DVBEventList;
import com.nds.epg.si.event.Event;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.si.event.InvalidEventFilterException;
import com.nds.epg.si.service.DVBService;
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.videoguard.PurchaseOptionFilter;
import com.nds.epg.videoguard.PurchaseOptionList;
import com.nds.epg.videoguard.VideoGuardException;
import com.nds.epg.videoguard.VideoGuardManager;
import com.nds.epg.xtvsi.BookingCommitOptions;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.BookingInformation;
import com.nds.epg.xtvsi.BookingOptions;
import com.nds.epg.xtvsi.BookingType;
import com.nds.epg.xtvsi.CancelOption;
import com.nds.epg.xtvsi.XTVEvent;
import com.nds.epg.xtvsi.XTVEventFilter;
import com.nds.epg.xtvsi.XTVEventList;
import com.nds.epg.xtvsi.XTVEventLocator;
import com.nds.epg.xtvsi.XTVManager;
import com.nds.epg.xtvsi.XTVSortType;
import com.nds.epg.xtvsi.rcm.ConflictException;
import com.nds.epg.xtvsi.rcm.ResourceConflictManager;

public class RecordAndRemindHelper {

	XTVEventLocator currLocForRecord = null;
	XTVEventLocator currLocForRemind = null;
	DVBEventFilter dvbEventFilter = null;
	DVBEventList dvbEventList = null;
	XTVManager xtvMgr = XTVManager.getInstance();

	/**
	 * @param dvbService
	 * @return DVBEventList corresponding with default mask
	 * @throws InvalidParameterException
	 * @throws InvalidEventFilterException
	 * @throws InvalidServiceException
	 */
	public DVBEventList getEventList(DVBService dvbService)
			throws InvalidParameterException, InvalidEventFilterException,
			InvalidServiceException {
		TestLog.info("inside of getEventList");
		if (dvbService != null) {
			dvbEventFilter = (DVBEventFilter) DVBEventFilter
					.getDVBEventFilter();
			dvbEventFilter
					.setEventFilterMaxEvent(DVBEventFilter.EVT_DEFAULT_MAX_EVENTS);
			dvbEventList = (DVBEventList) dvbService
					.getServiceEventList(dvbEventFilter);
		} else {
			throw new NullPointerException("dvbService is null");
		}
		return dvbEventList;
	}

	/**
	 * @param dvbService
	 * @param filterToGetDesiredNumberOfEvents
	 * @return DVBEventList corresponding to dvbService and filter type
	 * @throws InvalidParameterException
	 * @throws InvalidEventFilterException
	 * @throws InvalidServiceException
	 */
	public DVBEventList getEventList(DVBService dvbService,
			int filterToGetDesiredNumberOfEvents)
			throws InvalidParameterException, InvalidEventFilterException,
			InvalidServiceException {
		TestLog.info("inside of getEventList");
		if (dvbService != null) {
			dvbEventFilter = (DVBEventFilter) DVBEventFilter
					.getDVBEventFilter();
			dvbEventFilter
					.setEventFilterMaxEvent(filterToGetDesiredNumberOfEvents);
			dvbEventList = (DVBEventList) dvbService
					.getServiceEventList(dvbEventFilter);
		} else {
			throw new NullPointerException("dvbService is null");
		}
		return dvbEventList;
	}

	/**
	 * @param filterType
	 * @return XTVEventList corresponding to filterType
	 * @throws InvalidParameterException
	 * @throws BookingException
	 */
	public XTVEventList getXTVEventListForType(int filterType)
			throws InvalidParameterException, BookingException {
		TestLog.info("inside of getXTVEventListForType");
		XTVEventFilter xEventFilter = (XTVEventFilter) XTVEventFilter
				.getXTVEventFilter();
		xEventFilter.setXTVFilterType(filterType);
		XTVEventList xEventList = (XTVEventList) xtvMgr.getXTVEventList(
				xEventFilter, XTVSortType.EVENT_START_TIME);
		return xEventList;
	}

	/**
	 * 
	 * @param EventToBeBooked
	 *            Event which is being booked
	 * @return wait time(in milliseconds)
	 */
	public int getWaitTime(Event EventToBeBooked) {
		int currentTime = EPGTime.getLocalCurrentTime();
		TestLog.info("current time : "+currentTime);
		int eventStartTime = EPGTime.convertUTCTimeToLocalTime(EventToBeBooked
				.getEventStartTime());
		TestLog.info("eventStartTime time : "+eventStartTime);
		int waitDuration = eventStartTime - currentTime;
		TestLog.info("waitDuration time : "+waitDuration);
		return (RecordAndRemindSuite.THOUSAND_VALUE_MASK * waitDuration);
	}

	/**
	 * Book the event for Record.
	 * 
	 * @param event
	 * @paramepgBookingType
	 * @param updateOrStartegyChange true for update, false for new booking or
	 *                         strategy change
	 * 
	 * @throws InvalidParameterException
	 * @throws InvalidLocatorException
	 * @throws BookingException
	 * @throws ConflictException
	 */
	public void bookForUpdateRecording(Event event, final int epgBookingType,
			boolean updateOrStartegyChange) throws InvalidParameterException,
			BookingException, ConflictException {
		TestLog.debug("[RecordAndRemindHelper] called");
		if (event == null) {
			TestLog.debug("[RecordAndRemindHelper] event is null");
			throw (new InvalidParameterException(0, "Event is null"));
		}

		TestLog.debug("[RecordAndRemindHelper][addXTVBooking()] called : "
				+ event.getEventName());
		TestLog
				.debug(" [RecordAndRemindHelper][addXTVBooking()] Current time = "
						+ EPGTime.getUTCCurrentTime());
		TestLog
				.debug(" [RecordAndRemindHelper][addXTVBooking()] Event start time = "
						+ event.getEventStartTime());

		if (epgBookingType == BookingType.SCHEDULER_RECORD
				|| epgBookingType == BookingType.SERIES_RECORD
				|| epgBookingType == BookingType.MANUAL_RECORD) {

			BookingOptions options = BookingOptions
					.getBookingOptions(epgBookingType);

			/*
			 *setting flag for update booking
			 * */
			options
				.setUpdateFlag(updateOrStartegyChange);
			
			/*
			 * call isUpdateFlagSet method to check whether flag is set or not
			 * */
			boolean isUpdateFlag = options.isUpdateFlagSet();
			TestLog.info("isUpdateFlag is : " + isUpdateFlag);

			if (isUpdateFlag == updateOrStartegyChange) {
				currLocForRecord = (XTVEventLocator) xtvMgr.addEventBooking(
						event, options);

				if (currLocForRecord != null) {
					if (hasRecordConflicts()) {
						TestLog
								.debug(" [RecordAndRemindHelper][addXTVBooking()] Conflict happend ");
						throw new ConflictException(0, "conflict happened");
					} else {
						TestLog
								.info("[RecordAndRemindHelper][addXTVBooking()] event is booked");
					}
				}
			} else {
				TestLog
				.info("isUpdateFlag is not same as updateOrStartegyChange");
			}
		}

	}

	/**
	 * @return true if conflict is there otherwise false
	 * @throws InvalidParameterException
	 * @throws ConflictException
	 */
	private boolean hasRecordConflicts() throws InvalidParameterException,
			ConflictException {

		int checkConflict = 0;
		boolean isConflictHappen = false;

		TestLog.debug(" [RecordAndRemindHelper][hasRecordConflicts()] called ");
		ResourceConflictManager conMgr = ResourceConflictManager.getInstance();
		checkConflict = conMgr.checkConflict(currLocForRecord,
				ResourceConflictManager.MASK_ALL);

		if (0 != checkConflict) {
			isConflictHappen = true;
			TestLog.info("Recording conflict happened");
		} else {
			isConflictHappen = false;
		}
		TestLog
				.debug(" [RecordAndRemindHelper][hasRecordConflicts()] isConflictHappen = "
						+ isConflictHappen);
		return isConflictHappen;
	}

	/**
	 * @throws InvalidParameterException
	 * @throws BookingException
	 */
	public void commitRecord() throws InvalidParameterException,
			BookingException {
		TestLog.debug(" [RecordAndRemindHelper][commit()] calling function ");
		xtvMgr.commitEventBooking(currLocForRecord,
				BookingCommitOptions.IGNORE_ALL_CONFLICT);
		TestLog
				.debug(" [RecordAndRemindHelper][commit()] Event Commited successfully ");
	}

	/**
	 * Book the event for Reminder.
	 * 
	 * @param event
	 * @param epgBookingType
	 * @param updateOrStartegyChange true for update, false for new booking or
	 *                         strategy change 
	 * @throws InvalidParameterException
	 * @throws InvalidLocatorException
	 * @throws BookingException
	 * @throws ConflictException
	 */
	public void bookForUpdateRemind(Event event, final int epgBookingType,
			boolean updateOrStartegyChange) throws InvalidParameterException,
			BookingException, ConflictException {
		TestLog.debug("[RecordAndRemindHelper][addXTVBooking()] called");
		if ((epgBookingType == BookingType.REMIND)
				|| (epgBookingType == BookingType.AUTO_TUNE_REMIND)) {
			BookingOptions options = BookingOptions
					.getBookingOptions(epgBookingType);
			TestLog.debug("[RecordAndRemindHelper] [addXTVBooking] Options "
					+ options + "booking options type"
					+ options.getBookingType());
			
			/*
			 *setting flag for update booking
			 * */
			options
				.setUpdateFlag(updateOrStartegyChange);
			
			/*
			 * call isUpdateFlagSet method to check whether flag is set or not
			 * */ 
			boolean isUpdateFlag = options.isUpdateFlagSet();
			TestLog.info("isUpdateFlag is : " + isUpdateFlag);

			if (isUpdateFlag == updateOrStartegyChange) {
				currLocForRemind = (XTVEventLocator) xtvMgr.addEventBooking(
						event, options);
				TestLog
						.debug("[RecordAndRemindHelper] [addXTVBooking] Booking operation completed currLoc"
								+ currLocForRemind);
				if (currLocForRemind != null) {
					if (hasRemindConflicts()) {
						TestLog
								.debug(" [RecordAndRemindHelper][addXTVBooking()] Conflict happend ");
						throw new ConflictException(0, "conflict happened");
					} else {
						TestLog
								.info("[RecordAndRemindHelper][addXTVBooking()] event is booked");
					}
				}
			} else {
				TestLog
						.info("isUpdateFlag is not same as updateOrStartegyChange");
			}
		}

	}

	/**
	 * @return true if conflict is there otherwise false
	 * @throws InvalidParameterException
	 * @throws ConflictException
	 */
	private boolean hasRemindConflicts() throws InvalidParameterException,
			ConflictException {

		int checkConflict = 0;
		boolean isConflictHappen = false;
		TestLog.debug(" [RecordAndRemindHelper][hasRemindConflicts()] called ");
		ResourceConflictManager conMgr = ResourceConflictManager.getInstance();
		checkConflict = conMgr
				.checkConflict(
						currLocForRemind,
						ResourceConflictManager.TUNER_PREDICTED_STARTTIME_REMINDERS_MASK);

		if ((checkConflict & ResourceConflictManager.TUNER_PREDICTED_STARTTIME_REMINDERS_MASK) == ResourceConflictManager.TUNER_PREDICTED_STARTTIME_REMINDERS_MASK) {
			isConflictHappen = true;
			TestLog
					.info("TUNER_PREDICTED_STARTTIME_REMINDERS_MASK conflict happened");
		} else {
			checkConflict = conMgr.checkConflict(currLocForRemind,
					ResourceConflictManager.TUNER_PREDICTED_MASK);
			if ((checkConflict & ResourceConflictManager.TUNER_PREDICTED_MASK) == ResourceConflictManager.TUNER_PREDICTED_MASK) {
				isConflictHappen = true;
				TestLog.info("TUNER_PREDICTED_MASK conflict happened");
			}
		}
		TestLog
				.debug(" [RecordAndRemindHelper][hasRemindConflicts()] isConflictHappen = "
						+ isConflictHappen);
		return isConflictHappen;
	}

	/**
	 * @throws InvalidParameterException
	 * @throws BookingException
	 */
	public void commitRemind() throws InvalidParameterException,
			BookingException {
		TestLog.debug(" [RecordAndRemindHelper][commit()] calling function ");
		xtvMgr.commitEventBooking(currLocForRemind,
				BookingCommitOptions.IGNORE_ALL_CONFLICT);
		TestLog
				.debug(" [RecordAndRemindHelper][commit()] Event Commited successfully ");
	}

	/**
	 * @param content
	 * @param bookingType
	 * @return bookingType 
	 * for detail please see(XTVManager.getEventBookingTypes(Content content))
	 */
	public static int getBookingType(Content content, int bookingType) {
		TestLog.info("getting bookingType");
		int compositeBookingType = XTVManager.getInstance()
				.getEventBookingTypes(content);
		TestLog.info("compositeBookingType in RecordAndRemindHelper  "
				+ compositeBookingType);
		int f = bookingType & compositeBookingType;
		TestLog.info("compositeBookingType in RecordAndRemindHelper after masking  " + f);
		return (bookingType & compositeBookingType);
	}

	/**
	 * @param dvbEventLocator
	 * @param eventStartTime
	 * @param bookingType
	 * @return bookingType
	 * for detail please see XTVManager.getEventBookingTypes(com.nds.epg.si.event.EventLocator dvbEventLocator, int eventStartTime)
	 */
	public static int getBookingType(EventLocator dvbEventLocator,
			int eventStartTime, int bookingType) {
		TestLog.info("getting bookingType : "+bookingType);
		
		int compositeBookingType = XTVManager.getInstance()
				.getEventBookingTypes(dvbEventLocator, eventStartTime);
		TestLog.info("compositeBookingType in RecordAndRemindHelper  "
				+ compositeBookingType);
		int f = bookingType & compositeBookingType;
		TestLog.info("compositeBookingType in RecordAndRemindHelper after masking  " + f);
		return (bookingType & compositeBookingType);
	}

	/**
	 * @param xtvEvent
	 * @param bookingType
	 * @return bookingType
	 * for detail please see DiskEvent.getEventBookingTypes()
	 */
	public static int getBookingTypeForDiskEvent(XTVEvent xtvEvent,
			int bookingType) throws BookingException {
		TestLog.info("getting bookingType");
		int compositeBookingType = xtvEvent.getEventBookingTypes();
		return (bookingType & compositeBookingType);
	}

	/**
	 * @param xtvEvent
	 * @param bookingType
	 * @return @BookingTypes
	 * @throws BookingException
	 * for detail please see  BookingInformation.getEventBookingTypes()
	 */
	public static int getBookingTypeForDiskEventThroughBookingInformation(
			XTVEvent xtvEvent, int bookingType) throws BookingException {
		TestLog.info("getting bookingType");
		BookingInformation bookingInformation = xtvEvent
				.getBookingInformation();
		int compositeBookingType = bookingInformation.getEventBookingTypes();
		TestLog.info("compositeBookingType in getBookingTypeForDiskEventThroughBookingInformation : "+compositeBookingType);
		int f = bookingType & compositeBookingType;
		TestLog.info("compositeBookingType in getBookingTypeForDiskEventThroughBookingInformation after masking  " + f);
		return (bookingType & compositeBookingType);
	}

	/**
	 * @param locator
	 * @return PurchaseOptionList
	 * @throws VideoGuardException
	 * @throws InvalidParameterException
	 */
	public static PurchaseOptionList getPuchaseOptionList(Locator locator)
			throws VideoGuardException, InvalidParameterException {
		PurchaseOptionFilter purchaseOptionFilter = PurchaseOptionFilter
				.getPurchaseOptionFilter();
		purchaseOptionFilter
				.setPurchaseOptionType(PurchaseOptionFilter.ALL_OPTION_MASK);
		purchaseOptionFilter.setBestOptionOnly(true);
		PurchaseOptionList purchaseOptionList = VideoGuardManager.getInstance()
				.getPurchaseOptionList(locator, purchaseOptionFilter);
		return purchaseOptionList;
	}

	/**
	 * @param xtvEvent
	 * @param bookingType
	 * @throws BookingException
	 * @throws InvalidParameterException
	 */
	public static void cancelBookingForType(XTVEvent xtvEvent, final int bookingType)
			throws BookingException, InvalidParameterException {
		TestLog.info("going to cancel booking for type : " + bookingType);
		
		XTVManager.getInstance().cancelXTVEvent(xtvEvent.getEventLocator(),
				CancelOption.DELETE, bookingType);
		TestLog.info("Event is canceled succesfully");
	}
}
