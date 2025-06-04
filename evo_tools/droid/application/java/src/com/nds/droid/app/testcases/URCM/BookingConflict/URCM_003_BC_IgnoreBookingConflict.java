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
import com.nds.epg.rcm.ConflictListener;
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

public class URCM_003_BC_IgnoreBookingConflict extends TestCase implements
		PlannerEventListener, PlannerRequestListener, ConflictListener,
		ConflictActionListener {

	private String mainClassName = "URCM_003_BC_IgnoreBookingConflict ";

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
		} catch (InvalidServiceException e1) {
			TestLog.info(mainClassName + " init[] InvalidServiceException "
					+ e1.getMessageId());
			status = false;
		} catch (InvalidEventFilterException e1) {
			TestLog.info(mainClassName + " init[] InvalidServiceException "
					+ e1.getMessageId());
			status = false;
		}
		event1 = (Event) eventList1.elementAt(2);
		event2 = (Event) eventList2.elementAt(2);
		event3 = (Event) eventList3.elementAt(2);
		plannerRequest = conflictHelper
				.createBookingConflictRequestIgnoreConflict(event1, event2,
						event3, pPMHelper1, this);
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

		TestLog.info(mainClassName + " [onConflictActionNotification] Called ");

	}

	public void execute() {
		TestLog.info(mainClassName + " execute[] Called ");

	}

	public void unInit() {
		TestLog.info(mainClassName + " unInit[] Entry ");
		TestLog.info(mainClassName + " unInit[] ppmConflictResponse "
				+ ppmConflictResponse);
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

		if (bookingSucess && !ppmConflictResponse) {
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