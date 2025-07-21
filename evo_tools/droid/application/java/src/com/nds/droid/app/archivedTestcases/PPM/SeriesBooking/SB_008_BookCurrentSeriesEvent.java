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
package com.nds.droid.app.testcases.PPM.SeriesBooking;

import java.util.Hashtable;

import com.nds.core.content.Content;
import com.nds.droid.app.helper.RecordHelper;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.app.testcases.PPM.PPMHelper.PPMContantFields;
import com.nds.droid.app.testcases.PPM.PPMHelper.PPMHelper1;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.EPGTime;
import com.nds.epg.appbase.InvalidParameterException;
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
import com.nds.epg.ppm.PlannerParam.BookingCancellationType;
import com.nds.epg.ppm.PlannerParam.BookingRecurrence;
import com.nds.epg.ppm.PlannerParam.BookingStrategy;
import com.nds.epg.ppm.PlannerParam.BookingType;
import com.nds.epg.ppm.PlannerParam.TargetType;
import com.nds.epg.ppm.PlannerRecordEvent;
import com.nds.epg.ppm.PlannerRequest;
import com.nds.epg.ppm.PlannerRequestInfo;
import com.nds.epg.ppm.PlannerRequestListener;
import com.nds.epg.ppm.PlannerRequestParamType;
import com.nds.epg.ppm.PlannerRequestStatus;
import com.nds.epg.ppm.PlannerRequestType;
import com.nds.epg.ppm.PlannerResponseEvent;
import com.nds.epg.si.event.DVBEvent;
import com.nds.epg.si.event.Event;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.si.service.Service;
import com.nds.epg.si.service.ServiceList;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.XTVEvent;
import com.nds.epg.xtvsi.XTVEventLocator;

/**
 * Book a series event for recording
 */

public class SB_008_BookCurrentSeriesEvent extends TestCase implements
		PlannerRequestListener, PlannerEventListener, GlobalSearchListener {
	private String mainClassName = "SB_008_BookCurrentSeriesEvent ";
	private PPMHelper1 pPMHelper1;
	private PlannerRequest plannerRequest;
	private Hashtable reqTable;
	private PlannerRequestInfo plannerRequestInfo;
	private EventLocator dvbEventLocator;
	private ServiceList serList;
	private int indexOfService;
	private Service service;
	private boolean bookingSucess;
	private boolean eventDeletedSucess;
	private String dvbEventName;
	private boolean recordStarted;
	private boolean recordStopped;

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
	private boolean testCase;
	private EventLocator eventLocator;

	/**
	 * Init(): Get the service for booking and tune to it
	 * */
	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info(mainClassName + " init() entry");
		boolean status = false;
		RecordHelper recordHelper = null;

		recordHelper = new RecordHelper();
		try {
			recordHelper.deleteAllSeriesRecords();
		} catch (InvalidParameterException e1) {
			TestLog.info(mainClassName
					+ " init() Delete Record Invalid Parameter exception"
					+ e1.getMessage());
		} catch (BookingException e1) {
			TestLog.info(mainClassName
					+ " init() Delete Record Booking exception"
					+ e1.getMessage());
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

		try {
			TestLog.info(mainClassName + " init()  Service name = "
					+ service.getServiceName());
		} catch (InvalidServiceException e1) {
			// TODO Auto-generated catch block
			e1.printStackTrace();
		}

		boolean isFutureEvent = false;
		boolean isSeriesEvent = true;

		pPMHelper1 = PPMHelper1.getInstance(this);
		Event event = pPMHelper1
				.getEvent(service, isFutureEvent, isSeriesEvent);
		dvbEventName = event.getEventName();
		TestLog.info(mainClassName + "init() Event Name: " + dvbEventName);
		TestLog.info(mainClassName + "init() Event start time: "
				+ event.getEventStartTime());
		TestLog.info(mainClassName + "init() Current Time: "
				+ EPGTime.getUTCCurrentTime());
		dvbEventLocator = event.getEventLocator();

		reqTable = new Hashtable();
		if (dvbEventLocator != null)
			// set the Locator
			reqTable.put(new Integer(
					PlannerRequestParamType.DVB_EVENT_INFORMATION),
					(DVBEvent) event);

		reqTable.put(new Integer(PlannerRequestParamType.LOCATOR),
				dvbEventLocator);
		// set the target type
		reqTable.put(new Integer(PlannerRequestParamType.TARGET_TYPE),
				new Integer(PlannerParam.TargetType.LOCAL_PVR));

		reqTable.put(new Integer(PlannerRequestParamType.BOOKING_STRATEGY),
				new Integer(BookingStrategy.SCHEDULE));
		reqTable.put(new Integer(PlannerRequestParamType.BOOKING_RECURRENCE),
				new Integer(BookingRecurrence.MULTIPLE));

		// set the booking type
		reqTable.put(new Integer(PlannerRequestParamType.BOOKING_TYPE),
				new Integer(BookingType.RECORD));

		// get planner request info from helper class
		plannerRequestInfo = pPMHelper1.getPlannerRequestInfo(
				PlannerRequestType.BOOK, reqTable);

		// get planner request from helper class
		plannerRequest = pPMHelper1.getPlannerRequestInstance(this,
				plannerRequestInfo);

		try {

			// send planner request
			plannerRequest.send();
			status = true;
			TestLog.info("init() Sent planner request. Wait for event to book");
			stall(PPMContantFields.WAIT_TIME_FOR_RECORD);
		} catch (PlannerException e) {
			TestLog.info(mainClassName
					+ " init() PlannerException while sending request  "
					+ e.getMessageId());
		}

		return status;
	}

	/**
	 * execute(): Get the service list and event list. Get the event and
	 * register for respective listeners Send the booking request
	 * */
	public void execute() {
		TestLog.info(mainClassName + " execute() entry");

		sourceType = SourceType.RECORDED;// "BROADCAST";//ParameterExtractor.getIntParamValue(tcp,
		// "sourceType");
		searchField = 1; // title;ParameterExtractor.getIntParamValue(tcp,"searchField");
		languageCode = "eng";// ParameterExtractor.getIntParamValue(tcp,
		// "languageCode");

		globalSearchFilter = pPMHelper1.getGSFilter(sourceType, searchField,
				languageCode);
		/**
		 * DVR Filter to get Record in progress event
		 * */
		DVRFilter dvrFilters[] = new DVRFilter[1];
		dvrFilters[0] = DVRFilter.getDVRFilter();
		dvrFilters[0]
				.setBookingType(ContentFilterConstants.CONTENT_BOOKING_TYPE_FILTER_EXPLICIT);
		dvrFilters[0]
				.setEventStatus(ContentFilterConstants.EVENT_STATUS_PARTIAL_RECORDED_MASK
						| ContentFilterConstants.EVENT_STATUS_RECORDED_MASK);

		globalSearchFilter.setDVRFilters(dvrFilters);

		// gloabalSearchListener = new GlobalSearchListenerImpl();
		globalSearchProvider = pPMHelper1.getGSProvider(globalSearchFilter,
				this);
		try {
			TestLog.info("Start Search");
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

	}

	/**
	 * uninit: Clean-up and de-register all the listeners
	 * */

	public void unInit() {
		TestLog.info(mainClassName + " unInit() Entry");
		TestLog.info(mainClassName + " unInit() bookingSucess " + bookingSucess);
		TestLog.info(mainClassName + " unInit() testCase " + testCase);
		TestLog.info(mainClassName + " unInit() eventDeletedSucess "
				+ eventDeletedSucess);
		boolean status = pPMHelper1.destroyInstances(this);

		TestLog.info(mainClassName + " unInit() status " + status);
		if (bookingSucess && eventDeletedSucess && recordStarted
				&& recordStopped && testCase) {
			TestLog.info(mainClassName + " unInit() Test case PASS");
			setResult(PASS);
		} else {
			TestLog.info(mainClassName + " unInit() Test case FAIL");
			setResult(FAIL);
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

			eventDeletedSucess = true;
			TestLog.info(mainClassName
					+ "onPlannerResponse deleteing an event is sucess ");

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

		TestLog.debug("[onPlannerEvent] Entry ");
		if (!(event instanceof PlannerRecordEvent)) {

			TestLog.debug("Event is not record notification event");
			return;
		}

		TestLog.debug("[onPlannerEvent] getNotificationType "
				+ ((PlannerRecordEvent) event).getNotificationType());
		TestLog.debug("[onPlannerEvent]getRecordReasonCode  "
				+ ((PlannerRecordEvent) event).getRecordReasonCode());

		if (((PlannerRecordEvent) event).getNotificationType() == PlannerRecordEvent.PLANNER_RECORD_NOTIFICATION_TYPE_RECORD_STARTED) {

			TestLog.debug("Record started for the booked series event");
			recordStarted = true;
			eventLocator = (EventLocator) event.getLocator();
			try {
				reqTable = new Hashtable();
				TestLog.debug("new Hashtable()");
				// set the Locator
				reqTable.put(new Integer(PlannerRequestParamType.LOCATOR),
						event.getLocator());
				// set the target type
				TestLog.debug("PlannerRequestParamType.LOCATOR");
				reqTable.put(new Integer(PlannerRequestParamType.TARGET_TYPE),
						new Integer(TargetType.LOCAL_PVR));
				// set the booking type
				reqTable.put(new Integer(
						PlannerRequestParamType.CANCELLATION_TYPE),
						new Integer(BookingCancellationType.STOP_ITEM));
				TestLog.debug("CANCELLATION_TYPE");
				plannerRequestInfo = pPMHelper1.getPlannerRequestInfo(
						PlannerRequestType.CANCEL_BOOKING, reqTable);
				TestLog.debug("CANCEL_BOOKING");
				plannerRequest = pPMHelper1.getPlannerRequestInstance(this,
						plannerRequestInfo);

				plannerRequest.send();
				TestLog.debug("Stop request sent");
				stall(PPMContantFields.WAIT_TIME_FOR_EVENT_DELETE);
			} catch (PlannerException e) {
				TestLog.info(" onPlannerEvent() PlannerException "
						+ e.getMessageId());
			} catch (Exception e) {
				TestLog.info(" Unknown Exception " + e.getMessage());
			}

		} else if (((PlannerRecordEvent) event).getNotificationType() == PlannerRecordEvent.PLANNER_RECORD_NOTIFICATION_TYPE_RECORD_STOPPED) {

			TestLog.debug("Record stopped for the booked series event");
			recordStopped = true;

			try {
				reqTable = new Hashtable();
				TestLog.debug("new Hashtable()");
				// set the Locator
				reqTable.put(new Integer(PlannerRequestParamType.LOCATOR),
						event.getLocator());
				// set the target type
				TestLog.debug("PlannerRequestParamType.LOCATOR");
				reqTable.put(new Integer(PlannerRequestParamType.TARGET_TYPE),
						new Integer(TargetType.LOCAL_PVR));
				// set the booking type
				reqTable.put(new Integer(
						PlannerRequestParamType.CANCELLATION_TYPE),
						new Integer(BookingCancellationType.DELETE_SERIES));
				TestLog.debug("CANCELLATION_TYPE");
				plannerRequestInfo = pPMHelper1.getPlannerRequestInfo(
						PlannerRequestType.CANCEL_BOOKING, reqTable);
				TestLog.debug("CANCEL_BOOKING");
				plannerRequest = pPMHelper1.getPlannerRequestInstance(this,
						plannerRequestInfo);

				plannerRequest.send();
				TestLog.debug("Delete request sent");
				stall(PPMContantFields.WAIT_TIME_FOR_EVENT_DELETE);
			} catch (PlannerException e) {
				TestLog.info(" onPlannerEvent() PlannerException "
						+ e.getMessageId());
			} catch (Exception e) {
				TestLog.info(" Unknown Exception " + e.getMessage());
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

		if (gsResult.size() == 1) {
			gsResultsOne = (SearchResultItem) gsResult.elementAt(0);
			Content content = (Content) gsResultsOne.getContent();
			Event event = (XTVEvent) content;
			if (dvbEventName.equals(event.getEventName()))
				testCase = false;
			else
				testCase = true;
		} else {
			testCase = true;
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

}
