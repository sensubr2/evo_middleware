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
 * 	 Task/Module Name 	:	 Unified Resource Conflict Manager
 * 	 File Name			:	 URCM_001_BC_ConflictResolution.java            
 * 	 Author				:	 silambarasanm                  
 * 	 Date				:	 Dec 2, 2013           
 *****************************************************************************
 */
package com.nds.droid.app.testcases.URCM.BookingConflict;

import java.util.Hashtable;

import com.nds.droid.app.helper.RecordHelper;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.app.helper.TimerListener;
import com.nds.droid.app.helper.TimerManager;
import com.nds.droid.app.testcases.PPM.PPMHelper.PPMHelper1;
import com.nds.droid.app.testcases.PPM_DVRLite.DVRLite_PPMHelper.PPMContantFields;
import com.nds.droid.app.testcases.URCM.URCMHelper.URCMConstantFields;
import com.nds.droid.app.testcases.URCM.URCMHelper.URCMHelper;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.EPGTime;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.ppm.PlannerEvent;
import com.nds.epg.ppm.PlannerEventListener;
import com.nds.epg.ppm.PlannerException;
import com.nds.epg.ppm.PlannerParam;
import com.nds.epg.ppm.PlannerRequest;
import com.nds.epg.ppm.PlannerRequestListener;
import com.nds.epg.ppm.PlannerRequestStatus;
import com.nds.epg.ppm.PlannerRequestType;
import com.nds.epg.ppm.PlannerResponseEvent;
import com.nds.epg.rcm.ConflictActionEvent;
import com.nds.epg.rcm.ConflictActionListener;
import com.nds.epg.rcm.ConflictCheckActionEvent;
import com.nds.epg.rcm.ConflictController;
import com.nds.epg.rcm.ConflictEvent;
import com.nds.epg.rcm.ConflictException;
import com.nds.epg.rcm.ConflictItem;
import com.nds.epg.rcm.ConflictItemList;
import com.nds.epg.rcm.ConflictItemsRetrievalActionEvent;
import com.nds.epg.rcm.ConflictListener;
import com.nds.epg.rcm.ConflictParam;
import com.nds.epg.rcm.ConflictParamType;
import com.nds.epg.rcm.ConflictResolutionActionEvent;
import com.nds.epg.rcm.ConflictSet;
import com.nds.epg.rcm.ConflictSetsRetrievalActionEvent;
import com.nds.epg.rcm.ConflictStatus;
import com.nds.epg.si.event.DVBEventFilter;
import com.nds.epg.si.event.DVBEventList;
import com.nds.epg.si.event.Event;
import com.nds.epg.si.service.Service;
import com.nds.epg.si.service.ServiceList;
import com.nds.epg.xtvsi.BookingException;

/**
 * Description:Check,test and resolve the conflict with multiple conflict items.
 * 1. Book two future events e1 and e2 of service s1 and s2. e1 and e2 should
 * overlap in time. Book event e3 of service s3. 2. After fail response from
 * PPM, check for conflict with initiator(here e3) in URCM 3. Get those TWO
 * conflict items using controller. 4. Test the conflict items before actual
 * resolution 5. Resolve the conflict by using resolveConflict()
 */

public class URCM_007_BC_InitiatorExpiry extends TestCase implements
		PlannerEventListener, PlannerRequestListener, ConflictListener,
		ConflictActionListener, TimerListener {

	private String mainClassName = "URCM_007_BC_InitiatorExpiry ";

	private PPMHelper1 pPMHelper1;
	private URCMHelper conflictHelper;
	private RecordHelper recordHelper;
	private ConflictController conflictController;

	private DVBEventList eventList1, eventList2, eventList3;
	private Event event1, event2, event3;
	private boolean bookingSucess, gotConflictResolution,
			gotConflictItemRetrieval, gotConflictCheck,
			conflictGotAlreadyResolved, testConflictResolutionSent,
			resolveConflictSent, conflictGotTested, ppmConflictResponse,
			waitedForNextEvent;
	private Service service1, service2, service3;

	private ConflictItem affectingItems[];
	private int indexOfService;
	private ServiceList serList;
	private ServiceSelector serviceSelector;
	private PlannerRequest[] plannerRequest;
	private TimerManager timerManager;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info(mainClassName + " init[] Entry ");
		boolean status = true;

		pPMHelper1 = PPMHelper1.getInstance(this);
		conflictHelper = URCMHelper.getInstance(this);
		recordHelper = new RecordHelper();
		timerManager = TimerManager.getInstace();

		try {
			timerManager.registerTimerListener(this);
		} catch (InvalidParameterException e) {
			System.out
					.println("onConflictNotification registerTimerListener  InvalidParameterException ");
		}

		try {
			recordHelper.deleteAllRecords();
		} catch (InvalidParameterException e1) {
			TestLog.info(mainClassName
					+ " init() Delete Record Invalid Parameter exception"
					+ e1.getMessage());
			status = false;
		} catch (BookingException e1) {
			TestLog.info(mainClassName
					+ " init() Delete Record Booking exception"
					+ e1.getMessage());
			status = false;
		}
		serviceSelector = new ServiceSelector();
		serList = serviceSelector.getServiceList();
		try {
			if ((serList != null) && (serList.size() > 0)) {
				/* Get the first service */
				indexOfService = serList
						.findService(PPMContantFields.SERVICE_NUMBER_112);
				service1 = (Service) serList.elementAt(indexOfService);
				if (service1 != null) {
					/* copy the index of service1 */

					TestLog.info(mainClassName + "[init()] "
							+ "Service1 name = " + service1.getServiceName());

				}

				/* Get the second service */
				indexOfService = serList
						.findService(PPMContantFields.SERVICE_NUMBER_114);
				service2 = (Service) serList.elementAt(3);
				if (service2 != null) {
					/* copy the index of service2 */

					TestLog.info(mainClassName + "[init()] "
							+ "Service2 name = " + service2.getServiceName());

				}

				/* Get the third service */
				indexOfService = serList
						.findService(PPMContantFields.SERVICE_NUMBER_115);
				service3 = (Service) serList.elementAt(indexOfService);
				if (service3 != null) {
					/* copy the index of service3 */

					TestLog.info(mainClassName + "[init()] "
							+ "Service3 name = " + service3.getServiceName());

				}

			}
		} catch (Exception e) {

			TestLog.info(mainClassName + "[init()] Exception"
					+ e.getMessage());
			status = false;
		}

		/* Create event list for the 3 services */
		DVBEventFilter eventFilter = (DVBEventFilter) DVBEventFilter
				.getDVBEventFilter();

		try {
			eventFilter.setEventFilterMaxEvent(20);
			eventFilter.setEventFilterStartTime(EPGTime.getUTCCurrentTime());

			eventList1 = (DVBEventList) service1
					.getServiceEventList(eventFilter);
			System.out
					.println(mainClassName
							+ "[init()] Size of Event List 1 is = "
							+ eventList1.size());
			eventList2 = (DVBEventList) service2
					.getServiceEventList(eventFilter);
			System.out
					.println(mainClassName
							+ "[init()] Size of Event List 2 is = "
							+ eventList2.size());
			eventList3 = (DVBEventList) service3
					.getServiceEventList(eventFilter);
			System.out
					.println(mainClassName
							+ "[init()] Size of Event List 3 is = "
							+ eventList3.size());
		} catch (Exception e) {

			TestLog.info(mainClassName + "[init()] Exception"
					+ e.getMessage());
			status = false;

		}
		/*
		 * Find the 3 events which overlaps and will cause booking time conflict
		 */
		if ((eventList1 == null) || (eventList2 == null)
				|| (eventList3 == null)) {
			TestLog.info(mainClassName
					+ "[init()] Did not find overlapping events,"
					+ " test cannot continue ");
			return false;
		}

		event1 = (Event) eventList1.elementAt(0);
		event3 = (Event) eventList3.elementAt(0);
		if ((event1.getEventStartTime() + event1.getEventDuration()) != (event3
				.getEventStartTime() + event3.getEventDuration())) {

			event2 = (Event) eventList2.elementAt(0);

		} else {
			stall((event1.getEventDuration() + 3000)
					- ((EPGTime.getUTCCurrentTime() - event1
							.getEventStartTime()) * 1000));
			System.out
					.println(mainClassName
							+ "[init()] Stalling for "
							+ ((event1.getEventDuration() + 3000) - ((EPGTime
									.getUTCCurrentTime() - event1
									.getEventStartTime()) * 1000))
							+ "milliseconds");
			waitedForNextEvent = true;
		}
		return status;

	}

	public void execute() {
		TestLog.info(mainClassName + " execute[] Called ");

		if (waitedForNextEvent) {
			event1 = (Event) eventList1.elementAt(0);

			event3 = (Event) eventList3.elementAt(0);
			if ((event1.getEventStartTime() + event1.getEventDuration()) != (event3
					.getEventStartTime() + event3.getEventDuration())) {

				event2 = (Event) eventList2.elementAt(0);

			}
		}

		TestLog.info(" Event1 Duration " + event1.getEventDuration()
				+ " start time " + event1.getEventStartTime());
		TestLog.info(" Event2 Duration " + event2.getEventDuration()
				+ " start time " + event2.getEventStartTime());
		TestLog.info(" Event3 Duration " + event3.getEventDuration()
				+ " start time " + event3.getEventStartTime());

		TestLog.info(" Current UTC time " + EPGTime.getUTCCurrentTime());

		TestLog.info(" Current Local time "
				+ EPGTime.getLocalCurrentTime());

		plannerRequest = conflictHelper.createBookingConflictRequest(event3,
				event2, event1, pPMHelper1, this);
		try {
			plannerRequest[0].send();
			plannerRequest[1].send();
			plannerRequest[2].send();
			stall(URCMConstantFields.STALL_TIME_BC_CONFLICT_BOOK);
			TestLog.info(mainClassName
					+ " execute[] Planner Request Sent for creating conflict ");
		} catch (PlannerException e) {
			TestLog.info(mainClassName + " init[] PlannerException "
					+ e.getMessageId());
		}

		TestLog.info(mainClassName
				+ " execute[] Book the event that initiated the conflict");
	}

	public void onPlannerResponse(PlannerResponseEvent responseEvent) {

		TestLog.info(mainClassName
				+ " [onPlannerResponse] getRequestStatus "
				+ responseEvent.getRequestStatus());
		TestLog.info(mainClassName
				+ " [onPlannerResponse]getRequestType "
				+ responseEvent.getPlannerRequest().getRequestInfo()
						.getRequestType());

		if (responseEvent.getRequestStatus() == PlannerRequestStatus.SUCCESS
				&& responseEvent.getPlannerRequest().getRequestInfo()
						.getRequestType() == PlannerRequestType.BOOK) {
			if (conflictGotAlreadyResolved) {
				// This flag is to check booking success for initiated event
				// after resolving the conflict
				System.out
						.println(mainClassName
								+ "[onPlannerResponse] Booking SUCCESS after resolving conflict");
				bookingSucess = true;
			} else {
				System.out
						.println(mainClassName
								+ "[onPlannerResponse] Booking SUCCESS before resolving conflict");
			}

		} else if (responseEvent.getRequestStatus() == PlannerRequestStatus.FAILED
				&& responseEvent.getPlannerRequest().getRequestInfo()
						.getRequestType() == PlannerRequestType.BOOK) {
			TestLog.info(mainClassName
					+ "[onPlannerResponse] Booking FAIL :  ");

		} else if (responseEvent.getRequestStatus() == PlannerRequestStatus.SUCCESS
				&& responseEvent.getPlannerRequest().getRequestInfo()
						.getRequestType() == PlannerRequestType.CANCEL_BOOKING) {
			TestLog.info(mainClassName
					+ "[onPlannerResponse] CANCEL SUCCESS ");

		} else if (responseEvent.getRequestStatus() == PlannerRequestStatus.RESOURCE_CONFLICT
				&& responseEvent.getPlannerRequest().getRequestInfo()
						.getRequestType() == PlannerRequestType.BOOK) {
			ppmConflictResponse = true;
			TestLog.info(mainClassName
					+ "[onPlannerResponse] There is conflict ");
			System.out
					.println(mainClassName
							+ "[onPlannerResponse] Creating controller for checking conflict ");
			Hashtable initiator = new Hashtable();
			initiator.put(new Integer(ConflictParamType.LOCATOR),
					event1.getEventLocator());
			initiator.put(new Integer(ConflictParamType.CONFLICT_ITEM_TYPE),
					new Integer(ConflictParam.ConflictItemType.RECORD));
			initiator.put(new Integer(ConflictParamType.TARGET_TYPE),
					new Integer(PlannerParam.TargetType.LOCAL_PVR));
			conflictController = URCMHelper.conflictManager
					.createConflictController(initiator);
			try {
				conflictController.registerConflictActionListener(this);
			} catch (ConflictException e1) {
				TestLog.info(mainClassName
						+ "[onPlannerResponse] ConflictException "
						+ e1.getMessage());
			}
			try {
				TestLog.info(mainClassName
						+ "[onPlannerResponse] Calling CheckConflict ");
				conflictController.checkConflict();
				stall(URCMConstantFields.STALL_TIME_BC_CHECK);
			} catch (ConflictException e) {
				TestLog.info(mainClassName
						+ " [onPlannerResponse] ConflictException "
						+ e.getMessage());
			}

		} else {
			TestLog.info(mainClassName
					+ "onPlannerResponse Booking is fail : Test cases fail");
		}

		boolean isDestroyed = pPMHelper1.destroyPlannerRequest(responseEvent
				.getPlannerRequest());
		TestLog.info(mainClassName
				+ "onPlannerResponse() is planner request destroyed "
				+ isDestroyed);

	}

	public void onConflictActionNotification(ConflictActionEvent actionEvent) {

		TestLog.info(mainClassName
				+ " [onConflictActionNotification] Entry ");

		if (actionEvent.getEventType() == ConflictActionEvent.CONFLICT_CHECK_ACTION_EVENT_TYPE) {
			System.out
					.println(mainClassName
							+ " [onConflictActionNotification] Got CONFLICT CHECK Notification");

			gotConflictCheck = true;
			ConflictCheckActionEvent checkAction = (ConflictCheckActionEvent) actionEvent;
			ConflictStatus[] events = checkAction.getConflictStatus();

			for (int i = 0; i < events.length; i++) {
				ConflictStatus status = events[i];
				if (status.getConflictMask() == ConflictParam.ConflictType.TUNER_PREDICTED
						&& status.getTargetType() == PlannerParam.TargetType.LOCAL_PVR) {

					try {
						conflictController
								.getConflictItemList(ConflictParam.ConflictType.TUNER_PREDICTED);
						stall(URCMConstantFields.STALL_TIME_BC_RETRIEVAL);

					} catch (ConflictException e) {
						System.out
								.println(mainClassName
										+ " [onConflictActionNotification] ConflictException "
										+ e.getMessage());
					}
				}
			}

		}
		if (actionEvent.getEventType() == ConflictActionEvent.CONFLICT_ITEM_RETRIEVAL_ACTION_EVENT_TYPE) {
			System.out
					.println(mainClassName
							+ " [onConflictActionNotification] Got CONFLICT ITEM RETRIEVAL Notification");

			gotConflictItemRetrieval = true;
			ConflictItemsRetrievalActionEvent itemsAction = (ConflictItemsRetrievalActionEvent) actionEvent;
			ConflictItemList list = itemsAction.getConflictItemList();
			affectingItems = new ConflictItem[1];

			for (int itemIndex = 0; itemIndex < list.size(); itemIndex++) {
				affectingItems[0] = (ConflictItem) list.get(itemIndex);

				TestLog.info(mainClassName
						+ " [onConflictActionNotification] affectingItem["
						+ itemIndex + "].getItemType(): "
						+ affectingItems[itemIndex].getItemType());
				TestLog.info(mainClassName
						+ " [onConflictActionNotification] affectingItem["
						+ itemIndex + "].getJobType(): "
						+ affectingItems[itemIndex].getJobType());

				if (ConflictItem.CONFLICT_JOB_TYPE_AFFECTING == affectingItems[0]
						.getJobType()) {
					break;
				}
			}

			try {
				conflictController.testConflictResolution(
						ConflictParam.ConflictType.TUNER_PREDICTED,
						affectingItems);
				testConflictResolutionSent = true;
				stall(URCMConstantFields.STALL_TIME_BC_RESOLUTION);

			} catch (ConflictException e) {

				TestLog.info(mainClassName
						+ " [onConflictActionNotification] ConflictException "
						+ e.getMessage());
			}

		}
		if (actionEvent.getEventType() == ConflictActionEvent.CONFLICT_SET_RETRIEVAL_ACTION_EVENT_TYPE) {
			System.out
					.println(mainClassName
							+ " [onConflictActionNotification] Got CONFLICT SET RETRIEVAL Notification");

			ConflictSetsRetrievalActionEvent setAction = (ConflictSetsRetrievalActionEvent) actionEvent;
			ConflictSet[] sets = setAction.getConflictSets();

			for (int i = 0; i < sets.length; i++) {
				ConflictSet set = sets[i];
				set.getConflictItemList();
			}
		}
		if (actionEvent.getEventType() == ConflictActionEvent.CONFLICT_RESOLUTION_ACTION_EVENT_TYPE) {
			System.out
					.println(mainClassName
							+ " [onConflictActionNotification] Got CONFLICT RESOULTION Notification");

			ConflictResolutionActionEvent resAction = (ConflictResolutionActionEvent) actionEvent;

			if (!resolveConflictSent) {
				if (resAction.getConflictResolutionStatus() == ConflictResolutionActionEvent.CONFLICT_RESOLUTION_STATUS_RESOLVED) {
					conflictGotTested = true;

					TestLog.info("onConflictNotification Current time"
							+ EPGTime.getUTCCurrentTime());

					TestLog.info(mainClassName
							+ "Waiting for"
							+ ((event1.getEventDuration() + 30000) - ((EPGTime
									.getUTCCurrentTime() - event1
									.getEventStartTime()) * 1000))
							+ "milliseconds");

					stall((event1.getEventDuration() + 30000)
							- ((EPGTime.getUTCCurrentTime() - event1
									.getEventStartTime()) * 1000));

					timerManager.setWaitTime((event1.getEventDuration() + 3000)
							- ((EPGTime.getUTCCurrentTime() - event1
									.getEventStartTime()) * 1000));

				}
			} else if (conflictGotTested) {
				if (resAction.getConflictResolutionStatus() == ConflictResolutionActionEvent.CONFLICT_RESOLUTION_STATUS_ALREADY_RESOLVED) {

					conflictGotAlreadyResolved = true;
					try {
						conflictController.dispose();
					} catch (ConflictException e) {
						System.out
								.println(mainClassName
										+ " [onConflictActionNotification] ConflictException "
										+ e.getMessage());
					}

				}
			}
		}
	}

	public void unInit() {
		TestLog.info(mainClassName + " unInit[] Entry ");
		TestLog.info(mainClassName + " unInit[] ppmConflictResponse "
				+ ppmConflictResponse);
		TestLog.info(mainClassName + " unInit[] gotConflictCheck "
				+ gotConflictCheck);
		TestLog.info(mainClassName
				+ " unInit[] gotConflictItemRetrieval "
				+ gotConflictItemRetrieval);
		TestLog.info(mainClassName
				+ " unInit[] testConflictResolutionSent "
				+ testConflictResolutionSent);
		TestLog.info(mainClassName + " unInit[] gotConflictResolution "
				+ gotConflictResolution);
		TestLog.info(mainClassName
				+ " unInit[] conflictGotAlreadyResolved "
				+ conflictGotAlreadyResolved);
		TestLog.info(mainClassName
				+ " unInit[] Initiator booking Success " + bookingSucess);

		if (pPMHelper1 != null) {
			boolean status = pPMHelper1.destroyInstances(this);
			TestLog.info(mainClassName
					+ " unInit[] PPM destroyInstances " + status);
		}
		if (conflictHelper != null) {
			boolean status = conflictHelper.destroyInstances(this);
			TestLog.info(mainClassName
					+ " unInit[] URCM destroyInstances " + status);
		}
		if (conflictController != null) {

			conflictController.deRegisterConflictActionListener(this);
		}

		timerManager.deRegisterTimerListener(this);

		if (conflictGotAlreadyResolved) {
			TestLog.info(mainClassName + " unInit() Test case PASS");
			setResult(PASS);
		} else {
			TestLog.info(mainClassName + " unInit() Test case FAIL");
			setResult(FAIL);
		}

		recordHelper = null;
		recordHelper = null;
		conflictController = null;
		eventList1 = null;
		eventList2 = null;
		eventList3 = null;
		event2 = null;
		event3 = null;
		conflictHelper = null;
		pPMHelper1 = null;

		System.gc();
		TestLog.info(mainClassName + " unInit() Exit");

	}

	public void onPlannerEvent(PlannerEvent plannerEvent) {
		TestLog.info(mainClassName + " onPlannerEvent[] Called ");

	}

	public void onConflictNotification(ConflictEvent event) {
		TestLog.info(mainClassName + " onConflictNotification[] Called ");

	}

	public void waitTimeComplete() {
		TestLog.info(mainClassName + " waitTimeComplete[] Called ");
		try {
			conflictController.resolveConflict(
					ConflictParam.ConflictType.TUNER_PREDICTED, affectingItems);
			resolveConflictSent = true;
			stall(URCMConstantFields.STALL_TIME_BC_RESOLUTION);

		} catch (ConflictException e) {

			TestLog.info(mainClassName
					+ " [onConflictActionNotification] ConflictException "
					+ e.getMessage());
		}
		TestLog.info(mainClassName + " waitTimeComplete[] Exit ");
	}

}