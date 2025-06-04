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
 *  Task/Module Name    :  helper
 *  File Name           :  RecordHelper.java
 *  Author              :  prithvir
 *
 *****************************************************************************
 */
package com.nds.droid.app.helper;

import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.EPGTime;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.appbase.Locator;
import com.nds.epg.si.event.Event;
import com.nds.epg.si.event.EventList;
import com.nds.epg.si.event.InvalidEventFilterException;
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.xtvsi.BookingCommitOptions;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.BookingOptions;
import com.nds.epg.xtvsi.BookingType;
import com.nds.epg.xtvsi.CancelOption;
import com.nds.epg.xtvsi.RecordListener;
import com.nds.epg.xtvsi.XTVCollectionInfo;
import com.nds.epg.xtvsi.XTVCollectionInfoList;
import com.nds.epg.xtvsi.XTVEvent;
import com.nds.epg.xtvsi.XTVEventFilter;
import com.nds.epg.xtvsi.XTVEventList;
import com.nds.epg.xtvsi.XTVEventListener;
import com.nds.epg.xtvsi.XTVEventLocator;
import com.nds.epg.xtvsi.XTVFilterType;
import com.nds.epg.xtvsi.XTVManager;
import com.nds.epg.xtvsi.XTVSortType;
import com.nds.epg.xtvsi.rcm.ConflictException;
import com.nds.epg.xtvsi.rcm.ConflictListener;
import com.nds.epg.xtvsi.rcm.ConflictType;
import com.nds.epg.xtvsi.rcm.ResourceConflictManager;

/*
 * Copyright (c) NDS INDIA Pvt Ltd. All rights Reserved.
 * All Rights Reserved. No part of this software and its documentation may
 * be used, copied, modified, distributed or transmitted, in any form or
 * by any means, without the prior written permission of NDS India.
 *
 * @author anoops
 */

public class RecordHelper {

	public XTVManager xtvMgr = XTVManager.getInstance();

	public XTVEventLocator currLoc = null;

	private XTVEventLocator recordedEventLocator = null;

	public ResourceConflictManager resourceConflictManager = ResourceConflictManager
			.getInstance();

	private boolean isBoundaryCondition;

	public static boolean isEventEndTimeLessThan20Seconds;

	public RecordHelper() {
	}

	/**
	 * Book the event for Record.
	 *
	 * @param event
	 * @paramepgBookingType
	 *
	 * @throws InvalidParameterException
	 * @throws InvalidLocatorException
	 * @throws BookingException
	 * @throws ConflictException
	 */
	public void addXTVBooking(Event event, int epgBookingType)
			throws InvalidParameterException, BookingException,
			ConflictException {

		TestLog.debug("[RecordHelper][addXTVBooking()] called ");

		if (event == null) {
			TestLog.debug("[RecordHelper][addXTVBooking()] event null");
			throw (new InvalidParameterException(0, "Event is null"));
		}

		TestLog.debug("[RecordHelper][addXTVBooking()] called : "
				+ event.getEventName());
		TestLog.debug(" [RecordHelper][addXTVBooking()] Current time = "
				+ EPGTime.getUTCCurrentTime());
		TestLog.debug(" [RecordHelper][addXTVBooking()] Event start time = "
				+ event.getEventStartTime());

		if (epgBookingType == BookingType.SCHEDULER_RECORD
				|| epgBookingType == BookingType.SERIES_RECORD
				|| epgBookingType == BookingType.MANUAL_RECORD) {

			BookingOptions options = BookingOptions
					.getBookingOptions(epgBookingType);

			currLoc = (XTVEventLocator) xtvMgr.addEventBooking(event, options);

			if (currLoc != null) {
				if (hasRecordConflicts()) {
					TestLog
							.debug(" [RecordHelper][addXTVBooking()] Conflict happend ");
					throw new ConflictException(0, "conflict happened");
				} else {
					commit();
					TestLog
							.debug(" [RecordHelper][addXTVBooking()] Event booked ");
				}
			}
		}

	}
	public void mergeToSeries(XTVEventLocator xtvEventLocator){

		TestLog.debug("[RecordHelper][mergeToSeries()] called ");

		if (xtvEventLocator == null) {
		TestLog.debug("[RecordHelper][mergeToSeries()] event null"); 
		}

		TestLog.debug("[RecordHelper][addXTVBooking()] Event Id : " + xtvEventLocator.getXTVEventId());
		try{
			xtvMgr.mergeXTVEventToSeries(xtvEventLocator);
			}catch(Exception exp){
				exp.printStackTrace();
				}
		}
	public XTVEventLocator getRecordedEventLocator() {

		XTVEventFilter xEventFilter = (XTVEventFilter) XTVEventFilter
				.getXTVEventFilter();
		xEventFilter.setXTVFilterType(XTVFilterType.RECORD);
		XTVEventList xtvEventList = null;
		try {
			xtvEventList = (XTVEventList) xtvMgr.getXTVEventList(xEventFilter,
					XTVSortType.EVENT_START_TIME);
		} catch (InvalidParameterException e) {
			TestLog
					.debug("[RecordHelper][getRecordedEvent()] InvalidParameterException");
		} catch (BookingException e) {
			TestLog
					.debug("[RecordHelper][getRecordedEvent()] BookingException");
		}

		if ((xtvEventList == null) || (xtvEventList.size() <= 0)) {
			TestLog
					.debug("[RecordHelper][getRecordedEvent()] recorded event list size is zero");
		}

		else {
			recordedEventLocator = (XTVEventLocator) xtvEventList
					.getEventLocatorAt(0);
		}

		return recordedEventLocator;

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
	public void deleteRecord(XTVEvent xtvEvent)
			throws InvalidParameterException, BookingException {

		int locType = 0;

		TestLog.debug("[RecordHelper][deleteRecord()] called");
		locType = xtvEvent.getEventLocator().getType();
		TestLog.debug("[RecordHelper][deleteRecord()] locType=" + locType);

		if (locType == Locator.LOCATOR_TYPE_XTV_EVENT) {
			xtvMgr.cancelXTVEvent(xtvEvent.getEventLocator(),
					CancelOption.DELETE);
			TestLog
					.debug("[RecordHelper][deleteRecord()] Event deleted successfully");
		} else {
			TestLog.debug("[RecordHelper][deleteRecord()] Event not XTV ");
			throw new InvalidParameterException(0, "Invalid Parameter");
		}
	}

	public void cancelXTVEvent(XTVEvent xtvEvent, int cancelOption) {
		TestLog.debug("[RecordHelper][cancelXTVEvent] called");
		try {
			xtvMgr.cancelXTVEvent(xtvEvent.getEventLocator(), cancelOption);
		} catch (InvalidParameterException e) {
			TestLog
					.debug("[RecordHelper][cancelXTVEvent] InvalidParameterException"
							+ e.getMessage());

		} catch (BookingException e) {
			TestLog.debug("[RecordHelper][cancelXTVEvent] BookingException"
					+ e.getMessage());
		}

	}

	/**
	 * Delete all the booked event which is booked for RECORD.
	 *
	 * @throws InvalidParameterException
	 * @throws BookingException
	 */
	public void deleteAllRecords() throws InvalidParameterException,
			BookingException {

		int i = 0;

		TestLog.debug("[RecordHelper][deleteAllRecords()] called");
		XTVEventFilter xEventFilter = (XTVEventFilter) XTVEventFilter
				.getXTVEventFilter();
		xEventFilter.setXTVFilterType(XTVFilterType.RECORD);
		XTVEventList xEventList = (XTVEventList) xtvMgr.getXTVEventList(
				xEventFilter, XTVSortType.EVENT_START_TIME);
		TestLog
				.debug("[RecordHelper][deleteAllRecords()] xEventList Size before delete =  "
				+ xEventList.size());

		/* Remove all the booked events */
		for (i = 0; i < xEventList.size(); i++) {
			XTVEvent xtvEvent = (XTVEvent) xEventList.elementAt(i);
			TestLog.debug("[RecordHelper][deleteAllRecords()] "
					+ xtvEvent.getEventName());
			TestLog.debug("[RecordHelper][deleteAllRecords()] event type"
					+ xtvEvent.getEventType());
			try {
				xtvMgr.cancelXTVEvent(xtvEvent.getEventLocator(),
						CancelOption.DELETE);
				TestLog
						.debug(" [RecordHelper][deleteAllRecords()] Event deleted successfully");
			} catch (BookingException e) {
				TestLog
						.debug("[RecordHelper][deleteAllRecords()] got BookingException for event no:"
								+ i);
			} catch (Exception e) {
				TestLog
						.debug("[RecordHelper][deleteAllRecords()] got Exception for event no:"
								+ i);
			}
		}
		/* Again list is queried to check if xtv events are deleted or not */
		XTVEventList xEventList1 = (XTVEventList) xtvMgr.getXTVEventList(
				xEventFilter, XTVSortType.EVENT_START_TIME);
		TestLog
				.debug("[RecordHelper][deleteAllRecords()] xEventList Size after delete=  "
						+ xEventList1.size());
	}

	public void deleteAllSeriesRecords() throws InvalidParameterException,
			BookingException {

		int i = 0;

		TestLog.debug("[RecordHelper][deleteAllRecords()] called");
		XTVEventFilter xEventFilter = (XTVEventFilter) XTVEventFilter
				.getXTVEventFilter();
		xEventFilter.setXTVFilterType(XTVFilterType.SERIES_LINK_ALL);
		XTVEventList xEventList = (XTVEventList) xtvMgr.getXTVEventList(
				xEventFilter, XTVSortType.EVENT_START_TIME);
		TestLog
				.debug("[RecordHelper][deleteAllSeriesRecords()] xEventList Size before delete =  "
						+ xEventList.size());
		
		if(xEventList.size()>0){
			XTVCollectionInfoList collectionList = null;
	        try {
		    collectionList = xtvMgr.getXTVCollectionInfoList(
		                XTVCollectionInfo.COLLECTION_TYPE_SERIES,
		                XTVCollectionInfo.COLLECTION_SORT_TYPE_BOOKING_TIME);
	        } catch (BookingException e) {
	            TestLog
					.debug("[RecordHelper][deleteAllRecords()] BookingException");
	        }  catch (InvalidParameterException e) {
	            TestLog
					.debug("[RecordHelper][deleteAllRecords()] InvalidParameterException");
	        }
	        TestLog
					.debug("[RecordHelper][deleteAllRecords()] collection size = "+ collectionList.size());
		/* Remove all the booked events */
			for (i = 0; i < collectionList.size(); i++) {
	            XTVCollectionInfo collInfo = (XTVCollectionInfo)collectionList.elementAt(i);
	            try {
	                collInfo.delete(CancelOption.DELETE_ALL_EPISODES);

	                TestLog
	    				.debug("[RecordHelper][deleteAllRecords()] cancel series at index ="+ i);
	            } catch (BookingException e) {
	            TestLog
	    				.debug("[RecordHelper][deleteAllRecords()] BookingException on cancel series");
	            }
	        }
		}
		

		/* Remove all the booked events */
		/*	for (i = 0; i < xEventList.size(); i++) {
			 xtvEvent = (XTVEvent) xEventList.elementAt(i);
			TestLog.debug("[RecordHelper][deleteAllRecords()] "
					+ xtvEvent.getEventName());
			TestLog.debug("[RecordHelper][deleteAllRecords()] event type"
					+ xtvEvent.getEventType());
			try {
				xtvMgr.cancelXTVEvent(xtvEvent.getEventLocator(),
						CancelOption.DELETE);
				TestLog
						.debug(" [RecordHelper][deleteAllRecords()] Event deleted successfully");
			} catch (BookingException e) {
				TestLog
						.debug("[RecordHelper][deleteAllRecords()] got BookingException for event no:"
								+ i);
			} catch (Exception e) {
				TestLog
						.debug("[RecordHelper][deleteAllRecords()] got Exception for event no:"
								+ i);
			}
		}
		*/
		/* Again list is queried to check if xtv events are deleted or not */
		XTVEventList xEventList1 = (XTVEventList) xtvMgr.getXTVEventList(
				xEventFilter, XTVSortType.EVENT_START_TIME);
		TestLog
				.debug("[RecordHelper][deleteAllSeriesRecords()] xEventList Size after delete=  "
				+ xEventList1.size());
	}

	/**
	 * Commit the booked event.
	 *
	 * @throws InvalidParameterException
	 * @throws BookingException
	 */
	public void commit() throws InvalidParameterException, BookingException {

		TestLog.debug(" [RecordHelper][commit()] calling function ");
		xtvMgr.commitEventBooking(currLoc,
				BookingCommitOptions.IGNORE_ALL_CONFLICT);
		TestLog.debug(" [RecordHelper][commit()] Event Commited successfully ");
	}

	/**
	 * To register the XTV RCM notifications.
	 *
	 * @throws InvalidParameterException
	 */
	public void registerRCMListener(ConflictListener lis)
			throws InvalidParameterException {

		TestLog.debug(" [RecordHelper][registerRCMListener()] called ");
		if (null != lis) {
			/*
			 * resourceConflictManager.registerConflictEventListener(ConflictType
			 * .TUNER_IMMEDIATE, lis);
			 *//* NMJ */
			resourceConflictManager.registerConflictEventListener(
					resourceConflictManager.MASK_ALL, lis);

		}
	}

	/**
	 * To de-register the XTV RCM notifications.
	 *
	 * @throws InvalidParameterException
	 */
	public void deRegisterRCMListener(ConflictListener lis)
			throws InvalidParameterException {

		TestLog.debug(" [RecordHelper][deRegisterRCMListener()] called ");
		resourceConflictManager.deRegisterConflictEventListener(
				ConflictType.TUNER_IMMEDIATE, lis);
	}

	/**
	 * To register the XTV event notifications.
	 *
	 * @throws InvalidParameterException
	 */
	public void registerRecordListener(RecordListener lis,
			XTVEventListener evtLis) throws InvalidParameterException {

		TestLog.debug(" [RecordHelper][registerRecordListener()] called ");
		if (null != evtLis) {
			XTVManager.getInstance().registerXTVListener(
					XTVManager.XTV_NOTIFY_ALL_MASK, evtLis);
		}
		if (null != lis) {
			XTVManager.getInstance().registerRecordListener(lis);
		}
	}

	/**
	 * To de-register the XTV event notifications.
	 *
	 * @throws InvalidParameterException
	 */
	public void deRegisterRecordListener(RecordListener lis,
			XTVEventListener evtLis) throws InvalidParameterException {

		TestLog.debug(" [RecordHelper][deRegisterRecordListener()] called ");
		if (lis != null) {
			XTVManager.getInstance().deRegisterRecordListener(lis);
		}

		if (evtLis != null) {
			XTVManager.getInstance().deRegisterXTVListener(
					XTVManager.XTV_NOTIFY_ALL_MASK, evtLis);
		}

	}

	public XTVEventList getXTVEventListForType(int filterType)
			throws InvalidParameterException, BookingException {

		XTVEventFilter xEventFilter = (XTVEventFilter) XTVEventFilter
				.getXTVEventFilter();
		xEventFilter.setXTVFilterType(filterType);
		XTVEventList xEventList1 = (XTVEventList) xtvMgr.getXTVEventList(
				xEventFilter, XTVSortType.EVENT_START_TIME);
		return xEventList1;
	}

	/**
	 * Return true if conflict happens.
	 */
	private boolean hasRecordConflicts() throws InvalidParameterException,
			ConflictException {

		int checkConflict = 0;
		boolean isConflictHappen = false;

		TestLog.debug(" [RecordHelper][hasRecordConflicts()] called ");
		ResourceConflictManager conMgr = ResourceConflictManager.getInstance();
		checkConflict = conMgr.checkConflict(currLoc,
				ResourceConflictManager.MASK_ALL);

		if (0 != checkConflict) {
			isConflictHappen = true;
		} else {
			isConflictHappen = false;
		}
		TestLog
				.debug(" [RecordHelper][hasRecordConflicts()] isConflictHappen = "
						+ isConflictHappen);
		return isConflictHappen;
	}

	/**
	 *
	 * @param currevent
	 *            The event to be test for boundary condition
	 * @return -1 if the event is about to expire in 20 seconds or if the
	 *         elapsed duration is less than 20 seconds. 0 if it does not
	 *         matches the boundary condition
	 * @throws InvalidParameterException
	 */
	public int checkForBoundaryCondition(Event currevent)
			throws InvalidParameterException {
		if (currevent == null) {
			throw new InvalidParameterException(1, "Service is null");
		}

		int currentTime = 0, eventStartTime = 0, eventDuration = 0, waitTime = 0;

		currentTime = EPGTime.getUTCCurrentTime();
		eventStartTime = currevent.getEventStartTime();
		eventDuration = ((currevent.getEventDuration()) / 1000);

		TestLog.debug(" checkForCurrentEvent event name "
				+ currevent.getEventName());
		TestLog.debug(" checkForCurrentEvent Event start time = "
				+ eventStartTime);
		TestLog.debug(" checkForCurrentEvent current time = " + currentTime);
		TestLog
				.debug(" checkForCurrentEvent event duration = "
						+ eventDuration);

		if ((currentTime - eventStartTime) > 0) {
			TestLog.debug(" checkForCurrentEvent, event has already started");
			if (((eventStartTime + eventDuration) - currentTime) < 20) {
				TestLog
						.debug("checkForCurrentEvent has less than 20s to expire");
				waitTime = -1;
				/* used for event conflict validation */
				isEventEndTimeLessThan20Seconds = true;
			} else {
				TestLog
						.debug("checkForCurrentEvent event has more than 20s to expire");
			}
		} else if ((eventStartTime - currentTime) > 0) {
			TestLog.debug(" checkForCurrentEvent, event is future");
			if ((eventStartTime - currentTime) < 20) {
				waitTime = eventStartTime - currentTime;
				TestLog.debug("checkForCurrentEvent wait for " + waitTime
						+ "s for event to start");
			} else {
				waitTime = 0;
				TestLog.debug("checkForCurrentEvent wait for " + waitTime
						+ "s for event to start");
			}
		}
		return waitTime;
	}

	public Event getCurrentEvent(EventList eventList)
			throws InvalidParameterException, InvalidServiceException,
			InvalidEventFilterException {
		/* Re-initialise: used for event conflict validation */
		isEventEndTimeLessThan20Seconds = false;
		if (eventList == null) {
			throw new InvalidParameterException(1, "Service is null");
		}
		Event event = null;
		int index = 0, ret = 0;
		TestLog.debug("getCurrentEvent eventList size:" + eventList.size());

		for (index = 0; index < eventList.size(); index++) {
			event = (Event) eventList.elementAt(index);
			ret = checkForBoundaryCondition(event);
			if ((ret == 0) || (ret > 0)) {
				break;
			}
			setIsBoundaryCondition(true);
		}

		return event;
	}

	private void setIsBoundaryCondition(boolean b) {
		this.isBoundaryCondition = b;

	}

	public boolean isBoundaryCondition() {
		return isBoundaryCondition;
	}

}
