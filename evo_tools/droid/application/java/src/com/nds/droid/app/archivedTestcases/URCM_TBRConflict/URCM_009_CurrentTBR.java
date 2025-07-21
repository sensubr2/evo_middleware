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

import com.nds.droid.app.helper.RecordHelper;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.app.testcases.PPM.PPMHelper.PPMContantFields;
import com.nds.droid.app.testcases.PPM.PPMHelper.PPMHelper1;
import com.nds.droid.app.testcases.URCM.URCMHelper.URCMConstantFields;
import com.nds.droid.app.testcases.URCM.URCMHelper.URCMHelper;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.EPGTime;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.ppm.PlannerEvent;
import com.nds.epg.ppm.PlannerEventListener;
import com.nds.epg.ppm.PlannerException;
import com.nds.epg.ppm.PlannerRecordEvent;
import com.nds.epg.ppm.PlannerRequest;
import com.nds.epg.ppm.PlannerRequestListener;
import com.nds.epg.ppm.PlannerRequestStatus;
import com.nds.epg.ppm.PlannerRequestType;
import com.nds.epg.ppm.PlannerResponseEvent;
import com.nds.epg.rcm.ConflictActionEvent;
import com.nds.epg.rcm.ConflictActionListener;
import com.nds.epg.rcm.ConflictController;
import com.nds.epg.rcm.ConflictEvent;
import com.nds.epg.rcm.ConflictException;
import com.nds.epg.rcm.ConflictItem;
import com.nds.epg.rcm.ConflictItemList;
import com.nds.epg.rcm.ConflictItemsRetrievalActionEvent;
import com.nds.epg.rcm.ConflictListener;
import com.nds.epg.rcm.ConflictParam;
import com.nds.epg.rcm.ConflictParam.ConflictType;
import com.nds.epg.rcm.ConflictResolutionActionEvent;
import com.nds.epg.rcm.ConflictSet;
import com.nds.epg.rcm.ConflictSetsRetrievalActionEvent;
import com.nds.epg.si.service.ServiceLocator;
import com.nds.epg.si.service.ServiceNotFoundException;
import com.nds.epg.stream.StreamException;
import com.nds.epg.stream.StreamManager;
import com.nds.epg.stream.StreamStateListener;
import com.nds.epg.system.SystemManager;
import com.nds.epg.xtvsi.BookingException;

/**
 * Description:Check and resolve the conflict. 1. Book two future events e1 and
 * e2 of service s1 and s2. e1 and e2 should overlap in time. Book event e3 of
 * service s3. 2. After fail response from PPM, check for conflict with
 * initiator(here e3) in URCM 3. Get the conflict items using controller.
 * 4.Resolve the conflict by using resolveConflict()
 */

public class URCM_009_CurrentTBR extends TestCase implements
		PlannerEventListener, PlannerRequestListener, ConflictListener,
		ConflictActionListener, StreamStateListener {

	private static final int THIRTY_MIN = 30 * 60 * 1000;

	private String mainClassName = "URCM_009_CurrentTBR ";

	private PPMHelper1 pPMHelper1;
	private URCMHelper conflictHelper;
	private RecordHelper recordHelper;
	private ConflictController conflictController;

	private PlannerRequest plannerRequest[];
	private boolean gotConflictResolution, gotConflictItemRetrieval,
			conflictGotResolved, ppmConflictResponse;

	private ServiceLocator serviceLocator1, serviceLocator2;

	private int recordStartTime;

	private int bookingCount;
	SystemManager systemManager;

	private ServiceSelector serviceSelector;

	private boolean tuningSuccess;

	private int recordDuration;

	private PlannerRecordEvent recordEvent;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info(mainClassName + " init[] Entry ");
		boolean status = true;

		pPMHelper1 = PPMHelper1.getInstance(this);
		conflictHelper = URCMHelper.getInstance(this);
		plannerRequest = new PlannerRequest[2];
		recordHelper = new RecordHelper();
		serviceSelector = new ServiceSelector();
		systemManager = SystemManager.getInstance();
		try {
			StreamManager.getInstance().registerListener(
					StreamStateListener.STREAM_STATE_LISTENER, this);
		} catch (InvalidParameterException e2) {
			TestLog.info(mainClassName + " init[] InvalidParameterException "
					+ e2.getMessageId());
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
		TestLog.info(mainClassName + " init[] get service locator ");
		serviceLocator1 = URCM_TBRConflictSuite.serviceOne.getServiceLocator();
		serviceLocator2 = URCM_TBRConflictSuite.serviceTwo.getServiceLocator();
		TestLog.info(mainClassName + " init[] getLocalCurrentTime ");
		recordStartTime = EPGTime.getUTCCurrentTime();
		recordDuration = THIRTY_MIN;
		// Create planner request
		plannerRequest[0] = pPMHelper1.createplannerRequestForTBRSingle(
				serviceLocator1, "TBR_SINGLE_RECORD1", recordStartTime,
				recordDuration, this);

		// Event two Request
		plannerRequest[1] = pPMHelper1.createplannerRequestForTBRSingle(
				serviceLocator2, "TBR_SINGLE_RECORD2", recordStartTime,
				recordDuration, this);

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
							+ " [onConflictActionNotification] affectingItem[0].getLocator()"
							+ affectingItem[0].getLocator());
					break;
				} else {

					TestLog.info(mainClassName
							+ " [onConflictActionNotification] Else part:affectingItem[0].getJobType() "
							+ affectingItem[0].getJobType());
				}
			}

			try {
				conflictController.resolveConflict(
						ConflictParam.ConflictType.TUNER_IMMEDIATE,
						affectingItem);
				TestLog.info(mainClassName
						+ " [onConflictActionNotification] resolveConflict");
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
					+ " [onConflictActionNotification] resAction.getConflictResolutionStatus()"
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
			try {
				serviceSelector
						.tuneToChannel(URCM_TBRConflictSuite.indexOfServiceThree);
			} catch (IllegalArgumentException e) {
				TestLog.info(mainClassName
						+ "[onPlannerResponse] IllegalArgumentException"
						+ e.getMessage());
			} catch (ServiceNotFoundException e) {
				TestLog.info(mainClassName
						+ "[onPlannerResponse] ServiceNotFoundException"
						+ e.getMessageId());
			} catch (InvalidLocatorException e) {
				TestLog.info(mainClassName
						+ "[onPlannerResponse] InvalidLocatorException"
						+ e.getMessageId());
			} catch (StreamException e) {
				TestLog.info(mainClassName
						+ "[onPlannerResponse] StreamException"
						+ e.getMessageId());
			}
		} else {

			TestLog.info(mainClassName
					+ " execute[] Conflict Not Resolved. Cannot book for iniated event ");
		}

	}

	public void unInit() {
		TestLog.info(mainClassName + " unInit[] Entry ");
		TestLog.info(mainClassName + " unInit[] Initiator bookingCount"
				+ bookingCount);
		TestLog.info(mainClassName + " unInit[] ppmConflictResponse "
				+ ppmConflictResponse);
		TestLog.info(mainClassName + " unInit[] gotConflictItemRetrieval "
				+ gotConflictItemRetrieval);
		TestLog.info(mainClassName + " unInit[] gotConflictResolution "
				+ gotConflictResolution);
		TestLog.info(mainClassName + " unInit[] conflictGotResolved "
				+ conflictGotResolved);
		TestLog.info(mainClassName + " unInit[] tuningSuccess " + tuningSuccess);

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

		try {

			StreamManager.getInstance().deRegisterListener(
					StreamStateListener.STREAM_STATE_LISTENER, this);
			StreamManager.getInstance().getStream().stop();
		} catch (InvalidParameterException e2) {
			TestLog.info(mainClassName + " uninit[] InvalidParameterException "
					+ e2.getMessageId());
		} catch (StreamException e) {
			TestLog.info(mainClassName + " uninit[] StreamException "
					+ e.getMessageId());
		}

		if (conflictController != null) {

			conflictController.deRegisterConflictActionListener(this);
		}

		if (tuningSuccess) {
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

		if (plannerEvent instanceof PlannerRecordEvent) {

			recordEvent = (PlannerRecordEvent) plannerEvent;
			TestLog.debug("[onPlannerEvent] getNotificationType "
					+ recordEvent.getNotificationType());
			TestLog.debug("[onPlannerEvent]getRecordReasonCode  "
					+ recordEvent.getRecordReasonCode());

			if (recordEvent.getNotificationType() == PlannerRecordEvent.PLANNER_RECORD_NOTIFICATION_TYPE_RECORD_STARTED) {
				TestLog.debug("[onPlannerEvent] RECORD PLANNER_RECORD_NOTIFICATION_TYPE_RECORD_STARTED  ");
				bookingCount++;
				if (bookingCount == 1) {

					try {
						plannerRequest[1].send();
					} catch (PlannerException e) {
						TestLog.info(mainClassName
								+ " onPlannerEvent[] Called ");
					}

				} else if (bookingCount == 2) {

					try {
						serviceSelector
								.tuneToChannel(PPMContantFields.SERVICE_NUMBER_103);
					} catch (IllegalArgumentException e) {
						TestLog.info(mainClassName
								+ "[onPlannerResponse] IllegalArgumentException"
								+ e.getMessage());
					} catch (ServiceNotFoundException e) {
						TestLog.info(mainClassName
								+ "[onPlannerResponse] ServiceNotFoundException"
								+ e.getMessageId());
					} catch (InvalidLocatorException e) {
						TestLog.info(mainClassName
								+ "[onPlannerResponse] InvalidLocatorException"
								+ e.getMessageId());
					} catch (StreamException e) {
						TestLog.info(mainClassName
								+ "[onPlannerResponse] StreamException"
								+ e.getMessageId());
					}

				}
			}

			TestLog.info(mainClassName
					+ "[onPlannerResponse] Booking SUCCESS before resolving conflict");
		}

	}

	public void onConflictNotification(ConflictEvent event) {
		TestLog.info(mainClassName + " onConflictNotification[] Called ");
		if (event.getConflictNotificationType() == ConflictEvent.CONFLICT_NOTIFICATION_TYPE_CONFLICT_OPENED
				&& event.getConflictTypeMask() == ConflictType.TUNER_IMMEDIATE) {
			conflictController = URCMHelper.conflictManager
					.createConflictController(event.getConflictInitiatorInfo());
			try {
				conflictController.registerConflictActionListener(this);

				TestLog.info(mainClassName
						+ " onConflictNotification[] getConflictItemList Called ");

				conflictController
						.getConflictItemList(ConflictType.TUNER_IMMEDIATE);
			} catch (ConflictException e) {
				TestLog.info(mainClassName
						+ " onConflictNotification[] ConflictException "
						+ e.getMessage());
			}

		}

	}

	public void streamStateChanged(int streamType, int newState) {
		TestLog.info(mainClassName + " streamStateChanged() streamtype "
				+ streamType + " newState " + newState);
		if (conflictGotResolved)
			tuningSuccess = true;

	}

}