/*****************************************************************************
 *  
Copyright (c) 2013  : Cisco Video Technologies India Pvt Ltd.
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
 * 	 File Name			:	 REM_005_BookAnCurrentEventOfTunedServiceForAutoTuneReminder.java            
 * 	 Author				:	 silambarasanm                  
 * 	 Date				:	 June 3, 2013           
 *****************************************************************************
 */
package com.nds.droid.app.testcases.PPM_DVRLite.DVRLite_Reminder;

import java.util.Hashtable;

import com.nds.droid.app.helper.ReminderOperartion;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.app.testcases.PPM_DVRLite.DVRLite_PPMHelper.PPMContantFields;
import com.nds.droid.app.testcases.PPM_DVRLite.DVRLite_PPMHelper.PPMHelper1;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.ppm.PlannerEvent;
import com.nds.epg.ppm.PlannerEventListener;
import com.nds.epg.ppm.PlannerException;
import com.nds.epg.ppm.PlannerParam;
import com.nds.epg.ppm.PlannerParam.BookingCancellationType;
import com.nds.epg.ppm.PlannerParam.BookingStrategy;
import com.nds.epg.ppm.PlannerParam.BookingType;
import com.nds.epg.ppm.PlannerParam.TargetType;
import com.nds.epg.ppm.PlannerReminderEvent;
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
import com.nds.epg.stream.StreamException;
import com.nds.epg.stream.StreamManager;
import com.nds.epg.stream.StreamState;
import com.nds.epg.stream.StreamStateListener;
import com.nds.epg.stream.StreamType;
import com.nds.epg.xtvsi.BookingException;

/**
 * Book a current event of tuned service for auto tune reminder
 * 
 */
public class REM_005_BookAnCurrentEventOfTunedServiceForAutoTuneReminder extends
		TestCase implements PlannerRequestListener, StreamStateListener,
		PlannerEventListener {
	private String mainClassName = "REM_005_BookAnCurrentEventOfTunedServiceForAutoTuneReminder ";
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
	private boolean bookingFailed;
	private int targetType;
	private boolean eventDeletedSucess;

	/* NOTE : RECORD LISTNER also added to check whether record is initiated */
	/**
	 * <li>Get service list</li> <li>tune to required service from service list</li>
	 * <li>wait for notification</li>
	 * */
	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info(mainClassName + " init() entry");
		boolean status = false;
		try {
			ReminderOperartion.deleteAllReminders();
		} catch (InvalidParameterException e1) {
			TestLog.info(mainClassName
					+ " init() Delete Reminder Invalid Parameter exception"
					+ e1.getMessage());
		} catch (BookingException e1) {
			TestLog.info(mainClassName
					+ " init() Delete Reminder Booking exception"
					+ e1.getMessage());
		}
		ServiceSelector serviceSelector = new ServiceSelector();
		serList = serviceSelector.getServiceList();
		TestLog.info(mainClassName + " init() serList size " + serList.size());
		try {
			indexOfService = serList
					.findService(PPMContantFields.SERVICE_NUMBER_102);
			service = (Service) serList.elementAt(indexOfService);
			StreamManager.getInstance().registerListener(
					StreamStateListener.STREAM_STATE_LISTENER, this);
			serviceSelector.tuneToChannelByIndex(indexOfService);
			stall(PPMContantFields.WAIT_TIME_FOR_TUNE);
			TestLog.info(mainClassName + " init()  Service name = "
					+ service.getServiceName());
			status = true;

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
		TestLog.info(mainClassName + " execute() entry : tune Sucess ??"
				+ isTuneSucess);
		if (isTuneSucess) {

			boolean isFutureEvent = false;
			boolean isSeriesEvent = false;

			pPMHelper1 = PPMHelper1.getInstance(this);
			Event event = pPMHelper1.getEvent(service, isFutureEvent,
					isSeriesEvent);

			dvbEventLocator = event.getEventLocator();

			// targetType=ParameterExtractor.getIntParamValue(tcp,
			// "targetType");

			TestLog.info(mainClassName + " execute()  : targetType "
					+ targetType);

			reqTable = new Hashtable();

			if (dvbEventLocator != null) {
				// set the Locator
				reqTable.put(new Integer(PlannerRequestParamType.LOCATOR),
						dvbEventLocator);
				reqTable.put(new Integer(
						PlannerRequestParamType.DVB_EVENT_INFORMATION),
						(DVBEvent) event);
				// set the target type
				reqTable.put(new Integer(PlannerRequestParamType.TARGET_TYPE),
						new Integer(PlannerParam.TargetType.LOCAL_PVR));

				// set the booking strategy
				reqTable.put(new Integer(
						PlannerRequestParamType.BOOKING_STRATEGY), new Integer(
						BookingStrategy.SCHEDULE));

				// set the booking strategy
				reqTable.put(new Integer(
						PlannerRequestParamType.AUTO_TUNE_OPTION), new Boolean(
						true));
				// set the booking type
				reqTable.put(new Integer(PlannerRequestParamType.BOOKING_TYPE),
						new Integer(BookingType.REMIND));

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
				TestLog.info(mainClassName + " init() : event locator is null ");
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
		TestLog.info(mainClassName + " unInit() eventDeletedSucess "
				+ eventDeletedSucess);
		TestLog.info(mainClassName + " unInit() bookingFailed " + bookingFailed);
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
		if (eventDeletedSucess) {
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

		TestLog.info(mainClassName + " onPlannerResponse() getRequestStatus "
				+ event.getRequestStatus());

		TestLog.info(mainClassName + " onPlannerResponse() getRequestType "
				+ event.getPlannerRequest().getRequestInfo().getRequestType());

		if (event.getRequestStatus() == PlannerRequestStatus.SUCCESS
				&& event.getPlannerRequest().getRequestInfo().getRequestType() == PlannerRequestType.BOOK) {
			TestLog.info(mainClassName
					+ "onPlannerResponse Booking is sucess :  ");
			bookingSucess = true;
			boolean isDestroyed = pPMHelper1.destroyPlannerRequest(event
					.getPlannerRequest());
			TestLog.info(mainClassName
					+ "onPlannerResponse() is planner request destroyed "
					+ isDestroyed);

		} else if (event.getRequestStatus() == PlannerRequestStatus.SUCCESS
				&& event.getPlannerRequest().getRequestInfo().getRequestType() == PlannerRequestType.CANCEL_BOOKING) {
			TestLog.info(mainClassName
					+ "onPlannerResponse deleteing an event is sucess ");
			eventDeletedSucess = true;
			boolean isDestroyed = pPMHelper1.destroyPlannerRequest(event
					.getPlannerRequest());
			TestLog.info(mainClassName
					+ "onPlannerResponse() is planner request destroyed "
					+ isDestroyed);

		} else if (event.getRequestStatus() == 1
				&& event.getPlannerRequest().getRequestInfo().getRequestType() == PlannerRequestType.BOOK) {

			bookingFailed = true;
			boolean isDestroyed = pPMHelper1.destroyPlannerRequest(event
					.getPlannerRequest());
			TestLog.info(mainClassName
					+ "onPlannerResponse() is planner request destroyed "
					+ isDestroyed);

		} else {
			TestLog.info(mainClassName
					+ "onPlannerResponse Booking is fail : Test cases fail");
		}

	}

	public void onPlannerEvent(PlannerEvent event) {

		PlannerUpdateEvent plannerUpdateEvent = (PlannerUpdateEvent) event;

		TestLog.info(mainClassName + " notifyPlannerUpdate() getBookingType()"
				+ plannerUpdateEvent.getBookingType());

		TestLog.info(mainClassName + " notifyPlannerUpdate() getEventType "
				+ plannerUpdateEvent.getEventType());

		TestLog.info(mainClassName + " notifyPlannerUpdate() getLocator "
				+ plannerUpdateEvent.getLocator());

		if (event instanceof PlannerUpdateEvent) {

			if (plannerUpdateEvent.getEventType() == PlannerUpdateEvent.PLANNER_UPDATE_EVENT_TYPE_BOOKED) {

				reqTable = new Hashtable();
				// set the Locator
				reqTable.put(new Integer(PlannerRequestParamType.LOCATOR),
						plannerUpdateEvent.getLocator());
				// set the target type
				reqTable.put(new Integer(PlannerRequestParamType.TARGET_TYPE),
						new Integer(TargetType.LOCAL_PVR));

				// set the booking type
				reqTable.put(new Integer(
						PlannerRequestParamType.CANCELLATION_TYPE),
						new Integer(BookingCancellationType.DELETE_ITEM));

				plannerRequestInfo = pPMHelper1.getPlannerRequestInfo(
						PlannerRequestType.CANCEL_BOOKING, reqTable);
				plannerRequest = pPMHelper1.getPlannerRequestInstance(this,
						plannerRequestInfo);
				try {
					plannerRequest.send();
					TestLog.info("Sending cancelling request");
					stall(PPMContantFields.WAIT_TIME_FOR_EVENT_DELETE);
				} catch (PlannerException e) {
					TestLog.info(mainClassName
							+ " onPlannerEvent PlannerException "
							+ e.getMessageId());
				}
			}
		} else if (event instanceof PlannerReminderEvent) {
			int notificationType = ((PlannerReminderEvent) event)
					.getNotificationType();
			switch (notificationType) {
			case PlannerReminderEvent.PLANNER_REMINDER_NOTIFICATION_TYPE_REMINDER:
				TestLog.debug(" onPlannerEvent PLANNER_REMINDER_NOTIFICATION_TYPE_REMINDER ");
			}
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
		}

	}

}
