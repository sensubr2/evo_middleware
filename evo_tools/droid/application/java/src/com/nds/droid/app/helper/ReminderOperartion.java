/* ***************************************************************************
 *  Copyright (c) 2009  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  com.nds.droid.app.helper
 *  File Name           :  ReminderOperation.java
 *  Author              :  anoops
 *
 *****************************************************************************
 */
package com.nds.droid.app.helper;

import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.EPGTime;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.appbase.Locator;
import com.nds.epg.si.event.DVBEventFilter;
import com.nds.epg.si.event.DVBEventList;
import com.nds.epg.si.event.Event;
import com.nds.epg.si.event.EventList;
import com.nds.epg.si.event.InvalidEventFilterException;
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.si.service.Service;
import com.nds.epg.si.service.ServiceList;
import com.nds.epg.xtvsi.BookingCommitOptions;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.BookingOptions;
import com.nds.epg.xtvsi.BookingType;
import com.nds.epg.xtvsi.CancelOption;
import com.nds.epg.xtvsi.ReminderListener;
import com.nds.epg.xtvsi.XTVEvent;
import com.nds.epg.xtvsi.XTVEventFilter;
import com.nds.epg.xtvsi.XTVEventList;
import com.nds.epg.xtvsi.XTVEventLocator;
import com.nds.epg.xtvsi.XTVFilterType;
import com.nds.epg.xtvsi.XTVManager;
import com.nds.epg.xtvsi.XTVSortType;
import com.nds.epg.xtvsi.rcm.ConflictException;
import com.nds.epg.xtvsi.rcm.ResourceConflictManager;

/*
 * Copyright (c) NDS INDIA Pvt Ltd. All rights Reserved.
 * All Rights Reserved. No part of this software and its documentation may
 * be used, copied, modified, distributed or transmitted, in any form or
 * by any means, without the prior written permission of NDS India.
 *
 * @author anoops
 */

public class ReminderOperartion {

	public static XTVManager xtvMgr = XTVManager.getInstance();

	public static XTVEventLocator currLoc = null;

	public static int waitForActionCompletion = 5000;

	/** The duration to be used by the filter */
	private static final int DEFAULT_EVENT_DURATION = 6 * 60 * 60;

	private static final int EVENT_DURATION_ONE_MINUTE = 60;

	private static final int EVENT_DURATION_FIVE_MINUTES = 5 * 60;

	private static int futureEventIndex = 0;

	private static ServiceList serviceList = null;

	private static EventList selectedEventList = null;

	public static EventList getSelectedEventList() {
		return selectedEventList;
	}

	public static ServiceList getServiceList() {
		return serviceList;
	}

	/**
	 * Book the event for Reminder.
	 *
	 * @param event
	 * @paramepgBookingType
	 *
	 * @throws InvalidParameterException
	 * @throws InvalidLocatorException
	 * @throws BookingException
	 * @throws ConflictException
	 */
	public static void addXTVBooking(Event event, int epgBookingType)
			throws InvalidParameterException, BookingException,
			ConflictException {

		TestLog.debug("[ReminderOperartion][addXTVBooking()] called");
		if ((epgBookingType == BookingType.REMIND)
				|| (epgBookingType == BookingType.AUTO_TUNE_REMIND)) {

			BookingOptions options = BookingOptions
					.getBookingOptions(epgBookingType);
			TestLog.debug("[ReminderOperartion] [addXTVBooking] Options "
					+ options + "booking options type"
					+ options.getBookingType());
			currLoc = (XTVEventLocator) xtvMgr.addEventBooking(event, options);
			TestLog
					.debug("[ReminderOperartion] [addXTVBooking] Booking operation completed currLoc"
							+ currLoc);
			if (currLoc != null) {
				if (hasRemindConflicts()) {
					TestLog
							.debug(" [ReminderOperartion][addXTVBooking()] Conflict happend ");
					throw new ConflictException(0, "conflict happened");
				} else {
					/* Avoid calling commit method again as it is explicilty invoked in test case after calling addXTVBooking */
					//commit();
					TestLog
							.debug(" [ReminderOperartion][addXTVBooking()] Event booked ");
				}
			}
		}

	}

	/**
	 * Delete the Booked event.
	 *
	 * @param event
	 * @param cancelOptions
	 *
	 * @throws InvalidParameterException
	 * @throws BookingException
	 */
	public static void deleteReminder(XTVEvent xtvEvent)
			throws InvalidParameterException, BookingException {

		int locType = 0;
		TestLog.debug("[ReminderOperartion][deleteReminder()] called");
		locType = xtvEvent.getEventLocator().getType();
		TestLog.debug("[ReminderOperartion][deleteReminder()] locType="
				+ locType);

		if (locType == Locator.LOCATOR_TYPE_XTV_EVENT) {
			xtvMgr.cancelXTVEvent(xtvEvent.getEventLocator(),
					CancelOption.DELETE);
			TestLog
					.debug("[ReminderOperartion][deleteReminder()] Event deleted successfully");
		} else {
			throw new InvalidParameterException(0, "Invalid Parameter");
		}
	}

	/**
	 * Delete all the booked event which is booked for REMIND.
	 *
	 * @throws InvalidParameterException
	 * @throws BookingException
	 */
	public static void deleteAllReminders() throws InvalidParameterException,
			BookingException {

		int i = 0;
		TestLog.debug("[ReminderOperartion][deleteAllReminders()] called");
		XTVEventFilter xEventFilter = (XTVEventFilter) XTVEventFilter
				.getXTVEventFilter();
		xEventFilter.setXTVFilterType(XTVFilterType.REMIND);
		XTVEventList xEventList = (XTVEventList) xtvMgr.getXTVEventList(
				xEventFilter, XTVSortType.EVENT_START_TIME);
		TestLog.debug("[ReminderOperartion][deleteAllReminders()] xEventList size before deletion "+ xEventList.size());
		/* Remove all the booked events */
		for (i = 0; i < xEventList.size(); i++) {
			XTVEvent xtvEvent = (XTVEvent) xEventList.elementAt(i);
			TestLog.debug("[ReminderOperartion][deleteAllReminders()] xtvEvent deleted event  "+ xtvEvent.getName());
			xtvMgr.cancelXTVEvent(xtvEvent.getEventLocator(),
					CancelOption.DELETE);
		}
		xEventList = (XTVEventList) xtvMgr.getXTVEventList(
				xEventFilter, XTVSortType.EVENT_START_TIME);
		TestLog.debug("[ReminderOperartion][deleteAllReminders()] xEventList size after deletion "+ xEventList.size());
	}

	/**
	 * Commit the booked event.
	 *
	 * @throws InvalidParameterException
	 * @throws BookingException
	 */
	public static void commit() throws InvalidParameterException,
			BookingException {

		xtvMgr.commitEventBooking(currLoc,
				BookingCommitOptions.IGNORE_ALL_CONFLICT);
		TestLog
				.debug(" [ReminderOperartion][commit()] Event Commited successfully ");
		currLoc = null;
	}

	/**
	 * To register the XTV reminder event notifications.
	 *
	 * @throws InvalidParameterException
	 */
	public static void registerReminderListener(ReminderListener lis)
			throws InvalidParameterException {

		TestLog
				.debug(" [ReminderOperartion][registerReminderListener()] called ");
		XTVManager.getInstance().registerReminderListener(lis);
	}

	/**
	 * To de-register the XTV reminder event notifications.
	 *
	 * @throws InvalidParameterException
	 */
	public static void deRegisterReminderListener(ReminderListener lis)
			throws InvalidParameterException {

		TestLog
				.debug(" [ReminderOperartion][deRegisterReminderListener()] called ");
		XTVManager.getInstance().deRegisterReminderListener(lis);

	}

	/**
	 * Return true if conflict happens.
	 */
	private static boolean hasRemindConflicts()
			throws InvalidParameterException, ConflictException {

		int checkConflict = 0;
		boolean isConflictHappen = false;

		TestLog.debug(" [ReminderOperartion][hasRemindConflicts()] called ");
		ResourceConflictManager conMgr = ResourceConflictManager.getInstance();
		checkConflict = conMgr
				.checkConflict(
						currLoc,
						ResourceConflictManager.TUNER_PREDICTED_STARTTIME_REMINDERS_MASK);

		if ((checkConflict & ResourceConflictManager.TUNER_PREDICTED_STARTTIME_REMINDERS_MASK) == ResourceConflictManager.TUNER_PREDICTED_STARTTIME_REMINDERS_MASK) {
			isConflictHappen = true;
		} else {
			checkConflict = conMgr.checkConflict(currLoc,
					ResourceConflictManager.TUNER_PREDICTED_MASK);
			if ((checkConflict & ResourceConflictManager.TUNER_PREDICTED_MASK) == ResourceConflictManager.TUNER_PREDICTED_MASK) {
				isConflictHappen = true;
			}
		}
		TestLog
				.debug(" [ReminderOperartion][hasRemindConflicts()] isConflictHappen = "
						+ isConflictHappen);
		return isConflictHappen;

		/*
		 * EventList conflictEventList = null; int checkConflict = 0; int
		 * conflictIdentifier = 0; int conflictSession = 0; boolean conflict =
		 * false;
		 *
		 * try { TestLog
		 * .debug(" [ReminderOperartion][hasRemindConflicts()] called ");
		 * ResourceConflictManager conMgr = ResourceConflictManager
		 * .getInstance(); checkConflict =
		 * conMgr.checkConflict(currXEvent.getEventLocator(),
		 * ConflictType.TUNER_PREDICTED); if (checkConflict == 0) { conflict =
		 * false; } else { conflictIdentifier =
		 * conMgr.getConflictIdentifier(currXEvent .getEventLocator(),
		 * ConflictType.TUNER_PREDICTED_STARTTIME_REMINDERS);
		 * if(conflictIdentifier != conMgr.INVALID_CONFLICT_IDENTIFER) {
		 * conflictSession = conMgr .openConflictSession(conflictIdentifier);
		 * if(conflictSession != conMgr.INVALID_SESSION_HANDLE){
		 * conflictEventList = conMgr .getConflictEventList( conflictIdentifier,
		 * conflictSession,
		 * QueryType.BOOKING_CONFLICTING_SAME_START_TIME_REMINDERS); } } }
		 *
		 * } catch (InvalidParameterException e) { TestLog.debug(
		 * " [ReminderOperartion][hasRemindConflicts()] Exception Caught:InvalidParameterException "
		 * ); } catch (ConflictException ce) { TestLog.debug(
		 * " [ReminderOperartion][hasRemindConflicts()] Exception Caught:ConflictException "
		 * ); } return conflict;
		 */
	}

	/**
	 * Check if service list is empty
	 *
	 * @return True if is the service list is empty
	 */
	public static boolean isServiceListEmpty() {
		ServiceSelector serviceSelector = new ServiceSelector();
		serviceList = serviceSelector.getServiceList();
		return serviceList.isEmpty();
	}

	/**
	 * Get the service list which has non zero events with the set event type
	 *
	 * @return Non empty event list
	 * @throws InvalidEventFilterException
	 * @throws InvalidServiceException
	 * @throws InvalidParameterException
	 */
	public static Event getFutureEventForBooking()
			throws InvalidServiceException, InvalidEventFilterException,
			InvalidParameterException, InvalidServiceException {

		if (serviceList == null || isServiceListEmpty()) {
			throw new InvalidServiceException(1,
					"Services are not properly initialized");
		}

		Event selectedEvent = null;
		while (serviceList.hasNext()) {
			Service currentService = (Service) serviceList.next();
			TestLog.debug("[ReminderOperartion] [getFutureEventForBooking] "
					+ currentService.getServiceName());
			DVBEventFilter eventFilter = (DVBEventFilter) DVBEventFilter
					.getDVBEventFilter();
			eventFilter.setEventFilterStartTime(EPGTime.getUTCCurrentTime());
			eventFilter.setEventFilterDuration(DEFAULT_EVENT_DURATION);
			DVBEventList currentEventList = (DVBEventList) currentService
					.getServiceEventList(eventFilter);
			if (currentEventList.size() > 1) {
				if ((selectedEvent = getFutureEventForBooking(currentEventList)) != null)
					break;
			}
		}
		if (selectedEvent == null) {
			throw new InvalidServiceException(0,
					"No Events found in the available set of services");
		}
		return selectedEvent;
	}

	public static Event getFutureEventForBooking(EventList eventList) {
		Event selecetedEvent = null;
		futureEventIndex = 0;
		while (eventList.size() > futureEventIndex) {
			Event currentEvent = (Event) eventList.elementAt(futureEventIndex);
			TestLog.debug("[ReminderOperartion] [getFutureEventForBooking] "
					+ EPGTime.convertUTCTimeToLocalTime(currentEvent
							.getEventStartTime()) + "start time"
					+ +EPGTime.getLocalCurrentTime());

			TestLog.debug("[ReminderOperartion] Event start time  - cureent local time ="
					+(EPGTime.convertUTCTimeToLocalTime(currentEvent
							.getEventStartTime()) - EPGTime.getLocalCurrentTime()));

			if ((EPGTime.convertUTCTimeToLocalTime(currentEvent
					.getEventStartTime()) - EPGTime.getLocalCurrentTime()) > 20){
				/* future event start time should be greater than 20 seconds  */
				selectedEventList = eventList;
				selecetedEvent = (Event) selectedEventList
						.elementAt(futureEventIndex);

				break;
			}
			futureEventIndex++;
		}

		return selecetedEvent;
	}

	/**
	 * Get the future event from the service with the least event duration among all
	 * services. In a service, all events have the same duration. This method finds
	 * the service with the minimum event duration, then returns the first future
	 * event (start time > now + 20s) from that service.
	 *
	 * @return Event with the least duration among all services
	 * @throws InvalidEventFilterException
	 * @throws InvalidServiceException
	 * @throws InvalidParameterException
	 */
	public static Event getFutureEventForBookingLeastDuration() throws InvalidServiceException,
			InvalidEventFilterException, InvalidParameterException {

		if (serviceList == null || isServiceListEmpty()) {
			throw new InvalidServiceException(1, "Services are not properly initialized");
		}

		Event selectedEvent = null;
		int minDuration = Integer.MAX_VALUE;
		DVBEventList minDurationEventList = null;
		Service minDurationService = null;

		// First pass: find the service with the minimum event duration
		while (serviceList.hasNext()) {
			Service currentService = (Service) serviceList.next();
			TestLog.debug(
					"[ReminderOperartion] [getFutureEventForBookingLeastDuration] " + currentService.getServiceName());
			DVBEventFilter eventFilter = (DVBEventFilter) DVBEventFilter.getDVBEventFilter();
			eventFilter.setEventFilterStartTime(EPGTime.getUTCCurrentTime());
			eventFilter.setEventFilterDuration(DEFAULT_EVENT_DURATION);
			DVBEventList currentEventList = (DVBEventList) currentService.getServiceEventList(eventFilter);
			if (currentEventList.size() > 1) {
				Event firstEvent = (Event) currentEventList.elementAt(0);
				int duration = firstEvent.getEventDuration();
				TestLog.debug("[ReminderOperartion] Service " + currentService.getServiceName() + " event duration: "
						+ duration);
				if (duration < minDuration) {
					minDuration = duration;
					minDurationEventList = currentEventList;
					minDurationService = currentService;
				}
				// If we find an event with duration equal to 1 minutes (60s),
				// this is the least meaningful duration for reminders; break early.
				if ((duration >= EVENT_DURATION_ONE_MINUTE) || (duration <= EVENT_DURATION_FIVE_MINUTES)) {
					TestLog.debug("[ReminderOperartion] Found 5-minute event duration; breaking early.");
					break;
				}
			}
		}

		// Second pass: get the first future event from the min duration service
		if (minDurationEventList != null) {
			// reuse existing helper to find first future event in the list
			selectedEvent = getFutureEventForBooking(minDurationEventList);
		}

		if (selectedEvent == null) {
			throw new InvalidServiceException(0,
					"No Events found in the available set of services with least duration");
		}
		return selectedEvent;
	}

	public static int getFutureEventIndex() {
		return futureEventIndex;
	}

	/**
	 * Calculates the wait time within which callback is expected
	 *
	 * @param EventToBeBooked
	 *            Event which is being booked
	 * @return wait time
	 */
	public static int getWaitTime(Event EventToBeBooked) {
		int currentTime = EPGTime.getLocalCurrentTime();
		int eventStartTime = EPGTime.convertUTCTimeToLocalTime(EventToBeBooked
				.getEventStartTime());
		int waitDuration = eventStartTime - currentTime;
		return waitDuration;
	}
}
