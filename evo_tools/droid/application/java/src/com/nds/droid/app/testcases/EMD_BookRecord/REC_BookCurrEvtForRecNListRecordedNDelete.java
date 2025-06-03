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
 * File Name			:	 REC_BookCurrEvtForRecNListRecorededNDelete.java
 * Author				:	 Muthuraj B
 * Date				    :	 Nov 20, 2015
 * ***************************************************************************
 */
package com.nds.droid.app.testcases.EMD_BookRecord;

import com.nds.core.ObjectNotCreatedException;
import com.nds.core.content.ContentOriginType;
import com.nds.core.util.InvalidLocatorException;
import com.nds.droid.app.helper.RecordHelper;
import com.nds.droid.app.helper.TimerListener;
import com.nds.droid.app.helper.TimerManager;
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
 * 2) Get current event for satellite service => perform search to list future event 
 * 3) Book that current event for recording, wait till record completion
 * 4) Perform search to list recording or recorded 
 * 5) delete the recording or recorded events 
 * 6) perform search, now the search list should be zero 
 * 7) do cleanup and validation of use case
 */
public class REC_BookCurrEvtForRecNListRecordedNDelete extends TestCase implements StreamStateListener, TimerListener{

	private final String TN = "REC_BookCurrEvtForRecNListRecordedNDelete, ";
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
	private int defaultWaitingTime = 6 * 60 * 1000;
	private int waitTime = 0;
	private int record_status = -1;
	private int bookingWaitTime = 1 * 60 * 1000; // default booking wait time of 1 min
	private int guardWaitTime = 3 * 60 * 1000;
	private TimerManager timerManager;
	private XTVEvent recordingEvent =null;

	/*
	 * - delete all recordings 
	 * - get requires service(which has 5 min event duration) from EPG service list and tune to it 
	 * - perform search to list grid events for selected service 
	 * - get nearest future event and book for record
	 * 
	 */
	public boolean init(String sequenceId, TestCaseParam param) {
		log("init, start");

		log("init, registering for StreamListener & recordEventListener");

		try {
			serviceNumWith5minEvtDuration = EMD_BookRecordSuite.serviceNumWith5minEvtDuration;
			
			xtvManager = XTVManager.getInstance();
			streamManager = StreamManager.getInstance();
			recordHelper = new RecordHelper();
			recordEventListener = new RecordEventListener();
			timerManager= new TimerManager();
			
			streamManager.registerListener(StreamListener.STREAM_STATE_LISTENER, this);
			recordHelper.registerRecordListener(recordEventListener, recordEventListener);
			timerManager.registerTimerListener(this);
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
			 * this wait time includes - tuning, booking of event and perform search
			 */
			stall(defaultWaitingTime); // 6 min

		}

		log("init, end");
		return true;
	}

	/*
	 * - perform search for record booked event 
	 * - cancel record booked event 
	 * -again perform search after cancel booking is done(here result count should be ZERO)
	 * 
	 */
	public void execute() {
		log("execute, start");
		if (DVBEventForBooking != null) {
			log("execute, bookRecord called");
			bookRecord(DVBEventForBooking);
			log("execute, wait Time = " + waitTime);

			/*
			 * this wait time includes - book record , wait till record completion ,delete it and to perform search
			 */
			stall(waitTime + guardWaitTime);
		} else {
			log("execute, Event not available for booking !!!!!");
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

	
	/* 
	 * cancel recording after 1 min of record
	 */
	public void waitTimeComplete() {
		log("waitTimeComplete , start");
		cancelRecord(recordingEvent, CancelOption.USER_RECORD_SUSPEND);
		log("waitTimeComplete , end");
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
		log("validate, gRecordBookedListSize = " + gRecordBookedListSize);
		log("validate, isRecordingStoped = " + isRecordingStoped);
		log("validate, Recorded Event status (PARTIAL_RECORDED = 3 / FULLY_RECORDED = 5) = " + record_status);
		log("validate, gCancelBookedListSize = " + gCancelBookedListSize);

		log("validate, Event Record Status = " + record_status);

		if((isRecordingStarted == true) && (gRecordBookedListSize == 1) && (isRecordingStoped == true) 
				&& (record_status == RecordStatus.PARTIAL_RECORDED || record_status == RecordStatus.FULLY_RECORDED) && (gCancelBookedListSize == 0)){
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
		
		if(timerManager != null){
			timerManager.deRegisterTimerListener(this);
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
	 * cancel the event from recording
	 * 
	 * @param event
	 * @param option
	 */
	private void cancelRecord(XTVEvent event , int option) {
		log("cancelRecord, start");
		try {
			if (event != null) {
				log("cancelRecord, cancelXTVEvent called for event name = " + event.getName());
				xtvManager.cancelXTVEvent(event.getEventLocator(), option);
			} else {
				log("cancelRecord, Event to cancel is null");
			}
		} catch (InvalidParameterException e) {
			log("cancelRecord, InvalidParameterException " + e.getMessage());
			e.printStackTrace();
		} catch (BookingException e) {
			log("cancelRecord, BookingException " + e.getMessage());
			e.printStackTrace();
		} catch (Exception e) {
			log("cancelRecord, Exception " + e.getMessage());
		}
		log("cancelRecord, end");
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
				bookingWaitTime = 1000; 
				waitTime = ((nextEventStartTime - currentTime) + 30) * 1000;
				log("chooseCurrentEventForBooking, wait Time = " + waitTime);
				break;
			} else {
				preferredEvent = nextEvent;
				log("chooseCurrentEventForBooking, Next Event Selected and its start time = " + preferredEvent.getEventStartTime() );
				log("chooseCurrentEventForBooking, Event Selected = " + preferredEvent.getEventName());
				bookingWaitTime = ((nextEventStartTime - currentTime)+ 30 )* 1000; 
				log("chooseCurrentEventForBooking, bookingWaitTime = " + bookingWaitTime);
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
					recordingEvent =(XTVEvent) xtvEvent;
					stall((60 * 1000 ) + 5000);
					timerManager.setWaitTime(60 * 1000);
				}
			}

			if (type == RecordNotificationType.RECORD_STOPED) {
				log("recordNotification, RecordNotificationType.RECORD_STOPED >>>>>>>>>>>>>>>");
				isRecordingStoped = true;
				log("recordNotification, performSearchToListRecordBookedEvents called for record booked listing");
				performSearchToListRecordBookedEvents(BOOKED_SEARCH);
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
			if (type == XTVEventNotificationType.UPDATED) {
				log("xtvEventNotification, XTVEventNotificationType.UPDATED");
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
								stall(bookingWaitTime); // init stall time reset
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
							gCancelBookedListSize = totalResultCount; // cancel count
							stall(5 * 1000); // reseting execute stall() time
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
										try {
											record_status = plannerEvent.getEventRecordStatus();
											log("onGlobalSearchRetrieval, plannerEvent.getEventRecordStatus() " + record_status);
											log("onGlobalSearchRetrieval, cancelRecord called ");
											cancelRecord(plannerEvent, CancelOption.DELETE);
											log("onGlobalSearchRetrieval, performSearchToListRecordBookedEvents called after cancel record");
											performSearchToListRecordBookedEvents(DELETED_SEARCH);
										} catch (BookingException e) {
											log("onGlobalSearchRetrieval,BookingException occured " + e.getMessageId());
											e.printStackTrace();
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
							stall(5 * 1000); // reseting execute stall() time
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
