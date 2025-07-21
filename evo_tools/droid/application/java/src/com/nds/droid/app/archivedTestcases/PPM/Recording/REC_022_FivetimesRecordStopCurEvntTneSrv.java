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
 * 	 Project Name   	:	 MHC_DROID_PPM         
 * 	 Task/Module Name 	:	 Personal  Planner Management
 * 	 File Name			:	 REC_024_FivetimesRecordStopCurEvntTneSrv            
 * 	 Author				:	 silambarasanm                  
 * 	 Date				:	 June 03, 2013           
 *****************************************************************************
 */
package com.nds.droid.app.testcases.PPM.Recording;

import java.util.Hashtable;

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
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.XTVEventLocator;

/**
 * Book event for record and stop it. Repeat for 5 times
 **/
public class REC_022_FivetimesRecordStopCurEvntTneSrv extends TestCase
		implements PlannerRequestListener, StreamStateListener,
		PlannerEventListener, TimerListener {
	private String mainClassName = "REC_022_FivetimesRecordStopCurEvntTneSrv ";
	private ServiceSelector serviceSelector;
	private PPMHelper1 pPMHelper1;
	private PlannerRequest plannerRequest;
	private Hashtable reqTable;
	private PlannerRequestInfo plannerRequestInfo;
	private EventLocator dvbEventLocator;
	private ServiceList serList;
	private int indexOfService;
	private Service service;

	private int targetType;
	private boolean eventDeletedSucess;
	private boolean tuneSuccess;
	private boolean deleteEventRequested;
	private Event classEvent;
	private int bookingSuccessCounter;
	private int cancelSuccessCounter;
	private int cancelFailedCounter;
	private int bookingFailedCounter;
	private boolean weirdError;

	private TimerManager timerManager;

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
			StreamManager.getInstance().registerListener(
					StreamStateListener.STREAM_STATE_LISTENER, this);
			serviceSelector.tuneToChannel(PPMContantFields.SERVICE_NUMBER_101);
			stall(PPMContantFields.WAIT_TIME_FOR_TUNE);
			status = true;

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

		try {
			TestLog.info(mainClassName + " init()  Service name = "
					+ service.getServiceName());
		} catch (InvalidServiceException e1) {
			TestLog.info(mainClassName + " execute()" + e1.getMessage());
		}

		if (tuneSuccess) {
			boolean isSeriesEvent = false;
			boolean isFutureEvent = false;
			/* Get current event */

			pPMHelper1 = PPMHelper1.getInstance(this);
			classEvent = pPMHelper1.getEvent(service, isFutureEvent,
					isSeriesEvent);

			stall(40 * 1000);

			try {
				timerManager.registerTimerListener(this);
				if (pPMHelper1.checkForBoundaryCondition(classEvent) == -1) {

					timerManager.setWaitTime(30 * 1000);

				} else {
					timerManager.setWaitTime(10);
				}
			} catch (InvalidParameterException e) {
				TestLog.info(mainClassName
						+ " execute() Exception checkForBoundaryCondition");
			}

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
		TestLog.info(mainClassName + " unInit() bookingSuccessCounter "
				+ bookingSuccessCounter);
		TestLog.info(mainClassName + " unInit() cancelSuccessCounter "
				+ cancelSuccessCounter);
		TestLog.info(mainClassName + " unInit() cancelFailedCounter "
				+ cancelFailedCounter);
		TestLog.info(mainClassName + " unInit() bookingFailedCounter "
				+ bookingFailedCounter);
		TestLog.info(mainClassName + " unInit() eventDeletedSucess "
				+ eventDeletedSucess);

		boolean status = pPMHelper1.destroyInstances(this);
		timerManager.deRegisterTimerListener(this);
		try {
			StreamManager.getInstance().deRegisterListener(
					StreamStateListener.STREAM_STATE_LISTENER, this);
			StreamManager.getInstance().getStream().stop();
		} catch (InvalidParameterException e) {
			TestLog.info(mainClassName + " unInit() InvalidParameterException");
		} catch (StreamException e) {
			TestLog.info(mainClassName + " unInit() StreamException");
		}
		TestLog.info(mainClassName + " unInit() status " + status);
		if (!eventDeletedSucess || (bookingFailedCounter > 0)
				|| (cancelFailedCounter > 0) || weirdError) {
			TestLog.info(mainClassName + " unInit() Test case FAIL");
			setResult(FAIL);
		} else {
			TestLog.info(mainClassName + " unInit() Test case PASS");
			setResult(PASS);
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
		TestLog.info(mainClassName + " notifyPlannerResponse() Request status"
				+ event.getRequestStatus());
		TestLog.info(mainClassName + " notifyPlannerResponse() Request type "
				+ event.getPlannerRequest().getRequestInfo().getRequestType());
		TestLog.info(mainClassName + " notifyPlannerResponse() Event locator: "
				+ event.getExtraData().getValue(PlannerResponseExtraData.DESTINATION_LOCATOR));

		boolean isDestroyed = pPMHelper1.destroyPlannerRequest(plannerRequest);
		TestLog.info(mainClassName
				+ "notifyPlannerResponse() is planner request destroyed "
				+ isDestroyed);

		if (event.getRequestStatus() == PlannerRequestStatus.SUCCESS
				&& event.getPlannerRequest().getRequestInfo().getRequestType() == PlannerRequestType.BOOK) {

			bookingSuccessCounter++;
			TestLog.info(mainClassName
					+ " notifyPlannerResponse() bookingSuccess");

		} else if (event.getRequestStatus() == PlannerRequestStatus.SUCCESS
				&& event.getPlannerRequest().getRequestInfo().getRequestType() == PlannerRequestType.CANCEL_BOOKING) {

			cancelSuccessCounter++;
			eventDeletedSucess = true;
			TestLog.info(mainClassName
					+ " notifyPlannerResponse() cancelSuccess");

		} else if (event.getRequestStatus() == PlannerRequestStatus.FAILED // TODO
				&& event.getPlannerRequest().getRequestInfo().getRequestType() == PlannerRequestType.CANCEL_BOOKING) {
			cancelFailedCounter++;
			TestLog.info(mainClassName
					+ " notifyPlannerResponse() cancelFailed");
		} else if (event.getRequestStatus() == PlannerRequestStatus.FAILED // TODO
				&& event.getPlannerRequest().getRequestInfo().getRequestType() == PlannerRequestType.BOOK) {
			bookingFailedCounter++;
			TestLog.info(mainClassName
					+ " notifyPlannerResponse() bookingFailed");
		} else {

			TestLog.info(mainClassName
					+ "notifyPlannerResponse() WEIRD RESPONSE CHECK FOR ERROR");
			weirdError = true;
		}

	}

	public void onPlannerEvent(PlannerEvent event) {

		TestLog.info(mainClassName + "[onPlannerEvent]Entry ");
		TestLog.info(mainClassName + "[onPlannerEvent] Event Locator "
				+ event.getLocator());

		XTVEventLocator eventLocator = null;
		TestLog.info(mainClassName + "[onPlannerEvent]Event Locator  "
				+ ((XTVEventLocator) event.getLocator()).getXTVEventId());

		eventLocator = (XTVEventLocator) event.getLocator();

		if (!(event instanceof PlannerRecordEvent)) {

			TestLog.info(mainClassName
					+ "[onPlannerEvent] Event is not record notification event");
			return;
		}

		if (deleteEventRequested)
			return;

		// //////////////////////////////////
		// Checking for correct locator
		// ////////////////////////////////////
		try {
			if (dvbEventLocator.compareLocator(((XTVEventLocator) event
					.getLocator()).getEventLocator())) {
				TestLog.info(mainClassName
						+ "[onPlannerEvent] Same event locator");

			} else {
				TestLog.info(mainClassName
						+ "[onPlannerEvent] Differet event locator. Cleanning up and Returning");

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
					try {
						plannerRequest.send();
						deleteEventRequested = true;
					} catch (PlannerException e) {
						TestLog.info(mainClassName
								+ "[onPlannerEvent] PlannerException ");
					}
					TestLog.info(mainClassName
							+ "[onPlannerEvent] Sent delete request");
					stall(PPMContantFields.WAIT_TIME_FOR_EVENT_BOOK);
				} else {
					TestLog.info(mainClassName
							+ "[onPlannerEvent] event locator is null ");
				}

				return;
			}
		} catch (InvalidLocatorException e1) {
			TestLog.info(mainClassName
					+ "[onPlannerEvent] InvalidLocatorException"
					+ e1.getMessage());
		}

		// //////////////////////////////////
		// Checking for notifications
		// ////////////////////////////////////

		if (((PlannerRecordEvent) event).getNotificationType() == PlannerRecordEvent.PLANNER_RECORD_NOTIFICATION_TYPE_RECORD_STARTED) {

			TestLog.info(mainClassName
					+ "[onPlannerEvent] PLANNER_RECORD_NOTIFICATION_TYPE_RECORD_STARTED");
			reqTable.clear();
			// set the Locator
			reqTable.put(new Integer(PlannerRequestParamType.LOCATOR),
					eventLocator);
			// set the target type
			reqTable.put(new Integer(PlannerRequestParamType.TARGET_TYPE),
					new Integer(PlannerParam.TargetType.LOCAL_PVR));

			// set the booking type
			reqTable.put(
					new Integer(PlannerRequestParamType.CANCELLATION_TYPE),
					new Integer(BookingCancellationType.STOP_ITEM));

			// get planner request info from helper class
			plannerRequestInfo = pPMHelper1.getPlannerRequestInfo(
					PlannerRequestType.CANCEL_BOOKING, reqTable);

			// get planner request from helper class
			plannerRequest = pPMHelper1.getPlannerRequestInstance(this,
					plannerRequestInfo);
			try {
				plannerRequest.send();
			} catch (PlannerException e) {
				TestLog.info("PlannerException" + e.getMessage());
			}
			stall(PPMContantFields.WAIT_TIME_FOR_EVENT_BOOK);

		} else if (((PlannerRecordEvent) event).getNotificationType() == PlannerRecordEvent.PLANNER_RECORD_NOTIFICATION_TYPE_RECORD_STOPPED) {

			TestLog.info(mainClassName
					+ "[onPlannerEvent] PLANNER_RECORD_NOTIFICATION_TYPE_RECORD_STOPPED");
			try {

				reqTable.clear();
				if (dvbEventLocator != null) {
					// set the Locator

					// set the target type
					reqTable.put(new Integer(
							PlannerRequestParamType.TARGET_TYPE), new Integer(
							PlannerParam.TargetType.LOCAL_PVR));

					if (bookingSuccessCounter > 20) {

						reqTable.put(new Integer(
								PlannerRequestParamType.LOCATOR), eventLocator);
						reqTable.put(
								new Integer(
										PlannerRequestParamType.CANCELLATION_TYPE),
								new Integer(BookingCancellationType.DELETE_ITEM));
						// get planner request info from helper class
						plannerRequestInfo = pPMHelper1.getPlannerRequestInfo(
								PlannerRequestType.CANCEL_BOOKING, reqTable);
						deleteEventRequested = true;

					} else {
						reqTable.put(new Integer(
								PlannerRequestParamType.LOCATOR),
								dvbEventLocator);
						reqTable.put(new Integer(
								PlannerRequestParamType.DVB_EVENT_INFORMATION),
								classEvent);
						// set the booking strategy
						reqTable.put(new Integer(
								PlannerRequestParamType.BOOKING_STRATEGY),
								new Integer(BookingStrategy.SCHEDULE));
						// set the booking type
						reqTable.put(new Integer(
								PlannerRequestParamType.BOOKING_TYPE),
								new Integer(BookingType.RECORD));
						// get planner request info from helper class
						plannerRequestInfo = pPMHelper1.getPlannerRequestInfo(
								PlannerRequestType.BOOK, reqTable);
					}

					// get planner request from helper class
					plannerRequest = pPMHelper1.getPlannerRequestInstance(this,
							plannerRequestInfo);
					plannerRequest.send();
					stall(PPMContantFields.WAIT_TIME_FOR_EVENT_BOOK);
				} else {
					TestLog.info(mainClassName
							+ "[onPlannerEvent]  event locator is null ");
				}

			} catch (Exception e) {
				TestLog.info(mainClassName + "[onPlannerEvent]  Exception ");
				PPMHelper1.PrintException(e, mainClassName);

			}

		} else {
			TestLog.info(mainClassName
					+ "[onPlannerEvent] INCORRECT RECORD NOTIFICATION");
		}

	}

	public void streamStateChanged(int streamType, int newState) {

		TestLog.info(mainClassName + " streamStateChanged() streamtype "
				+ streamType + " newState " + newState);

		if (streamType == StreamType.LIVE
				&& newState == StreamState.STREAM_STATE_STARTED) {
			tuneSuccess = true;
			/** Get planner stop recording */

		}

	}

	public void waitTimeComplete() {
		dvbEventLocator = classEvent.getEventLocator();

		TestLog.info(mainClassName + " execute() dvbEventLocator "
				+ dvbEventLocator.toString());

		TestLog.info(mainClassName + " execute()  : targetType " + targetType);

		reqTable = new Hashtable();
		if (dvbEventLocator != null)
			// set the Locator
			reqTable.put(new Integer(PlannerRequestParamType.LOCATOR),
					dvbEventLocator);
		reqTable.put(
				new Integer(PlannerRequestParamType.DVB_EVENT_INFORMATION),
				classEvent);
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
