/*****************************************************************************
 *  
Copyright (c) 2009  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 * 	 Project Name   	:	 MHC_DROID_nPVR         
 * 	 Task/Module Name 	:	 Personal  Planner Management
 * 	 File Name			:	 NPVR_051_AutoTuneDisable_BookAutoTuneReminderWithUserAccept.java            
 * 	 Author				:	 sunilh                  
 * 	 Date				:	 Sep 21, 2012           
 *****************************************************************************
 */
package com.nds.droid.app.testcases.PPM_DVRLite.DVRLite_Reminder;

import java.util.Hashtable;
import java.util.NoSuchElementException;

import com.nds.droid.app.helper.ReminderOperartion;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.app.testcases.PPM_DVRLite.DVRLite_PPMHelper.PPMContantFields;
import com.nds.droid.app.testcases.PPM_DVRLite.DVRLite_PPMHelper.PPMHelper1;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.ppm.PlannerEvent;
import com.nds.epg.ppm.PlannerException;
import com.nds.epg.ppm.PlannerParam.BookingStrategy;
import com.nds.epg.ppm.PlannerParam.BookingType;
import com.nds.epg.ppm.PlannerEventListener;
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
 * <Strong><h1>Test cases Title:Reminder notification scenario for booking type
 * REMIND and Auto tune enabled - User accept the notification</h1></Strong>
 * 
 * <strong>Steps:</strong>
 * <p>
 * <ol>
 * <li>create service selector instance and get service list using API<br>
 * serList = serviceSelector.getServiceList()</li>
 * <li>get service list using API serList = serviceSelector.getServiceList()</li>
 * <li>get an index of required service from service list using API<br>
 * indexOfService = serList.findService(NPVRContantFields.SERVICE_NUMBER_101) by
 * passing service number</li>
 * <li>get an required service by passing index of service using API service =
 * (Service) serList.elementAt(indexOfService);</li>
 * <li>register stream state listener using API <br>
 * StreamManager.getInstance().registerListener(
 * StreamStateListener.STREAM_STATE_LISTENER, this)</li>
 * <li>tune to channel by passing index of service using API <br>
 * serviceSelector.tuneToChannel(indexOfService) wait for notification</li> <br>
 * <strong>-we should get notify in streamStateChanged(int streamType, int
 * newState)call back method as newState is STREAM_STARTED and Stream type LIVE.
 * </strong><br>
 * <li>if tune is success get current event locator using API <br>
 * dvbEventLocator = nPVRHelperClass.getEventLocator(service , false, false)</li>
 * <li>Get subscription status of box using helper class method <br>
 * NPVRHelperClass.getUserSubscriptionStatus( PlannerTargetType.NETWORK_PVR,
 * PlannerManager.PLANNER_SUBSCRIPTION_TYPE_PVR)</li>
 * <strong>- if box is enabled nPVR feature continue test cases or else exit
 * from test cases</strong>
 * <li>create NPVRHelperClass instance by passing required listener</li>
 * <li>
 * create an instance of Request hash table</li>
 * <li>put the event locator into request table reqTable.put(new Integer
 * (PlannerRequestParamType.LOCATOR), dvbEventLocator)</li>
 * <li>put target type into request table reqTable.put(new
 * Integer(PlannerRequestParamType.TARGET_TYPE), new
 * Integer(PlannerTargetType.NETWORK_PVR))</li>
 * <li>put the booking type into request table using API reqTable.put(new
 * Integer(PlannerRequestParamType.BOOKING_TYPE), new
 * Integer(BookingType.EVENT_BASED_RECORD))</li>
 * <li>get PlannerRequestInfo using Helper class API <br>
 * nPVRHelperClass.getPlannerRequestInfo(PlannerRequestType.BOOK, reqTable) by
 * passing Request hash table and PlannerRequestType</li>
 * <li>Get planner request from helper class API <br>
 * plannerRequest = nPVRHelperClass.getPlannerRequestInstance( this,
 * plannerRequestInfo)by passing plannerRequestListener and plannerRequestInfo</li>
 * <li>send a query to the PPM(personal planner manager) for requested planner
 * operation using API <br>
 * plannerRequest.send() wait for notification for record started and
 * PlannerResponse</li>
 * <strong>- if there is no conflict then we should get notify in
 * recordNotification(RecordEvent event) with notification type <br>
 * is RecordEvent.PLANNER_RECORD_NOTIFICATION_TYPE_RECORD_STARTED. - we should
 * also get notify in notifyPlannerResponse(PlannerResponseEvent event)with
 * status PlannerRequestStatus.SUCCESS.</strong>
 * 
 * <li>If there is any booking conflict than below sequence will be followed
 * before application get the {@link PlannerRequestStatus#SUCCESS}</li>
 * <li><strong>Once the there is booking conflict than we will be notified via
 * {@link ConflictListener#conflictNotification(ConflictEvent)}</strong></li>
 * 
 * <li>get ConflictInfo instance form API <br>
 * ConflictInfo info = event.getConflictInfo(); get the conflict controller to
 * manage the conflicts. controller = event.getConflictController();</li>
 * 
 * <li>if info.getNotificationType() ==
 * ConflictInfo.CONFLICT_NOTIFICATION_TYPE_OPENED && info.getConflictType() ==
 * ConflictInfo.CONFLICT_TYPE_TUNER_PREDICTED</li>
 * 
 * <li>get Conflict item list using API list = controller.getConflictItemList()</li>
 * <li>Resolve conflict by adding first element to API <br>
 * controller.addConflictItemsToConflictResoultion((ConflictItem) list .get(0))</li>
 * <li>test the conflict items which are added in resolution using <br>
 * ConflictController.testConflictResolution(ConflictResolutionListener) wait
 * for notification from
 * ConflictResolutionListener.notifyConflictResolutionStatus(int) callback
 * method</li>
 * 
 * <li><strong>If ConflictResolutionListener.notifyConflictResolutionStatus(int)
 * status is ConflictResolutionListener.CONFLICT_TEST_STATUS_PASS<br>
 * than application should commit the resolution using
 * ConflictController.commitConflictResolution(int).</strong></li>
 * 
 * - if ConflictResolutionListener.notifyConflictResolutionStatus(int) status is
 * ConflictResolutionListener.CONFLICT_TEST_STATUS_FAIL. <br>
 * add next item to API controller.addConflictItemsToConflictResoultion() and
 * test again till all conflict resolved
 * 
 * <li><strong>On successful commit we will receive the planner response <br>
 * via PlannerRequestListener.notifyPlannerResponse(PlannerResponseEvent)<br>
 * where we shall call PlannerResponseEvent.getRequestStatus() <br>
 * method to get the response status object i.e. PlannerRequestStatus.SUCCESS .<br>
 * and recordNotification(RecordEvent event) stating
 * RecordEvent.PLANNER_RECORD_NOTIFICATION_TYPE_RECORD_STARTED.<br>
 * if the status received is PlannerRequestStatus.SUCCESS and
 * RecordEvent.PLANNER_RECORD_NOTIFICATION_TYPE_RECORD_STARTED<br>
 * than we can conclude that requested booking is done successfully.</strong></li>
 * 
 * <li>After getting record start notification destroy planner request object
 * API plannerRequest.destroy()</li>
 * <li>get Planner request info instance from Helper class by passing
 * PlannerrequestType as CANCEL_BOOKING</li>
 * <li>Get planner request from helper class by passing PlannerrequestInfo and
 * listener</li>
 * <li>send request using API plannerequest.send() wait for notification</li>
 * 
 * <li><strong>On successful delete we will receive the planner response <br>
 * via PlannerRequestListener.notifyPlannerResponse(PlannerResponseEvent)<br>
 * where we shall call PlannerResponseEvent.getRequestStatus() <br>
 * method to get the response status object i.e. PlannerRequestStatus as
 * PlannerRequestStatus.SUCCESS.<br>
 * </strong></li>
 * 
 * </ol>
 * </p>
 * 
 */
public class REM_023_MultiReminderSameStartTime extends TestCase implements
		PlannerRequestListener, StreamStateListener, PlannerEventListener {
	private String mainClassName = "REM_023_MultiReminderSameStartTime ";
	private PPMHelper1 pPMHelper1;
	private PlannerRequest plannerRequest;
	private Hashtable reqTable;
	private PlannerRequestInfo plannerRequestInfo;
	private ServiceList serList;
	private int indexOfService;
	private Service service;
	private Service[] serviceArr;
	private boolean isTuneSucess;
	private boolean bookingSucess;
	private boolean testCase;
	private boolean notificationRecieved;
	private int targetType;
	private boolean eventDeletedSucess;
	private EventList eventlist;
	private DVBEvent[] eventArr;
	private int totalReminderNotificationCount;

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
		boolean event0assigned = false;
		TestLog.info(mainClassName + " init() ServiceSelector Start");
		ServiceSelector serviceSelector = new ServiceSelector();
		TestLog.info(mainClassName + " init() ServiceSelector");
		serList = serviceSelector.getServiceList();
		totalReminderNotificationCount = 0;
		TestLog.info(mainClassName + " init() getServiceList");
		serviceArr = new Service[30];
		int sameStartTimeEventIndex = 0;
		int correctBroadcastServiceIndex = 0;
		TestLog.info(mainClassName + " Loop to get correct service");
		for (int i = 0; i < serList.size(); i++) {
			try {
				if ((serList.elementAt(i) != null)
						&& (((Service) serList.elementAt(i)).getServiceName() != null)
						&& ((Service) serList.elementAt(i))
								.isBroadcasterNetworkService()
						&& (!((Service) serList.elementAt(i))
								.isBlockedService())) {
					TestLog.info(mainClassName
							+ " Inside Loop to get correct service");
					if (correctBroadcastServiceIndex > 29)
						break;
					serviceArr[correctBroadcastServiceIndex] = (Service) serList
							.elementAt(i);
					correctBroadcastServiceIndex++;
				}
			} catch (NoSuchElementException e) {
				TestLog.info(mainClassName + " NoSuchElementException"
						+ e.getMessage());
			} catch (InvalidServiceException e) {
				TestLog.info(mainClassName + " InvalidServiceException"
						+ e.getMessage());
			}
		}

		TestLog.info(mainClassName + " init() Number of correct services"
				+ correctBroadcastServiceIndex);

		try {
			indexOfService = serList
					.findService(PPMContantFields.SERVICE_NUMBER_101);
			service = (Service) serList.elementAt(indexOfService);
			StreamManager.getInstance().registerListener(
					StreamStateListener.STREAM_STATE_LISTENER, this);
			serviceSelector.tuneToChannelByIndex(indexOfService);
			stall(PPMContantFields.WAIT_TIME_FOR_TUNE);
		} catch (Exception e2) {

			e2.printStackTrace();
		}

		pPMHelper1 = PPMHelper1.getInstance(this);

		eventArr = new DVBEvent[15];
		TestLog.info(mainClassName + " init() serList size " + serList.size());
		try {
			for (int serviceIndex = 0; serviceIndex < serviceArr.length; serviceIndex++) {

				service = (Service) serviceArr[serviceIndex];
				TestLog.info(mainClassName + " init() Service Name"
						+ service.getServiceName());
				eventlist = pPMHelper1.getEventList(service);
				TestLog.info(mainClassName
						+ " init() Above Service's Total Events"
						+ eventlist.size());
				if (!event0assigned) {
					eventArr[0] = (DVBEvent) eventlist.elementAt(1);
					TestLog.info(mainClassName + " init() Event 0 "
							+ eventArr[0].getEventName());
					event0assigned = true;
				}

				for (int eventIndex = 0; eventIndex < eventlist.size(); eventIndex++) {
					if (eventArr[0].getEventStartTime() < ((DVBEvent) eventlist
							.elementAt(eventIndex)).getEventStartTime()) {
						TestLog.info(mainClassName
								+ " init() ComparingEventStartTime > Event0StartTime. Go to next service ");
						break;
					}
					if (eventArr[0].getEventStartTime() == ((DVBEvent) eventlist
							.elementAt(eventIndex)).getEventStartTime()) {
						TestLog.info(mainClassName + " Found"
								+ (sameStartTimeEventIndex + 1)
								+ "event with same start Time");
						eventArr[sameStartTimeEventIndex] = (DVBEvent) eventlist
								.elementAt(eventIndex);
						sameStartTimeEventIndex++;
						if (sameStartTimeEventIndex > 9)
							break;

					}
				}

				if (sameStartTimeEventIndex > 14)
					break;

			}

			status = true;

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

			TestLog.info(mainClassName + " execute() : event list size "
					+ eventlist.size());

			// targetType=ParameterExtractor.getIntParamValue(tcp,
			// "targetType");
			TestLog.info(mainClassName + " execute()  : targetType "
					+ targetType);
			for (int i = 0; i < 10; i++) {
				EventLocator dvbEventLocator = eventArr[i].getEventLocator();
				reqTable = new Hashtable();
				if (dvbEventLocator != null)
					// set the Locator
					reqTable.put(new Integer(PlannerRequestParamType.LOCATOR),
							dvbEventLocator);
				reqTable.put(new Integer(
						PlannerRequestParamType.DVB_EVENT_INFORMATION),
						eventArr[i]);
				reqTable.put(new Integer(
						PlannerRequestParamType.BOOKING_STRATEGY), new Integer(
						BookingStrategy.SCHEDULE));
				// set the target type
				reqTable.put(new Integer(PlannerRequestParamType.TARGET_TYPE),
						new Integer((PPMContantFields.LOCAL_PVR)));
				// set the booking type
				reqTable.put(new Integer(PlannerRequestParamType.BOOKING_TYPE),
						new Integer(BookingType.REMIND));
				reqTable.put(new Integer(
						PlannerRequestParamType.AUTO_TUNE_OPTION), new Boolean(
						true));
				// get planner request info from helper class
				plannerRequestInfo = pPMHelper1.getPlannerRequestInfo(
						PlannerRequestType.BOOK, reqTable);
				// get planner request from helper class
				plannerRequest = pPMHelper1.getPlannerRequestInstance(this,
						plannerRequestInfo);
				try {
					plannerRequest.send();
					TestLog.info(mainClassName + "BOOK REQUEST SENT " + i
							+ "EVENT DETAILS BELOW");
					TestLog.info(mainClassName + " booked event name : "
							+ eventArr[i].getEventName());
					TestLog.info(mainClassName + " booked Duration :  "
							+ eventArr[i].getEventDuration());
					if (i == 9) {
						TestLog.info(mainClassName
								+ " waiting   Duration :  "
								+ (ReminderOperartion.getWaitTime(eventArr[i]) + 5)
								* 1000);
						stall((ReminderOperartion.getWaitTime(eventArr[0]) + 5) * 1000);
					}
				} catch (PlannerException e) {
					TestLog.info(mainClassName
							+ " execute() PlannerException while sending request  "
							+ e.getMessageId());
				}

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
		if (testCase && (totalReminderNotificationCount == 10)) {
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

		TestLog.info(mainClassName
				+ " notifyPlannerResponse() planner response Event "
				+ event.getPlannerRequest().getRequestInfo().getRequestType());

		if (event.getRequestStatus() == PlannerRequestStatus.SUCCESS
				&& event.getPlannerRequest().getRequestInfo().getRequestType() == PlannerRequestType.BOOK) {
			TestLog.info(mainClassName
					+ "notifyPlannerResponse Booking is sucess :  ");
			bookingSucess = true;

			boolean isDestroyed = pPMHelper1.destroyPlannerRequest(event
					.getPlannerRequest());
			TestLog.info(mainClassName
					+ "notifyPlannerResponse() is planner request destroyed "
					+ isDestroyed);

		} else if (event.getRequestStatus() == PlannerRequestStatus.SUCCESS
				&& event.getPlannerRequest().getRequestInfo().getRequestType() == PlannerRequestType.CANCEL_BOOKING) {
			TestLog.info(mainClassName
					+ "notifyPlannerResponse deleteing an event is sucess ");
			eventDeletedSucess = true;
			boolean isDestroyed = pPMHelper1.destroyPlannerRequest(event
					.getPlannerRequest());
			TestLog.info(mainClassName
					+ "notifyPlannerResponse() is planner request destroyed "
					+ isDestroyed);
		} else {
			TestLog.info(mainClassName
					+ "notifyPlannerResponse Booking is fail : Test cases fail");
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
	public void onPlannerEvent(PlannerEvent event) {

		TestLog.debug(" [onPlannerEvent] called ");
		boolean hasTheSameLocator = false;
		if (event instanceof PlannerReminderEvent) {
			int notificationType = ((PlannerReminderEvent) event)
					.getNotificationType();
			switch (notificationType) {
			case PlannerReminderEvent.PLANNER_REMINDER_NOTIFICATION_TYPE_REMINDER:
				totalReminderNotificationCount++;
				TestLog.debug(" [onPlannerEvent] Notification for REMINDER ");
				for (int i = 0; i < 10; i++) {
					try {
						if (eventArr[i].getEventLocator().compareLocator(
								((XTVEventLocator) event.getLocator())
										.getEventLocator())) {
							TestLog.debug(" Has Same event locator");
							hasTheSameLocator = true;
						}
					} catch (InvalidLocatorException e) {
						// TODO Auto-generated catch block
						e.printStackTrace();
					}
				}
				if (!hasTheSameLocator) {

					testCase = true;
				}
				break;

			case PlannerReminderEvent.PLANNER_REMINDER_NOTIFICATION_TYPE_AUTO_TUNE:
				TestLog.debug(" [onPlannerEvent] Notification for TUNE ");

			}
		} else {

			TestLog.debug(" [onPlannerEvent] Event is not reminder event");
		}

	}

}
