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
 * 	 File Name			:	 REM_013_AutoTuneEnabled_BookReminderWithUserCancel.java            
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
import com.nds.epg.ppm.PlannerReminderEvent;
import com.nds.epg.ppm.PlannerRequest;
import com.nds.epg.ppm.PlannerRequestInfo;
import com.nds.epg.ppm.PlannerRequestListener;
import com.nds.epg.ppm.PlannerRequestParamType;
import com.nds.epg.ppm.PlannerRequestStatus;
import com.nds.epg.ppm.PlannerRequestType;
import com.nds.epg.ppm.PlannerResponseEvent;
import com.nds.epg.si.event.DVBEvent;
import com.nds.epg.si.event.EventList;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.si.service.Service;
import com.nds.epg.si.service.ServiceList;
import com.nds.epg.stream.StreamException;
import com.nds.epg.stream.StreamManager;
import com.nds.epg.stream.StreamState;
import com.nds.epg.stream.StreamStateListener;
import com.nds.epg.stream.StreamType;
import com.nds.epg.system.DisplayControl;
import com.nds.epg.system.SystemManager;
import com.nds.epg.system.VideoControl;
import com.nds.epg.xtvsi.BookingException;

/**
 * Book an event for reminder with auto tune enabled on video control with user
 * cancel
 * 
 */
public class REM_013_AutoTuneEnabled_BookReminderWithUserCancel extends
		TestCase implements PlannerRequestListener, StreamStateListener,
		PlannerEventListener {
	private String mainClassName = "REM_013_AutoTuneEnabled_BookReminderWithUserCancel ";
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
	private boolean notificationRecieved;
	private int targetType;
	private boolean eventDeletedSucess;
	private boolean isTestCasePass;
	private EventList eventlist;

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
		SystemManager sysMgr = SystemManager.getInstance();
		serList = serviceSelector.getServiceList();
		TestLog.info(mainClassName + " init() serList size " + serList.size());
		try {
			indexOfService = serList
					.findService(PPMContantFields.SERVICE_NUMBER_102);
			/* Setting reminder notification time in seconds */
			DisplayControl displayControl = sysMgr.getDisplayControl();
			displayControl
					.setEventReminderNotificationTime(PPMContantFields.REMINDER_NOTIFICATION_DURATION);
			sysMgr.setDisplayControl(displayControl);

			/* Setting auto tune value. */
			VideoControl videoControl = sysMgr.getVideoControl();
			videoControl.setAutoTuneOption(PPMContantFields.AUTO_TUNE_ENABLE);
			sysMgr.setVideoControl(videoControl);

			service = (Service) serList.elementAt(indexOfService);
			StreamManager.getInstance().registerListener(
					StreamStateListener.STREAM_STATE_LISTENER, this);
			serviceSelector.tuneToChannelByIndex(indexOfService);
			TestLog.info(mainClassName + " init()  Service name = "
					+ service.getServiceName());
			status = true;
			stall(PPMContantFields.WAIT_TIME_FOR_TUNE);
		} catch (Exception e) {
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

			pPMHelper1 = PPMHelper1.getInstance(this);
			eventlist = pPMHelper1.getEventList(service);

			TestLog.info(mainClassName + " execute() : event list size "
					+ eventlist.size());

			// targetType=ParameterExtractor.getIntParamValue(tcp,
			// "targetType");
			TestLog.info(mainClassName + " execute()  : targetType "
					+ targetType);

			if (eventlist.size() > 1) {
				DVBEvent event = (DVBEvent) eventlist.elementAt(1);
				dvbEventLocator = event.getEventLocator();
				reqTable = new Hashtable();
				if (dvbEventLocator != null)
					// set the Locator
					reqTable.put(new Integer(PlannerRequestParamType.LOCATOR),
							dvbEventLocator);
				reqTable.put(new Integer(
						PlannerRequestParamType.DVB_EVENT_INFORMATION), event);
				// set the target type
				reqTable.put(new Integer(PlannerRequestParamType.TARGET_TYPE),
						new Integer((PlannerParam.TargetType.LOCAL_PVR)));
				// set the booking strategy
				reqTable.put(new Integer(
						PlannerRequestParamType.BOOKING_STRATEGY), new Integer(
						BookingStrategy.SCHEDULE));

				// set the booking strategy
				reqTable.put(new Integer(
						PlannerRequestParamType.AUTO_TUNE_OPTION), new Boolean(
						false));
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
					TestLog.info(mainClassName + " booked event name : "
							+ event.getEventName());
					TestLog.info(mainClassName + " booked Duration :  "
							+ event.getEventDuration());
					TestLog.info(mainClassName + " waiting   Duration :  "
							+ (ReminderOperartion.getWaitTime(event) + 1)
							* 1000);
					stall((ReminderOperartion.getWaitTime(event) + 1) * 1000);
				} catch (PlannerException e) {
					TestLog.info(mainClassName
							+ " execute() PlannerException while sending request  "
							+ e.getMessageId());
				}
			} else {
				TestLog.info("event is not availble");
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

		boolean status = pPMHelper1.destroyInstances(this);
		TestLog.info(mainClassName + " unInit() status " + status);
		if (isTestCasePass) {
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
		} else {
			TestLog.info(mainClassName
					+ "onPlannerResponse Booking is fail : Test cases fail");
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

/**
	 * Add <code>ReminderListenerImpl</code> class is used to handle the event notification which was booked for reminder.
	 * <P>
	 * Application will get notified with the registered listener via
	 * {@link PlannerManager#addReminderListener(ReminderListener)
	 * . <br>
	 * On receiving the call-back, application need to get the event locator & notification type object via
	 * {@link ReminderEvent#geLocator()} & {@link ReminderEvent#getNotificationType()}. <br>
	 * Application can de-register the lister via
	 * {@link PlannerManager#removeReminderListener(ReminderListener)when no 
	 * more reminder notification are required.
	 * 
	 * @see ReminderEvent
	 * @see PlannerManager
	 */

	/**
	 * Method will be triggered by the PPM Event reminder system.
	 * 
	 * @param event
	 *            {@link #ReminderEvent}which has locator of the event booked
	 *            for REMIND/AUTOTUNE REMIND along with it notification type.
	 * 
	 */
	public void onPlannerEvent(PlannerEvent plannerEvent) {

		TestLog.info(" onPlannerEvent called ");

		if (plannerEvent instanceof PlannerReminderEvent) {
			int notificationType = ((PlannerReminderEvent) plannerEvent)
					.getNotificationType();
			switch (notificationType) {
			case PlannerReminderEvent.PLANNER_REMINDER_NOTIFICATION_TYPE_REMINDER:
				TestLog.info(" onPlannerEvent PLANNER_REMINDER_NOTIFICATION_TYPE_REMINDER ");
				isTestCasePass = true;
				reqTable = new Hashtable();

				// set the Locator
				reqTable.put(new Integer(PlannerRequestParamType.LOCATOR),
						plannerEvent.getLocator());
				// set the target type
				reqTable.put(new Integer(PlannerRequestParamType.TARGET_TYPE),
						new Integer(PlannerParam.TargetType.LOCAL_PVR));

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
					stall(PPMContantFields.WAIT_TIME_FOR_EVENT_DELETE);
				} catch (PlannerException e) {
					TestLog.info(mainClassName
							+ " onPlannerResponse() PlannerException "
							+ e.getMessageId());
				}

				break;

			case PlannerReminderEvent.PLANNER_REMINDER_NOTIFICATION_TYPE_AUTO_TUNE:
				TestLog.info(" onPlannerEvent Notification for TUNE ");
				isTestCasePass = false;
				stall(ReminderOperartion.waitForActionCompletion);
				break;
			}
		} else {
			TestLog.info(" [onPlannerEvent]  Event is not reminder event");

		}
	}

}
