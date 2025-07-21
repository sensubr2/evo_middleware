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
 * File Name			:	 RecordCurrentSerImmediateWithRBON.java
 * Author				:	 ajayk
 * Date					:	 oct 23, 2015
 * ***************************************************************************
 */
package com.nds.droid.app.testcases.EMD_Series;

import com.nds.core.ObjectNotCreatedException;
import com.nds.core.content.ContentOriginType;
import com.nds.core.epg.system.PVRControlImpl;
import com.nds.core.util.InvalidLocatorException;
import com.nds.droid.app.helper.GSAResultListener;
import com.nds.droid.app.helper.GSASearchHelper;
import com.nds.droid.app.helper.RecordHelper;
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
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.si.service.DVBService;
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.si.service.Service;
import com.nds.epg.si.service.ServiceFilter;
import com.nds.epg.si.service.ServiceLocator;
import com.nds.epg.stream.StreamException;
import com.nds.epg.stream.StreamManager;
import com.nds.epg.system.PVRControl;
import com.nds.epg.system.SystemManager;
import com.nds.epg.system.persistentstore.PersistentStoreException;
import com.nds.epg.xtvsi.*;
import com.nds.epg.xtvsi.rcm.ConflictException;

/**
 * TestDescription:- Record Current series event as series while RB is ON
 * Steps:- Please refer steps written above init,uninit and unint
 * 
 */
public class RecordCurrentSerImmediateWithRBON extends TestCase {

	private GSASearchHelper gsaHelper;
	private SortCriteria sortCriteria;
	private RecNotifyHelper notifyHelper;
	private RecordHelper recordHelper;
	private PVRControl pvrControl;
	private Event broadcastEvent = null;
	private boolean eventNameMatched;

	private boolean nonSeriesEventGot;
	private boolean recordNotificationReceived;
	private boolean isRecordingStarted;
	private boolean eventBookedForRecording;
	private String testcaseName = "RecordCurrentSerImmediateWithRBON ";
	private boolean isSeriesLink;
	private int bookedEventCount = 0;
	private int cancelEventCount = 0;

	private boolean seriesEpisodeGot;
	private boolean eventDeletionRequested;
	private boolean eventDeletedSuccessfully;
	private int seriesId = -1;
	private boolean seriesIDMatched;
	private boolean seriesIDdidnotMatched;
	private int defaultRBDepth;

	/*
	 * Find a sereies event and book for record as series, wait for record
	 * notification and after that make a GSA request to search all the booked
	 * and recorded events then cancel/delete all the episodes
	 */
	public boolean init(String sequenceId, TestCaseParam param) {

		log("init Started ");
		SystemManager sysManager = SystemManager.getInstance();
		pvrControl = new PVRControlImpl();
		try {
			defaultRBDepth = pvrControl.getRBDuration();
			pvrControl.setRBDuration(15 * 60 * 1000, true);
			sysManager.setXTVControl(pvrControl);
			log("rb depth = " + pvrControl.getRBDuration());
			log("rb start time guard = " + pvrControl.getRecordGuardTime(0));
			log("rb end time guard = " + pvrControl.getRecordGuardTime(1));
			recordHelper = new RecordHelper();
			notifyHelper = new RecNotifyHelper();
			recordHelper.registerRecordListener(notifyHelper, notifyHelper);
			log("init:: notifyHelper registered for record listener ");
		} catch (InvalidParameterException e) {
			log("invalid parameter exception occured" + e.getMessage());
			e.printStackTrace();
		} catch (PersistentStoreException e) {
			log("PersistentStore exception occured" + e.getExceptionID());
			e.printStackTrace();
		}
		sortCriteria = new SortCriteria();
		sortCriteria.setOrder(SortCriteria.SORT_ORDER_ASCENDING);
		sortCriteria.setType(SortCriteria.SORT_TYPE_START_TIME);
		gsaHelper = new GSASearchHelper();
		getServiceItemGrid();
		// wait here to fetch the series event and book them as record and
		// record notification should received
		stall(60000);
		return true;
	}

	/*
	 * Make GSA request to search planner(record) events And if any found delete
	 * them
	 */

	public void execute() {
		log(" execute starts ");
		if (isRecordingStarted == true) {
			performSearchToListRecordingEvents();
			// here we are waiting for fetching all the planner events and
			// delete
			// them and again requesting for empty planner
			stall(60000);
		}
		log(" execute ends ");
	}

	/*
	 * validate all the criteria and if matches pass the test case 1. Event
	 * should booked for recording 2.record should start 3. all event should be
	 * series linked 4.all episode should listed(upto one day) 5.all episode
	 * should be deleted successfully
	 */
	public void unInit() {
		log("rb depth = " + pvrControl.getRBDuration());

		log("eventBookedForRecording = " + eventBookedForRecording);
		log("recordNotificationReceived = " + recordNotificationReceived);
		log("isRecordStarted = " + isRecordingStarted);
		log("isSeriesLink = " + isSeriesLink);
		log("nonSeriesEventGot = " + nonSeriesEventGot);
		log("seriesEpisodeGot = " + seriesEpisodeGot);
		log("eventDeletedSuccessfully = " + eventDeletedSuccessfully);
		log("seriesIDdidnotMatched = " + seriesIDdidnotMatched);
		log("seriesIDMatched = " + seriesIDMatched);
		log("eventNameMatched = " + eventNameMatched);

		cleanUp();
		if ((eventBookedForRecording == true)
				&& (recordNotificationReceived == true)
				&& (isRecordingStarted == true) && (isSeriesLink == true)
				&& (nonSeriesEventGot == false) && (seriesEpisodeGot == true)
				&& (eventDeletedSuccessfully == true)
				&& (seriesIDMatched == true)
				&& (seriesIDdidnotMatched == false)
				&& (eventNameMatched == true)) {
			setResult(PASS);
		} else {
			setResult(FAIL);
		}
	}

	private void cleanUp() {
		try {
			pvrControl.setRBDuration(defaultRBDepth, true);
		} catch (InvalidParameterException e1) {
			log("InvalidParameterException occured " + e1.getMessageId());
			e1.printStackTrace();
		}
		if (notifyHelper != null && recordHelper != null) {
			try {
				recordHelper.deRegisterRecordListener(notifyHelper,
						notifyHelper);
				log(" Uninit :: record listener deregistered ");
			} catch (InvalidParameterException e) {
				log("InvalidParameterException occured " + e.getMessageId());
				e.printStackTrace();
			}
		}
		if (gsaHelper != null) {
			gsaHelper = null;
		}
	}

	private void getServiceItemGrid() {
		log("getServiceItemGrid start");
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
			gsFilter.setLocators(configureServiceLocator());
		} catch (InvalidLocatorException e) {
			log("InvalidLocatorException " + e.getMessage());
		}

		gsaHelper.startGSASearch(gsFilter, sortCriteria, new gsaSearchListener(
				0), false);
	}

	private ServiceLocator[] configureServiceLocator() {

		log("configureServiceLocator start");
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
			EPGServiceList epgServiceList = serviceListFactory
					.getEPGServiceList(compositeServiceFilter);

			log("configureServiceLocator" + ", EpgServiceList size = "
					+ epgServiceList.size());
			DVBService service = null;
			for (int index = 0; index < epgServiceList.size(); index++) {
				service = (DVBService) epgServiceList.get(index);
				int channelNUmber = service.getServiceChannelNumber();
				log("service channel NUmber  = " + channelNUmber);
				if ((EMD_SeriesSuite.SECOND_SERIES_SERVICE != 0)
						&& (channelNUmber == EMD_SeriesSuite.SECOND_SERIES_SERVICE)) {
					locator[0] = service.getServiceLocator();
					log("service name  = " + service.getServiceName());
					log("Actual channel NUmber  = "
							+ service.getActualChannelNumber());
					tuneToChannel(service);
					break;
				}
			}
			if (epgServiceList != null) {
				epgServiceList.destroy();
			}
		} catch (InvalidParameterException e) {

			log("configureServiceLocator"
					+ ", IllegalArgumentException is occured !!!!!"
					+ e.getMessageId());

		} catch (ObjectNotCreatedException e) {

			log("configureServiceLocator"
					+ ", ObjectNotCreatedException is occured !!!!!"
					+ e.getMessage());

		} catch (InvalidServiceException e) {

			log("inconfigureServiceLocatorit"
					+ ", InvalidServiceException is occured !!!!!"
					+ e.getMessageId());

		}
		log("configureServiceLocator ends");
		return locator;
	}

	private void tuneToChannel(Service service) {
		log("tuneToChannel called");
		try {
			StreamManager.getInstance().tune(service.getServiceLocator(), true);
			log("tuneToChannel ends");
		} catch (com.nds.epg.appbase.InvalidLocatorException e) {
			e.printStackTrace();
			log("tuneToChannel:: InvalidLocatorException " + e.getMessageId());
		} catch (StreamException e) {
			e.printStackTrace();
			log("tuneToChannel:: Streamexception " + e.getMessageId());
		}
	}

	private class RecNotifyHelper implements RecordListener, XTVEventListener {

		private boolean recordingUpdated;

		public void recordNotification(EventLocator eventLocator, int type,
				int reason) {
			log(" recordNotification callback received " + " type = " + type
					+ " reason code = " + reason);
			recordNotificationReceived = true;

			if (type == RecordNotificationType.RECORD_STARTED) {
				log("record started");
				isRecordingStarted = true;

			}
		}

		public void xtvEventNotification(EventLocator eventLocator, int type,
				int eventPropertyType) {

			log("xtvEventNotification callback received " + " type = " + type
					+ " eventPropertyType = " + eventPropertyType);
			log("recording status Updated = " + recordingUpdated);
			if (type == XTVEventNotificationType.BOOKED) {
				log("[xtvEventNotification] Recording booked ");
				eventBookedForRecording = true;
				bookedEventCount++;
			}
			if (type == XTVEventNotificationType.UPDATED) {
				log("[xtvEventNotification] Recording updated ");
				recordingUpdated = true;
			}
			if (type == XTVEventNotificationType.CANCELED) {
				log("[xtvEventNotification] Recording CANCELED ");
				cancelEventCount++;
				if (cancelEventCount == bookedEventCount) {
					log("number of event cancelled is equals to event booked");
					performSearchToListRecordingEvents();
				}
			}
		}
	}

	private class gsaSearchListener implements GSAResultListener {
		private int SEARCH_TYPE_GRID = 0;
		private int searchType;
		private boolean isEventSeries;

		public gsaSearchListener(int type) {
			this.searchType = type;
		}

		public void onGSACallback(GlobalSearchResultList list) {
			log(" onGSACallback starts ");
			if (searchType == SEARCH_TYPE_GRID) {
				SearchResultGridItem resultItem = null;
				log(" onGSACallback " + list.size());
				if (list.size() > 0) {
					while (list.hasNext()) {
						resultItem = (SearchResultGridItem) list.next();
						if (resultItem != null) {
							SearchResultGridItem gridItem = resultItem;
							// get the service from grid item
							Service s1 = gridItem.getGridItem();
							try {
								log("onGSACallback :: service Name  = "
										+ s1.getServiceName());
								log(" onGSACallback :: service type = "
										+ s1.getServiceType());
							} catch (InvalidServiceException e) {
								log(" onGSACallback :: InvalidServiceException "
										+ e.getMessageId());
							}

							// get the event list in iterator of the service
							ContentIterator contentIterator = gridItem
									.getGridItemContents();
							Event event = (Event) contentIterator.next();
							log(" Event Selected " + event.getEventName());
							if ((event.getEventStartTime()
									+ ((event.getEventDuration()) / 1000) - EPGTime
										.getUTCCurrentTime()) < 20) {
								log("event is going to expire so we are selecting next event as current event");
								event = (Event) contentIterator.next();
							}
							broadcastEvent = event;
							log(" broadcast event name = "
									+ broadcastEvent.getEventName());
							log(" Event Selected " + event.getEventName());
							isEventSeries = event.isSeriesEvent();
							log("isEventSeries = " + isEventSeries);
							if (!event.isSeriesEvent()) {
								nonSeriesEventGot = true;
								log("non series event got so we will not book for record");
							} else {
								bookRecord(event);
							}
							break;
						}
					}
				}
			} else if (eventDeletionRequested == false) {
				// PLANNER GSA SEARCH PROCESSING
				SearchResultItem resultItem = null;
				log(" GlobalSearchResultList " + list.size());
				if (list.size() > 0) {
					XTVEvent event = null;
					while (list.hasNext()) {
						log("event description ====   ");
						resultItem = (SearchResultItem) list.next();
						event = (XTVEvent) resultItem.getContent();
						log("GSAListener ::  Event " + event.getName()
								+ " is Event belongs to Series = "
								+ event.isSeriesEvent()
								+ " is series linked = "
								+ event.isSeriesLinked());
						log("channel number = " + event.getEventChannelNumber());
						log("channel name = " + event.getEventChannelName());
						log("Event duration = " + event.getEventDuration());
						log("category  = " + event.getEventCategory());
						isSeriesLink = event.isSeriesLinked();
						log("series id = " + event.getSeriesId());
						if (seriesId == -1) {
							seriesId = event.getSeriesId();
						}
						if (event.getSeriesId() == seriesId) {
							seriesIDMatched = true;
						} else {
							seriesIDdidnotMatched = true;
						}
						if ((isSeriesLink == true)
								&& (event.isSeriesEvent() == true)) {
							seriesEpisodeGot = true;
						} else {
							nonSeriesEventGot = true;
						}
						log(" postEvent Selected " + event.getName());
						log("event start time = "
								+ EPGTime.getMinute(event.getEventStartTime()));
						if (event.getName().equals(
								broadcastEvent.getEventName())) {
							eventNameMatched = true;
						}
					}
					eventDeletionRequested = true;
					cancelRecord(event);
				}
			} else {
				log(" get planner result size " + list.size()
						+ " and eventDeletionRequested = "
						+ eventDeletionRequested);
				if (list.size() == 0) {
					eventDeletedSuccessfully = true;
				} else {
					log(" event not deleted from planner");
				}
			}
		}

		private void cancelRecord(XTVEvent plannerEvent) {
			log("Enter cancelRecord");
			try {
				if (plannerEvent != null) {
					XTVManager xtvMgr = XTVManager.getInstance();
					xtvMgr.cancelXTVEvent(plannerEvent.getEventLocator(),
							CancelOption.DELETE_ALL_EPISODES);
					log("cancelRecord :: Cancel requested to XTVManager");
				} else {
					log("cancelRecord: Event to cancel is null");
				}
			} catch (InvalidParameterException e) {
				log("InvalidParameterException got and id = "
						+ e.getMessageId());
				e.printStackTrace();
			} catch (BookingException e) {
				log("BookingException got and id = " + e.getMessageId());
				e.printStackTrace();
			}
		}
	}

	private void bookRecord(Event event) {
		try {
			if (event != null) {
				recordHelper.addXTVBooking(event, BookingType.SERIES_RECORD);
				log(" bookRecord ::addXTVBooking successful");
				recordHelper.commit();
				log(" bookRecord ::commit successful");
			} else {
				log("bookRecord :: event selected is null");
			}
		} catch (InvalidParameterException e) {
			log("bookRecord:: InvalidParameter " + e.getMessageId());
		} catch (BookingException e) {
			log("bookRecord :: BookingException " + e.getMessageId());
		} catch (ConflictException e) {
			log("bookRecord::  Conflict Exc " + e.getMessageId());
		}
	}

	private void performSearchToListRecordingEvents() {
		log("performSearchToListRecordingEvents is called");
		int sourceType = SourceType.RECORDED;
		int searchField = SearchFields.TITLE;
		String languageCode = "eng";
		GlobalSearchFilter globalSearchFilter = getGSPlannerFilter(sourceType,
				searchField, languageCode);
		DVRFilter dvrFilters[] = new DVRFilter[1];
		dvrFilters[0] = DVRFilter.getDVRFilter();
		dvrFilters[0]
				.setBookingType(ContentFilterConstants.CONTENT_BOOKING_TYPE_FILTER_SERIES);
		dvrFilters[0]
				.setEventStatus(ContentFilterConstants.EVENT_STATUS_PARTIAL_RECORDING_MASK
						| ContentFilterConstants.EVENT_STATUS_RECORDING_IN_PROGRESS_MASK
						| ContentFilterConstants.EVENT_STATUS_STARTING_RECORDING_MASK
						| ContentFilterConstants.EVENT_STATUS_BOOKED_FOR_RECORDING_MASK);

		globalSearchFilter.setDVRFilters(dvrFilters);
		gsaHelper.startGSASearch(globalSearchFilter, sortCriteria,
				new gsaSearchListener(1), true);
		log("performSearchToListRecordingEvents end");
	}

	public GlobalSearchFilter getGSPlannerFilter(int sourceType,
			int searchField, String languageCode) {
		log("getGSPlannerFilter is called");
		GlobalSearchFilter globalSearchFilter = GlobalSearchFilter
				.getGlobalSearchFilter();
		globalSearchFilter.setSource(sourceType);
		// globalSearchFilter.setSearchField(searchField);
		globalSearchFilter.setMaxResults(20);
		// globalSearchFilter.setSearchLanguage(languageCode);
		globalSearchFilter.setThreshold(100);
		return globalSearchFilter;
	}

	private void log(String msg) {
		TestLog.info(testcaseName + " ::  " + msg);
	}
}
