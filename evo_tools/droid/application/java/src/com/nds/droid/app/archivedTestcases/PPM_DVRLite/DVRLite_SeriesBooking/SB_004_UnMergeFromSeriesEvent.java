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

import com.nds.core.content.Content;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.app.testcases.PPM.PPMHelper.PPMContantFields;
import com.nds.droid.app.testcases.PPM.PPMHelper.PPMHelper1;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidLocatorException;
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
import com.nds.epg.si.event.Event;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.si.service.Service;
import com.nds.epg.si.service.ServiceList;
import com.nds.epg.xtvsi.XTVEventLocator;

/**
 * Book a series event for recording. When got the XTV locator in
 * onPlannerEvent(), delete the particular event. Get the series Locator as well
 * in mean time when you get OnplannerEvent() for next event in the series. In
 * onPlannerRepsonse() for delete, book the same event for single record. On
 * onPlannerEvent() of single book,
 * 
 */

public class SB_004_UnMergeFromSeriesEvent extends TestCase implements
		PlannerRequestListener, PlannerEventListener, GlobalSearchListener {
	private String mainClassName = "SB_004_UnMergeFromSeriesEvent ";
	private PPMHelper1 pPMHelper1;
	private PlannerRequest plannerRequest;
	private EventLocator dvbEventLocator;
	private ServiceList serList;
	private int indexOfService;
	private Service service;
	private String dvbEventName;
	private boolean singleBookSent;
	Event Dvbevent;
	private boolean requestForDeleteSent;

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

	private boolean testCase = true;
	private XTVEventLocator singleLoc;
	private boolean searchForCleanup;;

	/**
	 * execute(): Get the service list and event list. Get the event and
	 * register for respective listeners Send the booking request
	 * */
	public void execute() {
		TestLog.info(mainClassName + " execute() entry");

		if (singleBookSent) {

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
					.setEventStatus(ContentFilterConstants.EVENT_STATUS_BOOKED_FOR_RECORDING_MASK);
			globalSearchFilter.setDVRFilters(dvrFilters);

			globalSearchProvider = pPMHelper1.getGSProvider(globalSearchFilter,
					this);
			try {
				TestLog.info("SEARCH FOR SINGLE NOT PRESENT AND SERIES CLEANUP");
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

	}

	/**
	 * Init(): Get the service for booking and tune to it
	 * */
	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info(mainClassName + " init() entry");
		boolean status = false;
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
		Dvbevent = pPMHelper1.getFutureSeriesEvent(service, isFutureEvent,
				isSeriesEvent);
		dvbEventName = Dvbevent.getEventName();
		TestLog.info("dvbEventName: " + dvbEventName);
		dvbEventLocator = Dvbevent.getEventLocator();
		if (dvbEventLocator != null)
			plannerRequest = pPMHelper1.createplannerRequestForSeries(
					dvbEventLocator, this);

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

		return status;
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
		Event event = null;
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

			for (int i = 0; i < gsResult.size(); i++) {
				gsResultsOne = (SearchResultItem) gsResult.elementAt(i);
				content = (Content) gsResultsOne.getContent();
				event = (Event) content;
				EventLocator eventLocator = (XTVEventLocator) event
						.getEventLocator();

				if (!searchForCleanup) {
					try {
						if (singleLoc
								.compareLocator((XTVEventLocator) eventLocator)) {

							testCase = false;
						}

					} catch (InvalidLocatorException e) {
						TestLog.info(mainClassName
								+ " "
								+ gsaClassName
								+ ":onGlobalSearchRetrieval (): InvalidLocatorException ");
						testCase = false;
					}

					plannerRequest = pPMHelper1
							.createplannerRequestForDeleteSeries(
									(XTVEventLocator) event.getEventLocator(),
									this);

					try {
						plannerRequest.send();
						TestLog.info("SENT PLANNER REQUEST FOR DELETE SERIES");
						stall(PPMContantFields.WAIT_TIME_FOR_EVENT_BOOK);
					} catch (PlannerException e) {
						TestLog.info(mainClassName
								+ " execute() PlannerException while sending request  "
								+ e.getMessageId());
					}

				} else {

					plannerRequest = pPMHelper1.createplannerRequestForDelete(
							(XTVEventLocator) event.getEventLocator(), this);

					try {
						plannerRequest.send();
						TestLog.info("SENT PLANNER REQUEST FOR SINGLE SERIES");
						stall(PPMContantFields.WAIT_TIME_FOR_EVENT_BOOK);
					} catch (PlannerException e) {
						TestLog.info(mainClassName
								+ " execute() PlannerException while sending request  "
								+ e.getMessageId());
					}

				}
			}

		} else {

			TestLog.info(mainClassName + " " + gsaClassName
					+ ":onGlobalSearchRetrieval ():GSRESULT ZERO. TEST FAIL.");
			testCase = false;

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

	public void onPlannerEvent(PlannerEvent event) {

		TestLog.debug("[onPlannerEvent] Entry ");

		if (!(event instanceof PlannerUpdateEvent)) {

			TestLog.debug("Event is not record notification event");
			return;
		}

		TestLog.debug("[onPlannerEvent] getBookingType "
				+ ((PlannerUpdateEvent) event).getBookingType());
		TestLog.debug("[onPlannerEvent]getEventType  "
				+ ((PlannerUpdateEvent) event).getEventType());

		if (((PlannerUpdateEvent) event).getBookingType() == PlannerUpdateEvent.PLANNER_UPDATE_EVENT_TYPE_BOOKED
				&& !requestForDeleteSent) {
			singleLoc = (XTVEventLocator) event.getLocator();
			plannerRequest = pPMHelper1.createplannerRequestForDelete(
					singleLoc, this);
			try {
				plannerRequest.send();
				TestLog.debug("[onPlannerEvent] SENT SINGLE DELETE REQUEST ");
				requestForDeleteSent = true;
				stall(PPMContantFields.WAIT_TIME_FOR_EVENT_DELETE);
			} catch (PlannerException e) {
				TestLog.info(" recordNotification() PlannerException "
						+ e.getMessageId());
			}

		}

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

		} else if (event.getRequestStatus() == PlannerRequestStatus.SUCCESS
				&& ((event.getPlannerRequest()).getRequestInfo()
						.getRequestType()) == PlannerRequestType.CANCEL_BOOKING) {

			if (!singleBookSent) {
				TestLog.info(mainClassName
						+ "onPlannerResponse UNMERGING FROM SERIES SUCCESS. BOOK FOR SINGLE NOW ");
				if (dvbEventLocator != null)
					plannerRequest = pPMHelper1.createPlannerRequestforRecord(
							dvbEventLocator, this);

				try {

					plannerRequest.send();
					singleBookSent = true;
					TestLog.info("Sent planner request. Wait for event to book");
					stall(PPMContantFields.WAIT_TIME_FOR_EVENT_BOOK);
				} catch (PlannerException e) {
					TestLog.info(mainClassName
							+ " execute() PlannerException while sending request  "
							+ e.getMessageId());
				}
			} else if (!searchForCleanup) {

				TestLog.info(mainClassName
						+ "onPlannerResponse DELETING SERIES EVENT SUCCESS. GSA SEARCH FOR SINGLE ");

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
						.setEventStatus(ContentFilterConstants.EVENT_STATUS_BOOKED_FOR_RECORDING_MASK);
				globalSearchFilter.setDVRFilters(dvrFilters);

				globalSearchProvider = pPMHelper1.getGSProvider(
						globalSearchFilter, this);
				try {
					TestLog.info("SEARCH FOR SINGLE CLEANUP");
					globalSearchProvider.startSearch();
					searchForCleanup = true;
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

	/**
	 * uninit: Clean-up and de-register all the listeners
	 * */

	public void unInit() {
		TestLog.info(mainClassName + " unInit() Entry");
		TestLog.info(mainClassName + " unInit() requestForDeleteSent"
				+ requestForDeleteSent);
		TestLog.info(mainClassName + " unInit() singleBookSent"
				+ singleBookSent);
		TestLog.info(mainClassName + " unInit() searchForCleanup"
				+ searchForCleanup);
		TestLog.info(mainClassName + " unInit() testCase " + testCase);

		if (globalSearchProvider != null) {
			try {

				globalSearchProvider.dispose();
			} catch (GlobalSearchException e) {
				TestLog.info(mainClassName + " unInit() GlobalSearchException"
						+ e.getMessageId());
			}
		}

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

}
