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
 * File Name			:	 RecordCurrentEpisodeFromSeriesWithRBON.java
 * Author				:	 ajayk
 * Date					:	 Oct 4, 2015
 * ***************************************************************************
 */
package com.nds.droid.app.testcases.EMD.BookRecording;

import com.nds.core.ObjectNotCreatedException;
import com.nds.core.content.ContentOriginType;
import com.nds.core.epg.system.PVRControlImpl;
import com.nds.core.util.InvalidLocatorException;
import com.nds.droid.app.helper.GSAResultListener;
import com.nds.droid.app.helper.GSASearchHelper;
import com.nds.droid.app.helper.RecordHelper;
import com.nds.droid.app.testcases.EMD.EMDSuite;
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
 * TestDescription:- Record current Episode from series when RB is ON Steps:-
 * 1.) Make sure RB is ON 2.) select a current episode from series 3.) Add
 * schedule record 4.) Record start notification should be received 5.) Make GSA
 * request to fetch planner (booked Event) list 6.)There should be only one
 * entry 7) If recorded content is without series linked event and the event
 * belongs to series one then only pass the test case only then pass the test
 * case 8) Delete the recorded event.
 * 
 */
public class RecordCurrentEpisodeFromSeriesWithRBON extends TestCase {

	private GSASearchHelper gsaHelper;
	private SortCriteria sortCriteria;
	private PVRControl pvrControl;
	private RecNotifyHelper recordNotifyHelper;
	private RecordHelper recordHelper;

	private boolean recordNotificationReceived;
	private boolean isRecordStarted;
	private boolean eventBookedForRecording;
	private String testcaseName = "RecordCurrentEpisodeFromSeriesWithRBON ";
	private boolean seriesEpisodeGot;
	private boolean eventDeletionRequested;
	private boolean eventDeleted;
	private boolean eventDeletedSuccessfully;
	private String eventBeforeBooking;
	private String eventAfterBooking;

	/*
	 * select a current episode from series, and book for recording to the
	 * current episode, List recorded content,delete the recorded content
	 */

	public boolean init(String sequenceId, TestCaseParam param) {
		log("init Started ");
		SystemManager sysManager = SystemManager.getInstance();
		pvrControl = new PVRControlImpl();
		try {
			pvrControl.setRBDuration(15 * 60 * 1000, true);
			sysManager.setXTVControl(pvrControl);
			log("rb depth = " + pvrControl.getRBDuration());
			log("rb start time guard = " + pvrControl.getRecordGuardTime(0));
			log("rb end time guard = " + pvrControl.getRecordGuardTime(1));
			recordHelper = new RecordHelper();
			recordNotifyHelper = new RecNotifyHelper();
			recordHelper.registerRecordListener(recordNotifyHelper,
					recordNotifyHelper);
			log("notifyHelper registered for record listener ");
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
		log("init end ");
		stall(120000);
		return true;
	}
/*
 * perform search to list planner event it should be zero.
 * 
 */
	public void execute() {
		log("  execute start ");
		performSearchToListRecordingEvents();
		log("  execute end ");
		stall(10000);
	}
	/*
	 *match all the validation criteria and pass or fail the test case 
	 */

	public void unInit() {
		log("  unInit start ");
		log("rb depth = " + pvrControl.getRBDuration());
		log("eventBookedForRecording = " + eventBookedForRecording);
		log("recordNotificationReceived = " + recordNotificationReceived);
		log("isRecordStarted = " + isRecordStarted);
		log("seriesEpisodeGot = " + seriesEpisodeGot);
		log("eventDeletedSuccessfully = " + eventDeletedSuccessfully);
		log("eventDeleted = " + eventDeleted);
		log("eventAfterBooking = " + eventAfterBooking);
		log("eventBeforeBooking = " + eventBeforeBooking);

		if ((isRecordStarted == true) && (eventBookedForRecording == true)
				&& (seriesEpisodeGot == true) && (eventDeleted == true)
				&& (eventDeletedSuccessfully == true)
				&& (recordNotificationReceived == true)
				&& (eventBeforeBooking == eventAfterBooking)) {
			setResult(PASS);
		} else {
			setResult(FAIL);
		}
		if (recordNotifyHelper != null && recordHelper != null) {
			try {
				recordHelper.deRegisterRecordListener(recordNotifyHelper,
						recordNotifyHelper);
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
				log("Actual channel NUmber  = "
						+ service.getActualChannelNumber());
				log("service name  = " + service.getServiceName());
				if ((EMDSuite.SERIES_SERVICE != 0)
						&& (channelNUmber == EMDSuite.SERIES_SERVICE)) {
					locator[0] = service.getServiceLocator();
					log(service.getServiceName());
					tuneToChannel(service);
					break;
				}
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

			log("configureServiceLocator"
					+ ", InvalidServiceException is occured !!!!!"
					+ e.getMessageId());

		}
		log("configureServiceLocator ends");
		return locator;
	}

	private void tuneToChannel(Service service) {

		try {
			StreamManager.getInstance().tune(service.getServiceLocator(), true);
		} catch (StreamException e) {
			e.printStackTrace();
			log("tuneToChannel:: Streamexception " + e.getMessageId());
		} catch (com.nds.epg.appbase.InvalidLocatorException e) {
			log("tuneToChannel"
					+ ", InvalidLocatorException is occured !!!!! with Id = "
					+ e.getMessageId());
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
				isRecordStarted = true;
				performSearchToListRecordingEvents();
			}
		}

		public void xtvEventNotification(EventLocator eventLocator, int type,
				int eventPropertyType) {

			log(" xtvEventNotification callback received " + " type = " + type
					+ " eventPropertyType = " + eventPropertyType);
			log("recordingUpdated = " + recordingUpdated);
			if (type == XTVEventNotificationType.BOOKED) {
				log("[xtvEventNotification] Recording booked ");
				eventBookedForRecording = true;
			}
			if (type == XTVEventNotificationType.UPDATED) {
				log("[xtvEventNotification] Recording updated ");
				recordingUpdated = true;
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
							eventBeforeBooking = event.getEventName();
							log(" eventBeforeBooking " + eventBeforeBooking);
							isEventSeries = event.isSeriesEvent();
							log("isEventSeries = " + isEventSeries);
							log("event start time = "
									+ EPGTime.getMinute(event
											.getEventStartTime()));
							log("current time = "
									+ EPGTime.getMinute(EPGTime
											.getUTCCurrentTime()));

							if (isEventSeries == true) {
								bookRecord(event);
							} else {
								log("selected event is not from series");
							}

							break;
						}
					}
				}
			} else if (eventDeletionRequested == false) {
				// PLANNER GSA SEARCH PROCESSING
				SearchResultItem resultItem = null;
				log(" get planner result size " + list.size()
						+ " and eventDeletionRequested = "
						+ eventDeletionRequested);
				if (list.size() > 0) {
					while (list.hasNext()) {
						log("event description ====   ");
						resultItem = (SearchResultItem) list.next();
						XTVEvent event = (XTVEvent) resultItem.getContent();
						log("GSAListener ::  Event " + event.getName()
								+ " is Event Series Linked = "
								+ event.isSeriesEvent()
								+ " is series linked = "
								+ event.isSeriesLinked());
						eventAfterBooking = event.getName();
						log(" eventAfterBooking " + eventAfterBooking);
						if ((event.isSeriesLinked() == false)
								&& (event.isSeriesEvent() == true)) {
							seriesEpisodeGot = true;
						}
						eventDeletionRequested = true;
						cancelRecord(event);
					
						log(" postEvent Selected " + event.getName());
						log("event start time = "
								+ EPGTime.getMinute(event.getEventStartTime()));
					}
				}
			} else if (eventDeletionRequested == true) {
				log(" get planner result size " + list.size()
						+ " and eventDeletionRequested = "
						+ eventDeletionRequested);
				if (list.size() == 0) {
					eventDeleted = true;
				} else {
					log(" event not deleted from planner");
				}
			} else {
				log("default call back from on planner request ");
			}
		}

		private void cancelRecord(XTVEvent plannerEvent) {
			log("Enter cancelRecord");
			try {
				if (plannerEvent != null) {
					XTVManager xtvMgr = XTVManager.getInstance();
					xtvMgr.cancelXTVEvent(plannerEvent.getEventLocator(),
							CancelOption.DELETE);
					eventDeletedSuccessfully = true;
					log("cancelRecord :: Cancel requested to XTVManager");
				} else {
					log("cancelRecord: Event to cancel is null");
				}
			} catch (InvalidParameterException e) {
				log("cancelRecord :: InvalidParameterException "
						+ e.getMessageId());
				e.printStackTrace();
			} catch (BookingException e) {
				log("cancelRecord :: BookingException " + e.getMessageId());
				e.printStackTrace();
			}
		}

	}

	private void bookRecord(Event event) {
		try {
			if (event != null) {
				recordHelper.addXTVBooking(event, BookingType.SCHEDULER_RECORD);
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
				.setBookingType(ContentFilterConstants.EVENT_STATUS_BOOKED_FOR_RECORDING_MASK);

		globalSearchFilter.setDVRFilters(dvrFilters);
		gsaHelper.startGSASearch(globalSearchFilter, sortCriteria,
				new gsaSearchListener(1), true);
	}

	public GlobalSearchFilter getGSPlannerFilter(int sourceType,
			int searchField, String languageCode) {

		GlobalSearchFilter globalSearchFilter = GlobalSearchFilter
				.getGlobalSearchFilter();
		globalSearchFilter.setSource(sourceType);
		// globalSearchFilter.setSearchField(searchField);
		globalSearchFilter.setMaxResults(PPMContantFields.MAX_GSA_RESULTS);
		// globalSearchFilter.setSearchLanguage(languageCode);
		globalSearchFilter.setThreshold(PPMContantFields.GSA_THRESHOLD_LIMIT);

		return globalSearchFilter;
	}

	private void log(String msg) {
		TestLog.info(testcaseName + " ::  " + msg);
	}
}
