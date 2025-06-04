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
 * 	 File Name			:	 REC_019_BookCurEvntGotoStandby.java            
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
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.si.service.Service;
import com.nds.epg.si.service.ServiceList;
import com.nds.epg.stream.StreamException;
import com.nds.epg.stream.StreamManager;
import com.nds.epg.stream.StreamState;
import com.nds.epg.stream.StreamStateListener;
import com.nds.epg.stream.StreamType;
import com.nds.epg.system.SystemManager;
import com.nds.epg.system.persistentstore.PersistentStoreException;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.RecordStatus;
import com.nds.epg.xtvsi.XTVEvent;
import com.nds.epg.xtvsi.XTVEventLocator;

/**
 * @author Book an event for record and go to standby. Come back from standby
 *         and check the status of the recording event
 * 
 */
public class REC_019_BookCurEvntGotoStandby extends TestCase implements
		PlannerRequestListener, StreamStateListener, PlannerEventListener,
		GlobalSearchListener, TimerListener {
	private String mainClassName = "REC_019_BookCurEvntGotoStandby ";
	private PPMHelper1 pPMHelper1;
	private PlannerRequest plannerRequest;
	private Hashtable reqTable;
	private PlannerRequestInfo plannerRequestInfo;
	private EventLocator dvbEventLocator;
	private ServiceList serList;
	private int indexOfService;
	private Service service;
	private boolean isTuneSucess;
	private boolean bookingSucess;
	private boolean recordStarted;
	private boolean eventDeletedSucess;
	private String dvbEventName;
	SystemManager systemManager;
	private boolean testCase;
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
	TimerManager timerManager = null;
	private Event event;
	private boolean bookCurrentTimer;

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
			timerManager.registerTimerListener(this);
		} catch (InvalidParameterException e2) {
			TestLog.info(mainClassName + " init() InvalidParameterException"
					+ e2.getMessageId());
		}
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
		systemManager = SystemManager.getInstance();
		ServiceSelector serviceSelector = new ServiceSelector();
		serList = serviceSelector.getServiceList();
		TestLog.info(mainClassName + " init() service List size "
				+ serList.size());
		try {
			indexOfService = serList
					.findService(PPMContantFields.SERVICE_NUMBER_102);
			service = (Service) serList.elementAt(indexOfService);
			StreamManager.getInstance().registerListener(
					StreamStateListener.STREAM_STATE_LISTENER, this);
			serviceSelector.tuneToChannelByIndex(indexOfService);
			TestLog.info(mainClassName + " init()  Service name = "
					+ service.getServiceName());
			status = true;
			stall(60 * 1000);
		} catch (Exception e) {
			TestLog.info(mainClassName + " init() Exception");
			PPMHelper1.PrintException(e, mainClassName);
		}

		return status;
	}

	/**
	 * <li>if tune is success get current locator</li> <li>check user
	 * subscription status</li> <li>create Planner Request info object with
	 * target Network PVR and request type BOOK</li> <li>create Planner Request
	 * object</li> <li>send a planner request</li>
	 * */
	public void execute() {
		TestLog.info(mainClassName + " execute() entry : tune Sucess ??"
				+ isTuneSucess);

		try {
			TestLog.info(mainClassName + " init()  Service name = "
					+ service.getServiceName());
		} catch (InvalidServiceException e1) {
			TestLog.info(mainClassName + " init()  InvalidServiceException"
					+ e1.getMessageId());
		}
		if (isTuneSucess) {
			boolean isFutureEvent = false;
			boolean isSeriesEvent = false;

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

		} else {
			TestLog.info(mainClassName + " execute() tune is not sucess ");
		}
	}

	/**
	 * <li>destroy all instance which is used in test case</li> <li>set the
	 * result</li> <li>initialize all object which is used in test cases to NULL
	 * </li>
	 *** */

	public void unInit() {
		TestLog.info(mainClassName + " unInit() Entry");
		TestLog.info(mainClassName + " unInit() bookingSucess " + bookingSucess);
		TestLog.info(mainClassName + " unInit() notificationRecieved "
				+ recordStarted);
		TestLog.info(mainClassName + " unInit() eventDeletedSucess "
				+ eventDeletedSucess);
		boolean status = pPMHelper1.destroyInstances(this);
		timerManager.deRegisterTimerListener(this);

		try {
			globalSearchProvider.dispose();
			stall(PPMContantFields.GSA_WIATING_TIME);
		} catch (GlobalSearchException e) {
			TestLog.info(mainClassName
					+ "onPlannerResponse():GlobalSearchException "
					+ e.getMessageId());
		}

		try {
			StreamManager.getInstance().deRegisterListener(
					StreamStateListener.STREAM_STATE_LISTENER, this);
			StreamManager.getInstance().getStream().stop();
		} catch (InvalidParameterException e) {
			TestLog.info(mainClassName + " unInit()InvalidParameterException");
		} catch (StreamException e) {
			TestLog.info(mainClassName + " unInit() StreamException");
		}

		TestLog.info(mainClassName + " unInit() status " + status);
		if (testCase) {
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
				+ " notifyPlannerResponse() planner response Event "
				+ event.getRequestStatus());
		TestLog.info(mainClassName + " notifyPlannerResponse() Event locator: "
				+ event.getExtraData().getValue(PlannerResponseExtraData.DESTINATION_LOCATOR));

		TestLog.info(mainClassName
				+ " notifyPlannerResponse() planner request Type "
				+ event.getPlannerRequest().getRequestInfo().getRequestType());
		if (event.getRequestStatus() == PlannerRequestStatus.SUCCESS
				&& ((event.getPlannerRequest()).getRequestInfo()
						.getRequestType()) == PlannerRequestType.BOOK) {
			TestLog.info(mainClassName
					+ "notifyPlannerResponse Booking is sucess :  ");
			bookingSucess = true;

			boolean isDestroyed = pPMHelper1.destroyPlannerRequest(event
					.getPlannerRequest());
			TestLog.info(mainClassName
					+ "notifyPlannerResponse() is planner request destroyed "
					+ isDestroyed);

		} else if (event.getRequestStatus() == PlannerRequestStatus.SUCCESS
				&& ((event.getPlannerRequest()).getRequestInfo()
						.getRequestType()) == PlannerRequestType.CANCEL_BOOKING) {

			eventDeletedSucess = true;
			boolean isDestroyed = pPMHelper1.destroyPlannerRequest(event
					.getPlannerRequest());
			TestLog.info(mainClassName
					+ "notifyPlannerResponse deleteing an event is sucess ");
			TestLog.info(mainClassName
					+ "notifyPlannerResponse() is planner request destroyed "
					+ isDestroyed);
		} else {
			TestLog.info(mainClassName
					+ "notifyPlannerResponse Booking is fail : Test cases fail");
			boolean isDestroyed = pPMHelper1.destroyPlannerRequest(event
					.getPlannerRequest());
			TestLog.info(mainClassName
					+ "notifyPlannerResponse() is planner request destroyed "
					+ isDestroyed);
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
			isTuneSucess = true;
			// stall(PPMContantFields.CLEAR_WAITING_TIME);
		}
	}

/**
	 * Add <code>RecordListenerImpl</code> class is used to handle the event record notification which was 
	 * booked for recording on planner source.
	 * <P>
	 * Application will get notified with the registered listener via
	 * {@link PlannerManager#addRecordListener(RecordListener)}. <br>
	 * On receiving the call-back, application need to get the event locator ,
	 *  notification type & record reason code object via
	 * {@link RecordEvent#geLocator()} ,{@link RecordEvent#getNotificationType()}
	 * & {@link RecordEvent#getRecordReasonCode()}. <br>
	 * Application can de-register the lister via
	 * {@link PlannerManager#removeRecordListener(RecordListener)when no 
	 * more record notification are required.
	 * 
	 * @see RecordEvent
	 * @see PlannerManager
	 */

	/**
	 * Method will be triggered by the XTV Event record sub system.
	 * 
	 * @param evevnt
	 *            : {@link RecordEvent}which has notification type,locator &
	 *            record reason codes.
	 * @see RecordReasonCode
	 */
	/**
	 * This notification happens when an watching (tuned service) event is
	 * booked for recording
	 */
	public void onPlannerEvent(PlannerEvent event) {

		TestLog.info(mainClassName + "[onPlannerEvent]Entry");
		TestLog.info(mainClassName + "[onPlannerEvent] Event Locator "
				+ event.getLocator());
		boolean isSameLocator = false;
		try {
			if (dvbEventLocator.compareLocator(((XTVEventLocator) event
					.getLocator()).getEventLocator())) {
				TestLog.info(mainClassName
						+ "[onPlannerEvent] Same event locator");
				isSameLocator = true;

			} else {

				TestLog.info(mainClassName
						+ "[onPlannerEvent] NOT Same event locator");
				return;

			}
		} catch (InvalidLocatorException e1) {
			TestLog.info(mainClassName
					+ "[onPlannerEvent]InvalidLocatorException");
			return;
		}

		if (!(event instanceof PlannerRecordEvent)) {

			TestLog.info(mainClassName
					+ "[onPlannerEvent] Event is not record notification event");
			return;
		}
		if (((PlannerRecordEvent) event).getNotificationType() == PlannerRecordEvent.PLANNER_RECORD_NOTIFICATION_TYPE_RECORD_STARTED
				&& isSameLocator) {
			recordStarted = true;
			TestLog.info(mainClassName
					+ "[onPlannerEvent] PLANNER_RECORD_NOTIFICATION_TYPE_RECORD_STARTED");

			try {
				TestLog.info(mainClassName
						+ "[onPlannerEvent] GOING TO STANDBY");
				systemManager
						.setSTBOperatingMode(SystemManager.OPERATING_MODE_STANDBY);
				if (systemManager.getSTBOperatingMode() == SystemManager.OPERATING_MODE_STANDBY) {
					systemManager
							.setSTBOperatingMode(SystemManager.OPERATING_MODE_NORMAL);
				}
			} catch (PersistentStoreException e1) {
				TestLog.info(mainClassName
						+ "[onPlannerEvent]PersistentStoreException");
			} catch (InvalidParameterException e) {
				TestLog.info(mainClassName
						+ "[onPlannerEvent]InvalidParameterException");
			}

			stall(20 * 1000);
			timerManager.setWaitTime(10 * 1000);

		} else if (((PlannerRecordEvent) event).getNotificationType() == PlannerRecordEvent.PLANNER_RECORD_NOTIFICATION_TYPE_RECORD_STOPPED
				&& isSameLocator) {
			TestLog.info(mainClassName
					+ "[onPlannerEvent] PLANNER_RECORD_NOTIFICATION_TYPE_RECORD_STOPPED");
		} else if (((PlannerRecordEvent) event).getNotificationType() == PlannerRecordEvent.PLANNER_RECORD_NOTIFICATION_TYPE_RECORD_FAILED
				&& isSameLocator) {
			TestLog.info(mainClassName
					+ "[onPlannerEvent] PLANNER_RECORD_NOTIFICATION_TYPE_RECORD_FAILED");
		} else if (!isSameLocator) {
			TestLog.info(mainClassName
					+ "[onPlannerEvent] Both locator are not the same");

		} else {

			TestLog.info(mainClassName
					+ "[onPlannerEvent] Record Notification Invalid response");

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
			gsResultsOne = (SearchResultItem) gsResult.elementAt(0);
			Content content = (Content) gsResultsOne.getContent();
			TestLog.info(mainClassName + " " + gsaClassName
					+ ":onGlobalSearchRetrieval (): Content Source: "
					+ content.getSource());
			Event event = (Event) content;
			EventLocator eventLocator = (EventLocator) event.getEventLocator();
			TestLog.info(mainClassName + " " + gsaClassName + "Event Name "
					+ event.getEventName());
			if (event instanceof XTVEvent) {

				if (event.getEventName().equals(dvbEventName)) {
					try {
						TestLog.info("onGlobalSearchRetrieval ()"
								+ "CHECK RECORDING STATUS"
								+ ((XTVEvent) event).getEventRecordStatus());
						if (((XTVEvent) event).getEventRecordStatus() == RecordStatus.RECORDING
								|| ((XTVEvent) event).getEventRecordStatus() == RecordStatus.PARTIAL_RECORDING) {
							testCase = true;
						}
					} catch (BookingException e) {
						TestLog.info(mainClassName
								+ " onGlobalSearchRetrieval() BookingException"
								+ e.getMessageId());
					}
				} else {

					TestLog.info(mainClassName
							+ " onGlobalSearchRetrieval() Not same locator");
					testCase = false;
				}
			}

			try {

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
							+ " "
							+ gsaClassName
							+ " onGlobalSearchRetrieval() : event locator is null ");
				}

			} catch (Exception e) {
				TestLog.info(mainClassName + " " + gsaClassName
						+ " onGlobalSearchRetrieval() : Exception ");
				PPMHelper1.PrintException(e, mainClassName + " :"
						+ gsaClassName);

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

		TestLog.info(mainClassName + "[waitTimeComplete]Entry");

		if (!bookCurrentTimer) {

			bookCurrentTimer = true;
			dvbEventName = event.getEventName();
			TestLog.info("dvbEventName: " + dvbEventName);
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

				// send planner request
				plannerRequest.send();
				TestLog.info("Sent planner request. Wait for event to book");
				stall(PPMContantFields.WAIT_TIME_FOR_EVENT_BOOK);
			} catch (PlannerException e) {
				TestLog.info(mainClassName
						+ " execute() PlannerException while sending request  "
						+ e.getMessageId());
			}

		} else {

			try {
				if (systemManager.getSTBOperatingMode() == SystemManager.OPERATING_MODE_NORMAL) {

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
							.setEventStatus(ContentFilterConstants.EVENT_STATUS_RECORDING_IN_PROGRESS_MASK);

					globalSearchFilter.setDVRFilters(dvrFilters);

					globalSearchProvider = pPMHelper1.getGSProvider(
							globalSearchFilter, this);
					try {
						TestLog.info(mainClassName
								+ "[onPlannerEvent] Start Search");
						globalSearchProvider.startSearch();
						TestLog.info(mainClassName
								+ "[onPlannerEvent] start search : wait for notification");
						stall(PPMContantFields.GSA_WIATING_TIME);
					} catch (GlobalSearchException e) {
						TestLog.info(mainClassName
								+ "[onPlannerEvent] GlobalSearchException while starting search "
								+ e.getMessageId());
						e.printStackTrace();
					} catch (Exception E) {

						TestLog.info(mainClassName
								+ "[onPlannerEvent] Exception while starting search "
								+ E.getMessage());

					}

				}
			} catch (PersistentStoreException e1) {
				TestLog.info(mainClassName
						+ "[onPlannerEvent]PersistentStoreException");
			}
		}
		TestLog.info(mainClassName + "[waitTimeComplete]Exit");

	}

}
