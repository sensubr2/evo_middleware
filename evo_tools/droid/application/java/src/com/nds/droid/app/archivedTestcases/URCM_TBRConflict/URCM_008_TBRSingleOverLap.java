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
package com.nds.droid.app.testcases.URCM_TBRConflict;

import java.util.Hashtable;

import com.nds.droid.app.helper.RecordHelper;
import com.nds.droid.app.testcases.PPM.PPMHelper.PPMContantFields;
import com.nds.droid.app.testcases.PPM.PPMHelper.PPMHelper1;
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
import com.nds.epg.si.service.ServiceLocator;
import com.nds.epg.xtvsi.BookingException;

/**
 * Description:Check and resolve the conflict. 1. Book two future events e1 and
 * e2 of service s1 and s2. e1 and e2 should overlap in time. Book event e3 of
 * service s3. 2. After fail response from PPM, check for conflict with
 * initiator(here e3) in URCM 3. Get the conflict items using controller.
 * 4.Resolve the conflict by using resolveConflict()
 */

public class URCM_008_TBRSingleOverLap extends TestCase implements
		PlannerEventListener, PlannerRequestListener, ConflictListener,
		ConflictActionListener {

	private static final int THIRTY_MIN = 30 * 60 * 1000;

	private String mainClassName = "URCM_008_TBRSingleOverLap ";

	private PPMHelper1 pPMHelper1;
	private URCMHelper conflictHelper;
	private RecordHelper recordHelper;
	private ConflictController conflictController;

	private PlannerRequest plannerRequest[], plannerRequestAfterResolution;
	private boolean bookingSucess, gotConflictResolution,
			gotConflictItemRetrieval, gotConflictCheck, conflictGotResolved,
			ppmConflictResponse;

	private ServiceLocator serviceLocator1, serviceLocator2, serviceLocator3;

	private int recordStartTime;

	private int recordDuration;

	private boolean twoBooked;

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
		TestLog.info(mainClassName + " init[] get service locator ");
		serviceLocator1 = URCM_TBRConflictSuite.serviceOne.getServiceLocator();
		serviceLocator2 = URCM_TBRConflictSuite.serviceTwo.getServiceLocator();
		serviceLocator3 = URCM_TBRConflictSuite.serviceThree
				.getServiceLocator();
		TestLog.info(mainClassName + " init[] getLocalCurrentTime ");
		recordStartTime = EPGTime.getUTCCurrentTime()
				+ PPMContantFields.FUTURE_TIME_SECS;
		recordDuration = THIRTY_MIN;
		// Create planner request

		plannerRequest[0] = pPMHelper1.createplannerRequestForTBRSingle(
				serviceLocator1, "TBR_SINGLE_RECORD1", recordStartTime,
				recordDuration, this);
		TestLog.info(mainClassName + " init[] Event 1 Record Start Time "
				+ recordStartTime + "Duration" + recordDuration);

		plannerRequest[1] = pPMHelper1.createplannerRequestForTBRSingle(
				serviceLocator2, "TBR_SINGLE_RECORD2", (recordStartTime + 180),
				recordDuration, this);
		TestLog.info(mainClassName + " init[] Event 2 Record Start Time "
				+ (recordStartTime + 180) + "Duration" + recordDuration);

		plannerRequest[2] = pPMHelper1.createplannerRequestForTBRSingle(
				serviceLocator3, "TBR_SINGLE_RECORD3", (recordStartTime + 240),
				recordDuration, this);
		TestLog.info(mainClassName + " init[] Event 3 Record Start Time "
				+ (recordStartTime + 240) + "Duration" + recordDuration);

		try {
			plannerRequest[0].send();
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

			if (!ppmConflictResponse) {
				if (!twoBooked) {

					try {
						plannerRequest[1].send();
						twoBooked = true;
						TestLog.info(mainClassName
								+ " [onPlannerResponse] twoBooked");
					} catch (PlannerException e) {
						TestLog.info(mainClassName
								+ " [onPlannerResponse] PlannerException Book2 "
								+ e.getMessageId());
					}
				} else {

					try {
						plannerRequest[2].send();
					} catch (PlannerException e) {
						TestLog.info(mainClassName
								+ " [onPlannerResponse] PlannerException Book3 "
								+ e.getMessageId());
					}

				}
			}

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
					serviceLocator3);
			initiator
					.put(new Integer(ConflictParamType.CONFLICT_ITEM_TYPE),
							new Integer(
									ConflictParam.ConflictItemType.TIME_BASE_RECORDING));
			initiator.put(new Integer(ConflictParamType.TARGET_TYPE),
					new Integer(PlannerParam.TargetType.LOCAL_PVR));
			initiator.put(new Integer(ConflictParamType.TBR_START_TIME),
					new Integer(recordStartTime + 240));

			initiator.put(new Integer(ConflictParamType.TBR_DURATION),
					new Integer(recordDuration));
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
					+ " [onConflictActionNotification] events.length:  "
					+ events.length);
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
			ConflictItem affectingItem[] = new ConflictItem[1];

			for (int itemIndex = 0; itemIndex < list.size(); itemIndex++) {
				affectingItem[0] = (ConflictItem) list.get(itemIndex);

				if (affectingItem[0].getJobType() == ConflictItem.CONFLICT_JOB_TYPE_AFFECTING) {
					TestLog.info(mainClassName
							+ " [onConflictActionNotification]affectingItem[0].getLocator() "
							+ affectingItem[0].getLocator());
					break;
				}
			}

			try {
				conflictController.resolveConflict(
						ConflictParam.ConflictType.TUNER_PREDICTED,
						affectingItem);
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

			gotConflictResolution = true;
			ConflictResolutionActionEvent resAction = (ConflictResolutionActionEvent) actionEvent;
			TestLog.info(mainClassName
					+ " [onConflictActionNotification] resAction.getConflictResolutionStatus() "
					+ resAction.getConflictResolutionStatus());

			if (resAction.getConflictResolutionStatus() == ConflictResolutionActionEvent.CONFLICT_RESOLUTION_STATUS_RESOLVED) {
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
		TestLog.info(mainClassName
				+ " execute[] Book the event that initiated the conflict");

		if (conflictGotResolved) {
			plannerRequestAfterResolution = pPMHelper1
					.createplannerRequestForTBRSingle(serviceLocator3,
							"TBR_SINGLE_RECORD3", (recordStartTime + 240),
							recordDuration, this);
			try {
				plannerRequestAfterResolution.send();
				TestLog.info(mainClassName + " execute[] Booking request sent ");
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