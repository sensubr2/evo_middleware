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
 * 	 Project Name   	:	 PDLLite
 * 	 Task/Module Name 	:	 PDL
 * 	 File Name			:	 PDLLite_007_BookCancelMaxBookings.java
 * 	 Author				:	 Basawaraj B
 * 	 Date				:	 Mar 16, 2015
 *****************************************************************************/
package com.nds.droid.app.testcases.PDLLite_PDL;


import java.util.Hashtable;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.appbase.Locator;
import com.nds.epg.ppm.PlannerDownloadSessionConfig;
import com.nds.epg.ppm.PlannerEvent;
import com.nds.epg.ppm.PlannerEventListener;
import com.nds.epg.ppm.PlannerException;
import com.nds.epg.ppm.PlannerManager;
import com.nds.epg.ppm.PlannerParam;
import com.nds.epg.ppm.PlannerRecordEvent;
import com.nds.epg.ppm.PlannerRequest;
import com.nds.epg.ppm.PlannerRequestInfo;
import com.nds.epg.ppm.PlannerRequestListener;
import com.nds.epg.ppm.PlannerRequestParamType;
import com.nds.epg.ppm.PlannerRequestStatus;
import com.nds.epg.ppm.PlannerRequestType;
import com.nds.epg.ppm.PlannerResponseEvent;
import com.nds.epg.ppm.PlannerSessionConfig;
import com.nds.epg.ppm.PlannerSessionEvent;
import com.nds.epg.ppm.PlannerUpdateEvent;
import com.nds.epg.ppm.PlannerParam.BookingType;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.xtvsi.IPEvent;
import com.nds.epg.xtvsi.XTVEventLocator;


/**
 * Title: Test to perform maximum number of PDL bookings and cancel them.
 * This test case makes use of previous test cases for fetching IPEventLocator
 * of PDL content to book, and it's delivery details.
 * 
 * Validation: 1) Maximum number of PDL bookings should happen.
 * 2) If we try to book one more PDL asset after that booking should fail
 *    with max_sessions_reached error.
 * 3) All booked contents should be successfully cancelled.
 *    Number of cancellations must be same as number of contents booked.
 * 
 * TestCase Design:
 * 1) On init, basic criteria checks are done like PVRModeReady etc.
 * 2) Once the criteria is met, booking is initiated for one PDL content.
 * 3) Upon PLANNER_UPDATE_EVENT_TYPE_BOOKED success notification from MW
 *    next booking is triggered for next PDL content.
 * 4) This process of booking is repeated until booking is failed with
 *    MAXIMUM_SESSIONS_REACHED error (either through onPlannerResponse notification
 *    or through PlannerException while booking the content).
 * 5) After this we try to delete/cancel the booking of PDL content.
 *    Cancellation is done reverse order to booking, meaning first booked content
 *    is the last one to be cancelled/deleted.
 * 6) Initially we cancel one booked PDL content, upon notification
 *    PLANNER_UPDATE_EVENT_TYPE_CANCELLED next cancel is triggered.
 * 7) This process is repeated until all bookings are cancelled.
 * 
 * Note: In case any PDL booking is failed for some reason some clean-up code
 * is added to delete/cancel bookings made till that point.
 */


public class PDLLite_007_BookCancelMaxBookings extends TestCase implements PlannerEventListener, PlannerRequestListener {

	static final int MAX_NUMBER_OF_BOOKINGS_ALLOWED = 10;
	static final int MAX_BOOKINGS = (MAX_NUMBER_OF_BOOKINGS_ALLOWED + 1);

	private final String TN = "PDLLite_007_BookCancelMaxBookings + ";
	private PlannerManager pManager = null;
	private Locator[] XTVEventLoc;

	private int bookedCount = 0;
	private int cancelledCount = 0;
	private boolean maxSessionsExceeded = false;

	public boolean init(String sequenceId, TestCaseParam param) {
		boolean initStatus = false;
		boolean PVRModeReady = false;

		TestLog.debug(TN + "init start");

		XTVEventLoc = new XTVEventLocator[MAX_BOOKINGS];
		pManager = PlannerManager.getInstance();
		pManager.addPlannerEventListener(PlannerManager.PLANNER_EVENT_NOTIFY_ALL_MASK, this);
		PVRModeReady = PDLLite_PDLSuite.pdlliteSetupReady;

		TestLog.info(TN + "PVRModeReady = " + PVRModeReady);

		if(PVRModeReady) {
			triggerNextBooking();
			initStatus = true;
		}

		TestLog.debug(TN + "init end");
		return initStatus;
	}


	public void execute() {
		TestLog.debug(TN + "execute start");
		TestLog.info(TN + "execute bookedCount = " + bookedCount);
		TestLog.info(TN + "execute cancelledCount = " + cancelledCount);
		TestLog.info(TN + "execute maxSessionsExceeded = " + maxSessionsExceeded);

		if ((MAX_NUMBER_OF_BOOKINGS_ALLOWED == bookedCount) && maxSessionsExceeded && (cancelledCount == MAX_NUMBER_OF_BOOKINGS_ALLOWED)){
			TestLog.info(TN + "execute Test case PASS");
			setResult(PASS);
		} else {
			TestLog.info(TN + "execute Test case FAIL");
			setResult(FAIL);
		}

		System.gc();
		TestLog.debug(TN + "execute end");
		return;
	}


	public void unInit() {
		TestLog.debug(TN + "unInit start");
		pManager.removePlannerEventListener(PlannerManager.PLANNER_EVENT_NOTIFY_ALL_MASK, this);
		TestLog.debug(TN + "unInit end");
		return;
	}


	public void onPlannerEvent(PlannerEvent plannerEvent) {
		TestLog.debug(TN + "onPlannerEvent start");

		if (plannerEvent instanceof PlannerUpdateEvent) {
			PlannerUpdateEvent updateEvent = (PlannerUpdateEvent)plannerEvent;

			TestLog.info(TN + "onPlannerEvent getBookingType = " + updateEvent.getBookingType());
			TestLog.info(TN + "onPlannerEvent getEventType = " + updateEvent.getBookingType());

			if (BookingType.CONTENT_DOWNLOAD == updateEvent.getBookingType()) {
				if (PlannerUpdateEvent.PLANNER_UPDATE_EVENT_TYPE_BOOKED == updateEvent.getEventType()) {
					TestLog.info(TN + "onPlannerEvent PLANNER_UPDATE_EVENT_TYPE_BOOKED");

					XTVEventLoc[bookedCount] = updateEvent.getLocator();
					++bookedCount;
					triggerNextBooking();

				} else if (PlannerUpdateEvent.PLANNER_UPDATE_EVENT_TYPE_CANCELLED == updateEvent.getEventType()) {
					TestLog.info(TN + "onPlannerEvent PLANNER_UPDATE_EVENT_TYPE_CANCELLED");

					++cancelledCount;
					triggerNextCancel();

				} else if (PlannerUpdateEvent.PLANNER_UPDATE_EVENT_TYPE_UPDATED == updateEvent.getEventType()) {
					TestLog.info(TN + "onPlannerEvent PLANNER_UPDATE_EVENT_TYPE_UPDATED");

				} else {
					TestLog.info(TN + "onPlannerEvent unhandled/unexpected event received");

				}
			}

		} else if (plannerEvent instanceof PlannerRecordEvent) {
			TestLog.info(TN + "onPlannerEvent unexpected/unhandled PlannerRecordEvent");

		} else if (plannerEvent instanceof PlannerSessionEvent) {
			PlannerSessionEvent sessionEvent = (PlannerSessionEvent) plannerEvent;

			TestLog.info(TN + "onPlannerEvent getSessionStatus = " + sessionEvent.getSessionStatus());

			if (PlannerParam.SessionParam.SessionStatus.SESSION_STATUS_PENDING == sessionEvent.getSessionStatus()) {
				TestLog.info(TN + "onPlannerEvent SESSION_STATUS_PENDING");

			} else if (PlannerParam.SessionParam.SessionStatus.SESSION_STATUS_STARTED == sessionEvent.getSessionStatus()) {
				TestLog.info(TN + "onPlannerEvent SESSION_STATUS_STARTED");

			} else if (PlannerParam.SessionParam.SessionStatus.SESSION_STATUS_PROGRESS == sessionEvent.getSessionStatus()) {
				TestLog.info(TN + "onPlannerEvent SESSION_STATUS_PROGRESS");

			} else if (PlannerParam.SessionParam.SessionStatus.SESSION_STATUS_COMPLETED == sessionEvent.getSessionStatus()) {
				TestLog.info(TN + "onPlannerEvent SESSION_STATUS_COMPLETED");

			} else if (PlannerParam.SessionParam.SessionStatus.SESSION_STATUS_STOPPED == sessionEvent.getSessionStatus()) {
				TestLog.info(TN + "onPlannerEvent SESSION_STATUS_STOPPED");

			} else if (PlannerParam.SessionParam.SessionStatus.SESSION_STATUS_DESTROYED == sessionEvent.getSessionStatus()) {
				TestLog.info(TN + "onPlannerEvent SESSION_STATUS_DESTROYED");

			} else {
				TestLog.info(TN + "onPlannerEvent unexpected/unhandled event");

			}

		} else {

		}

		TestLog.debug(TN + "onPlannerEvent end");
		return;
	}


	public void onPlannerResponse(PlannerResponseEvent responseEvent) {
		PlannerRequest pRequest = null;

		TestLog.debug(TN + "onPlannerResponse start");

		pRequest = responseEvent.getPlannerRequest();

		TestLog.info(TN + "onPlannerResponse getRequestType = " + pRequest.getRequestInfo().getRequestType());
		TestLog.info(TN + "onPlannerResponse getRequestStatus = " + responseEvent.getRequestStatus());

		if (PlannerRequestType.BOOK == pRequest.getRequestInfo().getRequestType()) {
			if (PlannerRequestStatus.SUCCESS == responseEvent.getRequestStatus()) {
				TestLog.info(TN + "onPlannerResponse BOOKING SUCCESS");

			} else if (PlannerRequestStatus.MAXIMUM_SESSIONS == responseEvent.getRequestStatus()) {
				TestLog.info(TN + "onPlannerResponse BOOKING MAXIMUM_SESSIONS");
				TestLog.info(TN + "onPlannerResponse bookedCount = " + bookedCount);

				if(MAX_NUMBER_OF_BOOKINGS_ALLOWED == bookedCount) {
					maxSessionsExceeded = true;
					triggerNextCancel();
				}
			} else if (PlannerRequestStatus.FAILED == responseEvent.getRequestStatus()) {
				TestLog.info(TN + "onPlannerResponse BOOKING FAILED");
				triggerNextCancel();

			} else {
				TestLog.info(TN + "onPlannerResponse unexpected/unhandled request status");

			}
		} else if (PlannerRequestType.CANCEL_BOOKING == pRequest.getRequestInfo().getRequestType()) {
			if (PlannerRequestStatus.SUCCESS == responseEvent.getRequestStatus()) {
				TestLog.info(TN + "onPlannerResponse CANCEL SUCCESS");

			} else if (PlannerRequestStatus.FAILED == responseEvent.getRequestStatus()) {
				TestLog.info(TN + "onPlannerResponse CANCEL FAILED");

			} else {
				TestLog.info(TN + "onPlannerResponse unexpected/unhandled request status");

			}

		} else {

		}

		try {
			pRequest.destroy();
		} catch (PlannerException e) {
			e.printStackTrace();
		}

		TestLog.debug(TN + "onPlannerResponse end");
		return;
	}


	private void triggerNextBooking() {
		IPEvent IPEventLoc = null;
		String deliveryURI = null;

		TestLog.debug(TN + "triggerNextBooking start");
		TestLog.info(TN + "bookedCount = " + bookedCount);

		if (MAX_BOOKINGS >= bookedCount) {
			IPEventLoc = PDLLite_001_PerformSearchToListPdlAssets.globalPdlIPEvent[PDLLite_PDLSuite.multiBookingIndices[bookedCount]];
			deliveryURI = PDLLite_006_GetMultipleURI.uri.uriList[bookedCount];
			TestLog.info(TN + "deliveryURI = " + deliveryURI);

			if (0 == bookedCount) {
				plannerPDLBookingRequest(IPEventLoc, deliveryURI, true);
			} else {
				plannerPDLBookingRequest(IPEventLoc, deliveryURI, false);
			}
			stall(PDLLite_PDLSuite.WAIT_TIME_20_SEC);
		}

		TestLog.debug(TN + "triggerNextBooking end");
		return;
	}


	private void triggerNextCancel() {
		TestLog.debug(TN + "triggerNextCancel start");

		TestLog.info(TN + "cancelledCount = " + cancelledCount);
		TestLog.info(TN + "bookedCount = " + bookedCount);
		if(cancelledCount < bookedCount) {
			plannerPDLCancelRequest(XTVEventLoc[bookedCount - cancelledCount - 1]);
			stall(PDLLite_PDLSuite.WAIT_TIME_20_SEC);
		}

		TestLog.debug(TN + "triggerNextCancel end");
		return;
	}


	private void plannerPDLBookingRequest(IPEvent IPEventLoc, String deliveryURI, boolean addToTop) {
		Hashtable pReqFilters = null;
		PlannerRequest pRequest = null;
		PlannerRequestInfo pRequestInfo = null;
		PlannerDownloadSessionConfig pSessionConfig = null;
		EventLocator eventLocator = IPEventLoc.getEventLocator();

		TestLog.debug(TN + "plannerPDLBookingRequest start");

		/* initialize all objects */
		pRequestInfo = pManager.createPlannerRequestInfo(PlannerRequestType.BOOK);
		pSessionConfig = (PlannerDownloadSessionConfig)PlannerSessionConfig.getPlannerSessionConfig(PlannerParam.SessionParam.SessionType.DOWNLOAD);
		pReqFilters = new Hashtable();

		/* configure session properties */
		pSessionConfig.setSessionStartType(PlannerParam.SessionParam.SessionStartType.IMMEDIATE);
		pSessionConfig.setSessionConfigInfo(PlannerParam.SessionParam.SessionConfigInfo.RESERVE_DISK_ON_START_FLAG);
		if(addToTop) {
			pSessionConfig.setSessionQueueOption(PlannerParam.SessionParam.SessionQueueOption.ADD_TO_TOP);
		} else {
			pSessionConfig.setSessionQueueOption(PlannerParam.SessionParam.SessionQueueOption.ADD_TO_BOTTOM);
		}

		/* configure request filters */
		try {
			IPEventLoc.setEventURL(deliveryURI);
		} catch (InvalidParameterException e) {
			TestLog.debug(TN + "InvalidParameterException while setting URL, msg: " + e.getMessage());
			e.printStackTrace();
		}

		pReqFilters.put(new Integer(PlannerRequestParamType.LOCATOR), eventLocator);
		pReqFilters.put(new Integer(PlannerRequestParamType.IP_EVENT_INFORMATION), IPEventLoc);
		pReqFilters.put(new Integer(PlannerRequestParamType.TARGET_TYPE), new Integer(PlannerParam.TargetType.LOCAL_PVR));
		pReqFilters.put(new Integer(PlannerRequestParamType.BOOKING_TYPE), new Integer(BookingType.CONTENT_DOWNLOAD));
		pReqFilters.put(new Integer(PlannerRequestParamType.BOOKING_STRATEGY), new Integer(PlannerParam.BookingStrategy.ON_DEMAND));
		pReqFilters.put(new Integer(PlannerRequestParamType.BOOKING_RECURRENCE), new Integer(PlannerParam.BookingRecurrence.SINGLE));
		pReqFilters.put(new Integer(PlannerRequestParamType.SESSION_CONFIGURATION), pSessionConfig);
		pRequestInfo.setRequestParams(pReqFilters);

		/* make the planner request now */
		try {
			pRequest = pManager.createPlannerRequest(pRequestInfo);
			pRequest.registerPlannerRequestListener(this);
			pRequest.send();
		} catch (PlannerException e) {
			if(PlannerException.REQUEST_EXCEED_MAX_COUNT == e.getMessageId()) {
				maxSessionsExceeded = true;
				TestLog.info(TN + "MAX_COUNT_EXCEEDED PlannerException occured");

			} else {
				TestLog.info(TN + "PlannerException while creating request, msg: " + e.getMessage());
				e.printStackTrace();
			}

			triggerNextCancel();
		}

		TestLog.debug(TN + "plannerPDLBookingRequest end");
		return;
	}


	private void plannerPDLCancelRequest(Locator XTVEventLoc) {
		PlannerRequestInfo pRequestInfo = null;
		Hashtable pReqFilters = null;
		PlannerRequest pRequest = null;

		TestLog.debug(TN + "plannerPDLCancelRequest start");

		/* preconditions - creating objects */
		pRequestInfo = pManager.createPlannerRequestInfo(PlannerRequestType.CANCEL_BOOKING);
		pReqFilters = new Hashtable();

		/* set various request parameters like target to operate, cancellation-type etc */
		pReqFilters.put(new Integer(PlannerRequestParamType.LOCATOR), XTVEventLoc);
		pReqFilters.put(new Integer(PlannerRequestParamType.TARGET_TYPE), new Integer(PlannerParam.TargetType.LOCAL_PVR));
		pReqFilters.put(new Integer(PlannerRequestParamType.CANCELLATION_TYPE), new Integer(PlannerParam.BookingCancellationType.DELETE_ITEM));
		pRequestInfo.setRequestParams(pReqFilters);

		/* create and execute requests */
		try {
			pRequest = pManager.createPlannerRequest(pRequestInfo);
			pRequest.registerPlannerRequestListener(this);
			pRequest.send();
		} catch (PlannerException e) {
			TestLog.debug(TN + "PlannerException occured, message : " + e.getMessage());
			e.printStackTrace();
		}

		TestLog.debug(TN + "plannerPDLCancelRequest end");
		return;
	}

}
