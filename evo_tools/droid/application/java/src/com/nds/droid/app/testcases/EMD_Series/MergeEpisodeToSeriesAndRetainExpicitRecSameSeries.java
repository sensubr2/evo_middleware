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
 * File Name			:	 MergeEpisodeToSeriesAndRetainExpicitRecSameSeries.java
 * Author				:	 Ajayk
 * Date					:	 Dec 3, 2015
 * ***************************************************************************
 */
package com.nds.droid.app.testcases.EMD_Series;

import com.nds.core.ObjectNotCreatedException;
import com.nds.core.content.ContentOriginType;
import com.nds.core.util.InvalidLocatorException;
import com.nds.droid.app.helper.GSAResultListener;
import com.nds.droid.app.helper.GSASearchHelper;
import com.nds.droid.app.helper.RecordHelper;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.EPGTime;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.appbase.Locator;
import com.nds.epg.content.management.ContentIterator;
import com.nds.epg.globalsearch.ContentFilterConstants;
import com.nds.epg.globalsearch.ContentOriginFilter;
import com.nds.epg.globalsearch.DVRFilter;
import com.nds.epg.globalsearch.GlobalSearchFilter;
import com.nds.epg.globalsearch.GlobalSearchResultList;
import com.nds.epg.globalsearch.SearchFields;
import com.nds.epg.globalsearch.SearchFilter;
import com.nds.epg.globalsearch.SearchResultGridItem;
import com.nds.epg.globalsearch.SearchResultItem;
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
import com.nds.epg.xtvsi.XTVCollectionInfo;
import com.nds.epg.xtvsi.XTVEvent;
import com.nds.epg.xtvsi.XTVEventListener;
import com.nds.epg.xtvsi.XTVEventLocator;
import com.nds.epg.xtvsi.XTVEventNotificationType;
import com.nds.epg.xtvsi.XTVManager;
import com.nds.epg.xtvsi.rcm.ConflictException;

/*
 * Test to merge current episode to series and keep future episode(same series) as episode only 
 * Validation: - current episode should converted as series booking while future episode should remain as episode only
 * 
 */

public class MergeEpisodeToSeriesAndRetainExpicitRecSameSeries extends TestCase {
	private String TN = "MergeEpisodeToSeriesAndRetainExpicitRecSameSeries ";

	private RecNotifyHelper recordNotifyer = null;
	private RecordHelper recordHelper = null;
	private SortCriteria sortCriteria = null;
	private GSASearchHelper gsaHelper = null;
	private Event seriesEpisode[] = null;

	private int mergedEventId = -1;
	private boolean recordNotificationReceived;
	private boolean isRecordingStarted;
	private boolean eventBookedForRecording;
	private boolean listNonSeriesRecord;
	private int SEARCH_TYPE_GRID = 0;
	private boolean listSeriesRecord;
	private static int SEARCH_TYPE_PLANNER = 1;
	private boolean mergedSucceessful;
	private boolean nonSeriesEventGot;
	private int eventCount;
	private boolean seriesEpisodeGot;
	private boolean eventNameMatched;
	private boolean eventNameDidnotMatched;
	private int seriesId = -1;
	private boolean seriesIDMatched;
	private boolean seriesIDdidnotMatched;
	private boolean eventDeletionSucceessful;
	private boolean listPlannerEvent;
	private boolean cancelAllEpisode;

	/*
	 * Take 2 events(current and immediate future) from series service. Register
	 * record listener and xtv event listener and book for schedule record for
	 * both of them. After record start notification received for current event
	 * merge that episode to series
	 */
	public boolean init(String sequenceId, TestCaseParam param) {
		log("Enter init ");
		recordHelper = new RecordHelper();
		log("Registering record listener");
		recordNotifyer = new RecNotifyHelper();
		seriesEpisode = new Event[2];
		try {
			recordHelper.registerRecordListener(recordNotifyer, recordNotifyer);
			log("record listener registered successfully");
		} catch (InvalidParameterException e) {
			log("init :: InvalidParameterException occured and id = "
					+ e.getMessageId());
			e.printStackTrace();
		}
		sortCriteria = new SortCriteria();
		sortCriteria.setOrder(SortCriteria.SORT_ORDER_ASCENDING);
		sortCriteria.setType(SortCriteria.SORT_TYPE_START_TIME);
		gsaHelper = new GSASearchHelper();
		getGridEventFromSeriesService();
		stall(120 * 1000);
		return true;
	}

	private void getGridEventFromSeriesService() {
		log("getGridEventFromSeriesService start");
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
			log("getGridEventFromSeriesService InvalidLocatorException "
					+ e.getMessage());
		}

		gsaHelper.startGSASearch(gsFilter, sortCriteria, new gsaSearchListener(
				0), false);
	}

	private Locator[] configureServiceLocator() {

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
				if ((EMD_SeriesSuite.SERIES_SERVICE != 0)
						&& (channelNUmber == EMD_SeriesSuite.SERIES_SERVICE)) {
					locator[0] = service.getServiceLocator();
					log("service name  = " + service.getServiceName());
					log("Actual channel NUmber  = "
							+ service.getActualChannelNumber());
					tuneToChannel(service);
					break;
				}
			}
		} catch (InvalidParameterException e) {

			log("configureServiceLocator"
					+ ", InvalidParameterException is occured !!!!!"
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

	private void tuneToChannel(DVBService service) {
		log("tuneToChannel called");
		try {
			if (service != null) {
				StreamManager.getInstance().tune(service.getServiceLocator());
			}
			// StreamManager.getInstance().tune(service.getServiceLocator(),
			// true);
			log("tuneToChannel ends");
		} catch (com.nds.epg.appbase.InvalidLocatorException e) {
			e.printStackTrace();
			log("tuneToChannel:: InvalidLocatorException " + e.getMessageId());
		} catch (StreamException e) {
			e.printStackTrace();
			log("tuneToChannel:: Streamexception " + e.getMessageId());
		}
	}

	/*
	 * Request and list the episode which was not converted to series. Request
	 * and list all the episode whish was merge to series. validate both the
	 * categories are maintains with their id. delete all the list from the
	 * planner.
	 */

	public void execute() {
		log("ENTER Execute");
		if (isRecordingStarted == true) {
			performSearchToListNonSeriesEvent();
			stall(120 * 1000);
		}
		log("EXIT Execute");
	}

	/*
	 * validate the result,and set pass or fail the test case cleanup all the
	 * registration
	 */
	public void unInit() {
		log("ENTER unInit");
		boolean testCaseStatus = validateResults();
		log("testCaseStatus = " + testCaseStatus);
		cleanUp();
		if (testCaseStatus == true) {
			setResult(PASS);
		} else {
			setResult(FAIL);
		}
		log("EXIT unInit");

	}

	/*
	 * events retrieved from serviese should belongs to series events booked for
	 * recording notification should received event record start notification
	 * should received merging of episode to series should be successfull non
	 * series episode should not be impacted(event name should match) Event
	 * deletion should be successful
	 */

	private boolean validateResults() {
		log("eventBookedForRecording = " + eventBookedForRecording);
		log("recordNotificationReceived = " + recordNotificationReceived);
		log("isRecordStarted = " + isRecordingStarted);
		log("nonSeriesEventGot = " + nonSeriesEventGot);
		log("seriesEpisodeGot = " + seriesEpisodeGot);
		log("mergedSucceessful = " + mergedSucceessful);
		log("seriesIDdidnotMatched = " + seriesIDdidnotMatched);
		log("seriesIDMatched = " + seriesIDMatched);
		log("eventNameDidnotMatched = " + eventNameDidnotMatched);
		log("eventNameMatched = " + eventNameMatched);
		log("eventDeletionSucceessful = " + eventDeletionSucceessful);
		log("cancelAllEpisode = " + cancelAllEpisode);

		if ((eventBookedForRecording == true)
				&& (recordNotificationReceived == true)
				&& (isRecordingStarted == true) && (mergedSucceessful == true)
				&& (nonSeriesEventGot == false)
				&& (seriesIDdidnotMatched == false)
				&& (seriesIDMatched == true)
				&& (eventNameDidnotMatched == false)
				&& (eventNameMatched == true)
				&& (eventDeletionSucceessful == true)
				&& (cancelAllEpisode == true)) {
			return true;
		} else {
			return false;
		}
	}

	private void cleanUp() {
		log("Enter cleanUp");
		if (recordNotifyer != null && recordHelper != null) {
			try {
				log("deleteAllSeriesRecords is called");
				recordHelper.deleteAllSeriesRecords();
				log("deleteAllSeriesRecords is finished");
				recordHelper.deleteAllRecords();
				log("deleteAllRecords is finished");
				recordHelper.deRegisterRecordListener(recordNotifyer,
						recordNotifyer);
				log(" cleanUp :: record listener deregistered ");
			} catch (InvalidParameterException e) {
				log("cleanUp :: InvalidParameterException occured "
						+ e.getMessageId());
				e.printStackTrace();
			} catch (BookingException e) {
				log("cleanUp :: BookingException occured " + e.getMessageId());
				e.printStackTrace();
			}
		}
		if (sortCriteria != null) {
			sortCriteria = null;
		}
		if (gsaHelper != null) {
			gsaHelper = null;
		}
		log("Exit MergeEpisodeToSeries:cleanUp");
	}

	private void bookRecord(Event event, int bookingType) {
		log("ENTER bookRecord");
		try {
			if (event != null) {
				log("bookRecord, addXTVBooking called for event name = "
						+ event.getEventName());
				log("bookRecord current time in min = "
						+ EPGTime.getMinute(EPGTime.getUTCCurrentTime()));
				recordHelper.addXTVBooking(event, bookingType);
				log(" bookRecord ::add successful");
			} else {
				log("bookRecord :: event selected is null");
			}
		} catch (InvalidParameterException e) {
			log("bookRecord:: InvalidParameterException " + e.getMessageId());
		} catch (BookingException e) {
			log("bookRecord :: BookingException " + e.getMessageId());
		} catch (ConflictException e) {
			log("bookRecord::  ConflictException " + e.getMessageId());
		}
		log("Exit bookRecord");
	}

	private void log(String msg) {
		TestLog.info(TN + msg);
	}

	private class gsaSearchListener implements GSAResultListener {
		private int searchType;

		public gsaSearchListener(int type) {
			this.searchType = type;
		}

		public void onGSACallback(GlobalSearchResultList list) {
			log("ENTER onGSACallback ");
			if (searchType == SEARCH_TYPE_GRID) {
				SearchResultGridItem resultItem = null;
				log(" onGSACallback list size = " + list.size());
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
							while (contentIterator.hasNext() && eventCount < 2) {
								Event event = (Event) contentIterator.next();// current
																				// event
								log("event start time = "
										+ EPGTime.getMinute(event
												.getEventStartTime()));
								log("isEventSeries = " + event.isSeriesEvent());
								if (event.isSeriesEvent()) {
									log(" Selected event Name = "
											+ event.getEventName());
									seriesEpisode[eventCount] = event;
									eventCount++;
									// for the same series event we are skipping
									// one
									event = (Event) contentIterator.next();
								} else {
									nonSeriesEventGot = true;
								}
							}
							for (int index = eventCount; index > 0;) {
								index--;
								bookRecord(seriesEpisode[index],
										BookingType.SCHEDULER_RECORD);

							}
						}
					}
				}
			} else if ((searchType == SEARCH_TYPE_PLANNER)
					&& (listNonSeriesRecord == true)
					&& (listSeriesRecord == false)
					&& (listPlannerEvent == false)) {
				log("listNonSeriesRecord = " + listNonSeriesRecord);
				log("listSeriesRecord = " + listSeriesRecord);
				SearchResultItem resultItem = null;
				log("search list size = " + list.size());
				if (list.size() > 0) {
					XTVEvent event = null;
					while (list.hasNext()) {
						log("event description ====   ");
						resultItem = (SearchResultItem) list.next();
						event = (XTVEvent) resultItem.getContent();
						log("GSAListener ::  Event name = " + event.getName()
								+ " is Event Series Linked = "
								+ event.isSeriesEvent()
								+ " is series linked = "
								+ event.isSeriesLinked());
						if (seriesEpisode[1] != null) {
							log("expected event name  = "
									+ seriesEpisode[1].getEventName());

							if (seriesEpisode[1].getEventName().equals(
									event.getName())) {
								eventNameMatched = true;
							} else {
								eventNameDidnotMatched = true;
							}
						}

						log("eventNameMatched = " + eventNameMatched);
						log("eventNameDidnotMatched = "
								+ eventNameDidnotMatched);
						if ((event.isSeriesLinked() == false)
								&& (event.isSeriesEvent() == true)) {
							seriesEpisodeGot = true;
						}
						log("request to cancel the event");
						cancelRecord(event);
					}

				}
			} else if ((searchType == SEARCH_TYPE_PLANNER)
					&& (listNonSeriesRecord == true)
					&& (listSeriesRecord == true)
					&& (listPlannerEvent == false)) {
				log("listNonSeriesRecord = " + listNonSeriesRecord);
				log("listSeriesRecord = " + listSeriesRecord);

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
						log("series id = " + event.getSeriesId());
						if (seriesId == -1) {
							seriesId = event.getSeriesId();
						}
						if (event.getSeriesId() == seriesId) {
							seriesIDMatched = true;
						} else {
							seriesIDdidnotMatched = true;
						}
						if ((event.isSeriesLinked() == true)
								&& (event.isSeriesEvent() == true)) {
							seriesEpisodeGot = true;
						}
						if (mergedEventId == ((XTVEventLocator) event
								.getEventLocator()).getXTVEventId()) {
							mergedSucceessful = true;
						}
						log(" postEvent Selected " + event.getName());
						log("event start time = "
								+ EPGTime.getMinute(event.getEventStartTime()));

					}
					log("request to cancel the event");
					cancelAllEpisode(event);

				}
			} else if (listPlannerEvent == true) {
				log("listNonSeriesRecord = " + listNonSeriesRecord);
				log("listSeriesRecord = " + listSeriesRecord);
				if (list.size() > 0) {
					XTVEvent event = null;
					SearchResultItem resultItem = null;
					while (list.hasNext()) {
						log("event description ====   ");
						resultItem = (SearchResultItem) list.next();
						event = (XTVEvent) resultItem.getContent();
						cancelRecord(event);
					}
				} else {
					log("all events deleted succeessfully");
					eventDeletionSucceessful = true;
				}
			}
		}

		private void cancelAllEpisode(XTVEvent plannerEvent) {
			log("ENTER cancelAllEpisode");
			if (plannerEvent != null) {
			try {
					XTVCollectionInfo xtvCollectionInfo = XTVManager
							.getInstance().getXTVCollectionInfo(
									plannerEvent.getEventLocator());
					xtvCollectionInfo.delete(CancelOption.DELETE_ALL_EPISODES);
					cancelAllEpisode = true;
					log("cancelAllEpisode :: Cancel requested to XTVManager");
					performSearchToListPlannerEvent();
				} catch (BookingException e) {
					log("cancelAllEpisode :: BookingException occured "
							+ e.getMessageId());
					e.printStackTrace();
				}			
				} else {
					log("cancelAllEpisode: plannerEvent to cancel is null");
				}
			log("EXIT cancelAllEpisode");
		}

		private void cancelRecord(XTVEvent plannerEvent) {
			log("ENTER cancelRecord");
				if (plannerEvent != null) {
				recordHelper.cancelXTVEvent(plannerEvent, CancelOption.DELETE);
					log("cancelRecord :: Cancel requested to XTVManager");
				performSearchToListSeriesEvent();
				} else {
					log("cancelRecord: plannerEvent to cancel is null");
				}
			log("EXIT cancelRecord");
		}
	}

	private void performSearchToListNonSeriesEvent() {
		log("Enter performSearchToListNonSeriesEvent");
		listNonSeriesRecord = true;
		int sourceType = SourceType.RECORDED;
		int searchField = SearchFields.TITLE;
		String languageCode = "eng";
		GlobalSearchFilter globalSearchFilter = getGSPlannerFilter(sourceType,
				searchField, languageCode);
		DVRFilter dvrFilters[] = new DVRFilter[1];
		dvrFilters[0] = DVRFilter.getDVRFilter();
		dvrFilters[0]
				.setBookingType(ContentFilterConstants.CONTENT_BOOKING_TYPE_FILTER_EXPLICIT);
		dvrFilters[0]
				.setEventStatus(ContentFilterConstants.EVENT_STATUS_PARTIAL_RECORDING_MASK
						| ContentFilterConstants.EVENT_STATUS_RECORDING_IN_PROGRESS_MASK
						| ContentFilterConstants.EVENT_STATUS_STARTING_RECORDING_MASK
						| ContentFilterConstants.EVENT_STATUS_BOOKED_FOR_RECORDING_MASK);

		globalSearchFilter.setDVRFilters(dvrFilters);
		gsaHelper.startGSASearch(globalSearchFilter, sortCriteria,
				new gsaSearchListener(SEARCH_TYPE_PLANNER), true);
		log("Exit performSearchToListNonSeriesEvent");
	}

	private void performSearchToListPlannerEvent() {
		log("Enter performSearchToListPlannerEvent");
		listPlannerEvent = true;
		int sourceType = SourceType.RECORDED;
		int searchField = SearchFields.TITLE;
		String languageCode = "eng";
		GlobalSearchFilter globalSearchFilter = getGSPlannerFilter(sourceType,
				searchField, languageCode);
		DVRFilter dvrFilters[] = new DVRFilter[1];
		dvrFilters[0] = DVRFilter.getDVRFilter();
		dvrFilters[0]
				.setBookingType(ContentFilterConstants.CONTENT_BOOKING_TYPE_FILTER_SERIES
						| ContentFilterConstants.CONTENT_BOOKING_TYPE_FILTER_EXPLICIT);
		dvrFilters[0]
				.setEventStatus(ContentFilterConstants.EVENT_STATUS_PARTIAL_RECORDING_MASK
						| ContentFilterConstants.EVENT_STATUS_RECORDING_IN_PROGRESS_MASK
						| ContentFilterConstants.EVENT_STATUS_STARTING_RECORDING_MASK
						| ContentFilterConstants.EVENT_STATUS_BOOKED_FOR_RECORDING_MASK);

		globalSearchFilter.setDVRFilters(dvrFilters);
		gsaHelper.startGSASearch(globalSearchFilter, sortCriteria,
				new gsaSearchListener(SEARCH_TYPE_PLANNER), true);
		log("Exit performSearchToListPlannerEvent");
	}

	private void performSearchToListSeriesEvent() {
		log("Enter performSearchToListSeriesEvent");
		listSeriesRecord = true;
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
				new gsaSearchListener(SEARCH_TYPE_PLANNER), true);
		log("Exit performSearchToListSeriesEvent");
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

	private class RecNotifyHelper implements RecordListener, XTVEventListener {

		public void recordNotification(EventLocator eventLocator, int type,
				int reason) {
			log(" recordNotification callback received " + " type = " + type
					+ " reason code = " + reason);
			recordNotificationReceived = true;
			if (type == RecordNotificationType.RECORD_STARTED) {
				log("recordNotification , record started");
				isRecordingStarted = true;
				recordHelper.mergeToSeries((XTVEventLocator) eventLocator);
				mergedEventId = ((XTVEventLocator) eventLocator)
						.getXTVEventId();
				log("recordNotification , mergedEventId = " + mergedEventId);
			}
		}

		public void xtvEventNotification(EventLocator eventLocator, int type,
				int eventPropertyType) {
			log("xtvEventNotification callback received " + " type = " + type
					+ " eventPropertyType = " + eventPropertyType);
			if (type == XTVEventNotificationType.BOOKED) {
				log("[xtvEventNotification] Recording booked ");
				eventBookedForRecording = true;
			}
			if (type == XTVEventNotificationType.UPDATED) {
				log("[xtvEventNotification] Recording updated ");
			}
			if (type == XTVEventNotificationType.CANCELED) {
				log("[xtvEventNotification] Recording CANCELED ");
			}
		}
	}
}
