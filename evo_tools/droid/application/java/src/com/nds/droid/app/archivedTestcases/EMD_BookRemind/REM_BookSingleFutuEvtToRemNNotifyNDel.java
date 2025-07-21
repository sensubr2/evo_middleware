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
 * Task/Module Name 	:	 EMD - Book Remind
 * File Name			:	 REM_BookSingleFutuEvtToRemNNotifyNDel.java
 * Author				:	 Muthuraj B
 * Date				    :	 Dec 11, 2015
 * ***************************************************************************
 */
package com.nds.droid.app.testcases.EMD_BookRemind;

import com.nds.core.ObjectNotCreatedException;
import com.nds.core.content.ContentOriginType;
import com.nds.core.util.InvalidLocatorException;
import com.nds.droid.app.helper.ReminderOperartion;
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
import com.nds.epg.xtvsi.ReminderListener;
import com.nds.epg.xtvsi.ReminderNotificationType;
import com.nds.epg.xtvsi.XTVEvent;
import com.nds.epg.xtvsi.XTVEventListener;
import com.nds.epg.xtvsi.XTVEventLocator;
import com.nds.epg.xtvsi.XTVEventNotificationType;
import com.nds.epg.xtvsi.XTVManager;
import com.nds.epg.xtvsi.rcm.ConflictException;

/**
 * Prerequisites-delete all reminders 
 * Steps: 
 * 1) Get EPG service list, tune(service 200) to any one satellite service(optional) 
 * 2) Get one nearest future event for satellite service => perform search to list future event 
 * 3) Book that future event for reminder, wait till reminder notification received 
 * 4) Perform search to list reminder
 * 5) delete the reminder events 
 * 6) perform search, now the search list should be zero 
 * 7) do cleanup and validation of use case
 */

public class REM_BookSingleFutuEvtToRemNNotifyNDel extends TestCase implements StreamStateListener, ReminderListener, XTVEventListener {

	private final String TN = "REM_BookSingleFutuEvtToRemNNotifyNDel, ";
	private Event bookedRmdrEvent;
	private XTVEvent plannerRmdrEvent;
	private boolean isReminderNotifReceived = false;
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
	private int gRmdrBookedListSize = -1;
	private int gDelBookedRmdrListSize = -1;
	private Event rmdrEventForBooking;
	private int defaultWaitingTime = 6 * 60 * 1000;

	/*
	 * - delete all reminders 
	 * - get requires service from EPG service list and tune to it 
	 * - perform search to list grid events for selected service 
	 * - get nearest future event and book for reminder
	 * - perform search for reminder booked event
	 */
	public boolean init(String sequenceId, TestCaseParam param) {
		log("init, start");
		boolean status = false;
		
		log("init, registering for StreamListener, registerXTVListener & reminderEventListener");

		try {
			serviceNumWith5minEvtDuration = EMD_BookRemindSuite.serviceNumWith5minEvtDuration;

			xtvManager = XTVManager.getInstance();
			streamManager = StreamManager.getInstance();

			streamManager.registerListener(StreamListener.STREAM_STATE_LISTENER, this);
			xtvManager.registerXTVListener(XTVManager.XTV_NOTIFY_ALL_MASK, this);
			xtvManager.registerReminderListener(this);
		} catch (InvalidParameterException e) {
			log("init, InvalidParameterException occured !!!!!" + e.getMessageId());
			e.printStackTrace();
		}

		/*
		 * delete all reminders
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
			status = true;
			/*
			 * this wait time includes - tuning, booking of reminder events and perform search
			 */
			stall(defaultWaitingTime); // 6 min

		}

		log("init, end");
		return status;
	}

	/*
	 * - delete reminder booked event
	 * - again perform search after delete booking is done(here result count should be ZERO)
	 */
	public void execute() {
		log("execute, start");

		if (isEventBooked == true) {
			// canceling of booked event
			log("execute, deleteReminder called");
			deleteReminder(plannerRmdrEvent);
			
			/*
			 * this wait time includes - delete reminder and to get reminders from planner
			 */
			stall(50 * 1000);
		} else {
			log("execute, booking was not done");
		}
		log("execute, end");
	}

	/*
	 * 
	 * Validation
	 * - future event should be booked for reminder
	 * - booked reminder search list should be one
	 * - booking event name and booked event from planner listing should be same
	 * - reminder notification should be received
	 * - cancel reminder booking should be success
	 * - search list after cancel booking should be zero
	 * 
	 * Cleanup
	 * - all listener are de-registered
	 * - delete all booked reminders
	 */
	public void unInit() {
		log("unInit, start");
		cleanUp();
		validate();
		log("unInit, end");

	}

	/**
	 * prerequisites
	 * - delete all reminders 
	 */
	private void prerequisites() {
		log("prerequisites, start");
		log("prerequisites, deleteAllReminders called");
		deleteAllReminders();
		log("prerequisites, end");
	}

	/**
	 * validation of data
	 */
	private void validate() {
		log("validate, start ===================");
		log("validate, isEventBooked = " + isEventBooked);
		log("validate, isReminderNotifReceived = " + isReminderNotifReceived);
		log("validate, gRmdrBookedListSize = " + gRmdrBookedListSize);
		log("validate, gDelBookedRmdrListSize = " + gDelBookedRmdrListSize);
		log("validate, Booked Reminder = " + bookedRmdrEvent.getEventName());
		log("validate, Deleted Reminder = " + plannerRmdrEvent.getName());
		

		if ((isEventBooked == true) && (isReminderNotifReceived == true) && (gRmdrBookedListSize == 1)
				&& (gDelBookedRmdrListSize == 0) && (bookedRmdrEvent.getEventName().equals(plannerRmdrEvent.getName()))) {
			setResult(PASS);
			log("validate, test case PASS");
		} else {
			setResult(FAIL);
			log("validate, test case FAIL");
		}

		log("validate, end ===================");
	}

	/**
	 * cleaning up the resource like listeners and reminders
	 */
	private void cleanUp() {
		log("cleanUp, Start");

		// de-register stream state listener, reminder and xtv listener
		if (streamManager != null) {
			try {
				log("cleanUp, streamManager.deRegisterListener STREAM_STATE_LISTENER called");
				streamManager.deRegisterListener(StreamListener.STREAM_STATE_LISTENER, this);

			} catch (InvalidParameterException e) {
				log("cleanUp, InvalidParameterException occured " + e.getMessageId());
				e.printStackTrace();
			}
		}

		// deRegister Reminder listener and XTV listener
		try {
			xtvManager.deRegisterXTVListener(XTVManager.XTV_NOTIFY_ALL_MASK, this);
			log(" cleanUp, XTV event listener deregistered ");
			xtvManager.deRegisterReminderListener(this);
			log(" cleanUp, remind listener deregistered ");
		} catch (InvalidParameterException e) {
			log("cleanUp, InvalidParameterException is occured !!!!!" + e.getMessageId());
			e.printStackTrace();
		}
		log("cleanUp, deleteAllReminders called");
		deleteAllReminders();
		log("cleanUp, End");
	}

	/**
	 * deleting all Reminders
	 */
	private void deleteAllReminders() {
		log("deleteAllReminders, start");
		try {
			ReminderOperartion.deleteAllReminders();
		} catch (InvalidParameterException e) {
			log("deleteAllReminders, InvalidParameterException is occured !!!!!" + e.getMessage());
			e.printStackTrace();
		} catch (BookingException e) {
			log("deleteAllReminders, BookingException is occured !!!!!" + e.getMessage());
			e.printStackTrace();
		}
		log("deleteAllReminders, end");
	}

	/**
	 * getting the service to tune and book for reminder.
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
			log("performSearchToListGridEvents, InvalidLocatorException "+ e.getMessageId());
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
	 * Filters to search for booked reminder event
	 * 
	 * @param type
	 */
	private void performSearchToListBookedReminders(int type) {
		log("performSearchToListBookedReminders, start");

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

		log("performSearchToListBookedReminders, end");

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
		dvrFilters[0].setBookingType(ContentFilterConstants.CONTENT_BOOKING_TYPE_FILTER_REMINDER);
		//dvrFilters[0].setEventStatus(ContentFilterConstants.EVENT_STATUS_BOOKED_FOR_REMINDER_MASK);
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
			log("performSearch, !!!!! GlobalSearchException on startSearch = " + e.getMessageId() + "e.getMessage = " + e.getMessage());
			e.printStackTrace();
		} catch (IllegalArgumentException e) {
			log("performSearch, !!!!! IllegalArgumentException on getGlobalSearchProvider = " + e.getMessage());
			e.printStackTrace();
		}

		log("performSearch, end");
	}

	/**
	 * Book the reminder event
	 * 
	 * @param event
	 */
	private void bookReminder(Event event) {
		log("bookReminder, start");
		try {
			log("bookReminder, addXTVBooking called for event = " + event.getEventName());
			ReminderOperartion.addXTVBooking(event, BookingType.REMIND);

			int bookingType = xtvManager.isEventBooked(event.getEventLocator());
			if (bookingType == BookingType.REMIND) {
				bookedRmdrEvent = event;
				log("bookReminder, event booked for REMIND >>>>>>>>>>>>>" + event.getEventName());
			}

		} catch (InvalidParameterException e) {
			log("bookReminder, InvalidParameterException " + e.getMessageId());
		} catch (BookingException e) {
			log("bookReminder, BookingException " + e.getMessageId());
		} catch (ConflictException e) {
			log("bookReminder, ConflictException " + e.getMessageId());
		}

		log("bookReminder, end");
	}

	/**
	 * delete the reminder event
	 * 
	 * @param event
	 */
	private void deleteReminder(XTVEvent event) {
		log("deleteReminder, start");
		try {
			if (event != null) {
				log("deleteReminder, deleteReminder called for event name = " + event.getName());
				ReminderOperartion.deleteReminder(event);
			} else {
				log("deleteReminder, Event to delete is null");
			}
		} catch (InvalidParameterException e) {
			log("deleteReminder, InvalidParameterException " + e.getMessage());
			e.printStackTrace();
		} catch (BookingException e) {
			log("deleteReminder, BookingException " + e.getMessage());
			e.printStackTrace();
		} catch (Exception e) {
			log("deleteReminder, Exception " + e.getMessage());
		}
		log("deleteReminder, end");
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

		log("getEventFromEventLocator, end");
		return xtvEvent;
	}

	/**
	 * choosing future event
	 * 
	 * @param eventIterator
	 * @return
	 */
	private Event chooseFutureEventForBooking(ContentIterator eventIterator) {

		final int MIN_GAP_NEAREST_FUTURE_EVENT = (1 * 20); // in secs
		int currentTime = 0;
		int eventStartTime = 0;
		Event tempEvent = null;
		Event preferredEvent = null;

		log("chooseFutureEventForBooking, start");

		currentTime = EPGTime.getUTCCurrentTime();
		log("chooseFutureEventForBooking, eventIterator.hasNext()" + eventIterator.hasNext());
		while (eventIterator.hasNext()) {

			tempEvent = (Event) eventIterator.next();
			eventStartTime = tempEvent.getEventStartTime();

			log("chooseFutureEventForBooking, Event = " + tempEvent.getEventName() + " eventStartTime = "
					+ EPGTime.getHour(eventStartTime) + ":" + EPGTime.getMinute(eventStartTime) + " currentTime = "
					+ EPGTime.getHour(currentTime) + ":" + EPGTime.getMinute(currentTime));

			if ((eventStartTime - currentTime) > MIN_GAP_NEAREST_FUTURE_EVENT) {
				preferredEvent = tempEvent;
				log("chooseFutureEventForBooking, Event Selected = " + preferredEvent.getEventName());
				log("chooseFutureEventForBooking, waiting time = " + ((eventStartTime - currentTime) * 1000));
				break;
			}
		}

		log("chooseFutureEventForBooking, end");
		return preferredEvent;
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
	 * notification of Stream changed listener
	 */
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
	 * Reminder Notification
	 */
	public void reminderNotification(EventLocator eventLocator, int notificationType) {
		log("reminderNotification, callback received, notificationType = " + notificationType);

		if (ReminderNotificationType.REMINDER == notificationType) {
			log("reminderNotification, ReminderNotificationType.REMINDER");
			Event xtvEvent = getEventFromEventLocator(eventLocator);
			log("reminderNotification, XTVEvent = " + xtvEvent.getEventName());
			log("reminderNotification, booked Reminder Event = " + bookedRmdrEvent.getEventName());

			if (xtvEvent != null && bookedRmdrEvent.getEventName().equals(xtvEvent.getEventName())) {
				log("reminderNotification, REMINDER Notification Received >>>>>>>>>>>>>>>>");
				isReminderNotifReceived = true;
				log("reminderNotification, performSearchToListBookedReminders called for reminder booked listing");
				performSearchToListBookedReminders(BOOKED_SEARCH);
				stall(30 * 1000); // reset the init() stall time after remind notification 
			}
		}

		if (ReminderNotificationType.TUNE == notificationType) {
			log("reminderNotification, ReminderNotificationType.TUNE");
		}

	}

	/**
	 * notification of XTV Events
	 */
	public void xtvEventNotification(EventLocator eventLocator, int type, int eventPropertyType) {
			log(" xtvEventNotification callback received " + " type = " + type + " eventPropertyType = " + eventPropertyType);

			if (type == XTVEventNotificationType.BOOKED && eventPropertyType == BookingType.REMIND) {
			Event xtvEvent = getEventFromEventLocator(eventLocator);
			log("xtvEventNotification, XTVEvent = " + xtvEvent.getEventName());
			log("xtvEventNotification, booked Reminder Event = " + bookedRmdrEvent.getEventName());

			if (xtvEvent != null && bookedRmdrEvent.getEventName().equals(xtvEvent.getEventName())) {
				log("xtvEventNotification, XTVEventNotificationType.BOOKED >>>>>>>>>>>>>>>");
				isEventBooked = true;
			}
		}
		if (type == XTVEventNotificationType.UPDATED) {
			log("xtvEventNotification, XTVEventNotificationType.UPDATED");
		}
		if (type == XTVEventNotificationType.CANCELED && eventPropertyType == BookingType.REMIND) {
			log("xtvEventNotification, XTVEventNotificationType.CANCELED " + eventLocator);
			
			log("xtvEventNotification, performSearchToListBookedReminders called after delete reminder");
			performSearchToListBookedReminders(DELETED_SEARCH);
			stall(5 * 1000); //resetting execute stall() time
		}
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
										if (contentIterator.hasNext()) {
											log("onGlobalSearchStart, chooseFutureEventForBooking called");
											rmdrEventForBooking = chooseFutureEventForBooking(contentIterator);
										} else {
											log("onGlobalSearchStart, contentIterator is Empty");
										}
									}
								}
								if (rmdrEventForBooking != null) {
									log("onGlobalSearchStart, bookReminder called");
									bookReminder(rmdrEventForBooking);
								} else {
									log("onGlobalSearchStart, bookReminder not called !!!!!");
								}
							}
							globalSearchProvider.dispose();
						}

						// book reminder listing
						if (type == BOOKED_SEARCH || type == DELETED_SEARCH) {
							log("onGlobalSearchStart, search responce for Reminder book listing  =======");

							RetrievalConfig retrievalConfig = new RetrievalConfig();
							retrievalConfig.setSize(PAGE_SIZE);
							retrievalConfig.setDirection(RetrievalDirection.FIRST_PAGE);

							log("onGlobalSearchStart, retrievePage called");
							globalSearchProvider.retrievePage(retrievalConfig);
						}
					} else {
						log("onGlobalSearchStart, ZERO result count !!!!!");

						// cancel reminder listing
						if (type == DELETED_SEARCH) {
							log("onGlobalSearchStart, search responce for cancel book for reminder 2 =======");
							gDelBookedRmdrListSize = totalResultCount; // cancel count
						}
						globalSearchProvider.dispose();
					}
				} catch (GlobalSearchException e) {
					log("onGlobalSearchStart ,!!!!! GlobalSearchException on getResultCount or retrievePage " + e.getMessageId() + " message " + e.getMessage());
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
							gRmdrBookedListSize = gsRetrievalResultList.size();
							for (int i = 0; i < gsRetrievalResultList.size(); i++) {
								SearchResultItem gsResult = (SearchResultItem) gsRetrievalResultList.elementAt(i);

								if (gsResult != null) {
									XTVEvent xtvEvent = (XTVEvent) gsResult.getContent();

									log("onGlobalSearchRetrieval, Event name = " + xtvEvent.getName());
									log("onGlobalSearchRetrieval, Event Locator = " + xtvEvent.getEventLocator());

									if (bookedRmdrEvent.getEventName().equals(xtvEvent.getName())) {
										plannerRmdrEvent = xtvEvent;
									} else {
										log("onGlobalSearchRetrieval, booked event name and planner event name miss match !!!!!");
									}

								} else {
									log("onGlobalSearchRetrieval, gsResult is null");
								}
							}
						} else {
							gDelBookedRmdrListSize = gsRetrievalResultList.size();
							log("onGlobalSearchRetrieval, !!!!! gCancelBookedListSize = " + gDelBookedRmdrListSize);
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
