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
 * 	 File Name			:	 REC_018_StopAlreadyStoppedEvent            
 * 	 Author				:	 silambarasanm	                  
 * 	 Date				:	 June 3,2013           
 *****************************************************************************
 */
package com.nds.droid.app.testcases.PPM.Recording;

import java.util.Hashtable;

import com.nds.core.content.Content;
import com.nds.droid.app.helper.RecordHelper;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.app.helper.TimerListener;
import com.nds.droid.app.helper.TimerManager;
import com.nds.droid.app.testcases.PPM.PPMHelper.PPMContantFields;
import com.nds.droid.app.testcases.PPM.PPMHelper.PPMHelper1;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidLocatorException;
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
import com.nds.epg.ppm.PlannerRecordEvent;
import com.nds.epg.ppm.PlannerRequest;
import com.nds.epg.ppm.PlannerRequestInfo;
import com.nds.epg.ppm.PlannerRequestListener;
import com.nds.epg.ppm.PlannerRequestParamType;
import com.nds.epg.ppm.PlannerRequestStatus;
import com.nds.epg.ppm.PlannerRequestType;
import com.nds.epg.ppm.PlannerResponseEvent;
import com.nds.epg.ppm.PlannerResponseExtraData;
import com.nds.epg.si.event.DVBEvent;
import com.nds.epg.si.event.Event;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.si.service.Service;
import com.nds.epg.si.service.ServiceList;
import com.nds.epg.stream.StreamState;
import com.nds.epg.stream.StreamType;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.IPEvent;
import com.nds.epg.xtvsi.RecordStatus;
import com.nds.epg.xtvsi.XTVEvent;
import com.nds.epg.xtvsi.XTVEventLocator;

/**
 * Book an event for record. While recording, stop the record. Try to stop the
 * record again.
 * 
 */
public class REC_018_StopAlreadyStoppedEvent extends TestCase implements
		PlannerRequestListener, PlannerEventListener, GlobalSearchListener,
		TimerListener {
	private String mainClassName = "REC_018_StopAlreadyStoppedEvent ";
	private ServiceSelector serviceSelector;
	private PPMHelper1 pPMHelper1;
	private PlannerRequest plannerRequest;
	private Hashtable reqTable;
	private PlannerRequestInfo plannerRequestInfo;
	private EventLocator dvbEventLocator;
	private EventLocator xTVEventLocator;
	private ServiceList serList;
	private int indexOfService;
	private Service service;

	private int targetType;
	private boolean eventstopSucess;
	private int sourceType;
	private int searchField;
	private GlobalSearchFilter globalSearchFilter;
	private String languageCode;
	private GlobalSearchProvider globalSearchProvider;
	private boolean retrieveStatus;
	private SearchResultItem gsResultsOne;
	private GlobalSearchResultList gsResult;

	private boolean bookingSucess;
	private boolean recordStopedRecieved1;
	private int sourceOfResults;
	private boolean secondstopinitiated;
	private boolean secondstopSucess;

	private TimerManager timerManager;
	private Event event;

	/**
	 * <li>Get service list</li> <li>tune to required service from service list</li>
	 * <li>wait for notification</li>
	 * */
	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info(mainClassName + " init() entry");
		boolean status = false;
		RecordHelper recordHelper = null;
		recordHelper = new RecordHelper();
		timerManager = TimerManager.getInstace();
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
		serviceSelector = new ServiceSelector();
		serList = serviceSelector.getServiceList();
		TestLog.info(mainClassName + " init() serList size " + serList.size());
		try {
			indexOfService = serList
					.findService(PPMContantFields.SERVICE_NUMBER_101);

			service = (Service) serList.elementAt(indexOfService);
			status = true;

		} catch (Exception e) {
			TestLog.info(mainClassName + " init() Exception ");
			PPMHelper1.PrintException(e, mainClassName);
			status = false;
		}
		boolean isSeriesEvent = false;
		boolean isFutureEvent = false;
		/* Get current event */

		pPMHelper1 = PPMHelper1.getInstance(this);

		event = pPMHelper1.getEvent(service, isFutureEvent, isSeriesEvent);
		stall(40 * 1000);

		try {
			timerManager.registerTimerListener(this);
			if (pPMHelper1.checkForBoundaryCondition(event) == -1) {

				timerManager.setWaitTime(30 * 1000);

			} else {
				timerManager.setWaitTime(10);
			}
		} catch (InvalidParameterException e) {
			TestLog.info(mainClassName
					+ " execute() Exception checkForBoundaryCondition");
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
		TestLog.info(mainClassName + " execute() entry ");

		try {

			reqTable.clear();
			if (xTVEventLocator != null) {
				// set the Locator
				reqTable.put(new Integer(PlannerRequestParamType.LOCATOR),
						xTVEventLocator);
				// set the target type
				reqTable.put(new Integer(PlannerRequestParamType.TARGET_TYPE),
						new Integer(PlannerParam.TargetType.LOCAL_PVR));

				// set the booking type
				reqTable.put(new Integer(
						PlannerRequestParamType.CANCELLATION_TYPE),
						new Integer(BookingCancellationType.DELETE_ITEM));

				// get planner request info from helper class
				plannerRequestInfo = pPMHelper1.getPlannerRequestInfo(
						PlannerRequestType.CANCEL_BOOKING, reqTable);

				// get planner request from helper class
				plannerRequest = pPMHelper1.getPlannerRequestInstance(this,
						plannerRequestInfo);
				plannerRequest.send();
				stall(PPMContantFields.WAIT_TIME_FOR_EVENT_BOOK);

			} else {
				TestLog.info(mainClassName
						+ " execute() eventLocator NULL Cannot Delete");
			}

		} catch (Exception e) {
			TestLog.info(mainClassName + "execute(): Exception ");

		}

		TestLog.info(mainClassName + " execute() exit ");
	}

	/**
	 * <li>destroy all instance which is used in test case</li> <li>set the
	 * result</li> <li>initialize all object which is used in test cases to NULL
	 * </li> <li>create Planner Request object</li>
	 * 
	 * */

	public void unInit() {
		TestLog.info(mainClassName + " unInit() Entry");

		TestLog.info(mainClassName + " unInit() bookingSucess " + bookingSucess);
		TestLog.info(mainClassName + " unInit() secondstopinitiated "
				+ secondstopinitiated);
		TestLog.info(mainClassName + " unInit() eventstopSucess "
				+ eventstopSucess);
		TestLog.info(mainClassName + " unInit() secondstopSucess "
				+ secondstopSucess);
		timerManager.deRegisterTimerListener(this);
		boolean status = pPMHelper1.destroyInstances(this);

		TestLog.info(mainClassName + " unInit() status " + status);
		if (!secondstopSucess) {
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
	 */
	public void onPlannerResponse(PlannerResponseEvent event) {
		TestLog.info(mainClassName
				+ " notifyPlannerResponse() planner response Event "
				+ event.getRequestStatus());
		TestLog.info(mainClassName + " notifyPlannerResponse() Event locator: "
				+ event.getExtraData().getValue(PlannerResponseExtraData.DESTINATION_LOCATOR));

		if (event.getRequestStatus() == PlannerRequestStatus.SUCCESS
				&& event.getPlannerRequest().getRequestInfo().getRequestType() == PlannerRequestType.BOOK) {
			TestLog.info(mainClassName
					+ "notifyPlannerResponse Booking is success");
			bookingSucess = true;
			boolean isDestroyed = pPMHelper1
					.destroyPlannerRequest(plannerRequest);
			TestLog.info(mainClassName
					+ "notifyPlannerResponse() is planner request destroyed "
					+ isDestroyed);

		} else if (event.getRequestStatus() == PlannerRequestStatus.SUCCESS
				&& event.getPlannerRequest().getRequestInfo().getRequestType() == PlannerRequestType.CANCEL_BOOKING) {
			stall(2000);

			if (eventstopSucess)
				secondstopSucess = true;
			TestLog.info(mainClassName
					+ "notifyPlannerResponse deleteing an event is sucess "
					+ this.eventstopSucess);

			boolean isDestroyed = pPMHelper1
					.destroyPlannerRequest(plannerRequest);
			TestLog.info(mainClassName
					+ "notifyPlannerResponse() is planner request destroyed "
					+ isDestroyed);

			try {
				globalSearchProvider.dispose();
				stall(PPMContantFields.GSA_WIATING_TIME);
			} catch (GlobalSearchException e) {
				TestLog.info(mainClassName
						+ "notifyPlannerResponse():GlobalSearchException "
						+ e.getMessageId());
			}

		} else if (event.getRequestStatus() == PlannerRequestStatus.FAILED
				&& event.getPlannerRequest().getRequestInfo().getRequestType() == PlannerRequestType.CANCEL_BOOKING) {
			secondstopSucess = false;
			TestLog.info(mainClassName + "notifyPlannerResponse():Stop failed ");
		}

	}

	public void onPlannerEvent(PlannerEvent event) {

		TestLog.info(mainClassName + " " + "[onPlannerEvent] Entry");
		TestLog.info(mainClassName + "[onPlannerEvent] Event Locator "
				+ event.getLocator());

		TestLog.info(mainClassName + " " + "[onPlannerEvent]Event Locator  "
				+ ((XTVEventLocator) event.getLocator()).getXTVEventId());

		try {
			if (dvbEventLocator.compareLocator(((XTVEventLocator) event
					.getLocator()).getEventLocator())) {
				TestLog.info(mainClassName
						+ " onPlannerEvent() Same event locator");
				xTVEventLocator = (EventLocator) event.getLocator();

			} else {
				TestLog.info(mainClassName
						+ " onPlannerEvent() NOT Same event locator");
				return;

			}
		} catch (InvalidLocatorException e1) {
			TestLog.info(mainClassName + " "
					+ "[onPlannerEvent] InvalidLocatorException"
					+ e1.getMessageId());
			return;
		}

		if (!(event instanceof PlannerRecordEvent)) {

			TestLog.info(mainClassName
					+ "onPlannerEvent() Event is not record notification event");
			return;
		}

		if (((PlannerRecordEvent) event).getNotificationType() == PlannerRecordEvent.PLANNER_RECORD_NOTIFICATION_TYPE_RECORD_STARTED) {
			try {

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

				globalSearchFilter.setDVRFilters(dvrFilters);

				globalSearchProvider = pPMHelper1.getGSProvider(
						globalSearchFilter, this);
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
			} catch (Exception e) {
				TestLog.info(mainClassName + " "
						+ "[onPlannerEvent]gsa dispose or search error");
				PPMHelper1.PrintException(e, mainClassName);
			}
		} else if (((PlannerRecordEvent) event).getNotificationType() == PlannerRecordEvent.PLANNER_RECORD_NOTIFICATION_TYPE_RECORD_STOPPED) {

			TestLog.info(mainClassName
					+ " "
					+ "[onPlannerEvent]PLANNER_RECORD_NOTIFICATION_TYPE_RECORD_STOPPED ");

			if (!recordStopedRecieved1) {
				recordStopedRecieved1 = true;

				try {

					reqTable.clear();
					// Locator eventLocator = event.getLocator();
					if (event.getLocator() != null) {
						// set the Locator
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
								PlannerRequestType.BOOK, reqTable);

						// get planner request from helper class
						plannerRequest = pPMHelper1.getPlannerRequestInstance(
								this, plannerRequestInfo);
						plannerRequest.send();
						TestLog.info(mainClassName + "Sent for second stop");
						secondstopinitiated = true;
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

		} else {
		}

	}

	public void streamStateChanged(int streamType, int newState) {

		TestLog.info(mainClassName + " streamStateChanged() streamtype "
				+ streamType + " newState " + newState);

		if (streamType == StreamType.LIVE
				&& newState == StreamState.STREAM_STATE_STARTED) {
			/** Get planner stop recording */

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
			TestLog.info(mainClassName + " " + " Global search result "
					+ gsResult.size());
			for (int i = 0; i < gsResult.size(); i++) {
				gsResultsOne = (SearchResultItem) gsResult.elementAt(i);
				TestLog.info(mainClassName + " " + "CurrentIndex: "
						+ gsResult.getCurrentIndex());
				pPMHelper1.printGlobalSearchResult(gsResultsOne);
				sourceOfResults = gsResultsOne.getContent().getSource();
				TestLog.info(mainClassName + " " + "sourceOfResults: "
						+ sourceOfResults);

			}
		}
		if (gsResult.size() > 0) {
			try {
				gsResultsOne = (SearchResultItem) gsResult.elementAt(0);
				Content content = (Content) gsResultsOne.getContent();
				TestLog.info(mainClassName + " "
						+ ":onGlobalSearchRetrieval (): Content Source: "
						+ content.getSource());
				Event event = (Event) content;
				EventLocator eventLocator = (EventLocator) event
						.getEventLocator();

				if (event instanceof IPEvent) {
					TestLog.info(mainClassName + " "
							+ ":onGlobalSearchRetrieval (): event is IP event ");

				} else if (event instanceof XTVEvent) {
					TestLog.info(mainClassName
							+ " "
							+ ":onGlobalSearchRetrieval (): event is XTV event ");
					XTVEvent xtvEvent = (XTVEvent) event;
					int recordStatus;

					recordStatus = xtvEvent.getEventRecordStatus();

					if (RecordStatus.PARTIAL_RECORDED == recordStatus) {
						TestLog.info(xtvEvent.getEventNameDVBString()
								+ "   is PARTIAL_RECORDED");

					}

				} else if (event instanceof DVBEvent) {
					TestLog.info(mainClassName
							+ " "
							+ ":onGlobalSearchRetrieval (): event is DVB event ");
				}

				reqTable.clear();
				if (eventLocator != null) {
					// set the Locator
					reqTable.put(new Integer(PlannerRequestParamType.LOCATOR),
							eventLocator);
					// set the target type
					reqTable.put(new Integer(
							PlannerRequestParamType.TARGET_TYPE), new Integer(
							PlannerParam.TargetType.LOCAL_PVR));

					// set the booking type
					reqTable.put(new Integer(
							PlannerRequestParamType.CANCELLATION_TYPE),
							new Integer(BookingCancellationType.STOP_ITEM));

					// get planner request info from helper class
					plannerRequestInfo = pPMHelper1.getPlannerRequestInfo(
							PlannerRequestType.CANCEL_BOOKING, reqTable);

					// get planner request from helper class
					plannerRequest = pPMHelper1.getPlannerRequestInstance(this,
							plannerRequestInfo);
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

	public void waitTimeComplete() {

		TestLog.info(mainClassName + " waitTimeComplete() Entry ");

		dvbEventLocator = event.getEventLocator();

		reqTable = new Hashtable();
		if (dvbEventLocator != null)
			// set the Locator
			reqTable.put(new Integer(PlannerRequestParamType.LOCATOR),
					dvbEventLocator);
		reqTable.put(
				new Integer(PlannerRequestParamType.DVB_EVENT_INFORMATION),
				event);
		// exset the target type
		reqTable.put(new Integer(PlannerRequestParamType.TARGET_TYPE),
				new Integer(PlannerParam.TargetType.LOCAL_PVR));
		// set the booking strategy
		reqTable.put(new Integer(PlannerRequestParamType.BOOKING_STRATEGY),
				new Integer(BookingStrategy.SCHEDULE));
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
			plannerRequest.send();
			stall(PPMContantFields.WAIT_TIME_FOR_EVENT_BOOK);
		} catch (PlannerException e) {
			TestLog.info(mainClassName
					+ " execute() PlannerException while sending request  "
					+ e.getMessageId());
		}

	}

}
