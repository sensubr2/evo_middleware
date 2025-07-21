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
import com.nds.droid.app.helper.ReminderOperartion;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.app.testcases.PPM.PPMHelper.PPMHelper1;
import com.nds.droid.app.testcases.PPM_DVRLite.DVRLite_PPMHelper.PPMContantFields;
import com.nds.droid.app.testcases.URCM.URCMSuite;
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
import com.nds.epg.si.event.InvalidEventFilterException;
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.si.service.Service;
import com.nds.epg.si.service.ServiceList;
import com.nds.epg.si.service.ServiceNotFoundException;
import com.nds.epg.xtvsi.BookingException;

/**
 * Description:Check,test and resolve the conflict with multiple conflict items.
 * 1. Book two future events e1 and e2 of service s1 and s2. e1 and e2 should
 * overlap in time. Book event e3 of service s3. 2. After fail response from
 * PPM, check for conflict with initiator(here e3) in URCM 3. Get those TWO
 * conflict items using controller. 4. Test the conflict items before actual
 * resolution 5. Resolve the conflict by using resolveConflict()
 */

// TODO Check the expected behavior

public class URCM_010_BC_OverlapReminderResolution extends TestCase implements
		PlannerEventListener, PlannerRequestListener, ConflictListener,
		ConflictActionListener {

	private String mainClassName = "URCM_010_BC_OverlapReminderResolution ";

	private PPMHelper1 pPMHelper1;
	private URCMHelper conflictHelper;
	private RecordHelper recordHelper;
	private ConflictController conflictController;

	private PlannerRequest plannerRequest[], plannerRequestAfterResolution;
	private Service service1, service2;
	private DVBEventList eventList1, eventList2;
	private Event event1, event2;
	private boolean bookingSucess, gotConflictResolution,
			gotConflictItemRetrieval, gotConflictCheck, conflictGotResolved,
			testConflictResolutionSent, resolveConflictSent,
			ppmConflictResponse;

	private ConflictItem affectingItems[];
	private ServiceSelector serviceSelector;
	private ServiceList serList;
	private int indexOfService;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info(mainClassName + " init[] Entry ");
		boolean status = true;

		pPMHelper1 = PPMHelper1.getInstance(this);
		conflictHelper = URCMHelper.getInstance(this);
		plannerRequest = new PlannerRequest[2];
		recordHelper = new RecordHelper();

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

		try {
			ReminderOperartion.deleteAllReminders();
		} catch (InvalidParameterException e1) {
			TestLog.info(mainClassName
					+ " init() Delete Reminder Invalid Parameter exception"
					+ e1.getMessage());
			status = false;
		} catch (BookingException e1) {
			TestLog.info(mainClassName
					+ " init() Delete Reminder Booking exception"
					+ e1.getMessage());
			status = false;
		}

		try {
			URCMSuite.eventFilter.setEventFilterStartTime(EPGTime
					.getUTCCurrentTime());
		} catch (InvalidParameterException e) {
			TestLog.info(mainClassName + " init[] InvalidParameterException "
					+ e.getMessageId());
		}

		serviceSelector = new ServiceSelector();
		TestLog.info(mainClassName + " init() serviceSelector"
				+ serviceSelector);
		if (serviceSelector != null)
			serList = serviceSelector.getServiceList();
		TestLog.info(mainClassName + " init() service List size"
				+ serList.size());
		if ((serList != null) && (serList.size() > 0)) {
			/* Get the first service */
			try {
				indexOfService = serList
						.findService(PPMContantFields.SERVICE_NUMBER_116);
				service1 = (Service) serList.elementAt(indexOfService);
				TestLog.info(mainClassName + " init() Got first service"
						+ service1.getServiceName());
			} catch (ServiceNotFoundException e) {
				TestLog.info(mainClassName
						+ " init[] ServiceNotFoundException ");
				status = false;
			} catch (InvalidServiceException e) {
				TestLog.info(mainClassName
						+ " init[] InvalidServiceException ");
				status = false;
			}

		}

		/* Get the second service */
		try {
			indexOfService = serList
					.findService(PPMContantFields.SERVICE_NUMBER_117);
			service2 = (Service) serList.elementAt(indexOfService);
			TestLog.info(mainClassName + " init() Got index of second service"
					+ indexOfService);
			TestLog.info(mainClassName + " init() Got second service"
					+ service2.getServiceName());
		} catch (ServiceNotFoundException e2) {
			TestLog.info(mainClassName + " init[] ServiceNotFoundException ");
			status = false;
		} catch (InvalidServiceException e) {
			TestLog.info(mainClassName + " init[] InvalidServiceException ");
			status = false;
		}

		/* Create event list for the 2 services */
		DVBEventFilter eventFilter = (DVBEventFilter) DVBEventFilter
				.getDVBEventFilter();

		try {
			eventFilter.setEventFilterMaxEvent(50);
			eventList1 = (DVBEventList) service1
					.getServiceEventList(URCMSuite.eventFilter);
			TestLog.info(mainClassName
					+ " [init()] Size of Event List 1 is = "
					+ eventList1.size());
			eventList2 = (DVBEventList) service2
					.getServiceEventList(URCMSuite.eventFilter);
			TestLog.info(mainClassName + "[init()] Size of Event List 2 is = "
					+ eventList2.size());
		} catch (InvalidServiceException e1) {
			TestLog.info(mainClassName + "[init()] InvalidServiceException "
					+ e1.getMessageId());
			status = false;
		} catch (InvalidEventFilterException e1) {
			TestLog.info(mainClassName
					+ "[init()] InvalidEventFilterException "
					+ e1.getMessageId());
			status = false;
		} catch (InvalidParameterException e) {
			TestLog.info(mainClassName + "[init()] InvalidParameterException "
					+ e.getMessageId());
			status = false;
		}

		/*
		 * Find the 2 events which overlaps and will cause booking time conflict
		 */
		if ((eventList1 == null) || (eventList2 == null)
				|| (false == findOverlappingEvents())) {
			TestLog.info(mainClassName
					+ " [init()] Did not find overlapping events,"
					+ " test cannot continue ");
			return false;
		}

		plannerRequest = conflictHelper.createBookingConflictRequest(event1,
				event2, null, pPMHelper1, this);
		try {
			plannerRequest[0].send();
			plannerRequest[1].send();
			stall(URCMConstantFields.STALL_TIME_BC_CONFLICT_BOOK);
			TestLog.info(mainClassName
					+ " init[] Planner Request Sent for creating conflict ");
		} catch (PlannerException e) {
			TestLog.info(mainClassName + " init[] PlannerException "
					+ e.getMessageId());
			status = false;
		}

		return status;
	}

	/*
	 * This function finds the events which overlap with each other required to
	 * test the conflcit
	 */
	private boolean findOverlappingEvents() {
		int i = 0, j = 0;
		boolean eventsOverlap = false;

		for (i = 2; i < eventList2.size(); i++) {
			/*
			 * Take the non current event of service 1 and check if it overlaps
			 * with service 2 event
			 */
			TestLog.info("First Loop");
			event2 = (Event) eventList2.elementAt(i);

			if (event2 != null) {
				for (j = 2; j < eventList1.size(); j++) {
					TestLog.info("Second Loop");
					event1 = (Event) eventList1.elementAt(j);
					if (event1 != null
							&& (event1.getEventStartTime() != event2
									.getEventStartTime())) {
						if ((event2.getEventStartTime() <= event1
								.getEventStartTime()) ? (((event2
								.getEventStartTime() + (event2
								.getEventDuration() / 1000)) > event1
								.getEventStartTime())) : (((event1
								.getEventStartTime() + (event1
								.getEventDuration() / 1000)) > event2
								.getEventStartTime()))) {
							TestLog.info(mainClassName + "Events Overlap");
							return true;
						}
					} else {

						TestLog.info("Event 1 is NULL");
					}
				}
			} else {

				TestLog.info("Event 2 is NULL");
			}
		}
		return eventsOverlap;
	}

	public void onPlannerResponse(PlannerResponseEvent responseEvent) {

		TestLog.info(mainClassName + " [onPlannerResponse] getRequestStatus "
				+ responseEvent.getRequestStatus());
		TestLog.info(mainClassName
				+ " [onPlannerResponse]getRequestType "
				+ responseEvent.getPlannerRequest().getRequestInfo()
						.getRequestType());

		if (responseEvent.getRequestStatus() == PlannerRequestStatus.SUCCESS
				&& responseEvent.getPlannerRequest().getRequestInfo()
						.getRequestType() == PlannerRequestType.BOOK) {
			if (conflictGotResolved) {
				// This flag is to check booking success for initiated event
				// after resolving the conflict
				TestLog.info(mainClassName
						+ "[onPlannerResponse] Booking SUCCESS after resolving conflict");
				bookingSucess = true;
			} else {
				TestLog.info(mainClassName
						+ "[onPlannerResponse] Booking SUCCESS before resolving conflict");
			}

		} else if (responseEvent.getRequestStatus() == PlannerRequestStatus.FAILED
				&& responseEvent.getPlannerRequest().getRequestInfo()
						.getRequestType() == PlannerRequestType.BOOK) {
			TestLog.info(mainClassName + "[onPlannerResponse] Booking FAIL :  ");

		} else if (responseEvent.getRequestStatus() == PlannerRequestStatus.SUCCESS
				&& responseEvent.getPlannerRequest().getRequestInfo()
						.getRequestType() == PlannerRequestType.CANCEL_BOOKING) {
			TestLog.info(mainClassName + "[onPlannerResponse] CANCEL SUCCESS ");

		} else if (responseEvent.getRequestStatus() == PlannerRequestStatus.RESOURCE_CONFLICT
				&& responseEvent.getPlannerRequest().getRequestInfo()
						.getRequestType() == PlannerRequestType.BOOK) {
			ppmConflictResponse = true;
			TestLog.info(mainClassName
					+ "[onPlannerResponse] There is conflict ");
			TestLog.info(mainClassName
					+ "[onPlannerResponse] Creating controller for checking conflict ");
			Hashtable initiator = new Hashtable();
			initiator.put(new Integer(ConflictParamType.LOCATOR),
					event2.getEventLocator());
			initiator.put(new Integer(ConflictParamType.CONFLICT_ITEM_TYPE),
					new Integer(ConflictParam.ConflictItemType.REMIND));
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

		TestLog.info(mainClassName + " [onConflictActionNotification] Entry ");

		if (actionEvent.getEventType() == ConflictActionEvent.CONFLICT_CHECK_ACTION_EVENT_TYPE) {
			TestLog.info(mainClassName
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
						TestLog.info(mainClassName
								+ " [onConflictActionNotification] ConflictException "
								+ e.getMessage());
					}
				}
			}

		}
		if (actionEvent.getEventType() == ConflictActionEvent.CONFLICT_ITEM_RETRIEVAL_ACTION_EVENT_TYPE) {
			TestLog.info(mainClassName
					+ " [onConflictActionNotification] Got CONFLICT ITEM RETRIEVAL Notification");

			gotConflictItemRetrieval = true;
			ConflictItemsRetrievalActionEvent itemsAction = (ConflictItemsRetrievalActionEvent) actionEvent;
			ConflictItemList list = itemsAction.getConflictItemList();
			affectingItems = new ConflictItem[1];

			for (int itemIndex = 0; itemIndex < list.size(); itemIndex++) {
				affectingItems[0] = (ConflictItem) list.get(itemIndex);
				if (affectingItems[0].getItemType() == ConflictParam.ConflictItemType.REMIND
						&& affectingItems[0].getJobType() == ConflictItem.CONFLICT_JOB_TYPE_AFFECTING)
					break;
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
			TestLog.info(mainClassName
					+ " [onConflictActionNotification] Got CONFLICT SET RETRIEVAL Notification");

			ConflictSetsRetrievalActionEvent setAction = (ConflictSetsRetrievalActionEvent) actionEvent;
			ConflictSet[] sets = setAction.getConflictSets();

			for (int i = 0; i < sets.length; i++) {
				ConflictSet set = sets[i];
				set.getConflictItemList();
			}
		}
		if (actionEvent.getEventType() == ConflictActionEvent.CONFLICT_RESOLUTION_ACTION_EVENT_TYPE) {
			TestLog.info(mainClassName
					+ " [onConflictActionNotification] Got CONFLICT RESOULTION Notification");

			ConflictResolutionActionEvent resAction = (ConflictResolutionActionEvent) actionEvent;

			if (!resolveConflictSent) {
				if (resAction.getConflictResolutionStatus() == ConflictResolutionActionEvent.CONFLICT_RESOLUTION_STATUS_RESOLVED) {
					try {
						conflictController.resolveConflict(
								ConflictParam.ConflictType.TUNER_PREDICTED,
								affectingItems);
						TestLog.info(mainClassName
								+ " [onConflictActionNotification] Sent Resolve conflict");
						resolveConflictSent = true;
						stall(URCMConstantFields.STALL_TIME_BC_RESOLUTION);

					} catch (ConflictException e) {

						TestLog.info(mainClassName
								+ " [onConflictActionNotification] ConflictException "
								+ e.getMessage());
					}
				}
			}

			else if (resolveConflictSent) {
				if (resAction.getConflictResolutionStatus() == ConflictResolutionActionEvent.CONFLICT_RESOLUTION_STATUS_RESOLVED) {

					conflictGotResolved = true;
					TestLog.info(mainClassName
							+ " [onConflictActionNotification] Conflict Resolved");
				}
			}
		}
	}

	public void execute() {
		TestLog.info(mainClassName + " execute[] Called ");
		TestLog.info(mainClassName
				+ " execute[] Book the event that initiated the conflict");

		if (conflictGotResolved) {
			plannerRequestAfterResolution = pPMHelper1

			.createPlannerRequestforReminder(event2.getEventLocator(), this,
					false);
			try {
				plannerRequestAfterResolution.send();
				TestLog.info(mainClassName
						+ " execute[] Booking request sent ");
				stall(PPMContantFields.WAIT_TIME_FOR_EVENT_BOOK);
			} catch (PlannerException e) {
				TestLog.info(mainClassName + " execute[] PlannerException "
						+ e.getMessageId());
			}
		} else {

			TestLog.info(mainClassName
					+ " execute[] Conflict Not Resolved. Cannot book for iniated event ");
		}

	}

	public void unInit() {
		TestLog.info(mainClassName + " unInit[] Entry ");
		TestLog.info(mainClassName + " unInit[] ppmConflictResponse "
				+ ppmConflictResponse);
		TestLog.info(mainClassName + " unInit[] gotConflictCheck "
				+ gotConflictCheck);
		TestLog.info(mainClassName + " unInit[] gotConflictItemRetrieval "
				+ gotConflictItemRetrieval);
		TestLog.info(mainClassName + " unInit[] testConflictResolutionSent "
				+ testConflictResolutionSent);
		TestLog.info(mainClassName + " unInit[] gotConflictResolution "
				+ gotConflictResolution);
		TestLog.info(mainClassName + " unInit[] conflictGotResolved "
				+ conflictGotResolved);
		TestLog.info(mainClassName + " unInit[] Initiator booking Success "
				+ bookingSucess);

		if (pPMHelper1 != null) {
			boolean status = pPMHelper1.destroyInstances(this);
			TestLog.info(mainClassName + " unInit[] PPM destroyInstances "
					+ status);
		}
		if (conflictHelper != null) {
			boolean status = conflictHelper.destroyInstances(this);
			TestLog.info(mainClassName + " unInit[] URCM destroyInstances "
					+ status);
		}
		if (conflictController != null) {

			conflictController.deRegisterConflictActionListener(this);
		}

		if (conflictController != null) {
			try {

				conflictController.dispose();
			} catch (ConflictException e) {
				TestLog.info(mainClassName
						+ " [onConflictActionNotification] ConflictException "
						+ e.getMessage());
			}
		}

		if (bookingSucess) {
			TestLog.info(mainClassName + " unInit() Test case PASS");
			setResult(PASS);
		} else {
			TestLog.info(mainClassName + " unInit() Test case FAIL");
			setResult(FAIL);
		}

		recordHelper = null;
		plannerRequest = null;
		recordHelper = null;
		conflictController = null;
		eventList1 = null;
		eventList2 = null;
		event2 = null;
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

}