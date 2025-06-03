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

import com.nds.core.content.Content;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.app.helper.RecordHelper;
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
import com.nds.epg.ppm.PlannerRequest;
import com.nds.epg.ppm.PlannerRequestListener;
import com.nds.epg.ppm.PlannerRequestStatus;
import com.nds.epg.ppm.PlannerRequestType;
import com.nds.epg.ppm.PlannerResponseEvent;
import com.nds.epg.ppm.PlannerUpdateEvent;
import com.nds.epg.ppm.PlannerParam.BookingType;
import com.nds.epg.si.event.Event;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.si.service.Service;
import com.nds.epg.si.service.ServiceList;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.XTVEventLocator;

/**
 * Book a series event for recording
 */

public class SB_016_BookFutureSingleOfSeries extends TestCase implements
		PlannerRequestListener, PlannerEventListener, GlobalSearchListener,
		TimerListener {
	private String mainClassName = "SB_016_BookFutureSingleOfSeries ";
	private PPMHelper1 pPMHelper1;
	private PlannerRequest plannerRequest;
	private EventLocator dvbEventLocator;
	private ServiceList serList;
	private int indexOfService;
	private Service service;
	private boolean bookingSucess;
	private String dvbEventName;
	private EventLocator dvbEventLocatorSeries;
	private PlannerUpdateEvent updateEvent;
	private boolean bookForSeriesSent;
	private EventLocator singleEventXTVLocator;
	private boolean deleteSingleSent;
	private boolean deleteSingleSuccess;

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
	private Content content;
	private boolean testCase;
	TimerManager timerManager;
	private Locator seriesXtvLocator;

	/**
	 * Init(): Get the service for booking and tune to it
	 * */
	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info(mainClassName + " init() entry");
		boolean status = false;
		RecordHelper recordHelper = new RecordHelper();
		timerManager = TimerManager.getInstace();

		try {
			timerManager.registerTimerListener(this);
		} catch (InvalidParameterException e) {
			TestLog.info(mainClassName
					+ " execute() timerManager InvalidParameterException"
					+ e.getMessageId());
		}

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

		boolean isFutureEvent = true;
		boolean isSeriesEvent = true;

		pPMHelper1 = PPMHelper1.getInstance(this);
		Event event = pPMHelper1.getFutureSeriesEvent(service, isFutureEvent,
				isSeriesEvent);
		dvbEventName = event.getEventName();
		TestLog.info("dvbEventName: " + dvbEventName);
		dvbEventLocator = event.getEventLocator();

		if (dvbEventLocator != null)
			plannerRequest = pPMHelper1.createPlannerRequestforRecord(
					dvbEventLocator, this);

		try {
			plannerRequest.send();
			status = true;
			TestLog.info("Sent planner request. Wait for event to book");
			stall(5 * 60 * 1000);
		} catch (PlannerException e) {
			TestLog.info(mainClassName
					+ " execute() PlannerException while sending request  "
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

		if (deleteSingleSuccess) {

			TestLog.info("Waiting for 20 seconds");
			stall(60 * 1000);
			timerManager.setWaitTime(45 * 1000);

		}

	}

	/**
	 * uninit: Clean-up and de-register all the listeners
	 * */

	public void unInit() {
		TestLog.info(mainClassName + " unInit() Entry");
		TestLog.info(mainClassName + " unInit() bookingSucess " + bookingSucess);
		TestLog.info(mainClassName + " unInit() bookForSeriesSent "
				+ bookForSeriesSent);
		TestLog.info(mainClassName + " unInit() deleteSingleSent "
				+ deleteSingleSent);
		TestLog.info(mainClassName + " unInit() bookingSucess "
				+ deleteSingleSuccess);
		TestLog.info(mainClassName + " unInit() bookingSucess " + testCase);

		boolean status = pPMHelper1.destroyInstances(this);
		if (timerManager != null) {

			timerManager.deRegisterTimerListener(this);
		}

		TestLog.info(mainClassName + " unInit() status " + status);
		if (testCase) {
			TestLog.info(mainClassName + " unInit() Test case PASS");
			setResult(PASS);
		} else {
			TestLog.info(mainClassName + " unInit() Test case FAIL");
			setResult(FAIL);
		}
		TestLog.info(mainClassName + " unInit() Exit");
		serList = null;
		service = null;
		pPMHelper1 = null;
		System.gc();

	}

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

			deleteSingleSuccess = true;
			TestLog.info("PLANNER_UPDATE_EVENT_TYPE_CANCELLED FOR SINGLE");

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

		TestLog.debug("[onPlannerEvent] Entry  ");
		if (event instanceof PlannerUpdateEvent) {

			TestLog.debug("[onPlannerEvent] getBookingType "
					+ ((PlannerUpdateEvent) event).getBookingType());
			TestLog.debug("[onPlannerEvent]getEventType  "
					+ ((PlannerUpdateEvent) event).getEventType());

			updateEvent = (PlannerUpdateEvent) event;

			if (updateEvent.getBookingType() == BookingType.RECORD
					&& updateEvent.getEventType() == PlannerUpdateEvent.PLANNER_UPDATE_EVENT_TYPE_BOOKED
					&& !bookForSeriesSent) {
				TestLog.info("PLANNER_UPDATE_EVENT_TYPE_BOOKED FOR SINGLE");
				singleEventXTVLocator = (EventLocator) event.getLocator();
				Event DVBEvent = pPMHelper1.getEvent(service, false, true);
				dvbEventName = DVBEvent.getEventName();
				TestLog.info("dvbEventName Series: " + dvbEventName);
				dvbEventLocatorSeries = DVBEvent.getEventLocator();

				if (dvbEventLocator != null)
					plannerRequest = pPMHelper1.createplannerRequestForSeries(
							dvbEventLocatorSeries, this);
				try {
					plannerRequest.send();
					bookForSeriesSent = true;
					TestLog.info("Sent planner request. Wait for event to book");
					stall(PPMContantFields.WAIT_TIME_FOR_EVENT_BOOK);
				} catch (PlannerException e) {
					TestLog.info(mainClassName
							+ " execute() PlannerException while sending request  "
							+ e.getMessageId());
				}

			} else if (updateEvent.getBookingType() == BookingType.RECORD
					&& updateEvent.getEventType() == PlannerUpdateEvent.PLANNER_UPDATE_EVENT_TYPE_BOOKED
					&& bookForSeriesSent && !deleteSingleSent) {
				seriesXtvLocator = event.getLocator();
				TestLog.info("PLANNER_UPDATE_EVENT_TYPE_BOOKED FOR SERIES");
				if (singleEventXTVLocator != null)
					plannerRequest = pPMHelper1.createplannerRequestForDelete(
							(XTVEventLocator) singleEventXTVLocator, this);
				try {
					plannerRequest.send();
					deleteSingleSent = true;
					TestLog.info("Sent planner request. Wait for event to book");
					stall(PPMContantFields.WAIT_TIME_FOR_EVENT_BOOK);
				} catch (PlannerException e) {
					TestLog.info(mainClassName
							+ " execute() PlannerException while sending request  "
							+ e.getMessageId());
				}

			} else if (updateEvent.getBookingType() == BookingType.RECORD
					&& updateEvent.getEventType() == PlannerUpdateEvent.PLANNER_UPDATE_EVENT_TYPE_CANCELLED
					&& deleteSingleSent && bookForSeriesSent) {
				deleteSingleSuccess = true;
				TestLog.info("PLANNER_UPDATE_EVENT_TYPE_CANCELLED FOR SINGLE");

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
		TestLog.info(mainClassName + "onGlobalSearchRetrieval "
				+ "onGlobalSearchRetrieval ");
		try {
			gsResult = globalSearchProvider.getSearchResultList();
		} catch (GlobalSearchException e) {
			TestLog.info(mainClassName + "onGlobalSearchRetrieval "
					+ "GlobalSearchException : while getting results"
					+ e.getMessageId());
		}
		if (gsResult != null && gsResult.size() > 0) {
			TestLog.info(mainClassName + " " + gsaClassName
					+ " Global search result " + gsResult.size());
			for (int i = 0; i < gsResult.size(); i++) {
				gsResultsOne = (SearchResultItem) gsResult.elementAt(i);
				TestLog.info(mainClassName + "onGlobalSearchRetrieval "
						+ "CurrentIndex: " + gsResult.getCurrentIndex());
				pPMHelper1.printGlobalSearchResult(gsResultsOne);
				sourceOfResults = gsResultsOne.getContent().getSource();
				content = (Content) gsResultsOne.getContent();
				Event event = (Event) content;
				TestLog.info(mainClassName + "onGlobalSearchRetrieval "
						+ " EVENT NAME: " + event.getEventName());

				if (event.getEventName().equals(dvbEventName)) {

					testCase = false;
					return;
				}

				TestLog.info(mainClassName + "onGlobalSearchRetrieval "
						+ " sourceOfResults " + sourceOfResults);
			}
			testCase = true;
			plannerRequest = pPMHelper1.createplannerRequestForDeleteSeries(
					(XTVEventLocator) seriesXtvLocator, this);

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

		sourceType = SourceType.RECORDED;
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

		globalSearchProvider = pPMHelper1.getGSProvider(globalSearchFilter,
				this);
		try {
			TestLog.info("Start Search");
			globalSearchProvider.startSearch();
			TestLog.info(mainClassName
					+ " execute() start search : wait for notification");
			stall(2 * 60 * 1000);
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

}
