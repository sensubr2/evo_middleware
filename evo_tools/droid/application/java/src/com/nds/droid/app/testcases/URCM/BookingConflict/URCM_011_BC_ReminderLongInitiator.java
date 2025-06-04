/*****************************************************************************
 *  
Copyright (c) 2013  : Cisco Video Technologies India Pvt Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in Cisco Video Technologies India Pvt Ltd.
 *  without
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

public class URCM_011_BC_ReminderLongInitiator extends TestCase implements
		PlannerEventListener, PlannerRequestListener, ConflictListener,
		ConflictActionListener {

	private String mainClassName = "URCM_011_BC_ReminderLongInitiator ";

	private PPMHelper1 pPMHelper1;
	private URCMHelper conflictHelper;
	private RecordHelper recordHelper;
	private ConflictController conflictController;

	private DVBEventList eventList1;
	private PlannerRequest plannerRequest[], plannerRequestAfterResolution;
	private Event event1, event2;
	private boolean bookingSucess, gotConflictResolution, gotConflictCheck,
			firstRetrieval, firstResolve, secondResolve,
			resolveConflictSent1, resolveConflictSent2;

	private ConflictItem affectingItems[];

	private boolean ppmConflictResponse;

	private ServiceSelector serviceSelector;

	private ServiceList serList;

	private Service service1;

	private Service service3;

	private DVBEventList eventList3;

	private Event event5;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info(mainClassName + " init[] Entry ");
		boolean status = true;

		pPMHelper1 = PPMHelper1.getInstance(this);
		conflictHelper = URCMHelper.getInstance(this);
		plannerRequest = new PlannerRequest[3];
		affectingItems = new ConflictItem[1];
		recordHelper = new RecordHelper();

		try {
			recordHelper = new RecordHelper();
			recordHelper.deleteAllRecords();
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

			serviceSelector = new ServiceSelector();
			serList = serviceSelector.getServiceList();
			if (serList == null) {
				TestLog.info(mainClassName + "[Init] serList NULL");
				return false;
			} else
				TestLog.info(mainClassName + "[Init] serList not null ");
			int indexOfService = serList
					.findService(PPMContantFields.SERVICE_NUMBER_114);
			service1 = (Service) serList.elementAt(indexOfService);
			indexOfService = serList
					.findService(PPMContantFields.SERVICE_NUMBER_115);
			service3 = (Service) serList.elementAt(indexOfService);
			if (service1 == null || service3 == null) {
				return false;
			}

			TestLog.info(mainClassName + "[init()] service1 "
					+ service1.getServiceName());
			TestLog.info(mainClassName + "[init()] service3 "
					+ service3.getServiceName());

			try {
				URCMSuite.eventFilter.setEventFilterStartTime(EPGTime
						.getUTCCurrentTime());
			} catch (InvalidParameterException e) {
				TestLog.info(mainClassName
						+ " init[] InvalidParameterException "
						+ e.getMessageId());
			}

			eventList3 = (DVBEventList) service3
					.getServiceEventList(URCMSuite.eventFilter);

			eventList1 = (DVBEventList) service1
					.getServiceEventList(URCMSuite.eventFilter);

			if (eventList1 == null || eventList3 == null) {
				return false;
			}
			event5 = (Event) eventList3.elementAt(5);

			for (int i = 0; i < eventList1.size(); i++) {

				event1 = (Event) eventList1.elementAt(i);
				if (event1 == null)
					return false;
				if (event1.getEventStartTime() == event5.getEventStartTime()) {
					// Get the next event to event1 of service1
					event2 = (Event) eventList1.elementAt(i + 1);
					if (event2 == null)
						return false;
					break;
				}
			}

		} catch (IllegalArgumentException e) {
			TestLog.info(mainClassName + "[init()] IllegalArgumentException"
					+ e.getMessage());
			status = false;
		} catch (InvalidServiceException e) {
			TestLog.info(mainClassName + "[init()] InvalidServiceException "
					+ e.getMessage());
			status = false;
		} catch (InvalidParameterException e) {
			TestLog.info(mainClassName + "[init()] InvalidParameterException "
					+ e.getMessage());
			status = false;
		} catch (BookingException e) {
			TestLog.info(mainClassName + "[init()] BookingException "
					+ e.getMessage());
			status = false;
		} catch (InvalidEventFilterException e) {
			TestLog.info(mainClassName
					+ "[init()] InvalidEventFilterException " + e.getMessage());
			status = false;
		} catch (ServiceNotFoundException e) {
			TestLog.info(mainClassName + "[init()] ServiceNotFoundException "
					+ e.getMessage());
			status = false;
		}

		TestLog.info(mainClassName + " init[] event1.getEventStartTime() "
				+ event1.getEventStartTime());
		TestLog.info(mainClassName + " init[] event2.getEventStartTime() "
				+ event2.getEventStartTime());
		TestLog.info(mainClassName + " init[] event5.getEventStartTime() "
				+ event5.getEventStartTime());

		plannerRequest = conflictHelper
				.createBookingConflictRequestReminderLongInitiator(event1,
						event2, event5, pPMHelper1, this);
		try {
			plannerRequest[0].send();
			plannerRequest[1].send();
			plannerRequest[2].send();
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
			if (secondResolve) {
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
					event5.getEventLocator());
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
			TestLog.info(mainClassName
					+ " [onConflictActionNotification] events size: "
					+ events.length);

			for (int i = 0; i < events.length; i++) {
				ConflictStatus status = events[i];
				TestLog.info(mainClassName
						+ " [onConflictActionNotification] status.getConflictMask()"
						+ status.getConflictMask());
				// Start time
				if (status.getConflictMask() == (ConflictParam.ConflictType.TUNER_PREDICTED_START_TIME_REMINDERS | ConflictParam.ConflictType.TUNER_PREDICTED)
						&& status.getTargetType() == PlannerParam.TargetType.LOCAL_PVR) {
					TestLog.info(mainClassName
							+ " [onConflictActionNotification] TUNER_PREDICTED_START_TIME_REMINDERS"
							+ events.length);
					try {
						conflictController
								.getConflictItemList(ConflictParam.ConflictType.TUNER_PREDICTED_START_TIME_REMINDERS);
						stall(URCMConstantFields.STALL_TIME_BC_RETRIEVAL);

					} catch (ConflictException e) {
						TestLog.info(mainClassName
								+ " [onConflictActionNotification] ConflictException "
								+ e.getMessage());
					}

				} else {

					TestLog.info(mainClassName
							+ " [onConflictActionNotification] Get Conflict item list not sent");

				}

			}

		}
		if (actionEvent.getEventType() == ConflictActionEvent.CONFLICT_ITEM_RETRIEVAL_ACTION_EVENT_TYPE) {
			TestLog.info(mainClassName
					+ " [onConflictActionNotification] Got CONFLICT ITEM RETRIEVAL Notification");

			if (!firstRetrieval) {
				firstRetrieval = true;
				ConflictItemsRetrievalActionEvent itemsAction = (ConflictItemsRetrievalActionEvent) actionEvent;
				ConflictItemList list = itemsAction.getConflictItemList();
				TestLog.info(mainClassName
						+ " [onConflictActionNotification] list size:"
						+ list.size());
				for (int itemIndex = 0; itemIndex < list.size(); itemIndex++) {
					affectingItems[0] = (ConflictItem) list.get(itemIndex);

					if (affectingItems[0].getItemType() == ConflictParam.ConflictItemType.REMIND
							&& affectingItems[0].getJobType() == ConflictItem.CONFLICT_JOB_TYPE_AFFECTING)
						break;
				}

				try {
					conflictController
							.resolveConflict(
									ConflictParam.ConflictType.TUNER_PREDICTED_START_TIME_REMINDERS,
									affectingItems);
					resolveConflictSent1 = true;
					stall(URCMConstantFields.STALL_TIME_BC_RESOLUTION);

				} catch (ConflictException e) {

					TestLog.info(mainClassName
							+ " [onConflictActionNotification] ConflictException "
							+ e.getMessage());
				}

				try {
					conflictController
							.getConflictItemList(ConflictParam.ConflictType.TUNER_PREDICTED);
					stall(URCMConstantFields.STALL_TIME_BC_RETRIEVAL);

				} catch (ConflictException e) {
					TestLog.info(mainClassName
							+ " [onConflictActionNotification] ConflictException "
							+ e.getMessage());
				}

			} else {
				ConflictItemsRetrievalActionEvent itemsAction = (ConflictItemsRetrievalActionEvent) actionEvent;
				ConflictItemList list = itemsAction.getConflictItemList();
				TestLog.info(mainClassName
						+ " [onConflictActionNotification] list size:"
						+ list.size());
				for (int itemIndex = 0; itemIndex < list.size(); itemIndex++) {
					affectingItems[0] = (ConflictItem) list.get(itemIndex);

					if (affectingItems[0].getItemType() == ConflictParam.ConflictItemType.REMIND
							&& affectingItems[0].getJobType() == ConflictItem.CONFLICT_JOB_TYPE_AFFECTING)
						break;
				}

				try {
					conflictController.resolveConflict(
							ConflictParam.ConflictType.TUNER_PREDICTED,
							affectingItems);
					resolveConflictSent2 = true;
					stall(URCMConstantFields.STALL_TIME_BC_RESOLUTION);

				} catch (ConflictException e) {

					TestLog.info(mainClassName
							+ " [onConflictActionNotification] ConflictException "
							+ e.getMessage());
				}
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

			if (!firstResolve
					&& resAction.getConflictResolutionStatus() == ConflictResolutionActionEvent.CONFLICT_RESOLUTION_STATUS_RESOLVED) {

				firstResolve = true;
			}

			else if (resAction.getConflictResolutionStatus() == ConflictResolutionActionEvent.CONFLICT_RESOLUTION_STATUS_RESOLVED) {
				secondResolve = true;
			}

		}

	}

	public void execute() {
		TestLog.info(mainClassName + " execute[] Called ");
		TestLog.info(mainClassName
				+ " execute[] Book the event that initiated the conflict");

		if (secondResolve) {
			plannerRequestAfterResolution = pPMHelper1

			.createPlannerRequestforReminder(event5.getEventLocator(), this,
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
		TestLog.info(mainClassName + " unInit[] firstRetrieval "
				+ firstRetrieval);
		TestLog.info(mainClassName + " unInit[] resolveConflictSent1 "
				+ resolveConflictSent1);
		TestLog.info(mainClassName + " unInit[] resolveConflictSent2 "
				+ resolveConflictSent2);
		TestLog.info(mainClassName + " unInit[] gotConflictResolution "
				+ gotConflictResolution);
		TestLog.info(mainClassName + " unInit[] firstResolve " + firstResolve);
		TestLog.info(mainClassName + " unInit[] secondResolve "
				+ secondResolve);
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