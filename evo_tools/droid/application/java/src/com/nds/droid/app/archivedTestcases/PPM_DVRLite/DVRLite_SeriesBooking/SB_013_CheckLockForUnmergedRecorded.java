/*****************************************************************************
 *  Copyright (c) 2013  : Cisco Video Technologies India Pvt Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested inCisco Video Technologies India 
 *  Pvt Ltd. without whose prior written permission its contents must not be 
 *  published,adapted or reproduced in any form or disclosed or issued to any 
 *  third party.
 *****************************************************************************
 *
 * 	 Project Name   	:	 PPM         
 * 	 Task/Module Name 	:	 Personal  Planner Management
 * 	 File Name			:	 SB_001_BookSeriesEvent           
 * 	 Author				:	 silambarasanm                  
 * 	 Date				:	 Sept 6,2013     
 *****************************************************************************
 */
package com.nds.droid.app.testcases.PPM_DVRLite.DVRLite_SeriesBooking;

import java.util.Hashtable;

import com.nds.core.content.Content;
import com.nds.droid.app.testcases.PPM.PPMHelper.PPMContantFields;
import com.nds.droid.app.testcases.PPM.PPMHelper.PPMHelper1;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.Locator;
import com.nds.epg.globalsearch.ContentFilterConstants;
import com.nds.epg.globalsearch.DVRFilter;
import com.nds.epg.globalsearch.GlobalSearchException;
import com.nds.epg.globalsearch.GlobalSearchFilter;
import com.nds.epg.globalsearch.GlobalSearchListener;
import com.nds.epg.globalsearch.GlobalSearchManager;
import com.nds.epg.globalsearch.GlobalSearchProvider;
import com.nds.epg.globalsearch.GlobalSearchResultList;
import com.nds.epg.globalsearch.RetrievalDirection;
import com.nds.epg.globalsearch.SearchFilter;
import com.nds.epg.globalsearch.SearchResultItem;
import com.nds.epg.globalsearch.SearchStatus;
import com.nds.epg.globalsearch.SortCriteria;
import com.nds.epg.globalsearch.SourceType;
import com.nds.epg.ppm.PlannerEvent;
import com.nds.epg.ppm.PlannerEventListener;
import com.nds.epg.ppm.PlannerException;
import com.nds.epg.ppm.PlannerParam;
import com.nds.epg.ppm.PlannerParam.BookingCancellationType;
import com.nds.epg.ppm.PlannerParam.BookingStrategy;
import com.nds.epg.ppm.PlannerParam.BookingType;
import com.nds.epg.ppm.PlannerParam.BookingUpdateType;
import com.nds.epg.ppm.PlannerRecordEvent;
import com.nds.epg.ppm.PlannerRequest;
import com.nds.epg.ppm.PlannerRequestInfo;
import com.nds.epg.ppm.PlannerRequestListener;
import com.nds.epg.ppm.PlannerRequestParamType;
import com.nds.epg.ppm.PlannerRequestStatus;
import com.nds.epg.ppm.PlannerRequestType;
import com.nds.epg.ppm.PlannerResponseEvent;
import com.nds.epg.ppm.PlannerUpdateEvent;
import com.nds.epg.si.event.DVBEvent;
import com.nds.epg.si.event.Event;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.si.event.GroupContent;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.DiskEvent;
import com.nds.epg.xtvsi.DiskStoreType;
import com.nds.epg.xtvsi.XTVEventLocator;

/**
 * Book a single current event of a series for record. Book next event of the
 * same series with series record. Lock the series event. The recorded single
 * event shouldn't be locked
 */

public class SB_013_CheckLockForUnmergedRecorded extends TestCase implements
		PlannerRequestListener, PlannerEventListener, GlobalSearchListener {
	private String mainClassName = "SB_013_CheckLockForUnmergedRecorded ";
	private PPMHelper1 pPMHelper1;
	private PlannerRequest plannerRequest;
	private Hashtable reqTable;
	private PlannerRequestInfo plannerRequestInfo;
	private EventLocator dvbEventLocator;
	private boolean bookingSucess;
	private String languageCode;
	private int searchField;
	private int sourceType;
	private GlobalSearchFilter globalSearchFilter;
	private GlobalSearchProvider globalSearchProvider;
	private GlobalSearchResultList gsResult;
	private boolean retrieveStatus;
	private SearchResultItem gsResultsOne;
	private int sourceOfResults;

	private boolean lockSeriesSent;
	private boolean lockOptionSet;
	private Locator groupLocator;
	private boolean gotGroupLocator;
	private EventLocator currentEventLocator;
	private EventLocator nextEventLocator;
	private boolean updateToSeriesSent;
	private boolean searchforLock;
	private boolean currentEventBooked;
	private boolean lockOptionSent;
	private Locator xtvLocator;

	/**
	 * Init(): Get the service for booking and tune to it
	 * */
	public boolean init(String sequenceId, TestCaseParam param) {

		TestLog.info(mainClassName + " init() entry");
		boolean status = false;

		// Do a GSA search for BROADCAST with series booking type.
		// Here you will get the result with set of series events and
		// group locator as well.

		sourceType = SourceType.BROADCAST;
		searchField = 1;
		languageCode = "eng";

		globalSearchFilter = pPMHelper1.getGSFilter(sourceType, searchField,
				languageCode);

		/**
		 * DVR Filter to get Record in progress event
		 * */
		DVRFilter dvrFilters[] = new DVRFilter[1];
		dvrFilters[0] = DVRFilter.getDVRFilter();
		dvrFilters[0]
				.setBookingType(ContentFilterConstants.CONTENT_BOOKING_TYPE_FILTER_SERIES);
		dvrFilters[0]
				.setEventStatus(ContentFilterConstants.EVENT_STATUS_BOOKED_FOR_RECORDING_MASK);

		globalSearchFilter.setDVRFilters(dvrFilters);
		globalSearchFilter.setGroupType(GroupContent.GROUP_TYPE_ACTIVE_SERIES);
		globalSearchFilter
				.setResultElementType(SearchFilter.RESULT_ELEMENT_TYPE_GROUP);
		globalSearchFilter.setChannelNumber(GlobalSearchFilter.LOGICAL,
				PPMContantFields.SERVICE_NUMBER_109);

		SortCriteria sortCriteria = new SortCriteria();
		sortCriteria.setOrder(SortCriteria.SORT_TYPE_START_TIME);
		GlobalSearchManager gsManger = GlobalSearchManager.getInstance();
		globalSearchProvider = gsManger.getGlobalSearchProvider(
				globalSearchFilter, sortCriteria, this);
		if (globalSearchProvider != null)
			return false;
		try {
			TestLog.info("Start Search");
			globalSearchProvider.startSearch();
			status = false;
			TestLog.info(mainClassName
					+ " execute() start search : wait for notification");
			stall(PPMContantFields.GSA_WIATING_TIME);
		} catch (GlobalSearchException e) {
			TestLog.info(mainClassName
					+ " execute() GlobalSearchException while starting search "
					+ e.getMessageId());
			e.printStackTrace();
		} catch (Exception E) {

			TestLog.info(mainClassName
					+ " execute()Exception while starting search "
					+ E.getMessage());

		}

		return status;

	}

	/**
	 * execute():GSA search for booked series event
	 * 
	 * */
	public void execute() {
		TestLog.info(mainClassName + " execute() entry ");

		if (updateToSeriesSent) {
			sourceType = SourceType.RECORDED;
			searchField = 1;
			languageCode = "eng";

			globalSearchFilter = pPMHelper1.getGSFilter(sourceType,
					searchField, languageCode);
			/**
			 * DVR Filter to get Record in progress event
			 * */
			DVRFilter dvrFilters[] = new DVRFilter[1];
			dvrFilters[0] = DVRFilter.getDVRFilter();
			dvrFilters[0]
					.setBookingType(ContentFilterConstants.CONTENT_BOOKING_TYPE_FILTER_EXPLICIT);
			dvrFilters[0]
					.setEventStatus(ContentFilterConstants.EVENT_STATUS_RECORDED_MASK);

			globalSearchFilter.setDVRFilters(dvrFilters);

			globalSearchProvider = pPMHelper1.getGSProvider(globalSearchFilter,
					this);
			try {
				TestLog.info("Start Search");
				globalSearchProvider.startSearch();
				searchforLock = true;
				TestLog.info(mainClassName
						+ " onPlannerResponse() start search : wait for notification");
				stall(PPMContantFields.GSA_WIATING_TIME);
			} catch (GlobalSearchException e) {
				TestLog.info(mainClassName
						+ " onPlannerResponse() GlobalSearchException while starting search "
						+ e.getMessageId());
				e.printStackTrace();
			} catch (Exception E) {

				TestLog.info(mainClassName
						+ " onPlannerResponse()Exception while starting search "
						+ E.getMessage());
			}
		} else {

			TestLog.info(mainClassName
					+ " Update to series not sent. Exiting Execute()");
		}

	}

	/**
	 * uninit: Clean-up and de-register all the listeners
	 * */

	public void unInit() {
		TestLog.info(mainClassName + " unInit() Entry");
		TestLog.info(mainClassName + " unInit() bookingSucess " + bookingSucess);
		TestLog.info(mainClassName + " unInit() lockSeriesSent "
				+ lockSeriesSent);
		TestLog.info(mainClassName + " unInit() lockOptionSet " + lockOptionSet);
		TestLog.info(mainClassName + " unInit() gotGroupLocator "
				+ gotGroupLocator);
		TestLog.info(mainClassName + " unInit() groupLocator " + groupLocator);
		TestLog.info(mainClassName + " unInit() updateToSeriesSent "
				+ updateToSeriesSent);
		TestLog.info(mainClassName + " unInit() lockSeriesSent "
				+ lockSeriesSent);
		TestLog.info(mainClassName + " unInit() searchforLock " + searchforLock);
		TestLog.info(mainClassName + " unInit() currentEventBooked "
				+ currentEventBooked);

		boolean status = false;
		if (pPMHelper1 != null)
			status = pPMHelper1.destroyInstances(this);
		TestLog.info(mainClassName + " unInit() status " + status);
		try {
			if (globalSearchProvider != null)
				globalSearchProvider.dispose();
		} catch (GlobalSearchException e) {
			TestLog.info(mainClassName + " unInit() GlobalSearchException");
		}
		if (lockOptionSet) {
			TestLog.info(mainClassName + " unInit() Test case PASS");
			setResult(PASS);
		} else {
			TestLog.info(mainClassName + " unInit() Test case FAIL");
			setResult(FAIL);
		}

		plannerRequestInfo = null;
		reqTable = null;
		pPMHelper1 = null;
		System.gc();
		TestLog.info(mainClassName + " unInit() Exit");
	}

	/**
	 * Call-back method that notifies application with the planner request
	 * status.
	 * 
	 * @param responseEvent
	 *            response event object i.e. {@link PlannerResponseEvent}
	 * 
	 *            On receiving the call-back, application need to get the status
	 *            object via {@link PlannerResponseEvent#getRequestStatus()}. <br>
	 *            If the request status returned by
	 *            {@link PlannerResponseEvent#getRequestStatus()} method is
	 *            {@link PlannerRequestStatus#SUCCESS}, it indicate the request
	 *            sent previously for the planner operation is completed and the
	 *            expected out data is available. <br>
	 * @see PlannerResponseEvent
	 * 
	 * 
	 */
	public void onPlannerResponse(PlannerResponseEvent event) {

		TestLog.info(mainClassName
				+ " onPlannerResponse() planner response Event "
				+ event.getRequestStatus());

		TestLog.info(mainClassName
				+ " onPlannerResponse() planner request Type "
				+ event.getPlannerRequest().getRequestInfo().getRequestType());
		if (event.getRequestStatus() == PlannerRequestStatus.SUCCESS
				&& ((event.getPlannerRequest()).getRequestInfo()
						.getRequestType()) == PlannerRequestType.BOOK) {
			TestLog.info(mainClassName
					+ "onPlannerResponse Booking is sucess :  ");
			bookingSucess = true;

		} else if (event.getRequestStatus() == PlannerRequestStatus.SUCCESS
				&& ((event.getPlannerRequest()).getRequestInfo()
						.getRequestType()) == PlannerRequestType.CANCEL_BOOKING) {

			TestLog.info(mainClassName
					+ "onPlannerResponse deleteing an event is sucess ");

		} else if (event.getRequestStatus() == PlannerRequestStatus.SUCCESS
				&& ((event.getPlannerRequest()).getRequestInfo()
						.getRequestType()) == PlannerRequestType.UPDATE) {

			TestLog.info(mainClassName
					+ "onPlannerResponse update an event is sucess ");

		} else {
			TestLog.info(mainClassName
					+ "onPlannerResponse Booking is fail : Test cases fail");

		}

		boolean isDestroyed = pPMHelper1.destroyPlannerRequest(event
				.getPlannerRequest());
		TestLog.info(mainClassName
				+ "onPlannerResponse() is planner request destroyed "
				+ isDestroyed);
	}

	public void onPlannerEvent(PlannerEvent event) {
		TestLog.debug("[onPlannerEvent] getBookingType "
				+ ((PlannerUpdateEvent) event).getBookingType());
		TestLog.debug("[onPlannerEvent]getEventType  "
				+ ((PlannerUpdateEvent) event).getEventType());

		if (event instanceof PlannerRecordEvent) {
			TestLog.debug("[onPlannerEvent] PlannerRecordEvent ");
			try {
				if (currentEventLocator.compareLocator(((XTVEventLocator) event
						.getLocator()).getEventLocator())) {

					if (((PlannerRecordEvent) event).getNotificationType() == PlannerRecordEvent.PLANNER_RECORD_NOTIFICATION_TYPE_RECORD_STARTED) {
						TestLog.debug("[onPlannerEvent] PlannerRecordEvent PLANNER_RECORD_NOTIFICATION_TYPE_RECORD_STARTED");
						reqTable.clear();

						reqTable.put(new Integer(
								PlannerRequestParamType.LOCATOR), event
								.getLocator());
						// set the target type
						reqTable.put(new Integer(
								PlannerRequestParamType.TARGET_TYPE),
								new Integer(PlannerParam.TargetType.LOCAL_PVR));

						// set the booking type
						reqTable.put(new Integer(
								PlannerRequestParamType.CANCELLATION_TYPE),
								new Integer(BookingCancellationType.STOP_ITEM));

						// get planner request info from helper class
						plannerRequestInfo = pPMHelper1.getPlannerRequestInfo(
								PlannerRequestType.CANCEL_BOOKING, reqTable);

						// get planner request from helper class
						plannerRequest = pPMHelper1.getPlannerRequestInstance(
								this, plannerRequestInfo);
						try {
							plannerRequest.send();
						} catch (PlannerException e) {
							TestLog.debug("[onPlannerEvent]PlannerException  "
									+ e.getMessageId());
						}
						stall(PPMContantFields.WAIT_TIME_FOR_EVENT_BOOK);

						TestLog.debug(" RECORD STARTED FOR OTHER EVENT. MAY BE NEXT EVENT BECAME CURRENT");

					} else if (((PlannerRecordEvent) event)
							.getNotificationType() == PlannerRecordEvent.PLANNER_RECORD_NOTIFICATION_TYPE_RECORD_STOPPED) {
						TestLog.debug("[onPlannerEvent] PlannerRecordEvent PLANNER_RECORD_NOTIFICATION_TYPE_RECORD_STOPPED");

						// Book the second event for record
						reqTable = new Hashtable();
						if (dvbEventLocator != null)
							reqTable.put(
									new Integer(
											PlannerRequestParamType.DVB_EVENT_INFORMATION),
									(DVBEvent) event);
						reqTable.put(new Integer(
								PlannerRequestParamType.LOCATOR),
								nextEventLocator);
						reqTable.put(new Integer(
								PlannerRequestParamType.TARGET_TYPE),
								new Integer(PlannerParam.TargetType.LOCAL_PVR));
						reqTable.put(new Integer(
								PlannerRequestParamType.BOOKING_STRATEGY),
								new Integer(BookingStrategy.SCHEDULE));
						reqTable.put(new Integer(
								PlannerRequestParamType.BOOKING_TYPE),
								new Integer(BookingType.RECORD));
						plannerRequestInfo = pPMHelper1.getPlannerRequestInfo(
								PlannerRequestType.BOOK, reqTable);
						plannerRequest = pPMHelper1.getPlannerRequestInstance(
								this, plannerRequestInfo);

						// send planner request
						try {
							plannerRequest.send();
							TestLog.info("Sent planner request. Wait for event to book");
							stall(PPMContantFields.WAIT_TIME_FOR_EVENT_BOOK);
						} catch (PlannerException e) {
							TestLog.info(mainClassName
									+ " execute() PlannerException while sending request  "
									+ e.getMessageId());
						}

					}
				}

				else {

					TestLog.debug(" PlannerRecordEvent notification NOT for current event");
				}
			} catch (InvalidLocatorException e) {
				TestLog.debug(" PlannerRecordEvent Compare locator InvalidLocatorException"
						+ e.getMessageId());
			}
		}
		if (event instanceof PlannerUpdateEvent) {
			TestLog.debug("[onPlannerEvent] PlannerUpdateEvent ");
			if (((PlannerUpdateEvent) event).getEventType() == PlannerUpdateEvent.PLANNER_UPDATE_EVENT_TYPE_UPDATED) {
				TestLog.debug("[onPlannerEvent] PlannerUpdateEvent PLANNER_UPDATE_EVENT_TYPE_UPDATED ");
				xtvLocator = event.getLocator();
				try {
					if (nextEventLocator
							.compareLocator(((XTVEventLocator) event
									.getLocator()).getEventLocator())) {
						if (!lockOptionSent) {

							reqTable.clear();
							reqTable.put(new Integer(
									PlannerRequestParamType.LOCATOR), event
									.getLocator());
							reqTable.put(new Integer(
									PlannerRequestParamType.TARGET_TYPE),
									new Integer(
											PlannerParam.TargetType.LOCAL_PVR));
							reqTable.put(new Integer(
									PlannerRequestParamType.LOCK_OPTION),
									new Boolean(true));
							plannerRequestInfo = pPMHelper1
									.getPlannerRequestInfo(
											PlannerRequestType.UPDATE, reqTable);
							plannerRequest = pPMHelper1
									.getPlannerRequestInstance(this,
											plannerRequestInfo);
							try {
								plannerRequest.send();
								lockOptionSent = true;
							} catch (PlannerException e) {
								TestLog.debug("[onPlannerEvent]PlannerException  "
										+ e.getMessageId());
							}
							stall(PPMContantFields.WAIT_TIME_FOR_EVENT_BOOK);

						} else if (!updateToSeriesSent) {

							reqTable = new Hashtable();
							if (dvbEventLocator != null)
								// set the Locator
								reqTable.put(new Integer(
										PlannerRequestParamType.LOCATOR), event
										.getLocator());

							// set the target type
							reqTable.put(new Integer(
									PlannerRequestParamType.TARGET_TYPE),
									new Integer(
											PlannerParam.TargetType.LOCAL_PVR));

							reqTable.put(new Integer(
									PlannerRequestParamType.BOOKING_STRATEGY),
									new Integer(BookingStrategy.SCHEDULE));

							// set the booking type
							reqTable.put(
									new Integer(
											PlannerRequestParamType.BOOKING_UPDATE_TYPE),
									new Integer(
											BookingUpdateType.UPDATE_RECORD_TO_SERIES));

							// get planner request info from helper class
							plannerRequestInfo = pPMHelper1
									.getPlannerRequestInfo(
											PlannerRequestType.UPDATE, reqTable);

							// get planner request from helper class
							plannerRequest = pPMHelper1
									.getPlannerRequestInstance(this,
											plannerRequestInfo);

							try {

								// send planner request
								plannerRequest.send();
								updateToSeriesSent = true;
								TestLog.info("Sent planner request. Wait for event to book");
								stall(PPMContantFields.WAIT_TIME_FOR_EVENT_BOOK);
							} catch (PlannerException e) {
								TestLog.info(mainClassName
										+ " execute() PlannerException while sending request  "
										+ e.getMessageId());
							}

						}
					} else {

						TestLog.debug(" PLANNER_UPDATE_EVENT_TYPE_UPDATED notification is NOT for next event. may be it is for current event");

					}
				} catch (InvalidLocatorException e1) {
					TestLog.debug(" Compare locator PlannerUpdateEvent InvalidLocatorException"
							+ e1.getMessageId());
				}

			}
		}

	}

	public void onGlobalSearchClose(GlobalSearchProvider globalSearchProvider,
			int status) {
		PPMHelper1.printGlobalSearchStatus(status, "onGlobalSearchClose");
		TestLog.info(mainClassName + " " + "onGlobalSearchClose ");

	}

	public void onGlobalSearchError(GlobalSearchProvider globalSearchProvider,
			int status) {
		PPMHelper1.printGlobalSearchStatus(status, "onGlobalSearchError");
		TestLog.info(mainClassName + " " + "onGlobalSearchError ");
	}

	public void onGlobalSearchExpand(GlobalSearchProvider globalSearchProvider,
			int status) {
		PPMHelper1.printGlobalSearchStatus(status, "onGlobalSearchExpand");
		TestLog.info(mainClassName + " " + "onGlobalSearchExpand ");
	}

	public void onGlobalSearchRetrieval(
			GlobalSearchProvider globalSearchProvider, int status) {
		PPMHelper1.printGlobalSearchStatus(status, "onGlobalSearchRetrieval");
		TestLog.info(mainClassName + " " + "onGlobalSearchRetrieval ");
		try {
			gsResult = globalSearchProvider.getSearchResultList();
		} catch (GlobalSearchException e) {
			TestLog.info(mainClassName + " "
					+ "GlobalSearchException : while getting results"
					+ e.getMessageId());
		}
		if (gsResult != null && gsResult.size() > 0) {
			TestLog.info(mainClassName + " " + " Global search result "
					+ gsResult.size());
			for (int i = 0; i < gsResult.size(); i++) {
				gsResultsOne = (SearchResultItem) gsResult.elementAt(i);
				TestLog.info(mainClassName + " " + "CurrentIndex: "
						+ gsResult.getCurrentIndex());
				pPMHelper1.printGlobalSearchResult(gsResultsOne);
				sourceOfResults = gsResultsOne.getContent().getSource();
				TestLog.info(mainClassName + " " + " sourceOfResults "
						+ sourceOfResults);
			}
		}

		if (gsResult.size() > 0) {
			Content content = null;

			gsResultsOne = (SearchResultItem) gsResult.elementAt(0);
			content = (Content) gsResultsOne.getContent();

			TestLog.info(mainClassName + " "
					+ ":onGlobalSearchRetrieval (): Content Source: "
					+ content.getSource());

			if (!gotGroupLocator) {
				TestLog.info("SB_006_LockSeriesEvent.onGlobalSearchRetrieval() Update LOCK OPTION STARTS");
				GroupContent groupEvent = (GroupContent) content;

				TestLog.info("SB_006_LockSeriesEvent.onGlobalSearchRetrieval got valid group content");
				groupLocator = groupEvent.getLocator();
				TestLog.info("SB_006_LockSeriesEvent.onGlobalSearchRetrieval() group type = "
						+ groupEvent.getType());
				if (groupLocator != null)
					gotGroupLocator = true;

				// After getting the group locator, do a GSA search for list of
				// all events in the series

				sourceType = SourceType.BROADCAST;
				searchField = 1;
				languageCode = "eng";

				globalSearchFilter = pPMHelper1.getGSFilter(sourceType,
						searchField, languageCode);
				/**
				 * DVR Filter to get Record in progress event
				 * */
				DVRFilter dvrFilters[] = new DVRFilter[1];
				dvrFilters[0] = DVRFilter.getDVRFilter();
				dvrFilters[0]
						.setBookingType(ContentFilterConstants.CONTENT_BOOKING_TYPE_FILTER_SERIES);
				dvrFilters[0]
						.setEventStatus(ContentFilterConstants.EVENT_STATUS_BOOKED_FOR_RECORDING_MASK);

				globalSearchFilter.setDVRFilters(dvrFilters);
				if (null != groupLocator) {
					try {
						globalSearchFilter.setGroupContentLocator(groupLocator);
					} catch (IllegalArgumentException e1) {
						TestLog.info("SB_006_LockSeriesEvent.onPlannerResponse() : groupLocator IllegalArgumentException");
					} catch (InvalidLocatorException e1) {
						TestLog.info("SB_006_LockSeriesEvent.onPlannerResponse() : groupLocator InvalidLocatorException");
					}
				} else {
					TestLog.info("groupLocator is null..!! cant proceed");
				}

				globalSearchProvider = pPMHelper1.getGSProvider(
						globalSearchFilter, this);
				try {
					TestLog.info("Start Search for checking lock option set");
					globalSearchProvider.startSearch();
					TestLog.info(mainClassName
							+ " execute() start search : wait for notification");
					stall(PPMContantFields.GSA_WIATING_TIME);
				} catch (GlobalSearchException e) {
					TestLog.info(mainClassName
							+ " execute() GlobalSearchException while starting search "
							+ e.getMessageId());
					e.printStackTrace();
				} catch (Exception E) {

					TestLog.info(mainClassName
							+ " execute()Exception while starting search "
							+ E.getMessage());

				}

			} else if (!currentEventBooked) {

				gsResultsOne = (SearchResultItem) gsResult.elementAt(0);
				content = (Content) gsResultsOne.getContent();
				Event event = (Event) content;
				TestLog.info(mainClassName
						+ "GlobalRetrival Current Event Name"
						+ event.getEventName());
				currentEventLocator = event.getEventLocator();
				gsResultsOne = (SearchResultItem) gsResult.elementAt(1);
				content = (Content) gsResultsOne.getContent();
				event = (Event) content;
				nextEventLocator = event.getEventLocator();

				// Book current single event of the series for record
				reqTable = new Hashtable();
				if (dvbEventLocator != null)
					reqTable.put(new Integer(
							PlannerRequestParamType.DVB_EVENT_INFORMATION),
							(DVBEvent) event);
				reqTable.put(new Integer(PlannerRequestParamType.LOCATOR),
						currentEventLocator);
				reqTable.put(new Integer(PlannerRequestParamType.TARGET_TYPE),
						new Integer(PlannerParam.TargetType.LOCAL_PVR));
				reqTable.put(new Integer(
						PlannerRequestParamType.BOOKING_STRATEGY), new Integer(
						BookingStrategy.SCHEDULE));
				reqTable.put(new Integer(PlannerRequestParamType.BOOKING_TYPE),
						new Integer(BookingType.RECORD));
				plannerRequestInfo = pPMHelper1.getPlannerRequestInfo(
						PlannerRequestType.BOOK, reqTable);
				plannerRequest = pPMHelper1.getPlannerRequestInstance(this,
						plannerRequestInfo);

				// send planner request
				try {
					plannerRequest.send();
					currentEventBooked = true;
					TestLog.info("Sent planner request. Wait for event to book");
					stall(PPMContantFields.WAIT_TIME_FOR_EVENT_BOOK);
				} catch (PlannerException e) {
					TestLog.info(mainClassName
							+ " execute() PlannerException while sending request  "
							+ e.getMessageId());
				}

			} else if (searchforLock) {

				if (gsResult.size() > 1) {

					lockOptionSet = false;

				} else {

					gsResultsOne = (SearchResultItem) gsResult.elementAt(0);
					content = (Content) gsResultsOne.getContent();
					DiskEvent event = (DiskEvent) content;

					try {
						if (event.getEventDiskStoreType() == DiskStoreType.RESIDENT) {

							TestLog.info(mainClassName
									+ " "
									+ ":onGlobalSearchRetrieval (): lockOptionSet = TRUE "
									+ content.getSource());
							lockOptionSet = true;
						} else {

							lockOptionSet = false;
							TestLog.info(mainClassName
									+ " "
									+ ":onGlobalSearchRetrieval (): lockOptionSet = FALSE "
									+ content.getSource());
						}
					} catch (BookingException e1) {
						TestLog.info(mainClassName
								+ " "
								+ ":onGlobalSearchRetrieval (): BookingException "
								+ e1.getMessageId());
					}

				}

				plannerRequest = pPMHelper1
						.createplannerRequestForDeleteSeries(
								(XTVEventLocator) xtvLocator, this);

				try {
					plannerRequest.send();
					TestLog.info("Sent planner request. Wait for event to book");
					stall(PPMContantFields.WAIT_TIME_FOR_EVENT_BOOK);
				} catch (PlannerException e) {
					TestLog.info(mainClassName
							+ " execute() PlannerException while sending request  "
							+ e.getMessageId());
				}

			}

		}
	}

	public void onGlobalSearchStart(GlobalSearchProvider globalSearchProvider,
			int status) {
		PPMHelper1.printGlobalSearchStatus(status, "onGlobalSearchStart");
		TestLog.info(mainClassName + " " + "onGlobalSearchStart ");

		if (status == SearchStatus.COMPLETED) {
			/* Retrieve first page. */
			retrieveStatus = pPMHelper1.getPage(PPMContantFields.PAGE_SIZE,
					RetrievalDirection.FIRST_PAGE, globalSearchProvider);
			TestLog.info(" :onGlobalSearchStart() retrievalSucess "
					+ retrieveStatus);
			if (retrieveStatus) {
				stall(PPMContantFields.GSA_WIATING_TIME);
			} else {
				stall(PPMContantFields.CLEAR_WAITING_TIME);
			}
		}
	}

	public void onGlobalSearchStop(GlobalSearchProvider globalSearchProvider,
			int status) {
		PPMHelper1.printGlobalSearchStatus(status, "onGlobalSearchStop");
		TestLog.info(mainClassName + " " + "onGlobalSearchStop ");
	}

}
