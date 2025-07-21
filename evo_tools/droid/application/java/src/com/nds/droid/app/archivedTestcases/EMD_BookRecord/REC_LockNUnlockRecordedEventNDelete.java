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
 * Project Name   	    :	 EMD PVR
 * Task/Module Name 	:	 EMD - Book Record
 * File Name			:	 REC_LockNUnlockRecordedEventNDelete.java
 * Author				:	 Muthuraj B
 * Date				    :	 Dec 03, 2015
 * ***************************************************************************
 */
package com.nds.droid.app.testcases.EMD_BookRecord;

import com.nds.core.ObjectNotCreatedException;
import com.nds.core.content.ContentOriginType;
import com.nds.core.util.InvalidLocatorException;
import com.nds.droid.app.helper.RecordHelper;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.EPGTime;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.content.management.ContentIterator;
import com.nds.epg.globalsearch.ContentFilterConstants;
import com.nds.epg.globalsearch.ContentOriginFilter;
import com.nds.epg.globalsearch.DVRFilter;
import com.nds.epg.globalsearch.GlobalSearchException;
import com.nds.epg.globalsearch.GlobalSearchFilter;
import com.nds.epg.globalsearch.GlobalSearchListener;
import com.nds.epg.globalsearch.GlobalSearchManager;
import com.nds.epg.globalsearch.GlobalSearchProvider;
import com.nds.epg.globalsearch.GlobalSearchResultList;
import com.nds.epg.globalsearch.RetrievalConfig;
import com.nds.epg.globalsearch.RetrievalDirection;
import com.nds.epg.globalsearch.SearchFilter;
import com.nds.epg.globalsearch.SearchResultGridItem;
import com.nds.epg.globalsearch.SearchResultItem;
import com.nds.epg.globalsearch.SearchStatus;
import com.nds.epg.globalsearch.SortCriteria;
import com.nds.epg.globalsearch.SourceType;
import com.nds.epg.servicequery.CompositeServiceFilter;
import com.nds.epg.servicequery.EPGServiceList;
import com.nds.epg.servicequery.EPGServiceListFilter;
import com.nds.epg.servicequery.ServiceListFactory;
import com.nds.epg.si.event.Event;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.si.service.DVBService;
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.si.service.Service;
import com.nds.epg.si.service.ServiceFilter;
import com.nds.epg.si.service.ServiceLocator;
import com.nds.epg.stream.StreamException;
import com.nds.epg.stream.StreamListener;
import com.nds.epg.stream.StreamManager;
import com.nds.epg.stream.StreamState;
import com.nds.epg.stream.StreamStateListener;
import com.nds.epg.stream.StreamType;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.BookingType;
import com.nds.epg.xtvsi.CancelOption;
import com.nds.epg.xtvsi.DiskEvent;
import com.nds.epg.xtvsi.DiskStoreType;
import com.nds.epg.xtvsi.RecordListener;
import com.nds.epg.xtvsi.RecordNotificationType;
import com.nds.epg.xtvsi.RecordReasonCode;
import com.nds.epg.xtvsi.RecordStatus;
import com.nds.epg.xtvsi.XTVEvent;
import com.nds.epg.xtvsi.XTVEventListener;
import com.nds.epg.xtvsi.XTVEventLocator;
import com.nds.epg.xtvsi.XTVEventNotificationType;
import com.nds.epg.xtvsi.XTVEventPropertyType;
import com.nds.epg.xtvsi.XTVManager;
import com.nds.epg.xtvsi.rcm.ConflictException;

/**
 * Prerequisites-delete all recordings Steps: 
 * 1) Get EPG service list, tune(service 200) to any one satellite service(optional) 
 * 2) Get current event for satellite service => perform search to list current event 
 * 3) Book that current event for recording, wait till record completion
 * 4) Perform search to list recorded event
 * 5) Lock the recorded event.
 * 6) Unlock the recorded event. 
 * 5) delete the recording or recorded events 
 * 6) perform search, now the search list should be zero 
 * 7) do cleanup and validation of use case
 */
public class REC_LockNUnlockRecordedEventNDelete extends TestCase implements StreamStateListener {

	private final String TN = "REC_LockNUnlockRecordedEventNDelete, ";
	private Event bookedEvent;
	private RecordHelper recordHelper;
	private RecordEventListener recordEventListener;
	private XTVEvent plannerEvent;

	private boolean isRecordingStarted = false;
	private boolean isRecordingStoped = false;
	private boolean isEventBooked;
	private XTVManager xtvManager;
	private int GRID_SEARCH = 0, BOOKED_SEARCH = 1, DELETED_SEARCH = 2;
	private final int GSA_MAX_RESULT = 100; 
	private final int GSA_THRESHOLD_LIMIT = 5;
	private int serviceNumWith5minEvtDuration;
	private static final int PAGE_SIZE = 5;
	private DVBService service1 = null;
	private StreamManager streamManager = null;
	private ServiceLocator[] service1Locator = new ServiceLocator[1];
	private int gRecordBookedListSize = -1;
	private int gCancelBookedListSize = -1;
	private Event DVBEventForBooking;
	private final int DEFAULT_WAIT_TIME_6MIN = 6 * 60 * 1000;
	private int waitTime = 0;
	private int record_status = -1;
	private boolean gRecordedAssetLock;
	private boolean gRecordedAssetUnlock;
	private int guardWaitTime = 3 * 60 * 1000;

	/*
	 * - delete all recordings - get requires service(which has 5 min event duration) from EPG service list and tune to it 
	 * - perform search to list grid events for selected service 
	 * - get current event and book for record
	 * - wait for record to finish. 
	 * - perform search to get the recorded event 
	 * - lock the recorded event 
	 * - perform search for recorded event to get updated planner event with lock.
	 */
	public boolean init(String sequenceId, TestCaseParam param) {
		log("init, start");

		log("init, registering for StreamListener & recordEventListener");

		try {
			serviceNumWith5minEvtDuration = EMD_BookRecordSuite.serviceNumWith5minEvtDuration; // 5 min event
			// getting instances
			xtvManager = XTVManager.getInstance();
			streamManager = StreamManager.getInstance();
			recordHelper = new RecordHelper();
			recordEventListener = new RecordEventListener();

			// registering listeners
			streamManager.registerListener(StreamListener.STREAM_STATE_LISTENER, this);
			recordHelper.registerRecordListener(recordEventListener, recordEventListener);
		} catch (InvalidParameterException e) {
			log("init, InvalidParameterException occured !!!!!" + e.getMessageId());
			e.printStackTrace();
		}

		/*
		 * delete all recordings
		 */
		log("init, prerequisites called");
		prerequisites();

		/*
		 * get satellite service
		 */
		log("init, getService called");
		getService();

		if (service1 != null) {

			/*
			 * tune to service1
			 */
			log("init, tuneToChannel called for service1");
			tuneToChannel(service1);

			/*
			 * perform search to list Grid events
			 */
			log("init, performSearchToListGridEvents called");
			performSearchToListGridEvents();

			/*
			 * this wait time includes - search of service, tune of service, booking
			 * , recording and to lock the recorded event.
			 */
			stall(DEFAULT_WAIT_TIME_6MIN); // 6 min
		}

		log("init, end");
		return true;
	}

	/*
	 * - perform unlock on the recorded event 
	 * - delete the recorded event.
	 * -again perform search after cancel booking is done(here result count should be ZERO)
	 */
	public void execute() {
		log("execute, start");

		if (gRecordedAssetLock == true) {
			log("execute, perform Unlock called");
			processUnLock(plannerEvent);
			
			/*
			 * this wait time includes - lock the record, delete the record and
			 * perform search details
			 */
			stall(60 * 1000);
		} else {
			log("execute , lock was not done");
		}
		log("execute, end");
	}

	/*
	 * cleanup
	 * 
	 * Validation
	 */
	public void unInit() {
		log("unInit, start");
		cleanUp();
		validate();
		log("unInit, end");

	}

	/**
	 * prerequisites
	 */
	private void prerequisites() {
		log("prerequisites, start");
		deleteAllRecords(); 
		log("prerequisites, end");
	}

	/**
	 * validation of data
	 */
	private void validate() {
		log("validate, start ===================");
		log("validate, isEventBooked = " + isEventBooked);
		log("validate, isRecordingStarted = " + isRecordingStarted);
		log("validate, isRecordingStoped = " + isRecordingStoped);
		log("validate, gRecordBookedListSize = " + gRecordBookedListSize);
		log("validate, Recorded Event status (PARTIAL_RECORDED = 3 / FULLY_RECORDED = 5) = " + record_status);
		log("validate, gRecordedAssetLock = " + gRecordedAssetLock);
		log("validate, gRecordedAssetUnlock = " + gRecordedAssetUnlock);
		log("validate, gCancelBookedListSize = " + gCancelBookedListSize);

		if ((record_status == RecordStatus.PARTIAL_RECORDED || record_status == RecordStatus.FULLY_RECORDED)
				&& (gRecordedAssetLock == true) && (gRecordedAssetLock == true) && (gRecordBookedListSize == 1)
				&& (gCancelBookedListSize == 0)) {
			setResult(PASS);
			log("validate, test case PASS");
		} else {
			setResult(FAIL);
			log("validate, test case FAIL");
		}
		log("validate, end ===================");
	}

	/**
	 * clearing the resources used and de-registering listeners 
	 */
	private void cleanUp() {
		log("cleanUp, Start");
		if (recordEventListener != null && recordHelper != null) {
			try {
				recordHelper.deRegisterRecordListener(recordEventListener, recordEventListener);
				log("[cleanUp] record listener deregistered ");
			} catch (InvalidParameterException e) {
				log("InvalidParameterException occured " + e.getMessageId());
				e.printStackTrace();
			}
		}

		// de-register stream state listener and RB listener
		if (streamManager != null) {
			try {
				log("cleanUp, streamManager.deRegisterListener STREAM_STATE_LISTENER called");
				streamManager.deRegisterListener(StreamListener.STREAM_STATE_LISTENER, this);

			} catch (InvalidParameterException e) {
				log("cleanUp, InvalidParameterException is occured !!!!!" + e.getMessage());
				e.printStackTrace();
			}
		}

		deleteAllRecords();
		log("cleanUp, End");
	}

	/**
	 * deleting all records
	 */
	private void deleteAllRecords() {
		log("deleteAllRecords, start");
		try {
			 new RecordHelper().deleteAllRecords();
		} catch (InvalidParameterException e) {
			log("deleteAllRecords, InvalidParameterException " + e.getMessageId());
			e.printStackTrace();
		} catch (BookingException e) {
			log("deleteAllRecords, BookingException " + e.getMessageId());
			e.printStackTrace();
		}
		log("deleteAllRecords, end");
	}

	/**
	 * getting the service to tune and book for record.
	 */
	private void getService() {

		log("getService, start");
		ServiceFilter serviceFilter = EPGServiceListFilter.getEPGServiceListFilter();
		ServiceListFactory serviceListFactory = ServiceListFactory.getInstance();
		CompositeServiceFilter compositeServiceFilter = CompositeServiceFilter.getCompositeServiceFilter();
		try {
			serviceFilter.setServiceFilterStartChannelNumber(1);
			serviceFilter.setServiceFilterEndChannelNumber(1000);
			compositeServiceFilter.add(serviceFilter);
			EPGServiceList epgServiceList = serviceListFactory.getEPGServiceList(compositeServiceFilter);

			log("getService, epgServiceList.size = " + epgServiceList.size());
			DVBService service = null;
			for (int serviceIndex = 0; serviceIndex < epgServiceList.size(); serviceIndex++) {
				service = (DVBService) epgServiceList.get(serviceIndex);

				log("getService, service name = " + service.getServiceName() + ", service num = " + service.getServiceChannelNumber());

				if (service != null) {
					if ((service.getAssociatedDeliveryType() == Service.DELIVERY_TYPE_SATELLITE) && (service.getServiceChannelNumber() == serviceNumWith5minEvtDuration)) {
						// get any satellite service
						service1 = service;
						service1Locator[0] = service.getServiceLocator();
						log("getService, required service collected ===============");
						log("getService, service1 num = " + service1.getServiceChannelNumber());
						log("getService, service1 name = " + service1.getServiceName());
						log("getService, service1Locator[0] = " + service1Locator[0]);

						break;
					}
				}
			}

			log("getService, epgServiceList.destroy called");
			epgServiceList.destroy();

			log("getService, end");
		} catch (InvalidParameterException e) {
			log("getService, InvalidParameterException is occured !!!!!" + e.getMessageId());
		} catch (ObjectNotCreatedException e) {
			log("getService, ObjectNotCreatedException is occured !!!!!" + e.getMessage());
		} catch (InvalidServiceException e) {
			log("getService, InvalidServiceException is occured !!!!!" + e.getMessageId());
		}
	}

	/**
	 * tune to channel
	 * 
	 * @param service
	 */
	private void tuneToChannel(DVBService service) {
		try {
			log("tuneToChannel, start, tune called for service num = " + service.getServiceChannelNumber()
					+ ", service name = " + service.getServiceName());

			int tuneStatus = streamManager.tune(service.getServiceLocator(), true);

			log("tuneToChannel, end, tuneStatus = " + tuneStatus + " (TUNE_INITIATED=1, TUNE_PENDING=2, TUNE_SKIPPED=3)");
		} catch (InvalidServiceException e) {
			e.printStackTrace();
			log("tuneToChannel, InvalidServiceException occured !!!!! " + e.getMessageId());
		} catch (com.nds.epg.appbase.InvalidLocatorException e) {
			e.printStackTrace();
			log("tuneToChannel, InvalidLocatorException occured !!!!! " + e.getMessageId());
		} catch (StreamException e) {
			e.printStackTrace();
			log("tuneToChannel, StreamException occured !!!!! " + e.getMessageId());
		}
	}

	/**
	 * Filters are set to search for list grid items
	 * 
	 */
	private void performSearchToListGridEvents() {
		log("performSearchToListGridEvents, start");

		int startEventQueryTime = EPGTime.getUTCCurrentTime();
		int endEventQueryTime = EPGTime.getUTCCurrentTime() + (24 * 60 * 60);

		GlobalSearchFilter gsFilter = GlobalSearchFilter.getGlobalSearchFilter();
		int[] origins = new int[] { ContentOriginType.LOCAL };
		ContentOriginFilter[] originFilters = new ContentOriginFilter[] {
				ContentOriginFilter.getContentOriginFilter(SourceType.BROADCAST) };
		originFilters[0].setOrigin(origins);

		gsFilter.setContentOriginFilters(originFilters);
		gsFilter.setResultElementType(SearchFilter.RESULT_ELEMENT_TYPE_GRID_ITEM);
		gsFilter.setResultElementGridItemType(SearchFilter.RESULT_ELEMENT_GRID_ITEM_TYPE_SERVICE);
		gsFilter.setStartTime(startEventQueryTime);
		gsFilter.setEndTime(endEventQueryTime);
		gsFilter.setSource(SourceType.BROADCAST);

		try {
			gsFilter.setLocators(service1Locator);
		} catch (InvalidLocatorException e) {
			log("InvalidLocatorException ");
		}

		// perform search to list review buffer events
		performSearch(gsFilter, getSortCriteria(), GRID_SEARCH);

		log("performSearchToListGridEvents, end");
	}

	/**
	 * sorting the list with these filters
	 * 
	 * @return sortCriteria
	 */
	private SortCriteria getSortCriteria() {
		log("getSortCriteria, start");
		SortCriteria sortCriteria = new SortCriteria();
		sortCriteria.setOrder(SortCriteria.SORT_ORDER_ASCENDING);
		sortCriteria.setType(SortCriteria.SORT_TYPE_START_TIME);

		log("getSortCriteria, end");
		return sortCriteria;
	}

	/**
	 * Filters to search for booked record event
	 * 
	 * @param type
	 */
	private void performSearchToListRecordBookedEvents(int type) {
		log("performSearchToListRecordBookedEvents, start");

		// set origin filters

		GlobalSearchFilter globalSearchFilter = GlobalSearchFilter.getGlobalSearchFilter();
		globalSearchFilter.setSource(SourceType.RECORDED);
		globalSearchFilter.setMaxResults(GSA_MAX_RESULT);
		globalSearchFilter.setThreshold(GSA_THRESHOLD_LIMIT);

		// set origin filters
		globalSearchFilter.setContentOriginFilters(getContentOriginFiltersForBooked());

		// set DVR Filters
		globalSearchFilter.setDVRFilters(getDVRFilter());

		// perform search to list review buffer events
		performSearch(globalSearchFilter, getSortCriteria(), type);

		log("performSearchToListRecordBookedEvents, end");

	}

	/**
	 * set origin filters to list pdl
	 * 
	 * @return originFilters[]
	 */
	private ContentOriginFilter[] getContentOriginFiltersForBooked() {
		ContentOriginFilter[] originFilters = new ContentOriginFilter[1];
		int[] origins = new int[1];
		// set origin filters to list pdl downloaded assets
		originFilters[0] = ContentOriginFilter.getContentOriginFilter(SourceType.RECORDED);
		origins[0] = ContentOriginType.LOCAL;
		originFilters[0].setOrigin(origins);
		return originFilters;
	}

	/**
	 * set dvr filter
	 * 
	 * @return dvrFilters[]
	 */
	private DVRFilter[] getDVRFilter() {
		DVRFilter dvrFilters[] = new DVRFilter[1];
		dvrFilters[0] = DVRFilter.getDVRFilter();
		dvrFilters[0].setBookingType(ContentFilterConstants.CONTENT_BOOKING_TYPE_FILTER_EXPLICIT);
		//dvrFilters[0].setEventStatus(ContentFilterConstants.EVENT_STATUS_BOOKED_FOR_RECORDING_MASK);
		return dvrFilters;
	}

	/**
	 * searching the planner
	 * 
	 * @param gsFilter
	 * @param sortCriteria
	 * @param type
	 */
	private void performSearch(GlobalSearchFilter gsFilter, SortCriteria sortCriteria, int type) {
		log("performSearch, start");

		try {
			GlobalSearchManager gsManger = GlobalSearchManager.getInstance();
			GlobalSearchProvider gsProvider = gsManger.getGlobalSearchProvider(gsFilter, sortCriteria, new GlbSearchListener(type));

			log("performSearch, startSearch called >>>>>>>>>>>>>>>>>>>>>>>>>>>");
			gsProvider.startSearch();

		} catch (GlobalSearchException e) {
			log("performSearch, !!!!! GlobalSearchException on startSearch = " + e.getMessageId() + "e.getMessage = "
					+ e.getMessage());
			e.printStackTrace();
		} catch (IllegalArgumentException e) {
			log("performSearch, !!!!! IllegalArgumentException on getGlobalSearchProvider = " + e.getMessage());
			e.printStackTrace();
		}

		log("performSearch, end");
	}

	/**
	 * Book the event for recording
	 * 
	 * @param event
	 */
	private void bookRecord(Event event) {
		log("bookRecord, start");
		try {
			RecordHelper recordHelper = new RecordHelper();
			log("bookRecord, addXTVBooking called for event name = " + event.getEventName());
			recordHelper.addXTVBooking(event, BookingType.SCHEDULER_RECORD);
		} catch (InvalidParameterException e) {
			log("bookRecord, InvalidParameterException " + e.getMessageId());
		} catch (BookingException e) {
			log("bookRecord, BookingExcepion " + e.getMessageId());
		} catch (ConflictException e) {
			log("bookRecord, ConflictException " + e.getMessageId());
		}

		bookedEvent = event;

		log("bookRecord, end");
	}

	/**
	 * delete the recorded event
	 * 
	 * @param event
	 */
	private void deleteRecord(XTVEvent event) {
		log("deleteRecord, start");
		try {
			if (event != null) {
				log("deleteRecord, cancelXTVEvent called for event name = " + event.getName());
				xtvManager.cancelXTVEvent(event.getEventLocator(), CancelOption.DELETE);
			} else {
				log("deleteRecord, Event to cancel is null");
			}
		} catch (InvalidParameterException e) {
			log("deleteRecord, InvalidParameterException " + e.getMessageId());
			e.printStackTrace();
		} catch (BookingException e) {
			log("deleteRecord, BookingException " + e.getMessageId());
			e.printStackTrace();
		} catch (Exception e) {
			log("deleteRecord, Exception " + e.getMessage());
		}
		log("cancelRecord, end");
	}

	/**
	 * lock the event
	 * @param event
	 */
	private void processLock(XTVEvent event) {
		log("processLock, start");
		int diskStoreType = -1;
		DiskEvent diskEvent = (DiskEvent) event;
		log("processLock, diskEvent = " + diskEvent.getName());
		try {
			diskStoreType = diskEvent.getEventDiskStoreType();
			log("processLock, diskStoreType = " + diskStoreType);
			// check for the event is not in lock state
			log("processLock, compare  " + (diskStoreType == DiskStoreType.NON_RESIDENT));
			if (diskStoreType == DiskStoreType.NON_RESIDENT) {
				log("processLock, diskStoreType is Non_resident " + diskStoreType);
				// set the download event to lock state
				diskEvent.setEventDiskStoreType(DiskStoreType.RESIDENT);
				log("processLock, diskStoreType after setting " + diskEvent.getEventDiskStoreType());
			}
		} catch (BookingException e) {
			log("BookingException Message = " + e.getMessage());
			e.printStackTrace();
		}
		log("processLock, end");
	}

	/**
	 * unlock the event
	 * @param event
	 */
	private void processUnLock(XTVEvent event) {
		log("processUnLock, start");
		int diskStoreType = -1;
		DiskEvent diskEvent = (DiskEvent) event;
		log("processUnLock, diskEvent = " + diskEvent.getName());
		try {
			diskStoreType = diskEvent.getEventDiskStoreType();
			log("processUnLock, diskStoreType = " + diskStoreType);
			// check for the event is in lock state
			log("processUnLock, compare  " + (diskStoreType == DiskStoreType.RESIDENT));
			if (diskStoreType == DiskStoreType.RESIDENT) {
				// set the download event to Unlock state
				diskEvent.setEventDiskStoreType(DiskStoreType.NON_RESIDENT);
				log("processUnLock, diskStoreType after setting " + diskEvent.getEventDiskStoreType());
			}
		} catch (BookingException e) {
			log("BookingException Message = " + e.getMessage());
			e.printStackTrace();
		}
		log("processUnLock, end");
	}

	
	
	/**
	 * get event from event locator.
	 * @param eventLocator
	 * @return
	 */
	private Event getEventFromEventLocator(EventLocator eventLocator) {
		log("getEventFromEventLocator, start");
		Event xtvEvent = null;
		try {
			xtvEvent = xtvManager.getXTVEvent((XTVEventLocator) eventLocator);
		} catch (com.nds.epg.appbase.InvalidLocatorException e) {
			log("getEventFromEventLocator, InvalidLocatorException " + e.getMessageId());
			e.printStackTrace();
		} catch (BookingException e) {
			log("getEventFromEventLocator, BookingException " + e.getMessageId());
			e.printStackTrace();
		}

		log("getEventFromEventLocator, start");
		return xtvEvent;
	}

	/**
	 * choosing current event
	 * @param eventIterator
	 * @return
	 */
	private Event chooseCurrentEventForBooking(ContentIterator eventIterator) {

		final int MIN_GAP_EVENT_BOOKING = (1 * 30); // mimimum gap
		int currentTime = 0;
		int nextEventStartTime = 0;
		Event currentEvent = null;
		Event nextEvent = null;
		Event preferredEvent = null;

		log("chooseCurrentEventForBooking, start");

		currentTime = EPGTime.getUTCCurrentTime();
		log("chooseCurrentEventForBooking, eventIterator.hasNext() " + eventIterator.hasNext());
		while (eventIterator.hasNext()) {

			currentEvent = (Event) eventIterator.next();
			nextEvent = (Event) eventIterator.next();
			nextEventStartTime = nextEvent.getEventStartTime();

			log("chooseCurrentEventForBooking, currentEvent = " + currentEvent.getEventName() + " eventStartTime = "
					+ EPGTime.getHour(currentEvent.getEventStartTime()) + ":"
					+ EPGTime.getMinute(currentEvent.getEventStartTime()) + " currentTime = "
					+ EPGTime.getHour(currentTime) + ":" + EPGTime.getMinute(currentTime));

			log("chooseCurrentEventForBooking, nextEvent = " + currentEvent.getEventName() + " eventStartTime = "
					+ EPGTime.getHour(nextEventStartTime) + ":" + EPGTime.getMinute(nextEventStartTime)
					+ " currentTime = " + EPGTime.getHour(currentTime) + ":" + EPGTime.getMinute(currentTime));

			if (currentEvent.getEventStartTime() <= currentTime
					&& (nextEventStartTime - currentTime) > MIN_GAP_EVENT_BOOKING) {
				preferredEvent = currentEvent;
				log("chooseCurrentEventForBooking, Event Selected = " + preferredEvent.getEventName());
				waitTime = ((nextEventStartTime - currentTime) + 30) * 1000;
				log("chooseCurrentEventForBooking, wait Time in ms = " + waitTime);
				break;
			} else {
				preferredEvent = nextEvent;
				log("chooseCurrentEventForBooking, Event Selected = " + preferredEvent.getEventName());
				waitTime = (nextEventStartTime - currentTime) * 1000 + nextEvent.getEventDuration() + (30 * 1000);
				log("chooseCurrentEventForBooking, wait Time in ms = " + waitTime);
				break;
			}
		}

		log("chooseCurrentEventForBooking, end");
		return preferredEvent;
	}

	private class RecordEventListener implements RecordListener, XTVEventListener {

		public void recordNotification(EventLocator eventLocator, int type, int reason) {
			log("recordNotification, callback received " + " type = " + type + " reason code = " + reason);

			if ((type == RecordNotificationType.RECORD_STARTED) && (reason == RecordReasonCode.OK)) {
				Event xtvEvent = getEventFromEventLocator(eventLocator);
				log("recordNotification, XTVEvent = " + xtvEvent.getEventName());
				log("recordNotification, bookedEvent = " + bookedEvent.getEventName());

				if (xtvEvent != null && bookedEvent.getEventName().equals(xtvEvent.getEventName())) {
					log("recordNotification, RecordNotificationType.RECORD_STARTED >>>>>>>>>>>>>>>>");
					isRecordingStarted = true;
					log("recordNotification, waitTime >>>>>>>>>>>>>>>>" + waitTime);
					// reset the init() stall to complete the recording 
					stall(waitTime + guardWaitTime);
				}
			}

			if (type == RecordNotificationType.RECORD_STOPED) {
				log("recordNotification, RecordNotificationType.RECORD_STOPED >>>>>>>>>>>>>>>");
				isRecordingStoped = true;
				log("recordNotification, performSearchToListRecordBookedEvents called for record booked listing");
				performSearchToListRecordBookedEvents(BOOKED_SEARCH);
				stall(1 * 60 * 1000); // resetting the stall wait to get the booked event and to lock the recording
			}

			if (type == RecordNotificationType.RECORD_FAILED) {
				Event xtvEvent = getEventFromEventLocator(eventLocator);
				log("recordNotification, XTVEvent = " + xtvEvent.getEventName());
				log("recordNotification, bookedEvent = " + bookedEvent.getEventName());

				if (xtvEvent != null && bookedEvent.getEventName().equals(xtvEvent.getEventName())) {
					log("recordNotification, RecordNotificationType.RECORD_FAILED " + reason);
				}
			}
		}

		public void xtvEventNotification(EventLocator eventLocator, int type, int eventPropertyType) {

			log("xtvEventNotification, callback received " + " type = " + type + " eventPropertyType = "
					+ eventPropertyType);

			if ((type == XTVEventNotificationType.BOOKED)
					&& (eventPropertyType == XTVEventPropertyType.RECORD_DURATION)) {
				Event xtvEvent = getEventFromEventLocator(eventLocator);
				log("xtvEventNotification, XTVEvent = " + xtvEvent.getEventName());
				log("xtvEventNotification, bookedEvent = " + bookedEvent.getEventName());

				if (xtvEvent != null && bookedEvent.getEventName().equals(xtvEvent.getEventName())) {
					log("xtvEventNotification, XTVEventNotificationType.BOOKED >>>>>>>>>>>>>>>");
					isEventBooked = true;
				}
			}
			if (type == XTVEventNotificationType.UPDATED && eventPropertyType == XTVEventPropertyType.DISK_STORE_TYPE) {
				log("xtvEventNotification, XTVEventNotificationType.UPDATED");

				XTVEvent xtvEvent = (XTVEvent) getEventFromEventLocator(eventLocator);
				log("xtvEventNotification, XTVEvent = " + xtvEvent.getName());
				log("xtvEventNotification, planned Event = " + plannerEvent.getName());
				try {
					log("xtvEventNotification, Disk Type changed " + xtvEvent.getEventDiskStoreType());
				} catch (BookingException e) {
					e.printStackTrace();
				}
				if (xtvEvent != null && plannerEvent.getName().equals(xtvEvent.getName())) {
					try {
						log("xtvEventNotification, Disk Type changed " + xtvEvent.getEventDiskStoreType());
						
						if (gRecordedAssetLock == false) {// record is locked
							gRecordedAssetLock = true;
							log("xtvEventNotification, performSearchToListRecordBookedEvents called");
							performSearchToListRecordBookedEvents(BOOKED_SEARCH); // for updating the planned event
							stall(5000); // reseting the stall time
						} else { // record is unlocked
							log("xtvEventNotification, else " + gRecordedAssetLock);
							gRecordedAssetUnlock = true;
							log("xtvEventNotification, deleteRecord called");
							deleteRecord(plannerEvent);
							log("xtvEventNotification, performSearchToListRecordBookedEvents called after delete");
							performSearchToListRecordBookedEvents(DELETED_SEARCH);
						}
					} catch (BookingException e) {
						e.printStackTrace();
					}

				}

			}
			if (type == XTVEventNotificationType.CANCELED) {
				log("xtvEventNotification, XTVEventNotificationType.CANCELED " + eventLocator);
			}
		}
	}

	public void streamStateChanged(int streamType, int newState) {
		log("streamStateChanged, start");

		log("streamStateChanged, streamType = " + streamType + ", newState = " + newState);

		if (StreamType.LIVE == streamType) {
			log("streamStateChanged, StreamType.LIVE");
		} else if (StreamType.PLAYBACK == streamType) {
			log("streamStateChanged, StreamType.PLAYBACK");
		} else if (StreamType.RB_PLAYBACK == streamType) {
			log("streamStateChanged, StreamType.RB_PLAYBACK");
		}

		if (newState == StreamState.STREAM_STATE_CREATED) {
			log("streamStateChanged, StreamState.STREAM_STATE_CREATED");
		} else if (newState == StreamState.STREAM_STATE_NONE) {
			log("streamStateChanged, StreamState.STREAM_STATE_NONE");
		} else if (newState == StreamState.STREAM_STATE_PAUSED) {
			log("streamStateChanged, StreamState.STREAM_STATE_PAUSED");
		} else if (newState == StreamState.STREAM_STATE_START_FAILED) {
			log("streamStateChanged, StreamState.STREAM_STATE_START_FAILED");
		} else if (newState == StreamState.STREAM_STATE_STARTED) {
			log("streamStateChanged, StreamState.STREAM_STATE_STARTED");
		} else if (newState == StreamState.STREAM_STATE_STARTING) {
			log("streamStateChanged, StreamState.STREAM_STATE_STARTING");
		} else if (newState == StreamState.STREAM_STATE_STOP_FAILED) {
			log("streamStateChanged, StreamState.STREAM_STATE_STOP_FAILED");
		} else if (newState == StreamState.STREAM_STATE_STOPPED) {
			log("streamStateChanged, StreamState.STREAM_STATE_STOPPED");
		} else if (newState == StreamState.STREAM_STATE_STOPPING) {
			log("streamStateChanged, StreamState.STREAM_STATE_STOPPING");
		}

		log("streamStateChanged, end");

	}

	/**
	 * logging the logs
	 * @param msg
	 */
	private void log(String msg) {
		TestLog.info(TN + msg);
		//System.out.println(TN + msg);
	}

	/**
	 * Search listener to get searched list.
	 * 
	 * @author muthb
	 *
	 */
	private class GlbSearchListener implements GlobalSearchListener {
		int type;

		GlbSearchListener(int type) {
			this.type = type;
		}

		public void onGlobalSearchStart(GlobalSearchProvider globalSearchProvider, int status) {
			log("onGlobalSearchStart start, status = " + status);

			if (status == SearchStatus.INITIATED) {
				log("onGlobalSearchStart, Search INITIATED");
			}

			if (status == SearchStatus.IN_PROGRESS) {
				log("onGlobalSearchStart, Search IN_PROGRESS");
			}

			if (status == SearchStatus.COMPLETED) {
				log("onGlobalSearchStart, Search COMPLETED <<<<<<<<<<<<<<<<<<<<<<<<<<");

				try {
					int totalResultCount = 0;
					GlobalSearchResultList gsGridResultList = null;

					totalResultCount = globalSearchProvider.getResultCount();
					log("onGlobalSearchStart, totalResultCount = " + totalResultCount);

					if (totalResultCount > 0) {
						// grid listing
						if (type == GRID_SEARCH) {
							log("onGlobalSearchStart, search responce for grid listing  =======");

							gsGridResultList = globalSearchProvider.getSearchResultList();
							log("onGlobalSearchStart, gsResultList.size = " + gsGridResultList.size());
							if ((gsGridResultList != null) && (gsGridResultList.size() > 0)) {
								SearchResultGridItem gsGridItem = null;

								while (gsGridResultList.hasNext()) {
									gsGridItem = (SearchResultGridItem) gsGridResultList.next();

									if (gsGridItem != null) {
										ContentIterator contentIterator = gsGridItem.getGridItemContents();
										if(contentIterator.hasNext()){
										log("onGlobalSearchStart, chooseCurrentEventForBooking called");
										DVBEventForBooking = chooseCurrentEventForBooking(contentIterator);
										} else{
											log("onGlobalSearchStart, contentIterator is Empty" + contentIterator.hasNext());
										}
									}
								}

								if (DVBEventForBooking != null) {
									log("onGlobalSearchStart, bookRecord called");
									bookRecord(DVBEventForBooking);
								} else {
									log("onGlobalSearchStart, bookRecord not called !!!!!");
								}
							}
							globalSearchProvider.dispose();
						}

						// book record listing
						if (type == BOOKED_SEARCH || type == DELETED_SEARCH) {
							log("onGlobalSearchStart, search responce for record book listing  =======");

							RetrievalConfig retrievalConfig = new RetrievalConfig();
							retrievalConfig.setSize(PAGE_SIZE);
							retrievalConfig.setDirection(RetrievalDirection.FIRST_PAGE);

							log("onGlobalSearchStart, retrievePage called");
							globalSearchProvider.retrievePage(retrievalConfig);
						}
					} else {
						log("onGlobalSearchStart, ZERO result count !!!!!");

						// cancel record listing
						if (type == DELETED_SEARCH) {
							log("onGlobalSearchStart, search responce for cancel book for record 2 =======");
							gCancelBookedListSize = totalResultCount; // cancel
																		// count
						}
						globalSearchProvider.dispose();
					}
				} catch (GlobalSearchException e) {
					log("onGlobalSearchStart ,!!!!! GlobalSearchException on getResultCount or retrievePage "
							+ e.getMessageId() + " message " + e.getMessage());
					e.printStackTrace();
				} catch (IllegalArgumentException e) {
					log("onGlobalSearchStart, !!!!! IllegalArgumentException on retrievePage " + e.getMessage());
					e.printStackTrace();
				}
			}

			log("onGlobalSearchStart, end");
		}

		public void onGlobalSearchRetrieval(GlobalSearchProvider globalSearchProvider, int status) {
			GlobalSearchResultList gsRetrievalResultList = null;

			log("onGlobalSearchRetrieval, start, status = " + status);
			if (status == SearchStatus.RETRIEVAL_SUCCESS) {
				try {
					gsRetrievalResultList = globalSearchProvider.getSearchResultList();

					if ((gsRetrievalResultList != null) && (gsRetrievalResultList.size() > 0)) {
						log("onGlobalSearchRetrieval, gsRetrievalResultList.size = " + gsRetrievalResultList.size());

						if (type == BOOKED_SEARCH) {
							gRecordBookedListSize = gsRetrievalResultList.size();
							for (int i = 0; i < gsRetrievalResultList.size(); i++) {
								SearchResultItem gsResult = (SearchResultItem) gsRetrievalResultList.elementAt(i);

								if (gsResult != null) {
									XTVEvent xtvEvent = (XTVEvent) gsResult.getContent();

									log("onGlobalSearchRetrieval, Event name = " + xtvEvent.getName());
									log("onGlobalSearchRetrieval, Event Locator = " + xtvEvent.getEventLocator());

									if (bookedEvent.getEventName().equals(xtvEvent.getName())) {
										plannerEvent = xtvEvent;

										// locking of recorded event
										
										if (gRecordedAssetLock == false) {
											try {
												record_status = plannerEvent.getEventRecordStatus();
												log("onGlobalSearchRetrieval, plannerEvent.getEventRecordStatus() " + record_status);
												log("onGlobalSearchRetrieval, before lock , Disk type " + plannerEvent.getEventDiskStoreType());
											} catch (BookingException e) {
												log("onGlobalSearchRetrieval,BookingException occured " + e.getMessageId());
												e.printStackTrace();
											}
											log("onGlobalSearchRetrieval, processLock called");
											processLock(plannerEvent);
										} else {
											try {
												log("onGlobalSearchRetrieval, after record lock, Disk type " + plannerEvent.getEventDiskStoreType());
											} catch (BookingException e) {
												log("onGlobalSearchRetrieval, Booking Exception occured !!!!!" + e.getMessageId());
												e.printStackTrace();
											}
										}
									} else {
										log("onGlobalSearchRetrieval, booked event name and planner event name miss match !!!!!");
									}

								} else {
									log("onGlobalSearchRetrieval, gsResult is null");
								}
							}
						} else {
							gCancelBookedListSize = gsRetrievalResultList.size();
							log("onGlobalSearchRetrieval, !!!!! gCancelBookedListSize = " + gCancelBookedListSize);
						}
					} else {
						log("onGlobalSearchRetrieval, !!!!! gsResultList is NULL OR gsResultList.size is ZERO = " + gsRetrievalResultList.size());
					}
					globalSearchProvider.dispose();
				} catch (GlobalSearchException e) {
					log("onGlobalSearchRetrieval , GlobalSearchException !!!!! while getSearchResultList = " + e.getMessageId());
					e.printStackTrace();
				}

				log("onGlobalSearchRetrieval, end");
			} else if (status == SearchStatus.RETRIEVAL_INSUFFICIENT) {

				log(" onGlobalSearchRetrieval() :: Insufficient ResultSet ");

			} else if (status == SearchStatus.RETRIEVAL_FAILED) {

				log(" onGlobalSearchRetrieval() :: Retrieval of ResulSet Failed ");
			}

		}

		public void onGlobalSearchClose(GlobalSearchProvider globalSearchProvider, int status) {
			log("onGlobalSearchClose, start, status = " + status);

			if (status == SearchStatus.DISPOSE_SUCCESS) {
				log("onGlobalSearchClose, Search DISPOSE_SUCCESS");
			}
			log("onGlobalSearchClose, end");
		}

		public void onGlobalSearchStop(GlobalSearchProvider globalSearchProvider, int status) {
			log("onGlobalSearchStop, start status = " + status);

			if (status == SearchStatus.STOP_SUCCESS) {
				log("onGlobalSearchStop, Search STOP_SUCCESS");
			}

			if (status == SearchStatus.STOP_FAILED) {
				log("onGlobalSearchStop, Search STOP_FAILED");
			}
			log("onGlobalSearchStop, end");
		}

		public void onGlobalSearchError(GlobalSearchProvider globalSearchProvider, int status) {
			log("onGlobalSearchError, start, status = " + status);
		}

		public void onGlobalSearchExpand(GlobalSearchProvider globalSearchProvider, int status) {
			log("onGlobalSearchExpand, start, status = " + status);
		}

	}
}
