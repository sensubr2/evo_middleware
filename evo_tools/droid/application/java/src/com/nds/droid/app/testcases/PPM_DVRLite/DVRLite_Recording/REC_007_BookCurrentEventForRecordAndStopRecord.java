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
 * 	 Project Name   	:	 MHC_DROID_nPVR         
 * 	 Task/Module Name 	:	 Personal  Planner Management
 * 	 File Name			:	 REC_007_BookCurrentEventForRecordAndStopRecord            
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
import com.nds.epg.appbase.InvalidLocatorException;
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
import com.nds.epg.si.event.DVBEvent;
import com.nds.epg.si.event.Event;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.si.service.Service;
import com.nds.epg.si.service.ServiceList;
import com.nds.epg.stream.StreamException;
import com.nds.epg.stream.StreamManager;
import com.nds.epg.stream.StreamState;
import com.nds.epg.stream.StreamStateListener;
import com.nds.epg.stream.StreamType;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.IPEvent;
import com.nds.epg.xtvsi.RecordStatus;
import com.nds.epg.xtvsi.XTVEvent;
import com.nds.epg.xtvsi.XTVEventLocator;

/**
 * Book a current event for record. After getting record notification, stop the
 * record Should get the stop record notification. Delete the booked event.
 * Should get tune success notification clean-up the booked event. Should get
 * cancel success from the planner response
 */

public class REC_007_BookCurrentEventForRecordAndStopRecord extends TestCase
		implements PlannerRequestListener, StreamStateListener,
		GlobalSearchListener, PlannerEventListener {
	private String mainClassName = "REC_007_BookCurrentEventForRecordAndStopRecord ";
	private ServiceSelector serviceSelector;
	private PPMHelper1 pPMHelper1;
	private PlannerRequest plannerRequest;
	private Hashtable reqTable;
	private PlannerRequestInfo plannerRequestInfo;
	private EventLocator dvbEventLocator;
	private ServiceList serList;
	private int indexOfService;
	private Service service;
	private boolean bookingSucess;
	private int targetType;
	private boolean bookingSuccess;
	private boolean eventDeletedSucess;
	private int sourceType;
	private int searchField;
	private GlobalSearchFilter globalSearchFilter;
	private String languageCode;
	private GlobalSearchProvider globalSearchProvider;
	private boolean retrieveStatus;
	private boolean retrieveInitiated;
	private SearchResultItem gsResultsOne;

	private GlobalSearchResultList gsResult;
	private boolean cancelFailed;
	private boolean bookingFailed;
	private boolean recordStopedRecieved;

	private boolean bookingRequest;
	private boolean searchCompleted;
	private boolean retrieveSucess;
	private boolean searchIntiated;
	private int sourceOfResults;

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
		serviceSelector = new ServiceSelector();
		serList = serviceSelector.getServiceList();
		TestLog.info(mainClassName + " init() serList size " + serList.size());
		try {
			indexOfService = serList
					.findService(PPMContantFields.SERVICE_NUMBER_104);
			service = (Service) serList.elementAt(indexOfService);
			StreamManager.getInstance().registerListener(
					StreamStateListener.STREAM_STATE_LISTENER, this);
			TestLog.info(mainClassName + " init()  Service name = "
					+ service.getServiceName());
			boolean isSeriesEvent = false;
			boolean isFutureEvent = false;
			/* Get current event */

			// conflictListner = new ConflictListenerImpl();
			pPMHelper1 = PPMHelper1.getInstance(this);

			Event event = pPMHelper1.getEvent(service, isFutureEvent,
					isSeriesEvent);
			event.getEventName();
			dvbEventLocator = event.getEventLocator();

			TestLog.info(mainClassName + " init() dvbEventLocator "
					+ dvbEventLocator.toString());
			// targetType = ParameterExtractor.getIntParamValue(tcp,
			// "targetType");
			TestLog.info(mainClassName + " init()  : targetType " + targetType);

			reqTable = new Hashtable();
			if (dvbEventLocator != null)
				// set the Locator
				reqTable.put(new Integer(PlannerRequestParamType.LOCATOR),
						dvbEventLocator);
			reqTable.put(new Integer(
					PlannerRequestParamType.DVB_EVENT_INFORMATION), event);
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
				bookingRequest = true;
				status = true;
			} catch (PlannerException e) {
				TestLog.info(mainClassName
						+ " execute() PlannerException while sending request  "
						+ e.getMessageId());
				status = false;
			}

		} catch (Exception e) {
			TestLog.info(mainClassName + " init() Exception ");
			PPMHelper1.PrintException(e, mainClassName);
			status = false;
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

		if (searchIntiated) {
			try {
				globalSearchProvider.dispose();
				stall(PPMContantFields.GSA_WIATING_TIME);
			} catch (GlobalSearchException e) {
				TestLog.info(mainClassName
						+ " GlobalSearchException while disposing search session  "
						+ e.getMessageId());
				e.printStackTrace();
			}
		} else {
			TestLog.info(mainClassName + " execute(): search is not intiated  ");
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

		TestLog.info(mainClassName + " unInit() bookingRequest "
				+ bookingRequest);
		TestLog.info(mainClassName + " unInit() bookingSucess " + bookingSucess);
		TestLog.info(mainClassName + " unInit() booking Failed "
				+ bookingFailed);
		TestLog.info(mainClassName + " unInit() booking Cancel Failed "
				+ cancelFailed);
		TestLog.info(mainClassName + " unInit() eventDeletedSucess "
				+ eventDeletedSucess);
		TestLog.info(mainClassName + " unInit() stopRecord "
				+ recordStopedRecieved);

		TestLog.info(mainClassName + " unInit() retrieveInitiated "
				+ retrieveInitiated);
		TestLog.info(mainClassName + " unInit() searchCompleted "
				+ searchCompleted);
		TestLog.info(mainClassName + " unInit() retrieveSucess "
				+ retrieveSucess);

		boolean status = pPMHelper1.destroyInstances(this);
		try {
			StreamManager.getInstance().deRegisterListener(
					StreamStateListener.STREAM_STATE_LISTENER, this);
			StreamManager.getInstance().getStream().stop();
		} catch (InvalidParameterException e) {
			// TODO Auto-generated catch block
			TestLog.info(" StreamManagerdeRegisterListener  InvalidParameterException");
		} catch (StreamException e) {
			TestLog.info(" StreamException");
		}
		TestLog.info(mainClassName + " unInit() status " + status);
		if (bookingSuccess && recordStopedRecieved && eventDeletedSucess) {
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
				+ " onPlannerResponse() planner response Event "
				+ event.getRequestStatus());
		boolean isDestroyed = pPMHelper1.destroyPlannerRequest(plannerRequest);
		TestLog.info(mainClassName
				+ "notifyPlannerResponse() is planner request destroyed "
				+ isDestroyed);

		if (event.getRequestStatus() == PlannerRequestStatus.SUCCESS
				&& event.getPlannerRequest().getRequestInfo().getRequestType() == PlannerRequestType.BOOK) {

			bookingSuccess = true;
			TestLog.info(mainClassName
					+ " notifyPlannerResponse() bookingSuccess");

		} else if (event.getRequestStatus() == PlannerRequestStatus.SUCCESS
				&& event.getPlannerRequest().getRequestInfo().getRequestType() == PlannerRequestType.CANCEL_BOOKING) {

			eventDeletedSucess = true;

			TestLog.info(mainClassName
					+ " notifyPlannerResponse() eventDeletedSucess");

		} else if (event.getRequestStatus() == PlannerRequestStatus.FAILED // TODO
				&& event.getPlannerRequest().getRequestInfo().getRequestType() == PlannerRequestType.CANCEL_BOOKING) {
			cancelFailed = true;
			TestLog.info(mainClassName
					+ " notifyPlannerResponse() cancelFailed");
		} else if (event.getRequestStatus() == PlannerRequestStatus.FAILED // TODO
				&& event.getPlannerRequest().getRequestInfo().getRequestType() == PlannerRequestType.BOOK) {
			bookingFailed = true;
			TestLog.info(mainClassName
					+ " notifyPlannerResponse() bookingFailed");
		} else {

			TestLog.info(mainClassName
					+ "notifyPlannerResponse() WEIRD RESPONSE CHECK FOR ERROR");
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
		TestLog.info(mainClassName + " "
				+ "[onPlannerEvent]Received Notificatione type "
				+ ((PlannerRecordEvent) event).getNotificationType());
		TestLog.info(mainClassName + " "
				+ "[onPlannerEvent]Received Record Reason Code  "
				+ ((PlannerRecordEvent) event).getRecordReasonCode());

		TestLog.info(mainClassName + " " + "[onPlannerEvent]Event Locator  "
				+ ((XTVEventLocator) event.getLocator()).getXTVEventId());

		try {
			if (dvbEventLocator.compareLocator(((XTVEventLocator) event
					.getLocator()).getEventLocator())) {
				TestLog.info("Same event locator");

			}
		} catch (InvalidLocatorException e1) {
			TestLog.info("InvalidLocatorException" + e1.getMessage());
		}

		if (!(event instanceof PlannerRecordEvent)) {

			TestLog.info("Event is not record notification event");
			return;
		}
		if (((PlannerRecordEvent) event).getNotificationType() == PlannerRecordEvent.PLANNER_RECORD_NOTIFICATION_TYPE_RECORD_STARTED) {

			try {

				serviceSelector
						.tuneToChannel(PPMContantFields.SERVICE_NUMBER_104);
				stall(PPMContantFields.WAIT_TIME_FOR_TUNE);
			} catch (Exception e) {
				TestLog.info(mainClassName + " " + "[recordNotification]");
				PPMHelper1.PrintException(e, mainClassName);
			}
		} else if (((PlannerRecordEvent) event).getNotificationType() == PlannerRecordEvent.PLANNER_RECORD_NOTIFICATION_TYPE_RECORD_STOPPED) {
			recordStopedRecieved = true;

			try {

				reqTable.clear();
				Locator eventLocator = event.getLocator();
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
							+ " onGlobalSearchRetrieval() : event locator is null ");
				}

			} catch (Exception e) {
				TestLog.info(mainClassName + " "
						+ " onGlobalSearchRetrieval() : Exception ");
				PPMHelper1.PrintException(e, mainClassName);

			}

		} else {

			TestLog.info("ERROR in RECORD NOTIFICATION");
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

			/** Get planner stop recording */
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

			globalSearchProvider = pPMHelper1.getGSProvider(globalSearchFilter,
					this);
			try {
				globalSearchProvider.startSearch();
				TestLog.info(mainClassName
						+ " execute() start search : wait for notification");
				searchIntiated = true;
				stall(PPMContantFields.GSA_WIATING_TIME);
			} catch (GlobalSearchException e) {
				TestLog.info(mainClassName
						+ " streamStateChanged() GlobalSearchException while starting search "
						+ e.getMessageId());
				e.printStackTrace();
			}
		}

	}

	/**
	 * <p>
	 * <code>GlobalSearchListenerImpl</code> class is used to handle global
	 * search events that are triggered to indicate the status of the search.
	 * The global search status events are notification to application for: <br>
	 * <ol>
	 * <li>For the search start status through
	 * {@link #onGlobalSearchStart(GlobalSearchProvider, int)}.</li>
	 * <li>For the search stop status through
	 * {@link #onGlobalSearchStop(GlobalSearchProvider, int)}.</li>
	 * <li>For the search close status through
	 * {@link #onGlobalSearchClose(GlobalSearchProvider, int)}.</li>
	 * <li>For the session error status through
	 * {@link #onGlobalSearchError(GlobalSearchProvider, int)}.</li>
	 * <li>For the session expansion status through
	 * {@link #onGlobalSearchExpand(GlobalSearchProvider, int)}.</li>
	 * </ol>
	 * </p>
	 * 
	 * <table border="2" bordercolor="#336699" cellpadding="2" cellspacing="2" * width="100%" summary="This table gives mapping between the callback method * that would be called on the event recieved.">
	 * <CAPTION><EM>This table gives
	 * mapping between the callback method that would be called on the event
	 * recieved.</EM></CAPTION>
	 * <tr>
	 * <th bgcolor="#cccccc">Status Event</th>
	 * <th bgcolor="#cccccc">callback Method to Application</th>
	 * </tr>
	 * <tr>
	 * <td>COMPLETED<br>
	 * IN_PROGRESS<br>
	 * INITIATED<br>
	 * </td>
	 * <td>onGlobalSearchStart()</td>
	 * </tr>
	 * <tr>
	 * <td>DISPOSE_SUCCESS</td>
	 * <td>onGlobalSearchClose()</td>
	 * </tr>
	 * <tr>
	 * <td>RETRIEVAL_SUCCESS</td>
	 * <td>onGlobalSearchRetrieval()</td>
	 * </tr>
	 * <tr>
	 * <td>STOP_SUCCESS</td>
	 * <td>onGlobalSearchStop()</td>
	 * </tr>
	 * <tr>
	 * <td>EXPAND_RESULT_SUCCESS</td>
	 * <td>onGlobalSearchExpand()</td>
	 * </tr>
	 * <tr>
	 * <td>FAILED<br>
	 * INTERRUPTED<br>
	 * TIMEDOUT_STOP_FAILED<br>
	 * TIMEDOUT<br>
	 * DISPOSE_FAILED<br>
	 * RETRIEVAL_FAILED<br>
	 * RETRIEVAL_INSUFFICIENT<br>
	 * STOP_FAILED<br>
	 * EXPAND_RESULT_FAILED<br>
	 * </td>
	 * <td>onGlobalSearchError()</td>
	 * </tr>
	 * </table>
	 * 
	 * @see SearchStatus
	 */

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
			retrieveSucess = true;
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

				pPMHelper1 = PPMHelper1.getInstance(this);
				reqTable = new Hashtable();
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
			searchCompleted = true;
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
