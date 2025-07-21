/**
 * **************************************************************************
 * <p/>
 * Copyright (c) 2013  : Cisco Video Technologies India Pvt Ltd.
 * <p/>
 * P R O P R I E T A R Y        C O N F I D E N T I A L
 * <p/>
 * The copyright of this document is vested in Cisco Video Technologies India Pvt Ltd. without
 * whose prior written permission its contents must not be published,adapted
 * or reproduced in any form or disclosed or issued to any third party.
 * ****************************************************************************
 * <p/>
 * Project Name   	:	 EMD
 * Task/Module Name 	:	 PVR
 * File Name			:	 RecordToRemindChangeStrategyInGuardTime.java
 * Author				:	 Emani
 * Date				:	 Nov 11, 2015
 * ***************************************************************************
 */
package com.nds.droid.app.testcases.EMD_ChangeStrategy;

import com.nds.core.ObjectNotCreatedException;
import com.nds.core.content.ContentOriginType;
import com.nds.core.util.InvalidLocatorException;
import com.nds.droid.app.helper.GSAResultListener;
import com.nds.droid.app.helper.GSASearchHelper;
import com.nds.droid.app.helper.RecordHelper;
import com.nds.droid.app.testcases.PPM.PPMHelper.PPMContantFields;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.EPGTime;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.content.management.ContentIterator;
import com.nds.epg.globalsearch.*;
import com.nds.epg.servicequery.CompositeServiceFilter;
import com.nds.epg.servicequery.EPGServiceList;
import com.nds.epg.servicequery.EPGServiceListFilter;
import com.nds.epg.servicequery.ServiceListFactory;
import com.nds.epg.si.event.Event;
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.si.service.Service;
import com.nds.epg.si.service.ServiceFilter;
import com.nds.epg.si.service.ServiceLocator;
import com.nds.epg.stream.StreamException;
import com.nds.epg.stream.StreamManager;
import com.nds.epg.xtvsi.*;
import com.nds.epg.xtvsi.rcm.ConflictException;
import com.nds.epg.system.PVRControl;
import com.nds.epg.system.SystemManager;
import com.nds.epg.system.persistentstore.PersistentStoreException;
import com.nds.epg.si.event.EventLocator;

/**
 * In init() method 1) Select a SAT service for booking a recording. 2) Make GSA
 * Grid Search request for events in SAT service. 3) Select nearest future event
 * for Recording. 4) Set the time to start the future event as event guard time
 * so that recording of future event will start immediately. 5) Wait for record
 * started notification from XTVManager. 4) Make planner GSA request for number
 * of recordings. In execute() method 5) Change record to remind 6) Make planner
 * GSA request for number of reminders. 7) Upon planner callback make GSA
 * request for number of recordings.
 */
public class RecordToRemindChangeStrategyInGuardTime extends TestCase implements
		RecordListener {

	private String testcaseName = "RecordToRemindChangeStrategyInGuardTime";
	private GSASearchHelper gsaHelper = null;
	private SortCriteria sortCriteria = null;
	private Event DVBEventForBooking = null;
	private XTVManager xtvInstance = null;
	private XTVEvent recordingXTVEventLoc = null;
	private XTVEvent reminderXTVEvent = null;
	private boolean eventBookedForRecord = false;
	private boolean eventChangedFromRecordingToReminder = false;
	private int numOfRecordingsAfterChangingRecordingToReminder = 0;
	private int numOfRemindersAfterChangingRecordingToReminder = 0;
	private int numOfRecordingAfterBookingRecording = 0;
	private int defaultStartGuardTime = 0;
	private int defaultEndGuardTime = 0;

	public boolean init(String sequenceId, TestCaseParam param) {
		log("Enter Init");

		xtvInstance = XTVManager.getInstance();

		// sort criteria used for listing grid, recording/reminders
		sortCriteria = new SortCriteria();
		sortCriteria.setOrder(SortCriteria.SORT_ORDER_ASCENDING);
		sortCriteria.setType(SortCriteria.SORT_TYPE_START_TIME);

		gsaHelper = new GSASearchHelper();

		// retrieve an event through GSA grid for booking
		retrieveBroadcastEvents();
		stall(40 * 1000);

		log("Exit Init");
		return true;
	}

	public void execute() {
		log("Enter execute");

		if ((null != DVBEventForBooking) && (null != recordingXTVEventLoc)) {

			changeRecordToRemind(DVBEventForBooking);
			searchPlannerForEventsBookedForReminder();
			stall(20 * 1000);

		} else {
			log("execute:: DVBEventForBooking " + DVBEventForBooking
					+ " recordingXTVEventLoc " + recordingXTVEventLoc);
		}

		log("Exit execute");
		return;
	}

	public void unInit() {
		boolean testCasePass = false;
		log("Enter unInit");

		log("numOfRecordingAfterBookingRecording "
				+ numOfRecordingAfterBookingRecording);
		log("numOfRecordingsAfterChangingRecordingToReminder "
				+ numOfRecordingsAfterChangingRecordingToReminder);
		log("numOfRemindersAfterChangingRecordingToReminder "
				+ numOfRemindersAfterChangingRecordingToReminder);

		if ((numOfRecordingAfterBookingRecording == 1)
				&& (numOfRecordingsAfterChangingRecordingToReminder == 0)
				&& (numOfRemindersAfterChangingRecordingToReminder == 1)) {

			// XTV-ProgId should not be changed when changed from record to
			// remind. Meaning same entry should be modified from record to
			// remind.
			boolean locatorsEqual = false;
			try {
				locatorsEqual = recordingXTVEventLoc.getEventLocator()
						.compareLocator(reminderXTVEvent.getEventLocator());
			} catch (com.nds.epg.appbase.InvalidLocatorException e) {
				log("unInit:: InvalidLocatorException " + e.getMessageId());
			}

			log("locatorsEqual " + locatorsEqual);
			if (true == locatorsEqual) {
				testCasePass = true;
			}
		}

		if (true == testCasePass) {
			setResult(PASS);
		} else {
			setResult(FAIL);
		}

		// cleanup
		setRecordGuardTime(defaultStartGuardTime, defaultEndGuardTime);
		cancelRecord();

		log("Exit unInit");
		return;
	}

	private void setRecordGuardTime(int startGuardTime, int endGuardTime) {
		PVRControl pvrControl = null;
		log("Enter setRecordGuardTime");

		try {
			pvrControl = SystemManager.getInstance().getXTVControl();

			defaultStartGuardTime = pvrControl.getRecordGuardTime(0);
			defaultEndGuardTime = pvrControl.getRecordGuardTime(1);

			pvrControl.setRecordGuardTime(startGuardTime, 0);
			pvrControl.setRecordGuardTime(endGuardTime, 1);

			SystemManager.getInstance().setXTVControl(pvrControl);

		} catch (InvalidParameterException e) {
			log("setRecordGuardTime:: InvalidParameterException "
					+ e.getMessageId());
		} catch (PersistentStoreException e) {
			log("setRecordGuardTime:: PersistentStoreException");
		}

		log("Exit setRecordGuardTime");
		return;
	}

	private void bookRecord(Event event) {
		log("Enter bookRecord");

		if (null != event) {
			try {
				int currentTime = EPGTime.getUTCCurrentTime();
				int eventStartTime = event.getEventStartTime();
				int startGuardTime = ((eventStartTime - currentTime) * 1000); /*
																			 * start
																			 * recording
																			 * from
																			 * now
																			 */
				int endGuardTime = (300 * 1000); /* 5 mins */

				setRecordGuardTime(startGuardTime, endGuardTime);
				xtvInstance.registerRecordListener(this);

				RecordHelper recordHelper = new RecordHelper();
				recordHelper.addXTVBooking(event, BookingType.SCHEDULER_RECORD);
				log("iseventBooked for record "
						+ xtvInstance.isEventBooked(event.getEventLocator()));

				if (xtvInstance.isEventBooked(event.getEventLocator()) == BookingType.SCHEDULER_RECORD) {
					eventBookedForRecord = true;
				}

			} catch (InvalidParameterException e) {
				log("bookRecord:: InvalidParameter " + e.getMessageId());
			} catch (BookingException e) {
				log("bookRecord :: BookingException " + e.getMessageId());
			} catch (ConflictException e) {
				log("bookRecord::  Conflict Exc " + e.getMessageId());
			}
		}

		log("Exit bookRecord");
		return;
	}

	private void changeRecordToRemind(Event event) {
		XTVEventLocator remindLoc = null;
		log("Enter changeRecordToRemind");

		try {

			BookingOptions options = BookingOptions
					.getBookingOptions(BookingType.REMIND);

			remindLoc = (XTVEventLocator) xtvInstance.addEventBooking(event,
					options);

			if (null != remindLoc) {

				xtvInstance.commitEventBooking(remindLoc,
						BookingCommitOptions.IGNORE_ALL_CONFLICT);

				log("iseventBooked for remind "
						+ xtvInstance.isEventBooked(event.getEventLocator()));

				if (xtvInstance.isEventBooked(event.getEventLocator()) == BookingType.REMIND) {
					eventChangedFromRecordingToReminder = true;
				}
			}

		} catch (InvalidParameterException e) {
			log("changeRecordToRemind:: InvalidParameter " + e.getMessageId());
		} catch (BookingException e) {
			log("changeRecordToRemind :: BookingException " + e.getMessageId());
		}

		log("Exit changeRecordToRemind");
		return;
	}

	private void cancelRecord() {
		log("Enter cancelRecord");

		try {

			if (recordingXTVEventLoc != null) {

				xtvInstance.cancelXTVEvent(
						recordingXTVEventLoc.getEventLocator(),
						CancelOption.DELETE);
				log("cancelRecord :: Cancel requested to XTVManager");

			}

		} catch (InvalidParameterException e) {
			log("cancelRecord:: InvalidParameter " + e.getMessageId());
		} catch (BookingException e) {
			log("cancelRecord :: BookingException " + e.getMessageId());
		}

		log("Exit cancelRecord");
		return;
	}

	private void retrieveBroadcastEvents() {
		log("Enter retrieveBroadcastEvents");

		GlobalSearchFilter gsFilter = GlobalSearchFilter
				.getGlobalSearchFilter();

		int startEventQueryTime = EPGTime.getUTCCurrentTime();
		int endEventQueryTime = EPGTime.getUTCCurrentTime() + (12 * 60 * 60);

		int[] origins = new int[] { ContentOriginType.LOCAL };
		ContentOriginFilter[] originFilters = new ContentOriginFilter[] { ContentOriginFilter
				.getContentOriginFilter(SourceType.BROADCAST) };
		originFilters[0].setOrigin(origins);

		gsFilter.setContentOriginFilters(originFilters);
		gsFilter.setResultElementType(SearchFilter.RESULT_ELEMENT_TYPE_GRID_ITEM);
		gsFilter.setResultElementGridItemType(SearchFilter.RESULT_ELEMENT_GRID_ITEM_TYPE_SERVICE);
		gsFilter.setStartTime(startEventQueryTime);
		gsFilter.setEndTime(endEventQueryTime);
		gsFilter.setSource(SourceType.BROADCAST);

		try {
			gsFilter.setLocators(configureServiceLocator());
		} catch (InvalidLocatorException e) {

			log("retrieveBroadcastEvents"
					+ ", InvalidLocatorException is occured !!!!!"
					+ e.getMessage());
		}

		gsaHelper.startGSASearch(gsFilter, sortCriteria, new GridGSAListener(),
				false);

		log("Exit retrieveBroadcastEvents");
		return;
	}

	private ServiceLocator[] configureServiceLocator() {
		Service service = null;
		log("Enter configureServiceLocator");

		ServiceFilter serviceFilter = EPGServiceListFilter
				.getEPGServiceListFilter();
		ServiceListFactory serviceListFactory = ServiceListFactory
				.getInstance();
		CompositeServiceFilter compositeServiceFilter = CompositeServiceFilter
				.getCompositeServiceFilter();
		ServiceLocator[] locator = new ServiceLocator[1];

		try {

			serviceFilter.setServiceFilterStartChannelNumber(1);
			serviceFilter.setServiceFilterEndChannelNumber(1000);
			compositeServiceFilter.add(serviceFilter);

			EPGServiceList serviceList = serviceListFactory
					.getEPGServiceList(compositeServiceFilter);
			service = selectSATServiceForRecording(serviceList);

			tuneToChannel(service);
			locator[0] = service.getServiceLocator();

			serviceList.destroy();

		} catch (InvalidParameterException e) {

			log("init" + ", InvalidParameterException is occured !!!!!"
					+ e.getMessageId());

		} catch (ObjectNotCreatedException e) {

			log("init" + ", ObjectNotCreatedException is occured !!!!!"
					+ e.getMessage());

		} catch (InvalidServiceException e) {

			log("init" + ", InvalidServiceException is occured !!!!!"
					+ e.getMessageId());

		}

		log("Exit configureServiceLocator");
		return locator;
	}

	private Service selectSATServiceForRecording(EPGServiceList serviceList)
			throws InvalidServiceException {
		int indx = 0;
		Service selectedService = null;
		Service tempService = null;

		log("Enter selectSATServiceForRecording");

		log("selectSATServiceForRecording" + "serviceList size "
				+ serviceList.size());

		while (indx < serviceList.size()) {
			tempService = (Service) serviceList.get(indx);

			if (tempService.getServiceType() == Service.DELIVERY_TYPE_SATELLITE) {
				selectedService = tempService;
				log("selectSATServiceForRecording " + "service "
						+ selectedService.getServiceName()
						+ " selected for recording");
				break;
			}
			++indx;
		}

		if (null == selectedService) {
			throw new InvalidServiceException(0, "Unable to find SAT service");
		}

		log("Exit selectSATServiceForRecording");
		return selectedService;
	}

	private void tuneToChannel(Service service) {
		log("Enter tuneToChannel");

		try {

			StreamManager.getInstance().tune(service.getServiceLocator(), true);

		} catch (com.nds.epg.appbase.InvalidLocatorException e) {
			e.printStackTrace();
			log("tuneToChannel:: InvalidLocatorException " + e.getMessageId());
		} catch (StreamException e) {
			e.printStackTrace();
			log("tuneToChannel:: Streamexception " + e.getMessageId());
		}

		log("Exit tuneToChannel");
		return;
	}

	private class GridGSAListener implements GSAResultListener {

		public void onGSACallback(GlobalSearchResultList list) {
			SearchResultGridItem resultItem = null;
			log(" onGSACallback " + list.size());

			if (list.size() > 0) {
				while (list.hasNext()) {
					resultItem = (SearchResultGridItem) list.next();

					if (resultItem != null) {
						SearchResultGridItem gridItem = resultItem;

						// get the service from grid item
						Service service = gridItem.getGridItem();
						try {
							log("service Name  = " + service.getServiceName()
									+ " Service type "
									+ service.getServiceType());

						} catch (InvalidServiceException e) {
							log(" onGSACallback :: InvalidServiceException "
									+ e.getMessageId());
						}

						DVBEventForBooking = chooseFutureEventForBooking(gridItem
								.getGridItemContents());
						bookRecord(DVBEventForBooking);
						break;
					}
				}
			}
		}
	}

	private Event chooseFutureEventForBooking(ContentIterator eventIterator) {

		final int MIN_GAP_NEAREST_FUTURE_EVENT = (10 * 60);
		int currentTime = 0;
		int eventStartTime = 0;
		Event tempEvent = null;
		Event preferredEvent = null;

		log("Enter chooseFutureEventForBooking");

		currentTime = EPGTime.getUTCCurrentTime();

		// Events from future are booked for recording so that they can be
		// changed to reminder.
		while (eventIterator.hasNext()) {

			tempEvent = (Event) eventIterator.next();
			eventStartTime = tempEvent.getEventStartTime();

			log("Event " + tempEvent.getEventName() + " eventStartTime "
					+ tempEvent.getEventStartTime() + " currentTime "
					+ currentTime);

			if ((eventStartTime - currentTime) > MIN_GAP_NEAREST_FUTURE_EVENT) {
				preferredEvent = tempEvent;

				log(" Event Selected " + preferredEvent.getEventName());
				break;
			}
		}

		log("Exit chooseFutureEventForBooking");
		return preferredEvent;
	}

	private class PlannerGSAListener implements GSAResultListener {

		private static final int SEARCH_QUERY_FOR_RECORDINGS = 1;
		private static final int SEARCH_QUERY_FOR_REMINDERS = 2;
		private int searchQueryType = 0;

		public PlannerGSAListener(int searchQueryType) {
			this.searchQueryType = searchQueryType;
		}

		public void onGSACallback(GlobalSearchResultList list) {
			SearchResultItem resultItem = null;
			log("PlannerGSAListener:: onGSACallback " + list.size());

			if (searchQueryType == SEARCH_QUERY_FOR_REMINDERS) {
				numOfRemindersAfterChangingRecordingToReminder = list.size();

				if (list.size() > 0) {
					while (list.hasNext()) {
						resultItem = (SearchResultItem) list.next();
						XTVEvent event = (XTVEvent) resultItem.getContent();
						log("PlannerGSAListener ::  Event " + event.getName()
								+ " Resolution "
								+ event.getEventResolutionType());
						reminderXTVEvent = event;
					}
				}

				searchPlannerForEventsBookedForRecording();

			} else if (searchQueryType == SEARCH_QUERY_FOR_RECORDINGS) {

				if (eventBookedForRecord == true) {
					numOfRecordingAfterBookingRecording = list.size();
					eventBookedForRecord = false;

					if (list.size() > 0) {
						while (list.hasNext()) {
							resultItem = (SearchResultItem) list.next();
							XTVEvent event = (XTVEvent) resultItem.getContent();
							log("PlannerGSAListener ::  Event "
									+ event.getName() + " Resolution "
									+ event.getEventResolutionType());
							recordingXTVEventLoc = event;
						}
					}

				} else if (eventChangedFromRecordingToReminder == true) {
					eventChangedFromRecordingToReminder = false;
					numOfRecordingsAfterChangingRecordingToReminder = list
							.size();
				}

			}

			return;
		}
	}

	private void searchPlannerForEventsBookedForRecording() {
		log("Enter searchPlannerForEventsBookedForRecording");

		int sourceType = SourceType.RECORDED;
		GlobalSearchFilter globalSearchFilter = GlobalSearchFilter
				.getGlobalSearchFilter();

		DVRFilter dvrFilters[] = new DVRFilter[1];
		dvrFilters[0] = DVRFilter.getDVRFilter();
		dvrFilters[0]
				.setBookingType(ContentFilterConstants.CONTENT_BOOKING_TYPE_FILTER_EXPLICIT);

		globalSearchFilter.setSource(sourceType);
		globalSearchFilter.setMaxResults(PPMContantFields.MAX_GSA_RESULTS);
		globalSearchFilter.setThreshold(PPMContantFields.GSA_THRESHOLD_LIMIT);
		globalSearchFilter.setDVRFilters(dvrFilters);

		gsaHelper.startGSASearch(globalSearchFilter, sortCriteria,
				new PlannerGSAListener(
						PlannerGSAListener.SEARCH_QUERY_FOR_RECORDINGS), true);

		log("Exit searchPlannerForEventsBookedForRecording");
		return;
	}

	private void searchPlannerForEventsBookedForReminder() {
		log("Enter searchPlannerForEventsBookedForReminder");

		int sourceType = SourceType.RECORDED;
		GlobalSearchFilter globalSearchFilter = GlobalSearchFilter
				.getGlobalSearchFilter();

		DVRFilter dvrFilters[] = new DVRFilter[1];
		dvrFilters[0] = DVRFilter.getDVRFilter();
		dvrFilters[0]
				.setBookingType(ContentFilterConstants.CONTENT_BOOKING_TYPE_FILTER_REMINDER);

		globalSearchFilter.setSource(sourceType);
		globalSearchFilter.setMaxResults(PPMContantFields.MAX_GSA_RESULTS);
		globalSearchFilter.setThreshold(PPMContantFields.GSA_THRESHOLD_LIMIT);
		globalSearchFilter.setDVRFilters(dvrFilters);

		gsaHelper.startGSASearch(globalSearchFilter, sortCriteria,
				new PlannerGSAListener(
						PlannerGSAListener.SEARCH_QUERY_FOR_REMINDERS), true);

		log("Exit searchPlannerForEventsBookedForReminder");
		return;
	}

	public void recordNotification(EventLocator eventLocator, int type,
			int reason) {
		log("recordNotification, eventLocator.getType = "
				+ eventLocator.getType() + ", type = " + type + ", reason = "
				+ reason);

		if (type == RecordNotificationType.RECORD_STARTED) {
			log("recordNotification, RecordNotificationType.RECORD_STARTED");
			searchPlannerForEventsBookedForRecording();
		} else if (type == RecordNotificationType.RECORD_FAILED) {
			log("recordNotification, RecordNotificationType.RECORD_FAILED");
		} else if (type == RecordNotificationType.RECORD_STOPED) {
			log("recordNotification, RecordNotificationType.RECORD_STOPED");
		}
	}

	private void log(String msg) {
		System.out.println(msg);
		// TestLog.info(testcaseName + " ::  " + msg);
	}
}
