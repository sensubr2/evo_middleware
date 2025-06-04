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
import com.nds.droid.app.testcases.PPM.PPMHelper.PPMContantFields;
import com.nds.droid.app.testcases.PPM.PPMHelper.PPMHelper1;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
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
import com.nds.epg.ppm.PlannerParam.BookingType;
import com.nds.epg.ppm.PlannerRequest;
import com.nds.epg.ppm.PlannerRequestListener;
import com.nds.epg.ppm.PlannerRequestStatus;
import com.nds.epg.ppm.PlannerRequestType;
import com.nds.epg.ppm.PlannerResponseEvent;
import com.nds.epg.ppm.PlannerUpdateEvent;
import com.nds.epg.si.event.Event;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.si.service.Service;
import com.nds.epg.si.service.ServiceList;
import com.nds.epg.xtvsi.XTVEventLocator;

/**
 * Book a series event for recording
 */

public class SB_010_BookSeriesAndList extends TestCase implements
		PlannerRequestListener, PlannerEventListener, GlobalSearchListener {
	private String mainClassName = "SB_010_BookSeriesAndList ";
	private PPMHelper1 pPMHelper1;
	private PlannerRequest plannerRequest;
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
	private boolean retrieveStatus;
	private SearchResultItem gsResultsOne;
	private boolean testCase;
	private PlannerUpdateEvent updateEvent;

	/**
	 * Init(): Get the service for booking and tune to it
	 * */
	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info(mainClassName + " init() entry");
		boolean status = false;
		/*
		 * try { recordHelper.deleteAllSeriesRecords(); } catch
		 * (InvalidParameterException e1) { TestLog.info(mainClassName +
		 * " init() Delete Record Invalid Parameter exception" +
		 * e1.getMessage()); } catch (BookingException e1) {
		 * TestLog.info(mainClassName +
		 * " init() Delete Record Booking exception" + e1.getMessage()); }
		 */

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
		Event event = pPMHelper1
				.getEvent(service, isFutureEvent, isSeriesEvent);
		dvbEventName = event.getEventName();
		TestLog.info("dvbEventName: " + dvbEventName);
		dvbEventLocator = event.getEventLocator();

		if (dvbEventLocator != null)
			plannerRequest = pPMHelper1.createplannerRequestForSeries(
					dvbEventLocator, this);
		try {
			// send planner request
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
		TestLog.info(mainClassName + " execute() entry ");

		sourceType = SourceType.RECORDED;
		searchField = 1;
		languageCode = "eng";

		globalSearchFilter = pPMHelper1.getGSFilter(sourceType, searchField,
				languageCode);
		/**
		 * DVR Filter to get booked series as group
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
			stall(60 * 1000);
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
		boolean status = pPMHelper1.destroyInstances(this);

		TestLog.info(mainClassName + " unInit() status " + status);
		if (testCase) {
			TestLog.info(mainClassName + " unInit() Test case PASS");
			setResult(PASS);
		} else {
			TestLog.info(mainClassName + " unInit() Test case FAIL");
			setResult(FAIL);
		}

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

		TestLog.debug("[onPlannerEvent] Entry");

		if (event instanceof PlannerUpdateEvent) {
			TestLog.debug("[onPlannerEvent] getBookingType "
					+ ((PlannerUpdateEvent) event).getBookingType());
			TestLog.debug("[onPlannerEvent]getEventType  "
					+ ((PlannerUpdateEvent) event).getEventType());
			updateEvent = (PlannerUpdateEvent) event;
			if (updateEvent.getBookingType() == BookingType.RECORD
					&& updateEvent.getEventType() == PlannerUpdateEvent.PLANNER_UPDATE_EVENT_TYPE_BOOKED) {
				TestLog.debug("PLANNER_UPDATE_EVENT_TYPE_BOOKED");
				TestLog.debug("Locator" + updateEvent.getLocator());

			}

		} else {

			TestLog.debug("Event is update notification event");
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
		if (gsResult != null) {
			TestLog.info(mainClassName + " " + " Global search result "
					+ gsResult.size());
			if (gsResult.size() > 0)
				testCase = true;

			for (int i = 0; i < gsResult.size(); i++) {
				gsResultsOne = (SearchResultItem) gsResult.elementAt(i);
				Content content = (Content) gsResultsOne.getContent();
				Event event = (Event) content;
				TestLog.info(mainClassName + " " + "Name: "
						+ event.getEventName() + "  Start Time: "
						+ event.getEventStartTime());
			}
		} else {

			TestLog.info(mainClassName + "onGlobalSearchRetrieval() "
					+ "Result size SHOULD BE ONE.FAIL");
		}

		plannerRequest = pPMHelper1.createplannerRequestForDeleteSeries(
				(XTVEventLocator) updateEvent.getLocator(), this);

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
