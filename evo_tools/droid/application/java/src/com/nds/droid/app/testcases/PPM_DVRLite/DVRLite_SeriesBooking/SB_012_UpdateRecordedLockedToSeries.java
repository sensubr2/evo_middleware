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
 * 	 File Name			:	 REC_001_BookCurrentEventFromTunedService            
 * 	 Author				:	 silambarasanm                  
 * 	 Date				:	 June 3, 2013           
 *****************************************************************************
 */
package com.nds.droid.app.testcases.PPM_DVRLite.DVRLite_SeriesBooking;

import java.util.Hashtable;

import com.nds.core.content.Content;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.app.helper.TimerListener;
import com.nds.droid.app.helper.TimerManager;
import com.nds.droid.app.testcases.PPM.PPMHelper.PPMContantFields;
import com.nds.droid.app.testcases.PPM.PPMHelper.PPMHelper1;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.appbase.Locator;
import com.nds.epg.globalsearch.ContentFilterConstants;
import com.nds.epg.globalsearch.DVRFilter;
import com.nds.epg.globalsearch.GlobalSearchException;
import com.nds.epg.globalsearch.GlobalSearchFilter;
import com.nds.epg.globalsearch.GlobalSearchListener;
import com.nds.epg.globalsearch.GlobalSearchProvider;
import com.nds.epg.globalsearch.GlobalSearchResultList;
import com.nds.epg.globalsearch.RetrievalDirection;
import com.nds.epg.globalsearch.SearchResultItem;
import com.nds.epg.globalsearch.SearchStatus;
import com.nds.epg.globalsearch.SourceType;
import com.nds.epg.ppm.PlannerEvent;
import com.nds.epg.ppm.PlannerEventListener;
import com.nds.epg.ppm.PlannerException;
import com.nds.epg.ppm.PlannerParam;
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
import com.nds.epg.si.service.Service;
import com.nds.epg.si.service.ServiceList;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.DiskEvent;
import com.nds.epg.xtvsi.DiskStoreType;
import com.nds.epg.xtvsi.XTVEventLocator;

/**
 * Book a single event for record and update it to series booking(Merging)
 **/

public class SB_012_UpdateRecordedLockedToSeries extends TestCase implements
		PlannerRequestListener, PlannerEventListener, GlobalSearchListener,
		TimerListener {
	private String mainClassName = "SB_012_UpdateRecordedLockedToSeries ";
	private PPMHelper1 pPMHelper1;
	private PlannerRequest plannerRequest;
	private Hashtable reqTable;
	private PlannerRequestInfo plannerRequestInfo;
	private EventLocator dvbEventLocator;
	private ServiceList serList;
	private int indexOfService;
	private Service service;
	private boolean bookingSucess;
	private String dvbEventName;
	private String languageCode;
	private int searchField;
	private int sourceType;
	private GlobalSearchFilter globalSearchFilter;
	private GlobalSearchProvider globalSearchProvider;
	private GlobalSearchResultList gsResult;
	private String gsaClassName;
	private boolean retrieveStatus;
	private SearchResultItem gsResultsOne;
	private int sourceOfResults;

	private boolean lockOptionSet;
	private boolean updateToSeriesSent;
	private boolean testCase;
	private boolean recordStarted;
	TimerManager timerManager;
	private Locator loc;
	private boolean gsaSearchSent;
	private Locator xtvLocator;

	/**
	 * Init(): Get the service for booking and tune to it
	 * */
	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info(mainClassName + " init() entry");
		boolean status = false;
		timerManager = TimerManager.getInstace();

		try {
			timerManager.registerTimerListener(this);
		} catch (InvalidParameterException e) {
			TestLog.info(mainClassName
					+ " execute() timerManager InvalidParameterException"
					+ e.getMessageId());
		}

		ServiceSelector serviceSelector = new ServiceSelector();
		serList = serviceSelector.getServiceList();
		TestLog.info(mainClassName + " init() service List size "
				+ serList.size());
		try {
			indexOfService = serList
					.findService(PPMContantFields.SERVICE_NUMBER_109);
			service = (Service) serList.elementAt(indexOfService);
			TestLog.info(mainClassName + " init()  Service name = "
					+ service.getServiceName());
		} catch (Exception e) {
			TestLog.info(mainClassName + " init() Exception");
			PPMHelper1.PrintException(e, mainClassName);
		}

		boolean isFutureEvent = false;
		boolean isSeriesEvent = true;

		pPMHelper1 = PPMHelper1.getInstance(this);
		Event event = pPMHelper1
				.getEvent(service, isFutureEvent, isSeriesEvent);
		dvbEventName = event.getEventName();
		TestLog.info("dvbEventName: " + dvbEventName);
		dvbEventLocator = event.getEventLocator();

		reqTable = new Hashtable();
		if (dvbEventLocator != null) {
			reqTable.put(new Integer(
					PlannerRequestParamType.DVB_EVENT_INFORMATION),
					(DVBEvent) event);
			reqTable.put(new Integer(PlannerRequestParamType.LOCATOR),
					dvbEventLocator);
			reqTable.put(new Integer(PlannerRequestParamType.TARGET_TYPE),
					new Integer(PlannerParam.TargetType.LOCAL_PVR));
			reqTable.put(new Integer(PlannerRequestParamType.BOOKING_STRATEGY),
					new Integer(BookingStrategy.SCHEDULE));
			reqTable.put(new Integer(PlannerRequestParamType.BOOKING_TYPE),
					new Integer(BookingType.RECORD));
			plannerRequestInfo = pPMHelper1.getPlannerRequestInfo(
					PlannerRequestType.BOOK, reqTable);
			plannerRequest = pPMHelper1.getPlannerRequestInstance(this,
					plannerRequestInfo);

			// send planner request
			try {
				plannerRequest.send();
				status = true;
				TestLog.info("Sent planner request. Wait for event to book");
				stall(PPMContantFields.WAIT_TIME_FOR_EVENT_BOOK);
			} catch (PlannerException e) {
				TestLog.info(mainClassName
						+ " execute() PlannerException while sending request  "
						+ e.getMessageId());
			}
		} else {
			TestLog.info(mainClassName + " execute() Locator is NULL");
		}

		return status;
	}

	public void execute() {

		TestLog.info(mainClassName + " execute() entry ");

		if (recordStarted) {
			TestLog.info("Waiting for 20 seconds");
			stall(30 * 1000);
			timerManager.setWaitTime(20 * 1000);
		} else {

			TestLog.info("Record did not start");
		}

	}

	public void unInit() {
		TestLog.info(mainClassName + " unInit() Entry");
		TestLog.info(mainClassName + " unInit() lockOptionSet " + lockOptionSet);
		TestLog.info(mainClassName + " unInit() bookingSucess " + bookingSucess);
		boolean status = false;
		if (pPMHelper1 != null)
			status = pPMHelper1.destroyInstances(this);
		TestLog.info(mainClassName + " unInit() status " + status);

		if (testCase) {
			TestLog.info(mainClassName + " unInit() Test case PASS");
			setResult(PASS);
		} else {
			TestLog.info(mainClassName + " unInit() Test case FAIL");
			setResult(FAIL);
		}

		try {
			if (globalSearchProvider != null)
				globalSearchProvider.dispose();
		} catch (GlobalSearchException e) {
			TestLog.info(mainClassName + " unInit() GlobalSearchException");
		}

		plannerRequestInfo = null;
		reqTable = null;
		serList = null;
		service = null;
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
			if (updateToSeriesSent) {
				TestLog.info(mainClassName
						+ " onPlannerResponse() Update to series Done  ");
			} else {
				TestLog.info(mainClassName
						+ " onPlannerResponse() LOCK OPTION UPDATED ");
			}
		}

		boolean isDestroyed = pPMHelper1.destroyPlannerRequest(event
				.getPlannerRequest());
		TestLog.info(mainClassName
				+ "onPlannerResponse() is planner request destroyed "
				+ isDestroyed);
	}

	public void onPlannerEvent(PlannerEvent event) {
		TestLog.debug("[onPlannerEvent] Entry ");

		if (event instanceof PlannerRecordEvent) {

			TestLog.debug("[onPlannerEvent] getNotificationType() "
					+ ((PlannerRecordEvent) event).getNotificationType());
			TestLog.debug("[onPlannerEvent] getRecordReasonCode()  "
					+ ((PlannerRecordEvent) event).getRecordReasonCode());

			if (((PlannerRecordEvent) event).getNotificationType() == PlannerRecordEvent.PLANNER_RECORD_NOTIFICATION_TYPE_RECORD_STARTED) {
				TestLog.debug("[onPlannerEvent] PLANNER_RECORD_NOTIFICATION_TYPE_RECORD_STARTED");

				loc = event.getLocator();
				recordStarted = true;
			} else if (((PlannerRecordEvent) event).getNotificationType() == PlannerRecordEvent.PLANNER_RECORD_NOTIFICATION_TYPE_RECORD_STOPPED
					&& !lockOptionSet) {
				TestLog.debug("[onPlannerEvent] PLANNER_RECORD_NOTIFICATION_TYPE_RECORD_STOPPED");
				reqTable.clear();

				// set the Locator
				reqTable.put(new Integer(PlannerRequestParamType.LOCATOR),
						event.getLocator());
				// set the target type
				reqTable.put(new Integer(PlannerRequestParamType.TARGET_TYPE),
						new Integer(PlannerParam.TargetType.LOCAL_PVR));

				// set the booking type
				reqTable.put(new Integer(PlannerRequestParamType.LOCK_OPTION),
						new Boolean(true));

				// get planner request info from helper class
				plannerRequestInfo = pPMHelper1.getPlannerRequestInfo(
						PlannerRequestType.UPDATE, reqTable);

				// get planner request from helper class
				plannerRequest = pPMHelper1.getPlannerRequestInstance(this,
						plannerRequestInfo);
				try {
					plannerRequest.send();
					lockOptionSet = true;
				} catch (PlannerException e) {
					TestLog.debug("[onPlannerEvent]PlannerException  "
							+ e.getMessageId());
				}
				stall(PPMContantFields.WAIT_TIME_FOR_EVENT_BOOK);

			}
		} else if (event instanceof PlannerUpdateEvent) {

			TestLog.debug("[onPlannerEvent] getBookingType() "
					+ ((PlannerUpdateEvent) event).getBookingType());
			TestLog.debug("[onPlannerEvent] getEventType() "
					+ ((PlannerUpdateEvent) event).getEventType());

			if (((PlannerUpdateEvent) event).getEventType() == PlannerUpdateEvent.PLANNER_UPDATE_EVENT_TYPE_UPDATED) {
				TestLog.debug("[onPlannerEvent] PLANNER_UPDATE_EVENT_TYPE_UPDATED");
				xtvLocator = event.getLocator();
				if (!updateToSeriesSent) {

					reqTable = new Hashtable();
					if (dvbEventLocator != null)
						// set the Locator
						reqTable.put(new Integer(
								PlannerRequestParamType.LOCATOR), event
								.getLocator());

					// set the target type
					reqTable.put(new Integer(
							PlannerRequestParamType.TARGET_TYPE), new Integer(
							PlannerParam.TargetType.LOCAL_PVR));

					reqTable.put(new Integer(
							PlannerRequestParamType.BOOKING_STRATEGY),
							new Integer(BookingStrategy.SCHEDULE));

					// set the booking type
					reqTable.put(new Integer(
							PlannerRequestParamType.BOOKING_UPDATE_TYPE),
							new Integer(
									BookingUpdateType.UPDATE_RECORD_TO_SERIES));

					// get planner request info from helper class
					plannerRequestInfo = pPMHelper1.getPlannerRequestInfo(
							PlannerRequestType.UPDATE, reqTable);

					// get planner request from helper class
					plannerRequest = pPMHelper1.getPlannerRequestInstance(this,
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

				} else if (!gsaSearchSent) {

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
							.setBookingType(ContentFilterConstants.CONTENT_BOOKING_TYPE_FILTER_SERIES);
					dvrFilters[0]
							.setEventStatus(ContentFilterConstants.EVENT_STATUS_BOOKED_FOR_RECORDING_MASK
									| ContentFilterConstants.EVENT_STATUS_PARTIAL_RECORDED_MASK);

					globalSearchFilter.setDVRFilters(dvrFilters);

					// gloabalSearchListener = new GlobalSearchListenerImpl();
					globalSearchProvider = pPMHelper1.getGSProvider(
							globalSearchFilter, this);
					try {
						TestLog.info("Start Search");
						globalSearchProvider.startSearch();
						gsaSearchSent = true;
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

				}

			}

		}

	}

	public void onGlobalSearchClose(GlobalSearchProvider globalSearchProvider,
			int status) {
		PPMHelper1.printGlobalSearchStatus(status, "onGlobalSearchClose");
		TestLog.info(mainClassName + " " + gsaClassName
				+ "onGlobalSearchClose ");

	}

	public void onGlobalSearchError(GlobalSearchProvider globalSearchProvider,
			int status) {
		PPMHelper1.printGlobalSearchStatus(status, "onGlobalSearchError");
		TestLog.info(mainClassName + " " + gsaClassName
				+ "onGlobalSearchError ");
	}

	public void onGlobalSearchExpand(GlobalSearchProvider globalSearchProvider,
			int status) {
		PPMHelper1.printGlobalSearchStatus(status, "onGlobalSearchExpand");
		TestLog.info(mainClassName + " " + gsaClassName
				+ "onGlobalSearchExpand ");
	}

	public void onGlobalSearchRetrieval(
			GlobalSearchProvider globalSearchProvider, int status) {
		PPMHelper1.printGlobalSearchStatus(status, "onGlobalSearchRetrieval");
		TestLog.info(mainClassName + " " + gsaClassName
				+ "onGlobalSearchRetrieval ");
		try {
			gsResult = globalSearchProvider.getSearchResultList();
		} catch (GlobalSearchException e) {
			TestLog.info(mainClassName + " " + gsaClassName
					+ "GlobalSearchException : while getting results"
					+ e.getMessageId());
		}
		if (gsResult != null && gsResult.size() > 0) {
			TestLog.info(mainClassName + " " + gsaClassName
					+ " Global search result " + gsResult.size());
			for (int i = 0; i < gsResult.size(); i++) {
				gsResultsOne = (SearchResultItem) gsResult.elementAt(i);
				TestLog.info(mainClassName + " " + gsaClassName
						+ "CurrentIndex: " + gsResult.getCurrentIndex());
				pPMHelper1.printGlobalSearchResult(gsResultsOne);
				sourceOfResults = gsResultsOne.getContent().getSource();
				TestLog.info(mainClassName + " " + gsaClassName
						+ " sourceOfResults " + sourceOfResults);
			}
		}

		if (gsResult.size() > 0) {
			Content content = null;

			gsResultsOne = (SearchResultItem) gsResult.elementAt(0);
			content = (Content) gsResultsOne.getContent();

			TestLog.info(mainClassName + " " + gsaClassName
					+ ":onGlobalSearchRetrieval (): Content Source: "
					+ content.getSource());

			for (int i = 0; i < gsResult.size(); i++) {
				gsResultsOne = (SearchResultItem) gsResult.elementAt(i);
				content = (Content) gsResultsOne.getContent();
				DiskEvent event = (DiskEvent) content;

				try {
					if (event.getEventDiskStoreType() == DiskStoreType.RESIDENT) {

						TestLog.info(mainClassName
								+ " "
								+ gsaClassName
								+ ":onGlobalSearchRetrieval (): Lock check = TRUE "
								+ content.getSource());
						testCase = true;
					} else {

						testCase = false;
						TestLog.info(mainClassName
								+ " "
								+ gsaClassName
								+ ":onGlobalSearchRetrieval (): lock check = FALSE "
								+ content.getSource());
					}
				} catch (BookingException e1) {
					TestLog.info(mainClassName + " " + gsaClassName
							+ ":onGlobalSearchRetrieval (): BookingException "
							+ e1.getMessageId());
				}

			}

			plannerRequest = pPMHelper1.createplannerRequestForDeleteSeries(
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

	public void onGlobalSearchStart(GlobalSearchProvider globalSearchProvider,
			int status) {
		PPMHelper1.printGlobalSearchStatus(status, "onGlobalSearchStart");
		TestLog.info(mainClassName + " " + gsaClassName
				+ "onGlobalSearchStart ");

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
		TestLog.info(mainClassName + " " + gsaClassName + "onGlobalSearchStop ");
	}

	public void waitTimeComplete() {
		TestLog.info(mainClassName + "waitTimeComplete() Entry");
		try {
			plannerRequest = pPMHelper1.createplannerRequestStopRecord(
					(XTVEventLocator) loc, this);
			plannerRequest.send();
			stall(PPMContantFields.WAIT_TIME_FOR_EVENT_DELETE);
		} catch (PlannerException e) {
			TestLog.info(" onPlannerEvent() PlannerException "
					+ e.getMessageId());
		}
		TestLog.info(mainClassName + "waitTimeComplete() Exit");

	}

}
