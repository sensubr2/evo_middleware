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
import com.nds.droid.app.testcases.PPM.PPMHelper.PPMHelper1;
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
import com.nds.epg.xtvsi.BookingException;

/**
 * Description:Ignore bookking conflict. 1. Book two future events e1 and e2 of
 * service s1 and s2. e1 and e2 should overlap in time. Book event e3 of service
 * s3 with ignoring booking conflict. 2. Get booking success response from PPM.
 */

public class URCM_015_BC_3IgnoreConf1Conf extends TestCase implements
		PlannerEventListener, PlannerRequestListener, ConflictListener,
		ConflictActionListener {

	private String mainClassName = "URCM_015_BC_3IgnoreConf1Conf ";

	private PPMHelper1 pPMHelper1;
	private URCMHelper conflictHelper;
	private RecordHelper recordHelper;
	private ConflictController conflictController;

	private DVBEventList eventList1, eventList2, eventList3;
	private PlannerRequest plannerRequest[];
	private Event event1, event2, event3;
	private boolean bookingSucess;
	private int bookingCount;

	private boolean ppmConflictResponse;

	private DVBEventList eventList4;

	private Event event4;

	private PlannerRequest plannerConflictRequest;

	private boolean gotConflictCheck;

	private boolean gotConflictItemRetrieval;

	private boolean conflictGotNotResolved;

	private ConflictItem correctAffectingItems[];

	private boolean conflictGotResolved;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info(mainClassName + " init[] Entry ");
		boolean status = true;

		pPMHelper1 = PPMHelper1.getInstance(this);
		conflictHelper = URCMHelper.getInstance(this);
		plannerRequest = new PlannerRequest[3];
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
			URCMSuite.eventFilter.setEventFilterStartTime(EPGTime
					.getUTCCurrentTime());
		} catch (InvalidParameterException e) {
			TestLog.info(mainClassName + " init[] InvalidParameterException "
					+ e.getMessageId());
		}

		try {
			eventList1 = (DVBEventList) URCMSuite.serviceOne
					.getServiceEventList(URCMSuite.eventFilter);

			TestLog.info(mainClassName + "[init()] Size of Event List 1 is = "
					+ eventList1.size());
			eventList2 = (DVBEventList) URCMSuite.serviceTwo
					.getServiceEventList(URCMSuite.eventFilter);
			TestLog.info(mainClassName + "[init()] Size of Event List 2 is = "
					+ eventList2.size());
			eventList3 = (DVBEventList) URCMSuite.serviceThree
					.getServiceEventList(URCMSuite.eventFilter);
			eventList4 = (DVBEventList) URCMSuite.serviceFour
					.getServiceEventList(URCMSuite.eventFilter); // TODO Check
																	// for
																	// correct
			// service whether
			// overlaps
		} catch (InvalidServiceException e1) {
			TestLog.info(mainClassName + " init[] InvalidServiceException "
					+ e1.getMessageId());
			status = false;
		} catch (InvalidEventFilterException e1) {
			TestLog.info(mainClassName + " init[] InvalidServiceException "
					+ e1.getMessageId());
			status = false;
		}
		event1 = (Event) eventList1.elementAt(6);
		event2 = (Event) eventList2.elementAt(6);
		event3 = (Event) eventList3.elementAt(6);
		event4 = (Event) eventList4.elementAt(6);

		TestLog.info(mainClassName + " event1 Start Time:"
				+ event1.getEventStartTime() + " Duration " + event1.getEventDuration());
		TestLog.info(mainClassName + " event2 Start Time:"
				+ event2.getEventStartTime() + " Duration " + event2.getEventDuration());
		TestLog.info(mainClassName + " event3 Start Time:"
				+ event3.getEventStartTime() + " Duration " + event3.getEventDuration());

		TestLog.info(mainClassName + " event4 Start Time:"
				+ event4.getEventStartTime() + " Duration " + event4.getEventDuration());

		TestLog.info(mainClassName + " current time:"
				+ EPGTime.getUTCCurrentTime());
		
		plannerRequest = conflictHelper
				.createBookingConflictRequestIgnoreConflict(event1, event2,
						event3, pPMHelper1, this);
		plannerConflictRequest = pPMHelper1.createPlannerRequestforRecord(
				event4.getEventLocator(), this);
		try {
			plannerRequest[0].send();
			plannerRequest[1].send();
			plannerRequest[2].send();
			plannerConflictRequest.send();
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

			TestLog.info(mainClassName + "[onPlannerResponse] Booking count"
					+ (++bookingCount));
			if (bookingCount == 3)
				bookingSucess = true;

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
					event4.getEventLocator());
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
				TestLog.info(mainClassName + " before check current time:"
						+ EPGTime.getUTCCurrentTime());				
				conflictController.checkConflict();
				TestLog.info(mainClassName + " after check current time:"
						+ EPGTime.getUTCCurrentTime());				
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
			TestLog.info(mainClassName
					+ " [onConflictActionNotification] list size:"
					+ list.size());
			ConflictItem wrongAffectingItem[] = new ConflictItem[1];
			correctAffectingItems = new ConflictItem[2];
			int i = 0;

			for (int itemIndex = 0; itemIndex < list.size(); itemIndex++) {

				wrongAffectingItem[0] = (ConflictItem) list.get(itemIndex);

				if ((wrongAffectingItem[0]).getItemType() == ConflictParam.ConflictItemType.RECORD
						&& (wrongAffectingItem[0]).getJobType() == ConflictItem.CONFLICT_JOB_TYPE_AFFECTING) {

					break;
				}
			}

			for (int itemIndex = 0; itemIndex < list.size(); itemIndex++) {

				if (((ConflictItem) list.get(itemIndex)).getItemType() == ConflictParam.ConflictItemType.RECORD
						&& ((ConflictItem) list.get(itemIndex)).getJobType() == ConflictItem.CONFLICT_JOB_TYPE_AFFECTING)
					correctAffectingItems[i] = (ConflictItem) list
							.get(itemIndex);
				if (i == 1)
					break;
				else
					i++;
			}

			try {
				conflictController.resolveConflict(
						ConflictParam.ConflictType.TUNER_PREDICTED,
						wrongAffectingItem);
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

			if (resAction.getConflictResolutionStatus() == ConflictResolutionActionEvent.CONFLICT_RESOLUTION_STATUS_NOT_RESOLVED) {
				conflictGotNotResolved = true;
				TestLog.info(mainClassName
						+ " [onConflictActionNotification] CONFLICT_RESOLUTION_STATUS_NOT_RESOLVED");

				try {
					conflictController.resolveConflict(
							ConflictParam.ConflictType.TUNER_PREDICTED,
							correctAffectingItems);
					stall(URCMConstantFields.STALL_TIME_BC_RESOLUTION);

				} catch (ConflictException e) {

					TestLog.info(mainClassName
							+ " [onConflictActionNotification] ConflictException "
							+ e.getMessage());
				}

				try {
					conflictController.dispose();
				} catch (ConflictException e) {
					TestLog.info(mainClassName
							+ " [onConflictActionNotification] ConflictException "
							+ e.getMessage());
				}

			} else if (resAction.getConflictResolutionStatus() == ConflictResolutionActionEvent.CONFLICT_RESOLUTION_STATUS_RESOLVED) {
				TestLog.info(mainClassName
						+ " [onConflictActionNotification] CONFLICT_RESOLUTION_STATUS_RESOLVED");
				if (conflictGotNotResolved)
					conflictGotResolved = true;
				try {
					conflictController.dispose();
				} catch (ConflictException e) {
					TestLog.info(mainClassName
							+ " [onConflictActionNotification] ConflictException "
							+ e.getMessage());
				}
			}
		}
	}

	public void execute() {
		TestLog.info(mainClassName + " execute[] Called ");

	}

	public void unInit() {
		TestLog.info(mainClassName + " unInit[] Entry ");
		TestLog.info(mainClassName + " unInit[] ppmConflictResponse "
				+ ppmConflictResponse);
		TestLog.info(mainClassName + " unInit[] gotConflictCheck "
				+ gotConflictCheck);
		TestLog.info(mainClassName + " unInit[] gotConflictItemRetrieval "
				+ gotConflictItemRetrieval);
		TestLog.info(mainClassName + " unInit[] conflictGotNotResolved "
				+ conflictGotNotResolved);
		TestLog.info(mainClassName + " unInit[] conflictGotResolved "
				+ conflictGotResolved);
		TestLog.info(mainClassName + " unInit[] Initiator booking Success "
				+ bookingSucess);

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

		if (conflictGotResolved) {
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

}