/*****************************************************************************
 *  Copyright (c) 2013  : Cisco Video Technologies India Pvt Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in Cisco Video Technologies India Pvt Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 * 	 Project Name   	:	 PPM         
 * 	 Task/Module Name 	:	 Personal  Planner Management
 * 	 File Name			:	 REC_010_ExceedMaxNoOfSimultaneousbooking
 * 	 Author				:	 silambarasanm                  
 * 	 Date				:	 June 3, 2013          
 *****************************************************************************
 */
package com.nds.droid.app.testcases.PPM_DVRLite.DVRLite_Recording;

import java.util.Hashtable;

import com.nds.core.content.Content;
import com.nds.droid.app.helper.RecordHelper;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.app.testcases.PPM_DVRLite.DVRLite_PPMHelper.PPMContantFields;
import com.nds.droid.app.testcases.PPM_DVRLite.DVRLite_PPMHelper.PPMHelper1;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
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
import com.nds.epg.ppm.PlannerParam.BookingStrategy;
import com.nds.epg.ppm.PlannerParam.BookingType;
import com.nds.epg.ppm.PlannerRequest;
import com.nds.epg.ppm.PlannerRequestInfo;
import com.nds.epg.ppm.PlannerRequestListener;
import com.nds.epg.ppm.PlannerRequestParamType;
import com.nds.epg.ppm.PlannerRequestStatus;
import com.nds.epg.ppm.PlannerRequestType;
import com.nds.epg.ppm.PlannerResponseEvent;
import com.nds.epg.si.event.DVBEventFilter;
import com.nds.epg.si.event.DVBEventList;
import com.nds.epg.si.event.Event;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.si.service.Service;
import com.nds.epg.si.service.ServiceList;
import com.nds.epg.stream.StreamState;
import com.nds.epg.stream.StreamType;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.XTVEvent;

/**
 * Book multiple number of events that surpasses the maximum limit. Check the
 * number of events booked. It should not be more than allowed number of events
 * can book.
 */
public class REC_024_ExceedMaxNoOfSimultaneousbooking extends TestCase
		implements PlannerRequestListener, GlobalSearchListener,
		PlannerEventListener {
	private String mainClassName = "REC_024_ExceedMaxNoOfSimultaneousbooking ";
	private PPMHelper1 pPMHelper1;
	private PlannerRequest plannerRequest;
	private Hashtable reqTable;
	private PlannerRequestInfo plannerRequestInfo;
	private EventLocator dvbEventLocator;
	private ServiceList serList;
	private int indexOfService;
	private Service service;
	private Service service1;
	private int targetType;
	private Event event;
	private ServiceSelector serviceSelector;

	private int bookingFailedCnt;
	private int eventDeleteFailedCnt;
	private int eventDeletedCnt;
	private int bookingSuccessCnt;

	private int sourceType;
	private int searchField;
	private GlobalSearchFilter globalSearchFilter;
	private String languageCode;
	private GlobalSearchProvider globalSearchProvider;
	private boolean retrieveStatus;
	private boolean maxBookReached;
	private SearchResultItem gsResultsOne;
	private GlobalSearchResultList gsResult;
	private int sourceOfResults;
	DVBEventList eventList;
	DVBEventList eventList1;
	private Event dvbevent;
	private int plannerRequestCount;
	private int plannerrequestofSecondService;

	/**
	 * <li>Get service list</li> <li>tune to required service from service list</li>
	 * <li>wait for notification</li>
	 * */
	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info(mainClassName + " init() entry");
		boolean status = false;
		RecordHelper recordHelper = null;
		recordHelper = new RecordHelper();
		try {
			recordHelper.deleteAllRecords();
		} catch (InvalidParameterException e1) {
			TestLog.info(mainClassName
					+ " init() Delete Record Invalid Parameter exception"
					+ e1.getMessage());
		} catch (BookingException e1) {
			TestLog.info(mainClassName
					+ " init() Delete Record Booking exception"
					+ e1.getMessage());
		}
		plannerRequestCount = 0;
		serviceSelector = new ServiceSelector();
		serList = serviceSelector.getServiceList();
		TestLog.info(mainClassName + " init() serList size " + serList.size());
		try {
			indexOfService = serList
					.findService(PPMContantFields.SERVICE_NUMBER_104);
			service = (Service) serList.elementAt(indexOfService);
			indexOfService = serList
					.findService(PPMContantFields.SERVICE_NUMBER_103);
			service1 = (Service) serList.elementAt(indexOfService);
			indexOfService = serList
					.findService(PPMContantFields.SERVICE_NUMBER_103);

		} catch (Exception e) {
			TestLog.info(mainClassName + " init() Exception");
			PPMHelper1.PrintException(e, mainClassName);
			return false;
		}

		TestLog.info(mainClassName + " init()  : targetType " + targetType);

		pPMHelper1 = PPMHelper1.getInstance(this);

		DVBEventFilter eventFilter = (DVBEventFilter) DVBEventFilter
				.getDVBEventFilter();

		try {
			eventFilter.setEventFilterMaxEvent(PPMContantFields.MAX_NO_BOOKING);
			eventList = (DVBEventList) service.getServiceEventList(eventFilter);
			eventList1 = (DVBEventList) service1
					.getServiceEventList(eventFilter);
			TestLog.info(mainClassName + " init() eventList" + eventList.size());
			TestLog.info(mainClassName + " init() eventList1"
					+ eventList1.size());

		} catch (Exception e1) {
			TestLog.info(mainClassName + " init() InvalidParameterException ");
			PPMHelper1.PrintException(e1, mainClassName);
			return false;

		}
		reqTable = new Hashtable();
		/* Exceed Max bookings */
		if ((eventList.size() + eventList1.size()) > 150) {

			event = (Event) eventList.elementAt(plannerRequestCount++);
			TestLog.info("Event name" + event.getEventName());
			dvbEventLocator = event.getEventLocator();
			TestLog.info("dvbEventLocator" + dvbEventLocator);
			if (dvbEventLocator != null)
				reqTable.put(new Integer(PlannerRequestParamType.LOCATOR),
						dvbEventLocator);
			reqTable.put(new Integer(
					PlannerRequestParamType.DVB_EVENT_INFORMATION), event);
			TestLog.debug("LOCATOR");
			// set the target type
			reqTable.put(new Integer(PlannerRequestParamType.TARGET_TYPE),
					new Integer((PlannerParam.TargetType.LOCAL_PVR)));
			TestLog.debug("TARGET_TYPE");
			// set the booking strategy
			reqTable.put(new Integer(PlannerRequestParamType.BOOKING_STRATEGY),
					new Integer(BookingStrategy.SCHEDULE));
			// set the booking type
			reqTable.put(new Integer(PlannerRequestParamType.BOOKING_TYPE),
					new Integer(BookingType.RECORD));
			TestLog.debug("BOOKING_TYPE");
			// get planner request info from helper class
			plannerRequestInfo = pPMHelper1.getPlannerRequestInfo(
					PlannerRequestType.BOOK, reqTable);
			TestLog.debug("plannerRequestInfo");
			// get planner request from helper class
			plannerRequest = pPMHelper1.getPlannerRequestInstance(this,
					plannerRequestInfo);
			TestLog.debug("plannerRequest");
			try {
				plannerRequest.send();
				status = true;
				TestLog.debug("Planner Request Sent INIT"
						+ (plannerRequestCount + plannerrequestofSecondService));
				stall(PPMContantFields.WAIT_TIME_FOR_EVENT_BOOK);

			} catch (PlannerException e) {
				TestLog.info(mainClassName
						+ " init() PlannerException while sending request  "
						+ e.getMessageId());
				return false;
			} catch (IllegalArgumentException e) {
				TestLog.info(mainClassName
						+ " init() InvalidParameterException ");
				return false;
			}

		} else {
			TestLog.info(mainClassName
					+ " execute() EventList size is not greater than 150 ");
		}

		return status;
	}

	/**
	 * <li>if tune is success get current locator</li> <li>check user
	 * subscription status</li> <li>create Planner Request info object with
	 * target Network PVR and request type BOOK</li> <li>create Planner Request
	 * object</li> <li>send a query</li>
	 * */

	public void execute() {
		TestLog.info(mainClassName + " execute() entry :");

		sourceType = SourceType.RECORDED; // ParameterExtractor.getIntParamValue(tcp,
											// "sourceType");
		searchField = 1; // ParameterExtractor.getIntParamValue(tcp,"searchField");
		languageCode = "eng"; // ParameterExtractor.getStringParamValue(tcp,"languageCode");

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
				.setEventStatus(ContentFilterConstants.EVENT_STATUS_BOOKED_FOR_RECORDING_MASK);

		globalSearchFilter.setDVRFilters(dvrFilters);

		globalSearchProvider = pPMHelper1.getGSProvider(globalSearchFilter,
				this);

		try {
			globalSearchProvider.startSearch();
			TestLog.info(mainClassName
					+ " execute() start search : wait for notification");
			stall(PPMContantFields.GSA_WIATING_TIME);
		} catch (GlobalSearchException e) {
			TestLog.info(mainClassName
					+ " streamStateChanged() GlobalSearchException while starting search "
					+ e.getMessageId());
			e.printStackTrace();
		}

	}

	/**
	 * <li>destroy all instance which is used in test case</li> <li>set the
	 * result</li> <li>initialize all object which is used in test cases to NULL
	 * </li> <li>create Planner Request object</li>
	 * 
	 * */

	public void unInit() {
		TestLog.info(mainClassName + " unInit() Entry");
		TestLog.info(mainClassName + " unInit() Event Booking Sucess Count"
				+ bookingSuccessCnt);
		TestLog.info(mainClassName + " unInit() Event Booking Failed Count"
				+ bookingFailedCnt);
		TestLog.info(mainClassName + " unInit() Event Delete Sucess Count"
				+ eventDeletedCnt);
		TestLog.info(mainClassName + " unInit() Event Delete Failed Count"
				+ eventDeleteFailedCnt);

		boolean status = pPMHelper1.destroyInstances(this);
		try {
			globalSearchProvider.dispose();
		} catch (GlobalSearchException e) {
			TestLog.info(mainClassName
					+ "notifyPlannerRespons(): GlobalSearchException  ");
		}
		stall(PPMContantFields.GSA_WIATING_TIME);

		TestLog.info(mainClassName + " unInit() status " + status);
		if (maxBookReached) {
			TestLog.info(mainClassName + " unInit() Test case PASS");
			setResult(PASS);
		} else {
			TestLog.info(mainClassName + " unInit() Test case FAIL");
			setResult(FAIL);
		}

		eventList1 = null;
		eventList = null;
		globalSearchFilter = null;
		plannerRequestInfo = null;
		gsResultsOne = null;
		reqTable = null;
		serList = null;
		service = null;
		pPMHelper1 = null;
		globalSearchProvider = null;
		dvbEventLocator = null;
		serviceSelector = null;
		gsResult = null;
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
	 */
	public void onPlannerResponse(PlannerResponseEvent event) {

		TestLog.info(mainClassName
				+ " notifyPlannerResponse() Get Request Status "
				+ event.getRequestStatus());
		TestLog.info(mainClassName
				+ " notifyPlannerResponse() Get Request Type "
				+ event.getPlannerRequest().getRequestInfo().getRequestType());
		TestLog.info(mainClassName
				+ " notifyPlannerResponse()plannerRequestCount,plannerrequestofSecondService"
				+ plannerRequestCount + "," + plannerrequestofSecondService);

		boolean isDestroyed = pPMHelper1.destroyPlannerRequest(event
				.getPlannerRequest());
		TestLog.info(mainClassName + "notifyPlannerResponse isDestroyed "
				+ isDestroyed);
		if (event.getRequestStatus() == PlannerRequestStatus.SUCCESS
				&& event.getPlannerRequest().getRequestInfo().getRequestType() == PlannerRequestType.BOOK) {
			TestLog.info(mainClassName
					+ "notifyPlannerResponse Booking is sucess :  ");

			bookingSuccessCnt++;

			if (plannerRequestCount < eventList.size()) {
				TestLog.info(mainClassName
						+ "onPlannerResponse TAKING FROM FIRST SERVICE ");
				dvbevent = (Event) eventList.elementAt(plannerRequestCount++);

			} else {
				TestLog.info(mainClassName
						+ "onPlannerResponse TAKING FROM SECOND SERVICE ");
				dvbevent = (Event) eventList1
						.elementAt(plannerrequestofSecondService++);
			}

			TestLog.info("Event name" + dvbevent.getEventName());
			dvbEventLocator = dvbevent.getEventLocator();
			TestLog.info("dvbEventLocator" + dvbEventLocator);
			if (dvbEventLocator != null)
				reqTable.put(new Integer(PlannerRequestParamType.LOCATOR),
						dvbEventLocator);
			reqTable.put(new Integer(
					PlannerRequestParamType.DVB_EVENT_INFORMATION), dvbevent);
			TestLog.debug("LOCATOR");
			// set the target type
			reqTable.put(new Integer(PlannerRequestParamType.TARGET_TYPE),
					new Integer((PlannerParam.TargetType.LOCAL_PVR)));
			TestLog.debug("TARGET_TYPE");

			// set the booking strategy
			reqTable.put(new Integer(PlannerRequestParamType.BOOKING_STRATEGY),
					new Integer(BookingStrategy.SCHEDULE));

			// set the booking type
			reqTable.put(new Integer(PlannerRequestParamType.BOOKING_TYPE),
					new Integer(BookingType.RECORD));
			TestLog.debug("BOOKING_TYPE");
			// get planner request info from helper class
			plannerRequestInfo = pPMHelper1.getPlannerRequestInfo(
					PlannerRequestType.BOOK, reqTable);
			TestLog.debug("plannerRequestInfo");
			// get planner request from helper class
			plannerRequest = pPMHelper1.getPlannerRequestInstance(this,
					plannerRequestInfo);
			TestLog.debug("plannerRequest");
			try {
				plannerRequest.send();
				TestLog.debug("Planner Request Sent BOOK SUCCESS PART"
						+ (plannerRequestCount + plannerrequestofSecondService));
				stall(PPMContantFields.WAIT_TIME_FOR_EVENT_BOOK);

			} catch (PlannerException e) {
				TestLog.info(mainClassName
						+ " execute() PlannerException while sending request  "
						+ e.getMessageId());

			} catch (IllegalArgumentException e) {
				TestLog.info(mainClassName
						+ " execute() InvalidParameterException ");

			}

		} else if (event.getRequestStatus() == PlannerRequestStatus.SUCCESS
				&& event.getPlannerRequest().getRequestInfo().getRequestType() == PlannerRequestType.CANCEL_BOOKING) {
			TestLog.info(mainClassName
					+ "notifyPlannerResponse deleteing an event is sucess ");

			eventDeletedCnt++;

		} else if (event.getRequestStatus() == PlannerRequestStatus.FAILED
				&& event.getPlannerRequest().getRequestInfo().getRequestType() == PlannerRequestType.BOOK) {
			TestLog.info(mainClassName
					+ "notifyPlannerResponse Booking is fail : Test cases fail");
			bookingFailedCnt++;

			if (plannerRequestCount <= eventList.size()) {
				dvbevent = (Event) eventList.elementAt(plannerRequestCount++);
				TestLog.info(mainClassName
						+ "onPlannerResponse TAKING FROM FIRST SERVICE ");

			} else { // if((plannerrequestofSecondService) <=
						// (eventList1.size())){
				TestLog.info(mainClassName
						+ "onPlannerResponse TAKING FROM SECOND SERVICE ");
				dvbevent = (Event) eventList1
						.elementAt(plannerrequestofSecondService++);
				TestLog.info(mainClassName
						+ "onPlannerResponse TAKING FROM SECOND SERVICE ");
			}
			/*
			 * else if((plannerrequestofThirdService) <= (eventList2.size())){
			 * 
			 * dvbevent = (Event) eventList2
			 * .elementAt(plannerrequestofThirdService++);
			 * TestLog.info(mainClassName +
			 * "onPlannerResponse TAKING FROM THIRD SERVICE "); }
			 */
			TestLog.info("Event name" + dvbevent.getEventName());
			dvbEventLocator = dvbevent.getEventLocator();
			TestLog.info("dvbEventLocator" + dvbEventLocator);
			if (dvbEventLocator != null)
				reqTable.put(new Integer(PlannerRequestParamType.LOCATOR),
						dvbEventLocator);
			reqTable.put(new Integer(
					PlannerRequestParamType.DVB_EVENT_INFORMATION), dvbevent);
			TestLog.debug("LOCATOR");
			// set the target type
			reqTable.put(new Integer(PlannerRequestParamType.TARGET_TYPE),
					new Integer((PlannerParam.TargetType.LOCAL_PVR)));
			TestLog.debug("TARGET_TYPE");

			// set the booking strategy
			reqTable.put(new Integer(PlannerRequestParamType.BOOKING_STRATEGY),
					new Integer(BookingStrategy.SCHEDULE));

			// set the booking type
			reqTable.put(new Integer(PlannerRequestParamType.BOOKING_TYPE),
					new Integer(BookingType.RECORD));
			TestLog.debug("BOOKING_TYPE");
			// get planner request info from helper class
			plannerRequestInfo = pPMHelper1.getPlannerRequestInfo(
					PlannerRequestType.BOOK, reqTable);
			TestLog.debug("plannerRequestInfo");
			// get planner request from helper class
			plannerRequest = pPMHelper1.getPlannerRequestInstance(this,
					plannerRequestInfo);
			TestLog.debug("plannerRequest");
			try {
				plannerRequest.send();
				TestLog.debug("Planner Request Sent BOOK SUCCESS PART"
						+ (plannerRequestCount + plannerrequestofSecondService));
				stall(PPMContantFields.WAIT_TIME_FOR_EVENT_BOOK);

			} catch (PlannerException e) {
				TestLog.info(mainClassName
						+ " execute() PlannerException while sending request  "
						+ e.getMessageId());

			} catch (IllegalArgumentException e) {
				TestLog.info(mainClassName
						+ " execute() InvalidParameterException ");

			}

		} else if (event.getRequestStatus() == PlannerRequestStatus.FAILED
				&& event.getPlannerRequest().getRequestInfo().getRequestType() == PlannerRequestType.CANCEL_BOOKING) {

			eventDeleteFailedCnt++;
		} else if (event.getRequestStatus() == PlannerRequestStatus.MAXIMUM_BOOKINGS
				&& event.getPlannerRequest().getRequestInfo().getRequestType() == PlannerRequestType.BOOK) {

			maxBookReached = true;
		}

		else {

			TestLog.info(mainClassName
					+ "notifyPlannerResponse WEIRD RESPONSE. CHECK FOR ERROR");
		}

	}

	/**
	 * Notification whenever there is a change in the stream state. For e.g, a
	 * new stream has just been started or stopped. NOTE: The application MUST
	 * get a new instance of the stream from the StreamManager upon receiving
	 * STREAM_STARTED notification.
	 * 
	 * STREAM_STARTED notification is sent, when: - LIVE StreamType is started
	 * as a result of the successful call to StreamManager.tune - PLAYBACK
	 * StreamType is started as a result of the successful call to
	 * StreamManager.tune or StreamManager.playback - RB_PLAYBACK StreamType is
	 * started as a result of a successful call to StreamManager.tune or
	 * Stream.setSpeed
	 * 
	 * 
	 * @param streamType
	 *            type of the stream (LIVE or PLAYBACK or RB_PLAYBACK)
	 * @see com.nds.epg.stream.StreamType
	 * @param newState
	 *            the new state of the stream (STARTED or STOPPED or
	 *            START_FAILED or PAUSED)
	 * 
	 */
	public void streamStateChanged(int streamType, int newState) {

		TestLog.info(mainClassName + " streamStateChanged() streamtype "
				+ streamType + " newState " + newState);

		if (streamType == StreamType.LIVE
				&& newState == StreamState.STREAM_STATE_STARTED) {
		}

	}

	public void onGlobalSearchClose(GlobalSearchProvider globalSearchProvider,
			int status) {
		PPMHelper1.printGlobalSearchStatus(status, "onGlobalSearchClose");
		TestLog.info(mainClassName + "onGlobalSearchClose ");

	}

	public void onGlobalSearchError(GlobalSearchProvider globalSearchProvider,
			int status) {
		PPMHelper1.printGlobalSearchStatus(status, "onGlobalSearchError");
		TestLog.info(mainClassName + " " + "onGlobalSearchError ");
	}

	public void onGlobalSearchExpand(GlobalSearchProvider globalSearchProvider,
			int status) {
		PPMHelper1.printGlobalSearchStatus(status, "onGlobalSearchExpand");
		TestLog.info(mainClassName + " ");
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

			TestLog.info(mainClassName + " " + " Global search result size "
					+ gsResult.size());
			for (int i = 0; i < gsResult.size(); i++) {
				gsResultsOne = (SearchResultItem) gsResult.elementAt(i);
				TestLog.info(mainClassName + " " + "CurrentIndex: "
						+ gsResult.getCurrentIndex());
				pPMHelper1.printGlobalSearchResult(gsResultsOne);
				sourceOfResults = gsResultsOne.getContent().getSource();
				TestLog.info(mainClassName + " " + "sourceOfResults: "
						+ sourceOfResults);
				try {
					Content content = (Content) gsResultsOne.getContent();
					TestLog.info(mainClassName + " "
							+ ":onGlobalSearchRetrieval (): Content Source: "
							+ content.getSource());
					Event event = (Event) content;
					EventLocator eventLocator = (EventLocator) event
							.getEventLocator();

					if (event instanceof XTVEvent) {
						TestLog.info(mainClassName
								+ " "
								+ ":onGlobalSearchRetrieval (): event is XTV event ");
					} else {
						TestLog.info(mainClassName
								+ " "
								+ ":onGlobalSearchRetrieval (): event is not XTV event ");
						continue;
					}
					reqTable.clear();
					if (eventLocator != null) {
						// set the Locator
						reqTable.put(new Integer(
								PlannerRequestParamType.LOCATOR), eventLocator);
						// set the target type
						reqTable.put(new Integer(
								PlannerRequestParamType.TARGET_TYPE),
								new Integer(PlannerParam.TargetType.LOCAL_PVR));

						// set the booking type
						reqTable.put(
								new Integer(
										PlannerRequestParamType.CANCELLATION_TYPE),
								new Integer(BookingCancellationType.DELETE_ITEM));

						// get planner request info from helper class
						plannerRequestInfo = pPMHelper1.getPlannerRequestInfo(
								PlannerRequestType.CANCEL_BOOKING, reqTable);

						// get planner request from helper class
						plannerRequest = pPMHelper1.getPlannerRequestInstance(
								this, plannerRequestInfo);
						plannerRequest.send();
						stall(PPMContantFields.WAIT_TIME_FOR_EVENT_BOOK);
					} else {
						TestLog.info(mainClassName
								+ " "
								+ " onGlobalSearchRetrieval() : event locator is null ");
					}
				} catch (Exception e) {
					TestLog.info(mainClassName + " "
							+ " onGlobalSearchRetrieval() : Exception ");
					PPMHelper1.PrintException(e, mainClassName);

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

	public void onPlannerEvent(PlannerEvent plannerEvent) {

	}

}
