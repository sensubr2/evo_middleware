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
 * Project Name   		:	 EMD
 * Task/Module Name 	:	 PVR
 * File Name			:	 BookSeriesRecord.java
 * Author				:	 Ajayk
 * Date					:	 Dec 3, 2015
 * ***************************************************************************
 */
package com.nds.droid.app.testcases.EMD_Series;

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
import com.nds.epg.stream.StreamManager;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.BookingType;
import com.nds.epg.xtvsi.CancelOption;
import com.nds.epg.xtvsi.RecordListener;
import com.nds.epg.xtvsi.RecordNotificationType;
import com.nds.epg.xtvsi.RecordStatus;
import com.nds.epg.xtvsi.XTVEvent;
import com.nds.epg.xtvsi.XTVEventListener;
import com.nds.epg.xtvsi.XTVEventNotificationType;
import com.nds.epg.xtvsi.XTVManager;
import com.nds.epg.xtvsi.rcm.ConflictException;

/*
 * Test to book current series record and delete
 */
public class BookSeriesRecord extends TestCase {

	private static final int GSA_MAX_RESULT = 400;
	private static final int GSA_THRESHOLD_LIMIT = 200;
	private static final int PAGE_SIZE = 200;
	private static final int GRID_SEARCH = 0;
	private static final int BOOKED_SEARCH = 1;
	private static final int DELETED_SEARCH = 2;

	private ServiceLocator[] serviceLocator = new ServiceLocator[1];
	private DVBService service;
	private Event DVBEventForBooking;
	private XTVManager xtvManager;
	private RecordHelper recordHelper;
	private RecordEventListener recordEventListener;

	private String TN = "BookSeriesRecord";
	private int bookingWaitTime;
	private int waitTime;
	private boolean isRecordingStarted;
	private boolean eventBookedForRecording;
	private int bookedEventCount;
	private int cancelEventCount;
	private int gRecordBookedListSize;
	private int record_status;
	private int gCancelBookedListSize;

	public boolean init(String sequenceId, TestCaseParam param) {
		log("init starts");
		xtvManager = XTVManager.getInstance();
		recordHelper = new RecordHelper();
		recordEventListener = new RecordEventListener();
		try {
			recordHelper.registerRecordListener(recordEventListener,
					recordEventListener);
		} catch (InvalidParameterException e) {
			log("init, InvalidParameterException occured !!!!!"
					+ e.getMessageId());
			e.printStackTrace();
		}
		getService();
		if (service != null) {
			log("init, tuneToChannel called for service1");
			tuneToChannel(service);
		}
		log("init, performSearchToListGridEvents called");
		performSearchToListGridEvents();
		stall(120000);
		return true;
	}

	private void tuneToChannel(DVBService service2) {
		try {
			if (service2 != null)
				StreamManager.getInstance().tune(service2.getServiceLocator(),
						true);
			log("tunned sucessful");
		} catch (StreamException e) {
			e.printStackTrace();
			log("tuneToChannel:: Streamexception " + e.getMessageId());
		} catch (com.nds.epg.appbase.InvalidLocatorException e) {
			log("tuneToChannel"
					+ ", InvalidLocatorException is occured !!!!! with Id = "
					+ e.getMessageId());
		}
	}

	public void execute() {
		log("execute, start");
		if (isRecordingStarted == true) {
			performSearchToListRecordBookedEvents(BOOKED_SEARCH);
			stall(120 * 1000);
		}
		log("execute, end");
	}

	public void unInit() {
		log("unInit, start");
		cleanUp();
		validate();
		log("unInit, end");
	}

	private void validate() {
		log("validate, start ===================");

		log("validate, eventBookedForRecording = " + eventBookedForRecording);
		log("validate, isRecordingStarted = " + isRecordingStarted);
		log("validate, gRecordBookedListSize = " + gRecordBookedListSize);

		log("validate, Recorded Event status " + record_status);
		log("validate, gCancelBookedListSize = " + gCancelBookedListSize);

		log("validate, Event Record Status = " + record_status);
		log("bookedEventCount = " + bookedEventCount);
		log("cancelEventCount = " + cancelEventCount);

		if ((eventBookedForRecording == true)
				&& (isRecordingStarted == true)
				&& (record_status == RecordStatus.PARTIAL_RECORDED
						|| record_status == RecordStatus.FULLY_RECORDED
						|| record_status == RecordStatus.RECORDING || record_status == RecordStatus.SCHEDULED_TO_RECORD)
				&& (gCancelBookedListSize == 0)) {
			setResult(PASS);
			log("validate, test case PASS");
		} else {
			setResult(FAIL);
			log("validate, test case FAIL");
		}
		log("validate, end ===================");
	}

	private void cleanUp() {
		log("cleanUp, Start");
		if (recordEventListener != null && recordHelper != null) {
			try {
				recordHelper.deRegisterRecordListener(recordEventListener,
						recordEventListener);
				log("[cleanUp] record listener deregistered ");
			} catch (InvalidParameterException e) {
				log("InvalidParameterException occured " + e.getMessageId());
				e.printStackTrace();
			}
		}
		log("cleanUp, End");
	}

	private void performSearchToListRecordBookedEvents(int type) {
		log("performSearchToListRecordBookedEvents, start");

		// set origin filters

		GlobalSearchFilter globalSearchFilter = GlobalSearchFilter
				.getGlobalSearchFilter();
		globalSearchFilter.setSource(SourceType.RECORDED);
		globalSearchFilter.setMaxResults(GSA_MAX_RESULT);
		globalSearchFilter.setThreshold(GSA_THRESHOLD_LIMIT);

		// set origin filters
		globalSearchFilter
				.setContentOriginFilters(getContentOriginFiltersForBooked());

		// set DVR Filters
		globalSearchFilter.setDVRFilters(getDVRFilter());

		// perform search to list review buffer events
		performSearch(globalSearchFilter, getSortCriteria(), type);

		log("performSearchToListRecordBookedEvents, end");

	}

	private ContentOriginFilter[] getContentOriginFiltersForBooked() {
		ContentOriginFilter[] originFilters = new ContentOriginFilter[1];
		int[] origins = new int[1];
		// set origin filters to list pdl downloaded assets
		originFilters[0] = ContentOriginFilter
				.getContentOriginFilter(SourceType.RECORDED);
		origins[0] = ContentOriginType.LOCAL;
		originFilters[0].setOrigin(origins);
		return originFilters;
	}

	private DVRFilter[] getDVRFilter() {
		DVRFilter dvrFilters[] = new DVRFilter[1];
		dvrFilters[0] = DVRFilter.getDVRFilter();
		dvrFilters[0]
				.setBookingType(ContentFilterConstants.CONTENT_BOOKING_TYPE_FILTER_SERIES);

		dvrFilters[0]
				.setEventStatus(ContentFilterConstants.EVENT_STATUS_BOOKED_FOR_RECORDING_MASK
						| ContentFilterConstants.EVENT_STATUS_STOPPING_RECORDING_MASK
						| ContentFilterConstants.EVENT_STATUS_RECORDING_IN_PROGRESS_MASK
						| ContentFilterConstants.EVENT_STATUS_STARTING_RECORDING_MASK);
		return dvrFilters;
	}

	private void getService() {

		log("getService, start");
		ServiceFilter serviceFilter = EPGServiceListFilter
				.getEPGServiceListFilter();
		ServiceListFactory serviceListFactory = ServiceListFactory
				.getInstance();
		CompositeServiceFilter compositeServiceFilter = CompositeServiceFilter
				.getCompositeServiceFilter();
		try {
			serviceFilter.setServiceFilterStartChannelNumber(1);
			serviceFilter.setServiceFilterEndChannelNumber(1000);
			compositeServiceFilter.add(serviceFilter);
			EPGServiceList epgServiceList = serviceListFactory
					.getEPGServiceList(compositeServiceFilter);

			log("getService, epgServiceList.size = " + epgServiceList.size());

			for (int serviceIndex = 0; serviceIndex < epgServiceList.size(); serviceIndex++) {
				service = (DVBService) epgServiceList.get(serviceIndex);

				log("getService, service name = " + service.getServiceName()
						+ ", service num = "
						+ service.getServiceChannelNumber());

				if (service != null) {
					if (service.getServiceChannelNumber() == EMD_SeriesSuite.SECOND_SERIES_SERVICE) {
						// get any satellite service

						serviceLocator[0] = service.getServiceLocator();
						log("getService, required service collected ===============");
						log("getService, service1 num = "
								+ service.getServiceChannelNumber());
						log("getService, service1 name = "
								+ service.getServiceName());
						log("getService, service1Locator[0] = "
								+ serviceLocator[0]);
						break;
					}
				}
			}

			log("getService, epgServiceList.destroy called");
			epgServiceList.destroy();

			log("getService, end");
		} catch (InvalidParameterException e) {
			log("getService, InvalidParameterException is occured !!!!!"
					+ e.getMessageId());
		} catch (ObjectNotCreatedException e) {
			log("getService, ObjectNotCreatedException is occured !!!!!"
					+ e.getMessage());
		} catch (InvalidServiceException e) {
			log("getService, InvalidServiceException is occured !!!!!"
					+ e.getMessageId());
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

		GlobalSearchFilter gsFilter = GlobalSearchFilter
				.getGlobalSearchFilter();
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
			gsFilter.setLocators(serviceLocator);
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

	private void performSearch(GlobalSearchFilter gsFilter,
			SortCriteria sortCriteria, int type) {
		log("performSearch, start");

		try {
			GlobalSearchManager gsManger = GlobalSearchManager.getInstance();
			GlobalSearchProvider gsProvider = gsManger.getGlobalSearchProvider(
					gsFilter, sortCriteria, new GlbSearchListener(type));

			log("performSearch, startSearch called >>>>>>>>>>>>>>>>>>>>>>>>>>>");
			gsProvider.startSearch();

		} catch (GlobalSearchException e) {
			log("performSearch, !!!!! GlobalSearchException on startSearch = "
					+ e.getMessageId() + "e.getMessage = " + e.getMessage());
			e.printStackTrace();
		} catch (IllegalArgumentException e) {
			log("performSearch, !!!!! IllegalArgumentException on getGlobalSearchProvider = "
					+ e.getMessage());
			e.printStackTrace();
		}

		log("performSearch, end");
	}

	private void log(String msg) {
		TestLog.info(TN + " : " + msg);
		System.out.println(TN + " Ajay : " + msg);
	}

	private Event chooseCurrentEventForBooking(ContentIterator eventIterator) {

		final int MIN_GAP_EVENT_BOOKING = (1 * 30); // mimimum gap
		int currentTime = 0;
		int nextEventStartTime = 0;
		Event currentEvent = null;
		Event nextEvent = null;
		Event preferredEvent = null;

		log("chooseCurrentEventForBooking, start");

		currentTime = EPGTime.getUTCCurrentTime();
		log("chooseCurrentEventForBooking, eventIterator.hasNext() "
				+ eventIterator.hasNext());
		while (eventIterator.hasNext()) {

			currentEvent = (Event) eventIterator.next();
			nextEvent = (Event) eventIterator.next();
			nextEventStartTime = nextEvent.getEventStartTime();

			log("chooseCurrentEventForBooking, currentEvent = "
					+ currentEvent.getEventName() + " eventStartTime = "
					+ EPGTime.getHour(currentEvent.getEventStartTime()) + ":"
					+ EPGTime.getMinute(currentEvent.getEventStartTime())
					+ " currentTime = " + EPGTime.getHour(currentTime) + ":"
					+ EPGTime.getMinute(currentTime));

			log("chooseCurrentEventForBooking, nextEvent = "
					+ currentEvent.getEventName() + " eventStartTime = "
					+ EPGTime.getHour(nextEventStartTime) + ":"
					+ EPGTime.getMinute(nextEventStartTime) + " currentTime = "
					+ EPGTime.getHour(currentTime) + ":"
					+ EPGTime.getMinute(currentTime));

			if (currentEvent.getEventStartTime() <= currentTime
					&& (nextEventStartTime - currentTime) > MIN_GAP_EVENT_BOOKING) {
				preferredEvent = currentEvent;
				log("chooseCurrentEventForBooking, Event Selected = "
						+ preferredEvent.getEventName());
				bookingWaitTime = 1000;
				waitTime = ((nextEventStartTime - currentTime) + 30) * 1000;
				log("chooseCurrentEventForBooking, wait Time = " + waitTime);
				break;
			} else {
				preferredEvent = nextEvent;
				log("chooseCurrentEventForBooking, Next Event Selected and its start time = "
						+ preferredEvent.getEventStartTime());
				log("chooseCurrentEventForBooking, Event Selected = "
						+ preferredEvent.getEventName());
				bookingWaitTime = ((nextEventStartTime - currentTime) + 30) * 1000;
				log("chooseCurrentEventForBooking, bookingWaitTime = "
						+ bookingWaitTime);
				waitTime = (nextEventStartTime - currentTime) * 1000
						+ nextEvent.getEventDuration() + (30 * 1000);
				log("chooseCurrentEventForBooking, wait Time in ms = "
						+ waitTime);
				break;
			}
		}

		log("chooseCurrentEventForBooking, end");
		return preferredEvent;
	}

	private class GlbSearchListener implements GlobalSearchListener {
		int type;

		GlbSearchListener(int type) {
			this.type = type;
		}

		public void onGlobalSearchStart(
				GlobalSearchProvider globalSearchProvider, int status) {
			log("onGlobalSearchStart start, status = " + status);
			if (status == SearchStatus.INITIATED) {
				log("onGlobalSearchStart, Search INITIATED");
			}

			if (status == SearchStatus.IN_PROGRESS) {
				log("onGlobalSearchStart, Search IN_PROGRESS");
			}
			if (status == SearchStatus.COMPLETED) {
				log("onGlobalSearchStart, Search COMPLETED <<<<<<<<<<<<<<<<<<<<<<<<<<");
				int totalResultCount = 0;
				GlobalSearchResultList gsGridResultList = null;

				try {
					totalResultCount = globalSearchProvider.getResultCount();
					log("onGlobalSearchStart, totalResultCount = "
							+ totalResultCount);
					if (totalResultCount > 0) {
						// grid listing
						if (type == GRID_SEARCH) {
							log("onGlobalSearchStart, search responce for grid listing  =======");
							gsGridResultList = globalSearchProvider
									.getSearchResultList();
							log("onGlobalSearchStart, gsResultList.size = "
									+ gsGridResultList.size());
							if ((gsGridResultList != null)
									&& (gsGridResultList.size() > 0)) {
								SearchResultGridItem gsGridItem = null;

								while (gsGridResultList.hasNext()) {
									gsGridItem = (SearchResultGridItem) gsGridResultList
											.next();

									if (gsGridItem != null) {
										ContentIterator contentIterator = gsGridItem
												.getGridItemContents();
										if (contentIterator.hasNext()) {
											log("onGlobalSearchStart, chooseCurrentEventForBooking called");
											DVBEventForBooking = chooseCurrentEventForBooking(contentIterator);
											bookRecord(DVBEventForBooking);
											break;
										} else {
											log("onGlobalSearchStart, contentIterator is Empty"
													+ contentIterator.hasNext());
										}
									}
								}

							}
							globalSearchProvider.dispose();
						}
						if (type == BOOKED_SEARCH) {
							log("onGlobalSearchStart, search responce for record book listing  =======");

							RetrievalConfig retrievalConfig = new RetrievalConfig();
							retrievalConfig.setSize(PAGE_SIZE);
							retrievalConfig
									.setDirection(RetrievalDirection.FIRST_PAGE);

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
				}

			}
			log("onGlobalSearchStart, end");
		}

		public void onGlobalSearchClose(
				GlobalSearchProvider globalSearchProvider, int status) {

			log("onGlobalSearchClose, start, status = " + status);

			if (status == SearchStatus.DISPOSE_SUCCESS) {
				log("onGlobalSearchClose, Search DISPOSE_SUCCESS");
			}
			log("onGlobalSearchClose, end");

		}

		public void onGlobalSearchRetrieval(
				GlobalSearchProvider globalSearchProvider, int status) {
			GlobalSearchResultList gsRetrievalResultList = null;

			log("onGlobalSearchRetrieval, start, status = " + status);
			if (status == SearchStatus.RETRIEVAL_SUCCESS) {
				try {
					gsRetrievalResultList = globalSearchProvider
							.getSearchResultList();

					if ((gsRetrievalResultList != null)
							&& (gsRetrievalResultList.size() > 0)) {
						log("onGlobalSearchRetrieval, gsRetrievalResultList.size = "
								+ gsRetrievalResultList.size());

						if (type == BOOKED_SEARCH) {
							gRecordBookedListSize = gsRetrievalResultList
									.size();
							for (int i = 0; i < gsRetrievalResultList.size(); i++) {
								SearchResultItem gsResult = (SearchResultItem) gsRetrievalResultList
										.elementAt(i);
								if (gsResult != null) {
									XTVEvent xtvEvent = (XTVEvent) gsResult
											.getContent();

									log("onGlobalSearchRetrieval, Event name = "
											+ xtvEvent.getName());
									log("onGlobalSearchRetrieval, Event Locator = "
											+ xtvEvent.getEventLocator());
									if (record_status == 0) {
										record_status = xtvEvent
												.getEventRecordStatus();
									}
									cancelRecord(xtvEvent);
								} else {
									log("onGlobalSearchRetrieval, gsResult is null");
								}
							}
						} else {
							gCancelBookedListSize = gsRetrievalResultList
									.size();
							log("onGlobalSearchRetrieval, !!!!! gCancelBookedListSize = "
									+ gCancelBookedListSize);
						}
					} else {
						log("onGlobalSearchRetrieval, !!!!! gsResultList is NULL OR gsResultList.size is ZERO = "
								+ gsRetrievalResultList.size());
					}
					globalSearchProvider.dispose();
				} catch (GlobalSearchException e) {
					log("onGlobalSearchRetrieval , GlobalSearchException !!!!! while getSearchResultList = "
							+ e.getMessageId());
					e.printStackTrace();
				} catch (BookingException e) {
					log("onGlobalSearchRetrieval , BookingException id = "
							+ e.getMessageId());
					e.printStackTrace();
				}
				log("onGlobalSearchRetrieval, end");
			} else if (status == SearchStatus.RETRIEVAL_INSUFFICIENT) {

				log(" onGlobalSearchRetrieval() :: Insufficient ResultSet ");

			} else if (status == SearchStatus.RETRIEVAL_FAILED) {

				log(" onGlobalSearchRetrieval() :: Retrieval of ResulSet Failed ");
			}
		}

		public void onGlobalSearchStop(
				GlobalSearchProvider globalSearchProvider, int status) {

			log("onGlobalSearchStop, start status = " + status);

			if (status == SearchStatus.STOP_SUCCESS) {
				log("onGlobalSearchStop, Search STOP_SUCCESS");
			}

			if (status == SearchStatus.STOP_FAILED) {
				log("onGlobalSearchStop, Search STOP_FAILED");
			}
			log("onGlobalSearchStop, end");
		}

		public void onGlobalSearchError(
				GlobalSearchProvider globalSearchProvider, int status) {
			log("onGlobalSearchError, start, status = " + status);
		}

		public void onGlobalSearchExpand(
				GlobalSearchProvider globalSearchProvider, int status) {
			log("onGlobalSearchExpand, start, status = " + status);
		}
	}

	private void bookRecord(Event event) {
		log("bookRecord, start");

		try {
			log("bookRecord, addXTVBooking called for event name = "
					+ event.getEventName());
			recordHelper.addXTVBooking(event, BookingType.SERIES_RECORD);
			log("bookRecord, add Booking successful");
		} catch (InvalidParameterException e) {
			log("bookRecord, InvalidParameterException " + e.getMessageId());
		} catch (BookingException e) {
			log("bookRecord, BookingExcepion " + e.getMessageId());
		} catch (ConflictException e) {
			log("bookRecord, ConflictException " + e.getMessageId());
		}
		log("bookRecord, end");
	}

	private void cancelRecord(XTVEvent event) {
		log("cancelRecord, start");
		try {
			if (event != null) {
				log("cancelRecord, cancelXTVEvent called for event name = "
						+ event.getName());
				xtvManager.cancelXTVEvent(event.getEventLocator(),
						CancelOption.DELETE);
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

	private class RecordEventListener implements RecordListener,
			XTVEventListener {

		public void xtvEventNotification(EventLocator eventLocator, int type,
				int eventPropertyType) {

			log("xtvEventNotification callback received " + " type = " + type
					+ " eventPropertyType = " + eventPropertyType);

			if (type == XTVEventNotificationType.BOOKED) {
				log("[xtvEventNotification] Recording booked ");
				eventBookedForRecording = true;
				if ((eventPropertyType == BookingType.SCHEDULER_RECORD)
						|| (eventPropertyType == BookingType.SERIES_RECORD)) {
					bookedEventCount++;
				}
			}
			if (type == XTVEventNotificationType.UPDATED) {
				log("[xtvEventNotification] Recording updated ");
			}
			if (type == XTVEventNotificationType.CANCELED) {
				log("[xtvEventNotification] Recording CANCELED ");
				cancelEventCount++;
				if (cancelEventCount == bookedEventCount) {
					log("number of event cancelled is equals to event booked");
					performSearchToListRecordBookedEvents(DELETED_SEARCH);
				}
			}
		}

		public void recordNotification(EventLocator eventLocator, int type,
				int reason) {
			log("recordNotification, callback received " + " type = " + type
					+ " reason code = " + reason);
			if (type == RecordNotificationType.RECORD_STARTED) {
				log("record started");
				isRecordingStarted = true;
			}
			if (type == RecordNotificationType.RECORD_STOPED) {
				log("record stopped");
			}
			if (type == RecordNotificationType.RECORD_FAILED) {
				log("record failed");
			}
		}

	}

}
