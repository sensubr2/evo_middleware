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
 * 	 File Name			:	 REC_006_BookCurrEvtOfNonTndServAndTuneToIt.java            
 * 	 Author				:	 silambarasanm                  
 * 	 Date				:	 June 3, 2013          
 *****************************************************************************
 */
package com.nds.droid.app.testcases.PPM_DVRLite.DVRLite_Recording;

import java.util.Hashtable;

import com.nds.droid.app.helper.RecordHelper;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.app.testcases.PPM_DVRLite.DVRLite_PPMHelper.PPMContantFields;
import com.nds.droid.app.testcases.PPM_DVRLite.DVRLite_PPMHelper.PPMHelper1;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.InvalidParameterException;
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
import com.nds.epg.ppm.PlannerUpdateEvent;
import com.nds.epg.si.event.DVBEvent;
import com.nds.epg.si.event.Event;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.si.service.Service;
import com.nds.epg.si.service.ServiceList;
import com.nds.epg.si.service.ServiceNotFoundException;
import com.nds.epg.stream.StreamException;
import com.nds.epg.stream.StreamManager;
import com.nds.epg.stream.StreamState;
import com.nds.epg.stream.StreamStateListener;
import com.nds.epg.stream.StreamType;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.XTVEventLocator;

/**
 * Book a current event from non-tuned service for record and tune to the
 * service. Should get the record notification and planner response as booking
 * success. Should get tune success notification clean-up the booked event.
 * Should get cancel success from the planner response
 */

public class REC_006_BookCurrEvtOfNonTndServAndTuneToIt extends TestCase
		implements PlannerRequestListener, StreamStateListener,
		PlannerEventListener {
	private String mainClassName = "REC_006_BookCurrEvtOfNonTndServAndTuneToIt ";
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
	private boolean notificationRecieved;
	private int targetType;
	private boolean eventDeletedSucess;
	private boolean isTuneSucess;
	private boolean tuneCalled;
	private EventLocator XTVEventLocator;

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

			StreamManager.getInstance().registerListener(
					StreamStateListener.STREAM_STATE_LISTENER, this);
			serviceSelector.tuneToChannel(PPMContantFields.SERVICE_NUMBER_103);

			indexOfService = serList
					.findService(PPMContantFields.SERVICE_NUMBER_104);
			service = (Service) serList.elementAt(indexOfService);

			TestLog.info(mainClassName + " init()  Service name = "
					+ service.getServiceName());
			status = true;
			stall(PPMContantFields.WAIT_TIME_FOR_TUNE);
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
	 * object</li> <li>send a query</li>
	 * */

	public void execute() {
		TestLog.info(mainClassName + " execute() entry ");
		if (isTuneSucess) {
			boolean isFutureEvent = false;
			boolean isSeriesEvent = false;

			pPMHelper1 = PPMHelper1.getInstance(this);

			Event event = pPMHelper1.getEvent(service, isFutureEvent,
					isSeriesEvent);
			event.getEventName();
			dvbEventLocator = event.getEventLocator();
			TestLog.info(mainClassName + " execute() dvbEventLocator "
					+ dvbEventLocator);
			// targetType = ParameterExtractor.getIntParamValue(tcp,
			// "targetType");

			TestLog.info(mainClassName + " execute()  : targetType "
					+ targetType);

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
				plannerRequest.send();
				stall(PPMContantFields.WAIT_TIME_FOR_EVENT_BOOK);
			} catch (PlannerException e) {
				TestLog.info(mainClassName
						+ " execute() PlannerException while sending request  "
						+ e.getMessageId());
			}

		} else {
			TestLog.info(mainClassName + " execute() tune is not sucess ");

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
		TestLog.info(mainClassName + " unInit() bookingSucess " + bookingSucess);
		TestLog.info(mainClassName + " unInit() notificationRecieved "
				+ notificationRecieved);
		TestLog.info(mainClassName + " unInit() eventDeletedSucess "
				+ eventDeletedSucess);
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
		if (notificationRecieved && eventDeletedSucess && bookingSucess) {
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
		TestLog.info(mainClassName
				+ " onPlannerResponse() planner response Event "
				+ event.getPlannerRequest().getRequestInfo().getRequestType());
		if (event.getRequestStatus() == PlannerRequestStatus.SUCCESS
				&& event.getPlannerRequest().getRequestInfo().getRequestType() == PlannerRequestType.BOOK) {
			TestLog.info(mainClassName
					+ "onPlannerResponse Booking is sucess :  ");
			bookingSucess = true;

		} else if (event.getRequestStatus() == PlannerRequestStatus.SUCCESS
				&& event.getPlannerRequest().getRequestInfo().getRequestType() == PlannerRequestType.CANCEL_BOOKING) {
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
		TestLog.debug(mainClassName + " "
				+ "[onPlannerEvent]Received Notificatione type "
				+ ((PlannerRecordEvent) event).getNotificationType());
		TestLog.debug(mainClassName + " "
				+ "[onPlannerEvent]Received Record Reason Code  "
				+ ((PlannerRecordEvent) event).getRecordReasonCode());

		if ((event instanceof PlannerRecordEvent)) {

			TestLog.debug("Event is record notification event");
			TestLog.debug(mainClassName + " " + "[onPlannerEvent]getLocator "
					+ ((PlannerRecordEvent) event).getLocator());

		} else if (event instanceof PlannerUpdateEvent) {

			TestLog.debug("Event PlannerUpdateEvent");
			TestLog.debug(mainClassName + " " + "[onPlannerEvent]getLocator "
					+ ((PlannerUpdateEvent) event).getLocator());
			return;

		}

		try {
			if (dvbEventLocator.compareLocator(((XTVEventLocator) event
					.getLocator()).getEventLocator())) {
				TestLog.debug("Same event locator");

			} else {

				TestLog.debug("NOT Same event locator");
				return;
			}
		} catch (InvalidLocatorException e1) {
			// TODO Auto-generated catch block
			e1.printStackTrace();
		}

		XTVEventLocator = (EventLocator) event.getLocator();

		if (((PlannerRecordEvent) event).getNotificationType() == PlannerRecordEvent.PLANNER_RECORD_NOTIFICATION_TYPE_RECORD_STARTED) {
			notificationRecieved = true;

			try {
				serviceSelector
						.tuneToChannel(PPMContantFields.SERVICE_NUMBER_104);
				tuneCalled = true;
				stall(PPMContantFields.WAIT_TIME_FOR_TUNE);
			} catch (ServiceNotFoundException e) {
				TestLog.info(mainClassName + " "
						+ "[onPlannerEvent]ServiceNotFoundException "
						+ e.getMessageId());
				e.printStackTrace();
			} catch (IllegalArgumentException e) {
				TestLog.info(mainClassName + " "
						+ "[onPlannerEvent]IllegalArgumentException ");
				e.printStackTrace();
			} catch (InvalidLocatorException e) {
				TestLog.info(mainClassName + " "
						+ "[onPlannerEvent]InvalidLocatorException "
						+ e.getMessageId());
			} catch (StreamException e) {
				TestLog.info(mainClassName
						+ " [onPlannerEvent]StreamException "
						+ e.getMessageId());
				e.printStackTrace();
			}

		} else if (((PlannerRecordEvent) event).getNotificationType() == PlannerRecordEvent.PLANNER_RECORD_NOTIFICATION_TYPE_RECORD_STOPPED) {

			TestLog.info(mainClassName
					+ " [onPlannerEvent]Record Stoppped Notification");
		} else {
			if (!notificationRecieved)
				notificationRecieved = false;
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
				&& newState == StreamState.STREAM_STATE_STARTED && !tuneCalled) {
			isTuneSucess = true;
		}

		if (streamType == StreamType.LIVE
				&& newState == StreamState.STREAM_STATE_STARTED && tuneCalled) {

			reqTable.clear();

			// set the Locator
			reqTable.put(new Integer(PlannerRequestParamType.LOCATOR),
					XTVEventLocator);
			// set the target type
			reqTable.put(new Integer(PlannerRequestParamType.TARGET_TYPE),
					new Integer(PlannerParam.TargetType.LOCAL_PVR));

			// set the booking type
			reqTable.put(
					new Integer(PlannerRequestParamType.CANCELLATION_TYPE),
					new Integer(BookingCancellationType.DELETE_ITEM));

			plannerRequestInfo = pPMHelper1.getPlannerRequestInfo(
					PlannerRequestType.CANCEL_BOOKING, reqTable);

			plannerRequest = pPMHelper1.getPlannerRequestInstance(this,
					plannerRequestInfo);
			try {
				plannerRequest.send();
				stall(PPMContantFields.WAIT_TIME_FOR_EVENT_DELETE);
			} catch (PlannerException e) {
				TestLog.info(mainClassName + " PlannerException "
						+ e.getMessageId());
			}
		}
	}

}
