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
 * Task/Module Name 	:	 EMD - RB
 * File Name			:	 RB_BookPastSeriesRBEventForRecord.java
 * Author				:	 Muthuraj B
 * Date				    :	 Jan 04, 2016
 * ***************************************************************************
 */

package com.nds.droid.app.testcases.EMD_RB;

import com.nds.core.ObjectNotCreatedException;
import com.nds.core.content.ContentOriginType;
import com.nds.core.epg.system.PVRControlImpl;
import com.nds.droid.app.helper.RecordHelper;
import com.nds.droid.app.helper.TimerListener;
import com.nds.droid.app.helper.TimerManager;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.EPGTime;
import com.nds.epg.appbase.InvalidParameterException;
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
import com.nds.epg.globalsearch.SearchResultItem;
import com.nds.epg.globalsearch.SearchStatus;
import com.nds.epg.globalsearch.SortCriteria;
import com.nds.epg.globalsearch.SourceType;
import com.nds.epg.servicequery.CompositeServiceFilter;
import com.nds.epg.servicequery.EPGServiceList;
import com.nds.epg.servicequery.EPGServiceListFilter;
import com.nds.epg.servicequery.ServiceListFactory;
import com.nds.epg.si.event.Event;
import com.nds.epg.si.event.EventList;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.si.service.DVBService;
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.si.service.Service;
import com.nds.epg.si.service.ServiceFilter;
import com.nds.epg.si.service.ServiceLocator;
import com.nds.epg.stream.StreamException;
import com.nds.epg.stream.StreamListener;
import com.nds.epg.stream.StreamManager;
import com.nds.epg.stream.StreamRBListener;
import com.nds.epg.stream.StreamState;
import com.nds.epg.stream.StreamStateListener;
import com.nds.epg.stream.StreamType;
import com.nds.epg.system.SystemManager;
import com.nds.epg.system.persistentstore.PersistentStoreException;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.BookingType;
import com.nds.epg.xtvsi.CancelOption;
import com.nds.epg.xtvsi.XTVEvent;
import com.nds.epg.xtvsi.XTVEventFilter;
import com.nds.epg.xtvsi.XTVEventList;
import com.nds.epg.xtvsi.XTVEventListener;
import com.nds.epg.xtvsi.XTVEventLocator;
import com.nds.epg.xtvsi.XTVEventNotificationType;
import com.nds.epg.xtvsi.XTVFilterType;
import com.nds.epg.xtvsi.XTVManager;
import com.nds.epg.xtvsi.XTVSortType;

/**
 * Prerequisites-delete all recordings Steps: 
 * 1) Get EPG service list, tune(service 200) to any one satellite service(optional) 
 * 2) Set RB so some value wait for some event to finish 
 * 3) save the RB event and merge the event to series
 * 4) Perform search to list recording or recorded event
 * 5) delete the recording or recorded event 
 * 6) perform search, now the search list should be zero 
 * 7) do cleanup and validation of use case
 */
public class RB_BookPastSeriesRBEventForRecord extends TestCase implements StreamStateListener, StreamRBListener, TimerListener {

	private final String TN = "RB_BookPastSeriesRBEventForRecord, ";
	private Event bookedEvent;
	private RecordHelper recordHelper;
	private xtvEventListener xtvEventListener;
	private boolean isEventBooked;
	private XTVManager xtvManager;
	private int BOOKED_SEARCH = 0, DELETED_SEARCH = 1;
	private final int GSA_MAX_RESULT = 300;
	private final int GSA_THRESHOLD_LIMIT = 200;
	private int serviceNumWith5minEvtDuration;
	private static final int PAGE_SIZE = 300;
	private DVBService service1 = null;
	private StreamManager streamManager = null;
	private ServiceLocator[] service1Locator = new ServiceLocator[1];
	private int gRecordBookedListSize = -1;
	private int gCancelBookedListSize = -1;
	private boolean isSeriesBookingCancelled = false;
	private Event[] gRBEvents;
	private int defaultWaitingTime = 6 * 60 * 1000;
	private int stallThreeMin = 3 * 60 * 1000;
	private PVRControlImpl pvrControl;
	private boolean gRBStarted;
	private SystemManager sysManager;
	private TimerManager timerManager;
	private XTVEvent seriesRecord[];
	private int thirtyMin = 30 * 60 * 1000;
	private int defaultRBDuration = 0;

	/*
	 * - delete all recordings 
	 * - get requires service(which has 5 min event duration) from EPG service list and tune to it 
	 * - RB Should be started and wait for 6 -10 min so an event is fully or partially recorded
	 * 
	 */
	public boolean init(String sequenceId, TestCaseParam param) {
		log("init, start");
		boolean status = false;

		log("init, registering for StreamListener & recordEventListener");

		try {
			serviceNumWith5minEvtDuration = EMD_RBSuite.serviceNumWith5minEvtDuration;
			sysManager = SystemManager.getInstance();
			pvrControl = new PVRControlImpl();
			defaultRBDuration = pvrControl.getRBDuration();
			log("init,  default rb depth = " + defaultRBDuration);
			
			if (defaultRBDuration < thirtyMin) {
				pvrControl.setRBDuration(thirtyMin, true);
			}
			sysManager.setXTVControl(pvrControl);
			
			log("init, rb depth = " + pvrControl.getRBDuration());
			log("init, rb start time guard = " + pvrControl.getRecordGuardTime(0));
			log("init, rb end time guard = " + pvrControl.getRecordGuardTime(1));

			xtvManager = XTVManager.getInstance();
			streamManager = StreamManager.getInstance();
			recordHelper = new RecordHelper();
			xtvEventListener = new xtvEventListener();
			timerManager = new TimerManager();

			streamManager.registerListener(StreamListener.STREAM_STATE_LISTENER, this);
			streamManager.registerListener(StreamRBListener.RB_LISTENER, this);
			xtvManager.registerXTVListener(XTVManager.XTV_NOTIFY_ALL_MASK, xtvEventListener);
			timerManager.registerTimerListener(this);
		} catch (InvalidParameterException e) {
			log("init, InvalidParameterException occured !!!!!" + e.getMessageId());
			e.printStackTrace();
		} catch (PersistentStoreException e) {
			log("init, PersistentStoreException occured !!!!!" + e.getExceptionID());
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

			status = true;

			/*
			 * this wait time includes - tuning, booking of event and perform
			 * search
			 */
			stall(defaultWaitingTime); // 6 min

		}

		log("init, end");
		return status;
	}

	/*
	 * - perform search for to get RB event. 
	 * - save RB event to disk - merge RB event to series 
	 * - wait for 3 min to get the series booked notification 
	 * - after wait search for planner list for booked event and delete it
	 * 
	 */
	public void execute() {
		log("execute, start");
		log("execute, gRBStarted ?? " + gRBStarted);
		if (gRBStarted) {
			log("execute, performSearchToGetRBEvents called");
			performSearchToGetRBEvents();
			stall(stallThreeMin + 5000);
			timerManager.setWaitTime(stallThreeMin); // wait till all merged series event is booked.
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
	 * perform search booked events list
	 */
	public void waitTimeComplete() {
		log("waitTimeComplete, performSearchToListRecordBookedEvents called for record booked listing");
		performSearchToListRecordBookedEvents(BOOKED_SEARCH);
		stall(3 * 60 * 1000);
	}
	

	/**
	 * perform search to get RB Events
	 */
	private void performSearchToGetRBEvents() {
		XTVManager xtvManager = XTVManager.getInstance();
		XTVEventFilter eventFilter = (XTVEventFilter) XTVEventFilter.getXTVEventFilter();
		eventFilter.setXTVFilterType(XTVFilterType.REVIEW_BUFFER);
		try {
			EventList eventList = xtvManager.getXTVEventList(eventFilter, XTVSortType.EVENT_START_TIME);
			Event event = null;
			log("eventList size = " + eventList.size());
			if (eventList.size() > 0) {
				gRBEvents = new Event[eventList.size()];
				log("performSearchToGetRBEvents, Current time = " + EPGTime.getUTCCurrentTime());
				for (int index = 0; index < eventList.size(); index++) {
					log("performSearchToGetRBEvents, index = " + index);
					if (eventList.elementAt(index) != null) {
						event = (Event) eventList.elementAt(index);
						log("performSearchToGetRBEvents, starttime = " + event.getEventStartTime());
						log("performSearchToGetRBEvents, duration = " + event.getEventDuration());
						log("performSearchToGetRBEvents, name = " + event.getEventName());
						log("performSearchToGetRBEvents, rating = " + event.getEventRating());
						log("performSearchToGetRBEvents, type = " + event.getEventType());
						log("performSearchToGetRBEvents, series = " + event.isSeriesEvent());
						gRBEvents[index] = event;
					}
				}
				
				for (int i = 0; i < gRBEvents.length; i++) {
					if (gRBEvents[i] != null && gRBEvents[i].isSeriesEvent()) {
						log("performSearchToGetRBEvents, save Record Called for event  " + gRBEvents[i].getEventName());
						saveRecord(gRBEvents[i]);
						log("performSearchToGetRBEvents, events duration  " + gRBEvents[i].getEventDuration());
						break;
					}
				}
			}
		} catch (InvalidParameterException e) {
			log("performSearchToGetRBEvents" + ", InvalidParameterException is occured !!!!!" + e.getMessageId());
			e.printStackTrace();
		} catch (BookingException e) {
			log("performSearchToGetRBEvents" + ", BookingException is occured !!!!!" + e.getMessageId());
			e.printStackTrace();
		} catch (Exception e) {
			log("performSearchToGetRBEvents" + ", Exception is occured !!!!!" + e.getMessage());
			e.printStackTrace();
		}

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
		log("validate, gRBStarted = " + gRBStarted);
		log("validate, isEventBooked = " + isEventBooked);
		log("validate, gRecordBookedListSize = " + gRecordBookedListSize);
		log("validate, gCancelBookedListSize = " + gCancelBookedListSize);
		log("validate, isSeriesEvent = " + bookedEvent.isSeriesEvent());
		log("validate, isSeriesEventLinked = " + seriesRecord[0].isSeriesLinked());
		log("validate, xtvEventListener.bookCount = " + xtvEventListener.bookCount);
		log("validate, xtvEventListener.cancelCount = " + xtvEventListener.cancelCount);
		log("validate, compare booked event and series[0] " + (bookedEvent.getEventName().equals(seriesRecord[0].getName())));
		log("validate, isSeriesBookingCancelled = " + isSeriesBookingCancelled);

		if (gRBStarted && seriesRecord[0].isSeriesEvent() && isSeriesBookingCancelled) {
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
		if (xtvEventListener != null && recordHelper != null) {
			try {
				xtvManager.deRegisterXTVListener(XTVManager.XTV_NOTIFY_ALL_MASK, xtvEventListener);
				log("cleanUp, xtv event listener deregistered ");
			} catch (InvalidParameterException e) {
				log("cleanUp, InvalidParameterException occured " + e.getMessageId());
				e.printStackTrace();
			}
		}

		// de-register stream state listener and RB listener
		if (streamManager != null) {
			try {
				log("cleanUp, streamManager.deRegisterListener STREAM_STATE_LISTENER called");
				streamManager.deRegisterListener(StreamListener.STREAM_STATE_LISTENER, this);
				streamManager.deRegisterListener(StreamRBListener.RB_LISTENER, this);
			} catch (InvalidParameterException e) {
				log("cleanUp, InvalidParameterException is occured !!!!!" + e.getMessage());
				e.printStackTrace();
			}
		}

		// de-register timermanager
		if (timerManager != null) {
			log("cleanUp, timerManager.deRegisterTimerListener called");
			timerManager.deRegisterTimerListener(this);
		}

		try {
			sysManager = SystemManager.getInstance();
			pvrControl.setRBDuration(defaultRBDuration, true);
			sysManager.setXTVControl(pvrControl);
			log("cleanUp, rb depth = " + pvrControl.getRBDuration());

		} catch (PersistentStoreException e) {
			log("cleanUp, PersistentStoreException is occured !!!!!" + e.getMessage());
			e.printStackTrace();
		} catch (InvalidParameterException e) {
			log("cleanUp, InvalidParameterException is occured !!!!!" + e.getMessageId());
			e.printStackTrace();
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
					if ((service.getAssociatedDeliveryType() == Service.DELIVERY_TYPE_SATELLITE)
							&& (service.getServiceChannelNumber() == serviceNumWith5minEvtDuration)) {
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
			log("tuneToChannel, start, tune called for service num = " + service.getServiceChannelNumber() + ", service name = " + service.getServiceName());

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
		dvrFilters[0].setBookingType(ContentFilterConstants.CONTENT_BOOKING_TYPE_FILTER_SERIES
				| ContentFilterConstants.CONTENT_BOOKING_TYPE_FILTER_EXPLICIT);
		// filter to get both recorded and booked for recording events
		dvrFilters[0].setEventStatus(ContentFilterConstants.EVENT_STATUS_PARTIAL_RECORDING_MASK
				| ContentFilterConstants.EVENT_STATUS_RECORDING_IN_PROGRESS_MASK
				| ContentFilterConstants.EVENT_STATUS_STARTING_RECORDING_MASK
				| ContentFilterConstants.EVENT_STATUS_BOOKED_FOR_RECORDING_MASK
				| ContentFilterConstants.EVENT_STATUS_RECORDED_MASK
				| ContentFilterConstants.EVENT_STATUS_PARTIAL_RECORDED_MASK);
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
	 * save the RB recording
	 * 
	 * @param event
	 */
	private void saveRecord(Event event) {
		log("saveRecord, start");
		try {
			log("saveRecord, addXTVBooking called for event name = " + event.getEventName());
			xtvManager.saveRBRecordinging(event.getEventLocator());
		} catch (InvalidParameterException e) {
			log("saveRecord, InvalidParameterException " + e.getMessageId());
		} catch (BookingException e) {
			log("saveRecord, BookingExcepion " + e.getMessageId());
		}
		bookedEvent = event;

		log("saveRecord, end");
	}

	/**
	 * cancel the event from recording
	 * 
	 * @param event
	 */
	private void cancelRecord(XTVEvent event, int option) {
		log("cancelRecord, start ");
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
		log("cancelRecord, end ");
	}

	/**
	 * get event from event locator.
	 * 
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
	 * EventListener
	 * 
	 * @author muthb
	 *
	 */
	private class xtvEventListener implements XTVEventListener {
		int bookCount = 0;
		int cancelCount = 0;

		public void xtvEventNotification(EventLocator eventLocator, int type, int eventPropertyType) {

			log("xtvEventNotification, callback received " + " type = " + type + " eventPropertyType = " + eventPropertyType);

			if ((type == XTVEventNotificationType.BOOKED) && (eventPropertyType != BookingType.NONE)) {

				Event xtvEvent = getEventFromEventLocator(eventLocator);
				log("xtvEventNotification, XTVEvent = " + xtvEvent.getEventName());

				if (eventPropertyType == BookingType.SCHEDULER_RECORD) {
					if (xtvEvent != null && bookedEvent.getEventName().equals(xtvEvent.getEventName())) {
						log("xtvEventNotification, XTVEventNotificationType.BOOKED >>>>>>>>>>>>>>>");
						isEventBooked = true;
						bookCount++;
						try {
							XTVEventList xtvEventList = recordHelper.getXTVEventListForType(XTVFilterType.RECORDED_ON_DISK);
							log("xtvEventNotification, event list size " + xtvEventList.size());
							if (xtvEventList.size() > 0) {
								XTVEvent xtvEventRecorded = (XTVEvent) xtvEventList.elementAt(0);
								log("xtvEventNotification, xtvEventRecorded name" + xtvEventRecorded.getName()); // recorded event name
								log("xtvEventNotification, xtvEventRecorded record status" + xtvEventRecorded.getEventRecordStatus()); // Check if its recorded
							}
						} catch (InvalidParameterException e) {
							log("xtvEventNotification, InvalidParameterException occured " + e.getMessageId());
							e.printStackTrace();
						} catch (BookingException e) {
							log("xtvEventNotification, BookingException occured " + e.getMessageId());
							e.printStackTrace();
						}

						log("recordNotification, mergeToSeries is called");
						recordHelper.mergeToSeries((XTVEventLocator) xtvEvent.getEventLocator());
						
					}
				} else if (eventPropertyType == BookingType.SERIES_RECORD) {
					log("xtvEventNotification, XTVEventNotificationType.BOOKED >>>>>>>>>>>>>>>");
					bookCount++;
					log("recordNotification, Series Booked Count " + bookCount);
				}
			}
			if (type == XTVEventNotificationType.UPDATED) {
				log("xtvEventNotification, XTVEventNotificationType.UPDATED");
			}
			if (type == XTVEventNotificationType.CANCELED) {
				log("xtvEventNotification, XTVEventNotificationType.CANCELED " + eventLocator);
				
				if (eventPropertyType == BookingType.SCHEDULER_RECORD || eventPropertyType == BookingType.SERIES_RECORD) {
					log("xtvEventNotification, cancel notification " + cancelCount);
					isSeriesBookingCancelled = true;
					cancelCount++;
					log("xtvEventNotification, cancel notification " + cancelCount);
					
					log("xtvEventNotification, performSearchToListRecordBookedEvents called after cancel notification");
					performSearchToListRecordBookedEvents(DELETED_SEARCH);
					
				}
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
	 * 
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
					totalResultCount = globalSearchProvider.getResultCount();
					log("onGlobalSearchStart, totalResultCount = " + totalResultCount);

					if (totalResultCount > 0) {
						log("onGlobalSearchStart, search responce for record book listing  =======");

						RetrievalConfig retrievalConfig = new RetrievalConfig();
						retrievalConfig.setSize(PAGE_SIZE);
						retrievalConfig.setDirection(RetrievalDirection.FIRST_PAGE);

						log("onGlobalSearchStart, retrievePage called");
						globalSearchProvider.retrievePage(retrievalConfig);
					} else {
						log("onGlobalSearchStart, ZERO result count !!!!!");

						// cancel record listing
						if (type == DELETED_SEARCH) {
							log("onGlobalSearchStart, search responce for cancel book for record 2 =======");
							gCancelBookedListSize = totalResultCount; // cancel count
						}
						//stall(10 * 1000); // reseting execute stall time 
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
							seriesRecord = new XTVEvent[gRecordBookedListSize];
							for (int i = 0; i < gsRetrievalResultList.size(); i++) {
								SearchResultItem gsResult = (SearchResultItem) gsRetrievalResultList.elementAt(i);

								if (gsResult != null) {
									XTVEvent xtvEvent = (XTVEvent) gsResult.getContent();
									seriesRecord[i] = xtvEvent;
									log("onGlobalSearchRetrieval, Event name = " + xtvEvent.getName());
									log("onGlobalSearchRetrieval, Event Locator = " + xtvEvent.getEventLocator());
								} else {
									log("onGlobalSearchRetrieval, gsResult is null");
								}
							}
							if (gRecordBookedListSize > 0) {
								
								if (seriesRecord[0] != null) {
									log("onGlobalSearchRetrieval, cancelRecord called for element 0");
									cancelRecord(seriesRecord[0], CancelOption.DELETE);
								}
								
								if (seriesRecord[1] != null) {
									log("onGlobalSearchRetrieval, cancelRecord called for element 1");
									cancelRecord(seriesRecord[1], CancelOption.DELETE_ALL_EPISODES_RETAIN_RECORDED);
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

	/* 
	 * RB state Listener
	 */
	public void rbStateChanged(int newState) {
		log("rbStateChanged, RB state " + newState);
		if (newState == RB_STARTED) {
			log("rbStateChanged, RB Started");
			gRBStarted = true;
		} else {
			log("rbStateChanged, RB not started");
		}

	}
}
