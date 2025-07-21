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
 * File Name			:	 MergeEpisodeToSeries.java
 * Author				:	 Thiyagrajan
 * Date					:	 Dec 4, 2015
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
import com.nds.epg.stream.StreamManager;
import com.nds.epg.system.PVRControl;
import com.nds.epg.system.SystemManager;
import com.nds.epg.system.persistentstore.PersistentStoreException;
import com.nds.epg.xtvsi.*;
import com.nds.epg.xtvsi.rcm.ConflictException;

/**
 * TestDescription:- Book few episode as schedule record and merge them as
 * series
 * 
 * Steps:- Please refer steps written above init,uninit and unint
 */

public class MergeEpisodeToSeries extends TestCase {

	private GSASearchHelper gsaHelper;
	private PVRControl pvrControl;
	private RecordEventListener recordEventListener;
	private RecordHelper recordHelper;
	private boolean mergeSeriesBooked;
	private int mergedEventId = -1;
	private boolean eventBookedForSeriesRecording = false;

	private String testcaseName = "MergeEpisodeToSeries";
	private static final int REVIEW_BUFFER_DEPTH = 15 * 60 * 1000;
	// private static final int NUMBER_OF_EVENTS_TO_BE_BOOKED = 4;
	private static int SEARCH_TYPE_GRID = 0;
	private static int SEARCH_TYPE_PLANNER = 1;
	private boolean recordStarted;

	private Event seriesEpisode[] = null;
	private int defaultRBDepth;
	private boolean mergeSeriesIdMatched;
	private boolean deletionRequest;
	private boolean eventDeletionSuccess;

	/*
	 * Find a sereies event and book for record as series, wait for record
	 * notification and after that make a GSA request to search all the booked
	 * and recorded events then cancel/delete all the episodes
	 */
	public boolean init(String sequenceId, TestCaseParam param) {
		log("Enter MergeEpisodeToSeries:init");

		try {
			/*
			 * Set review buffer depth to REVIEW_BUFFER_DEPTH(15 min).
			 */
			SystemManager sysManager = SystemManager.getInstance();
			pvrControl = new PVRControlImpl();
			defaultRBDepth = pvrControl.getRBDuration();
			pvrControl.setRBDuration(REVIEW_BUFFER_DEPTH, true);
			sysManager.setXTVControl(pvrControl);

			/*
			 * Register listener for record events.
			 */
			recordHelper = new RecordHelper();
			recordEventListener = new RecordEventListener();
			recordHelper.registerRecordListener(
					(RecordEventListener) recordEventListener,
					(XTVEventListener) recordEventListener);

			gsaHelper = new GSASearchHelper();
			/*
			 * Get service items.
			 */
			searchSeriesServiceGridItems();

			log("Record Listeners Registered");
			log("Review Buffer Depth = " + pvrControl.getRBDuration());
			log("Review Buffer Start Guard Time = "
					+ pvrControl.getRecordGuardTime(0));
			log("Review Buffer End Guard Time = "
					+ pvrControl.getRecordGuardTime(1));
		} catch (InvalidParameterException e) {
			log("InvalidParameterException occured " + e.getMessage());
			e.printStackTrace();
		} catch (PersistentStoreException e) {
			log("PersistentStoreException occured " + e.getMessage());
			e.printStackTrace();
		} catch (Exception e) {
			log("Exception occured " + e.getMessage());
			e.printStackTrace();
		}
		stall(120000);
		log("Exit MergeEpisodeToSeries:init");
		return true;
	}

	/*
	 * Make GSA request to search planner(record) events And if any found delete
	 * them
	 */

	public void execute() {
		log("Enter MergeEpisodeToSeries:execute");
		if (recordStarted == true) {
			performSearchToListRecordingEvents();
			stall(60000);
		}
		log("Exit MergeEpisodeToSeries:execute");

	}

	/*
	 * validate all the criteria and if matches pass the test case 1. Event
	 * should booked for recording 2.record should start 3. all event should be
	 * series linked 4.all episode should listed(upto one day) 5.all episode
	 * should be deleted successfully
	 */
	public void unInit() {
		log("Enter MergeEpisodeToSeries:unInit");

		log("eventBookedForSeriesRecording = " + eventBookedForSeriesRecording);
		log("recordStarted = " + recordStarted);
		log("mergeSeriesBooked = " + mergeSeriesBooked);
		log("mergeSeriesIdMatched = " + mergeSeriesIdMatched);
		log("eventDeletionSuccess = " + eventDeletionSuccess);

		cleanUp();
		if (mergeSeriesBooked && eventBookedForSeriesRecording && recordStarted
				&& eventDeletionSuccess && mergeSeriesIdMatched) {
			setResult(PASS);
		} else {
			setResult(FAIL);
		}
		log("Exit MergeEpisodeToSeries:unInit");
	}

	private void cleanUp() {
		log("Enter MergeEpisodeToSeries:cleanUp");
		log("rb depth = " + pvrControl.getRBDuration());
		try {
			pvrControl.setRBDuration(defaultRBDepth, true);
			log("rb depth is set properly ");
		} catch (InvalidParameterException e1) {
			log("InvalidParameterException got and messageId= "
					+ e1.getMessageId());
			e1.printStackTrace();
		}
		if (recordEventListener != null && recordHelper != null) {
			try {
				recordHelper.deRegisterRecordListener(recordEventListener,
						recordEventListener);
				log(" Uninit :: record listener deregistered ");
			} catch (InvalidParameterException e) {
				log("InvalidParameterException occured " + e.getMessageId());
				e.printStackTrace();
			}
		}
		if (gsaHelper != null) {
			gsaHelper = null;
		}
		log("Exit MergeEpisodeToSeries:cleanUp");
	}

	private void searchSeriesServiceGridItems() {
		log("Enter MergeEpisodeToSeries:searchSeriesServiceGridItems");
		int startEventQueryTime = EPGTime.getUTCCurrentTime();
		int endEventQueryTime = EPGTime.getUTCCurrentTime() + (24 * 60 * 60);

		/*
		 * Create GSA filter.
		 */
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

		/*
		 * Create sort criteria.
		 */

		SortCriteria sortCriteria = new SortCriteria();
		sortCriteria.setOrder(SortCriteria.SORT_ORDER_ASCENDING);
		sortCriteria.setType(SortCriteria.SORT_TYPE_START_TIME);
		/*
		 * Start GSA Search.
		 */
		try {
			ServiceLocator[] serviceLocator = getServiceLocator(EMD_SeriesSuite.SECOND_SERIES_SERVICE);
			StreamManager.getInstance().tune(serviceLocator[0], true);
			gsFilter.setLocators(getServiceLocator(EMD_SeriesSuite.SECOND_SERIES_SERVICE));
			gsaHelper.startGSASearch(gsFilter, sortCriteria,
					new gsaSearchListener(SEARCH_TYPE_GRID), false);
		} catch (InvalidLocatorException e) {
			log(" InvalidLocatorException got and messageId = "
					+ e.getMessageId());
			e.printStackTrace();
		} catch (Exception e) {
			log(" Exception got and message = " + e.getMessage());
		}
		log("Exit MergeEpisodeToSeries:searchSeriesServiceGridItems");
	}

	private ServiceLocator[] getServiceLocator(int channelNumber) {
		log("Enter MergeEpisodeToSeries:getServiceLocator");

		ServiceLocator[] locator = new ServiceLocator[1];
		if (channelNumber > 0) {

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

				log("EpgServiceList size = " + epgServiceList.size());

				DVBService service = null;
				int localChannelNumber = 0;

				for (int index = 0; index < epgServiceList.size(); index++) {

					service = (DVBService) epgServiceList.get(index);
					localChannelNumber = service.getServiceChannelNumber();
					log("Service Number = " + localChannelNumber);
					if (channelNumber == localChannelNumber) {
						locator[0] = service.getServiceLocator();
						log("Found Series Service :" + service.getServiceName());
						break;
					}
				}
				epgServiceList.destroy();
			} catch (InvalidParameterException e) {
				log(" InvalidParameterException got and messageId = "
						+ e.getMessageId());
				e.printStackTrace();
			} catch (ObjectNotCreatedException e) {
				log(" ObjectNotCreatedException got and message = "
						+ e.getMessage());
				e.printStackTrace();
			} catch (InvalidServiceException e) {
				log(" InvalidServiceException got and messageId = "
						+ e.getMessageId());
			}
		}
		log("Exit MergeEpisodeToSeries:getServiceLocator");
		return locator;
	}

	private class RecordEventListener implements RecordListener,
			XTVEventListener {

		public void recordNotification(EventLocator eventLocator, int type,
				int reason) {
			log(" recordNotification callback received " + " type = " + type
					+ " reason code = " + reason);
			if (type == RecordNotificationType.RECORD_STARTED) {
				log("record started");
				recordStarted = true;
			}
		}

		public void xtvEventNotification(EventLocator eventLocator, int type,
				int eventPropertyType) {

			log("Enter MergeEpisodeToSeries:xtvEventNotification");
			log(" xtvEventNotification callback received " + " type = " + type
					+ " eventPropertyType = " + eventPropertyType);

			if (type == XTVEventNotificationType.BOOKED) {
				log("[xtvEventNotification] Recording booked ");

				if (!eventBookedForSeriesRecording) {
					recordHelper.mergeToSeries((XTVEventLocator) eventLocator);
					mergedEventId = ((XTVEventLocator) eventLocator)
							.getXTVEventId();
					eventBookedForSeriesRecording = true;
				}
			}
			if (type == XTVEventNotificationType.UPDATED) {
				log("[xtvEventNotification] Recording updated ");
			}
			if (type == XTVEventNotificationType.CANCELED) {
				log("[xtvEventNotification] Recording CANCELED ");
			}
			log("Exit MergeEpisodeToSeries:xtvEventNotification");
		}
	}

	private class gsaSearchListener implements GSAResultListener {
		private int searchType;

		public gsaSearchListener(int type) {
			this.searchType = type;
		}

		public void onGSACallback(GlobalSearchResultList list) {
			int foundItems = 0;
			boolean isSeriesEvent = false;
			boolean isSeriesLinked = false;
			log("Enter MergeEpisodeToSeries:onGSACallback");
			seriesEpisode = new Event[4];
			try {
				if (searchType == SEARCH_TYPE_GRID) {
					SearchResultGridItem resultItem = null;

					log("Grid Event List, Size = " + list.size());
					if (list.hasNext() && (list.size() > 0)) {
						resultItem = (SearchResultGridItem) list.next();
						if (resultItem != null) {
							// get the service from grid item
							Service s1 = ((SearchResultGridItem) resultItem)
									.getGridItem();

							// get the event list in iterator of the service
							ContentIterator contentIterator = ((SearchResultGridItem) resultItem)
									.getGridItemContents();
							while (contentIterator.hasNext() && foundItems < 4) {
								Event event = (Event) contentIterator.next();
								if ((event.getEventStartTime()
										+ ((event.getEventDuration()) / 1000) - EPGTime
											.getUTCCurrentTime()) < 20) {
									log("event is going to expire so we are selecting next event as current event");
									event = (Event) contentIterator.next();
								}
								isSeriesEvent = event.isSeriesEvent();

								if (isSeriesEvent) {
									seriesEpisode[foundItems] = event;
									bookRecord(seriesEpisode[foundItems],
											BookingType.SCHEDULER_RECORD);
									foundItems++;
								}
								log("isEventSeries = " + isSeriesEvent);
								log("Service Name  = " + s1.getServiceName());
								log("Service type = " + s1.getServiceType());
								log("Selected Event Name : "
										+ event.getEventName());
								log("Start Time = "
										+ EPGTime.getMinute(event
												.getEventStartTime()));
								log("End Time = "
										+ EPGTime.getMinute(EPGTime
												.getUTCCurrentTime()));
							}
							// bookRecord(event);
						}
					}
				} else if ((searchType == SEARCH_TYPE_PLANNER)
						&& (deletionRequest == false)) {
					// PLANNER GSA SEARCH PROCESSING
					SearchResultItem resultItem = null;
					log("Planner Event List, size = " + list.size()
							+ " deletion request  = " + deletionRequest);
					log("Merged Event id : " + mergedEventId);
					if (list.size() > 0) {
						XTVEvent event = null;
						while (list.hasNext()) {
							resultItem = (SearchResultItem) list.next();
							event = (XTVEvent) resultItem.getContent();
							isSeriesLinked = event.isSeriesLinked();
							XTVEventLocator eventLocator = (XTVEventLocator) event
									.getEventLocator();
							if (mergedEventId == eventLocator.getXTVEventId()
									&& isSeriesLinked) {
								mergeSeriesBooked = true;
							} else {
								// this will be true because we are converting
								// only one episode to series and rest of them
								// are as it is
								mergeSeriesIdMatched = true;
							}
							log("GSAListener ::  Event " + event.getName()
									+ " is event belongs to Series = "
									+ event.isSeriesEvent()
									+ " is series linked = " + isSeriesLinked);
							log("Channel Number = "
									+ event.getEventChannelNumber());
							log("Channel Name = " + event.getEventChannelName());
							log("Event Duration = " + event.getEventDuration());
							log("Series Id = " + event.getSeriesId());
							log("Event Name = " + event.getName());
							log("Event duration = "
									+ EPGTime.getMinute(event
											.getEventStartTime()));
							log("Event Locator = " + eventLocator);
							/*
							 * Cancel record.
							 */
							cancelRecord(event, CancelOption.DELETE);
							deletionRequest = true;
						}
					}
					performSearchToListRecordingEvents();
				} else if ((searchType == SEARCH_TYPE_PLANNER)
						&& (deletionRequest == true)) {
					SearchResultItem resultItem = null;
					log("Planner Event List, size = " + list.size());
					if (list.size() == 0) {
						eventDeletionSuccess = true;
					} else {
						XTVEvent event = null;
						while (list.hasNext()) {
							resultItem = (SearchResultItem) list.next();
							event = (XTVEvent) resultItem.getContent();
							cancelRecord(event, CancelOption.DELETE);
						}
					}
				}
			} catch (Exception exp) {
				log(" Exception =" + exp);
			}
			log("Exit MergeEpisodeToSeries:onGSACallback");
		}

		private void cancelRecord(XTVEvent plannerEvent, int option) {
			log("Enter MergeEpisodeToSeries:cancelRecord");
			try {
				if (plannerEvent != null) {
					XTVManager xtvMgr = XTVManager.getInstance();
					log(" cancelRecord ::addXTVBooking successful");
					xtvMgr.cancelXTVEvent(plannerEvent.getEventLocator(),
							option);
					log("Cancel requested to XTVManager");
				} else {
					log("cancelRecord: Event to cancel is null");
				}
			} catch (InvalidParameterException e) {
				log(" InvalidParameterException got and messageId = "
						+ e.getMessageId());
				e.printStackTrace();
			} catch (BookingException e) {
				log(" BookingException got and messageId = " + e.getMessageId());
				e.printStackTrace();
			}
			log("Exit MergeEpisodeToSeries:cancelRecord");
		}
	}

	private void bookRecord(Event event, int bookingType) {
		log("Enter MergeEpisodeToSeries:bookRecord");
		try {
			if (event != null) {
				recordHelper.addXTVBooking(event, bookingType);
				log(" bookRecord ::book successful");
				recordHelper.commit();
				log(" bookRecord ::commit successful");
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
		log("Exit MergeEpisodeToSeries:bookRecord");
	}

	private void performSearchToListRecordingEvents() {
		log("Enter MergeEpisode:performSearchToListRecordingEvents");
		int sourceType = SourceType.RECORDED;
		int searchField = SearchFields.TITLE;
		String languageCode = "eng";
		GlobalSearchFilter globalSearchFilter = getGSPlannerFilter(sourceType,
				searchField, languageCode);
		DVRFilter dvrFilters[] = new DVRFilter[1];
		dvrFilters[0] = DVRFilter.getDVRFilter();
		dvrFilters[0]
				.setBookingType(ContentFilterConstants.CONTENT_BOOKING_TYPE_FILTER_EXPLICIT
						| ContentFilterConstants.CONTENT_BOOKING_TYPE_FILTER_SERIES);
		dvrFilters[0]
				.setEventStatus(ContentFilterConstants.EVENT_STATUS_PARTIAL_RECORDING_MASK
						| ContentFilterConstants.EVENT_STATUS_RECORDING_IN_PROGRESS_MASK
						| ContentFilterConstants.EVENT_STATUS_STARTING_RECORDING_MASK
						| ContentFilterConstants.EVENT_STATUS_BOOKED_FOR_RECORDING_MASK);

		globalSearchFilter.setDVRFilters(dvrFilters);

		SortCriteria sortCriteria = new SortCriteria();
		sortCriteria.setOrder(SortCriteria.SORT_ORDER_ASCENDING);
		sortCriteria.setType(SortCriteria.SORT_TYPE_START_TIME);

		gsaHelper.startGSASearch(globalSearchFilter, sortCriteria,
				new gsaSearchListener(SEARCH_TYPE_PLANNER), true);
		log("Exit MergeEpisode:performSearchToListRecordingEvents ");
	}

	public GlobalSearchFilter getGSPlannerFilter(int sourceType,
			int searchField, String languageCode) {
		log("Enter MergeEpisode:GlobalSearchFilter");
		GlobalSearchFilter globalSearchFilter = GlobalSearchFilter
				.getGlobalSearchFilter();
		globalSearchFilter.setSource(sourceType);
		// globalSearchFilter.setSearchField(searchField);
		globalSearchFilter.setMaxResults(PPMContantFields.MAX_GSA_RESULTS);
		// globalSearchFilter.setSearchLanguage(languageCode);
		globalSearchFilter.setThreshold(PPMContantFields.GSA_THRESHOLD_LIMIT);
		log("Exit MergeEpisode:GlobalSearchFilter");
		return globalSearchFilter;
	}

	private void log(String msg) {
		TestLog.info(testcaseName + " ::  " + msg);
	}
}
