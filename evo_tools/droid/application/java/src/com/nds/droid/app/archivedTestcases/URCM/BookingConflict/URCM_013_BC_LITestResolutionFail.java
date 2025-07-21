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
import com.nds.droid.app.testcases.PPM_DVRLite.DVRLite_PPMHelper.PPMContantFields;
import com.nds.droid.app.testcases.URCM.URCMSuite;
import com.nds.droid.app.testcases.URCM.URCMHelper.URCMConstantFields;
import com.nds.droid.app.testcases.URCM.URCMHelper.URCMHelper;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.EPGTime;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.appbase.Locator;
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
import com.nds.epg.si.event.DVBEventLocator;
import com.nds.epg.si.event.Event;
import com.nds.epg.si.event.InvalidEventFilterException;
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.XTVEventLocator;

/**
 * Description:Check,test and resolve the conflict. 1. Book four future events
 * e1,e2 and e3,e4 of service s1 and s2. e1,e2 and e3,e4 should overlap in time.
 * Book event e5(long initiator) of service s3. 2. After fail response from PPM,
 * check for conflict with initiator(here e5) in URCM 3. Get those FOUR conflict
 * items using controller. 4. Test the conflict items before actual resolution
 * 5. Resolve the conflict by using resolveConflict()
 */

public class URCM_013_BC_LITestResolutionFail extends TestCase implements
		PlannerEventListener, PlannerRequestListener, ConflictListener,
		ConflictActionListener {

	private String mainClassName = "URCM_004_BC_LongInitiatorResolution ";

	private PPMHelper1 pPMHelper1;
	private URCMHelper conflictHelper;
	private RecordHelper recordHelper;
	private ConflictController conflictController;

	private DVBEventList eventList1, eventList2, eventListLongInitiator;
	private PlannerRequest plannerRequest[], plannerRequestAfterResolution;
	private Event event1, event2, event3, event4, eventLongInitiator;
	private boolean bookingSucess, gotConflictResolution,
			gotConflictItemRetrieval, gotConflictCheck, conflictGotResolved,
			testConflictResolutionSent, resolveConflictSent, conflictGotTested;

	private ConflictItem affectingItems[];

	private boolean ppmConflictResponse;

	private ConflictItem[] correctResolvingItems;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info(mainClassName + " init[] Entry ");
		boolean status = true;

		pPMHelper1 = PPMHelper1.getInstance(this);
		conflictHelper = URCMHelper.getInstance(this);
		plannerRequest = new PlannerRequest[5];
		correctResolvingItems = new ConflictItem[2];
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
			eventListLongInitiator = (DVBEventList) URCMSuite.serviceLongInitiator
					.getServiceEventList(URCMSuite.eventFilter);
		} catch (InvalidServiceException e1) {
			TestLog.info(mainClassName + " init[] InvalidServiceException "
					+ e1.getMessageId());
			status = false;
		} catch (InvalidEventFilterException e1) {
			TestLog.info(mainClassName + " init[] InvalidServiceException "
					+ e1.getMessageId());
			status = false;
		}
		if (eventList1 == null || eventList2 == null
				|| eventListLongInitiator == null) {
			return false;
		}
		eventLongInitiator = (Event) eventListLongInitiator.elementAt(2);

		for (int index = 0; index < eventList1.size(); index++) {

			event1 = (Event) eventList1.elementAt(index);
			if (event1 == null)
				return false;
			if (event1.getEventStartTime() == eventLongInitiator
					.getEventStartTime()) {
				// Get the next event to event1 of service1
				event2 = (Event) eventList1.elementAt(index + 1);
				if (event2 == null)
					return false;
				break;
			} else
				continue;

		}

		for (int index = 0; index < eventList2.size(); index++) {

			event3 = (Event) eventList2.elementAt(index);
			if (event3 == null)
				return false;
			if (event3.getEventStartTime() == eventLongInitiator
					.getEventStartTime()) {
				// Get the next event to event3 of service2
				event4 = (Event) eventList2.elementAt(index + 1);
				if (event4 == null)
					return false;
				break;
			} else
				continue;

		}
		plannerRequest = conflictHelper
				.createLongIntitiatorBookingConflictRequest(event1, event2,
						event3, event4, eventLongInitiator, pPMHelper1, this);
		try {
			plannerRequest[0].send();
			plannerRequest[1].send();
			plannerRequest[2].send();
			plannerRequest[3].send();
			plannerRequest[4].send();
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
					eventLongInitiator.getEventLocator());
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
			Locator conflictingLocator = null;
			DVBEventLocator dvbEventLocator = null;

			TestLog.info(mainClassName
					+ " [onConflictActionNotification] Conflict List Size:"
					+ list.size());
			affectingItems = new ConflictItem[2];
			try {
				for (int itemIndex = 0; itemIndex < list.size(); itemIndex++) {
					TestLog.info(mainClassName
							+ " [onConflictActionNotification] Loop");
					conflictingLocator = (Locator) ((ConflictItem) list
							.get(itemIndex)).getLocator();
					TestLog.info(mainClassName
							+ " [onConflictActionNotification] locator type"
							+ conflictingLocator.getType());
					if (Locator.LOCATOR_TYPE_DVB_EVENT == conflictingLocator
							.getType()) {
						dvbEventLocator = (DVBEventLocator) conflictingLocator;
					} else if (Locator.LOCATOR_TYPE_XTV_EVENT == conflictingLocator
							.getType()) {
						dvbEventLocator = (DVBEventLocator) ((XTVEventLocator) conflictingLocator)
								.getEventLocator();
					}
					TestLog.info(mainClassName
							+ " [onConflictActionNotification] event "
							+ itemIndex);
					if (true == (event1.getEventLocator()
							.compareLocator(dvbEventLocator))) {
						TestLog.info(mainClassName
								+ " [onConflictActionNotification] compare true ");

						affectingItems[0] = (ConflictItem) list.get(itemIndex);
						correctResolvingItems[0] = affectingItems[0];

						TestLog.info(mainClassName
								+ " [onConflictActionNotification] affectingItem["
								+ itemIndex + "].getItemType(): "
								+ affectingItems[0].getItemType());
						TestLog.info(mainClassName
								+ " [onConflictActionNotification] affectingItem["
								+ itemIndex + "].getJobType(): "
								+ affectingItems[0].getJobType());
						break;
					}
				}
				for (int itemIndex = 0; itemIndex < list.size(); itemIndex++) {
					conflictingLocator = (Locator) ((ConflictItem) list
							.get(itemIndex)).getLocator();

					if (Locator.LOCATOR_TYPE_DVB_EVENT == conflictingLocator
							.getType()) {
						dvbEventLocator = (DVBEventLocator) conflictingLocator;
					} else if (Locator.LOCATOR_TYPE_XTV_EVENT == conflictingLocator
							.getType()) {
						dvbEventLocator = (DVBEventLocator) ((XTVEventLocator) conflictingLocator)
								.getEventLocator();
					}

					if (true == (event3.getEventLocator()
							.compareLocator(dvbEventLocator))) {
						affectingItems[1] = (ConflictItem) list.get(itemIndex);

						TestLog.info(mainClassName
								+ " [onConflictActionNotification] affectingItem[1].getItemType(): "
								+ affectingItems[1].getItemType());
						TestLog.info(mainClassName
								+ " [onConflictActionNotification] affectingItem[1].getJobType(): "
								+ affectingItems[1].getJobType());
						break;
					}

				}

				for (int itemIndex = 0; itemIndex < list.size(); itemIndex++) {
					conflictingLocator = (Locator) ((ConflictItem) list
							.get(itemIndex)).getLocator();

					if (Locator.LOCATOR_TYPE_DVB_EVENT == conflictingLocator
							.getType()) {
						dvbEventLocator = (DVBEventLocator) conflictingLocator;
					} else if (Locator.LOCATOR_TYPE_XTV_EVENT == conflictingLocator
							.getType()) {
						dvbEventLocator = (DVBEventLocator) ((XTVEventLocator) conflictingLocator)
								.getEventLocator();
					}

					if (true == (event2.getEventLocator()
							.compareLocator(dvbEventLocator))) {
						correctResolvingItems[1] = (ConflictItem) list
								.get(itemIndex);
						TestLog.info(mainClassName
								+ " [onConflictActionNotification] correctResolvingItems[0].getItemType(): "
								+ correctResolvingItems[0].getItemType());
						TestLog.info(mainClassName
								+ " [onConflictActionNotification] correctResolvingItems[0].getJobType(): "
								+ correctResolvingItems[0].getJobType());
						TestLog.info(mainClassName
								+ " [onConflictActionNotification] correctResolvingItems[1].getItemType(): "
								+ correctResolvingItems[1].getItemType());
						TestLog.info(mainClassName
								+ " [onConflictActionNotification] correctResolvingItems[1].getJobType(): "
								+ correctResolvingItems[1].getJobType());
						break;
					}

				}

			} catch (IndexOutOfBoundsException e) {
				TestLog.info(mainClassName
						+ " [onConflictActionNotification] Got CONFLICT ITEM RETRIEVAL Notification");
			} catch (InvalidLocatorException e) {
				TestLog.info(mainClassName
						+ " [onConflictActionNotification] Got InvalidLocatorException");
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
			TestLog.info(mainClassName
					+ " [onConflictActionNotification] resAction.getConflictResolutionStatus()"
					+ resAction.getConflictResolutionStatus());

			if (!resolveConflictSent) {
				if (resAction.getConflictResolutionStatus() == ConflictResolutionActionEvent.CONFLICT_RESOLUTION_STATUS_NOT_RESOLVED) {
					conflictGotTested = true;

					try {
						conflictController.resolveConflict(
								ConflictParam.ConflictType.TUNER_PREDICTED,
								correctResolvingItems);
						resolveConflictSent = true;
						stall(URCMConstantFields.STALL_TIME_BC_RESOLUTION);

					} catch (ConflictException e) {

						TestLog.info(mainClassName
								+ " [onConflictActionNotification] ConflictException "
								+ e.getMessage());
					}
				}
			} else if (conflictGotTested) {
				if (resAction.getConflictResolutionStatus() == ConflictResolutionActionEvent.CONFLICT_RESOLUTION_STATUS_RESOLVED) {

					conflictGotResolved = true;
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

			.createPlannerRequestforRecord(
					eventLongInitiator.getEventLocator(), this);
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
		eventListLongInitiator = null;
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