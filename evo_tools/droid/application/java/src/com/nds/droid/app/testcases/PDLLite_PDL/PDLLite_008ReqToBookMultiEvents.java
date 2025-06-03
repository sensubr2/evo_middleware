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
 * 	 File Name			:	 PDLLite_008ReqToBookMultiEvents.java            
 * 	 Author				:	 Basawaraj B                  
 * 	 Date				:	 Feb 25, 2015           
 *****************************************************************************/
package com.nds.droid.app.testcases.PDLLite_PDL;

import java.util.Hashtable;

import com.nds.droid.app.testcases.PPM.PPMHelper.PPMContantFields;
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
 * Title: Test to Book one PDL asset to download complete(using valid delivery uri) 
 *		
 * validation: 1) asset booking should be success 
 * 2) session start should be posted/success 
 * 3) session inprogress should be posted/success  
 * 4) session complete should be posted/success 
 *
 */

public class PDLLite_008ReqToBookMultiEvents extends TestCase implements
		PlannerRequestListener, PlannerEventListener {

	private String TN = " PDLLite_008ReqToBookMultiEvents, ";

	private PlannerRecordEvent recordEvent;
	private PlannerSessionEvent sessionEvent;
	private PlannerUpdateEvent updateEvent;
	private Locator[] xTVLocator = new XTVEventLocator[12];

	private EventLocator eventLocator;
	private int eventDuration;
	private String deliveryUri;
	private boolean initFlag = false;
	private boolean pvrModeReady = false;
	private IPEvent locIPEvent;

	private boolean bookingSucess = false;	
	
	PlannerDownloadSessionConfig sesConfig = null;
	PlannerRequest plannerRequest;
	private int bookCount = 0;
	private int failedCount = 0;
	private int index = 0;
	private boolean maximumSessionsReached;
	PlannerManager plannerManager = null;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info(TN + "init start");
		
		locIPEvent = PDLLite_001_PerformSearchToListPdlAssets.globalPdlIPEvent[PDLLite_PDLSuite.multiBookingIndices[0]];
		deliveryUri = PDLLite_006_GetMultipleURI.uri.uriList[0];
		eventLocator = locIPEvent.getEventLocator();
		eventDuration = locIPEvent.getEventDuration();
		pvrModeReady = PDLLite_PDLSuite.pdlliteSetupReady;
		
		
		TestLog.debug(TN + "init deliveryUri: " + deliveryUri);
		TestLog.debug(TN + "init eventLocator: " + eventLocator);
		TestLog.debug(TN + "init eventDuration: " + (eventDuration/(60 * 1000)) + " mins");
		TestLog.info(TN + "init pvrModeReady: " + pvrModeReady);
		
		if((deliveryUri != null) && (pvrModeReady == true))	{
			BookAPdlEvtToDownload(eventLocator, true); // add to top is true, since it is first booking
			initFlag = true;
		}	
		
		TestLog.info(TN + "init end");
		return initFlag;
	}

	public void execute() {
		TestLog.info(TN + "execute start");

		TestLog.info(TN + "execute bookingSucess " + bookingSucess);
		stall(PDLLite_PDLSuite.WAIT_TIME_90_SEC *6);
		if ((bookCount == 10) && ((failedCount == 1) || (maximumSessionsReached == true))) {
			TestLog.info(TN + "execute Test case PASS");
			
			setResult(PASS);
		} else {
			TestLog.info(TN + "execute Test case FAIL");
			setResult(FAIL);
		}

		System.gc();

		TestLog.info(TN + "execute end");
	}

	public void unInit() {
		TestLog.info(TN + "unInit start");
		plannerManager.removePlannerEventListener(
				PlannerManager.PLANNER_EVENT_NOTIFY_ALL_MASK,
				this);
		TestLog.info(TN + "unInit end");
	}


	public void BookAPdlEvtToDownload(EventLocator eventLocator, boolean isTop) {
		PlannerRequestInfo plannerRequestInfo = null;
		Hashtable reqTable = null;
		plannerManager = PlannerManager.getInstance();
		plannerManager.addPlannerEventListener(
				PlannerManager.PLANNER_EVENT_NOTIFY_ALL_MASK, this);

		TestLog.debug(TN + "BookAPdlEvtToDownload start");

		// Create Session Config Info
		if (sesConfig == null)	{
			sesConfig = (PlannerDownloadSessionConfig) PlannerSessionConfig
					.getPlannerSessionConfig(PlannerParam.SessionParam.SessionType.DOWNLOAD);
			
			sesConfig
					.setSessionStartType(PlannerParam.SessionParam.SessionStartType.IMMEDIATE);
			sesConfig
					.setSessionConfigInfo(PlannerParam.SessionParam.SessionConfigInfo.RESERVE_DISK_ON_START_FLAG);		
		}

		if (true == isTop)	{
			sesConfig
					.setSessionQueueOption(PlannerParam.SessionParam.SessionQueueOption.ADD_TO_TOP);
		} else	{
			sesConfig
				.setSessionQueueOption(PlannerParam.SessionParam.SessionQueueOption.ADD_TO_BOTTOM);
		}
			
		reqTable = new Hashtable();

		reqTable.put(new Integer(PlannerRequestParamType.LOCATOR),
				eventLocator);
		
		try {
			locIPEvent.setEventURL(deliveryUri);
			TestLog
			.debug(TN
					+ "EventURL : " + 
					locIPEvent.getEventURL());
		} catch (InvalidParameterException e1) {
			TestLog
			.debug(TN
					+ "InvalidParameterException for setEventURL, e.getMessage:"
					+ e1.getMessage());
			e1.printStackTrace();
		}		
		reqTable.put(new Integer(PlannerRequestParamType.IP_EVENT_INFORMATION),
				locIPEvent);
		
		reqTable.put(new Integer(PlannerRequestParamType.TARGET_TYPE),
				new Integer(PlannerParam.TargetType.LOCAL_PVR));
		
		reqTable.put(new Integer(PlannerRequestParamType.BOOKING_TYPE),
				new Integer(BookingType.CONTENT_DOWNLOAD));
		
		reqTable.put(new Integer(PlannerRequestParamType.BOOKING_STRATEGY),
				new Integer(PlannerParam.BookingStrategy.ON_DEMAND));
		
		reqTable.put(new Integer(PlannerRequestParamType.BOOKING_RECURRENCE),
				new Integer(PlannerParam.BookingRecurrence.SINGLE));
		
		reqTable.put(
				new Integer(PlannerRequestParamType.SESSION_CONFIGURATION),
				sesConfig);
		TestLog
		.debug(TN
				+ " BookForDownload plannerManager.createPlannerRequestInfo called");
		plannerRequestInfo = plannerManager
				.createPlannerRequestInfo(PlannerRequestType.BOOK);
		TestLog
		.debug(TN
				+ " BookForDownload plannerManager.setRequestParams called");
		plannerRequestInfo.setRequestParams(reqTable);
		TestLog
		.debug(TN
				+ " BookForDownload plannerManager.setRequestParams after called");

		try {
			TestLog
					.debug(TN
							+ " BookForDownload plannerManager.createPlannerRequest called");
			plannerRequest = plannerManager
					.createPlannerRequest(plannerRequestInfo);
		} catch (PlannerException e) {
			TestLog
					.debug(TN
							+ "PlannerException for createPlannerRequest, e.getMessage:"
							+ e.getMessage());
			e.printStackTrace();
		}
		TestLog.debug(TN + "sessionconfig created11");
		plannerRequest.registerPlannerRequestListener(this);

		try {
			TestLog.debug(TN + " BookForDownload plannerRequest.send called");
			plannerRequest.send();
			stall(PDLLite_PDLSuite.WAIT_TIME_90_SEC);
		} catch (PlannerException e) {
			failedCount++;
			TestLog.info(TN + "[onPlannerResponse] Booking Failed count : " + failedCount + ", Booking Success count : " + (bookCount-1));
			TestLog.debug(TN
					+ "PlannerException for plannerRequest.send, e.getMessage:"
					+ e.getMessage());
			e.printStackTrace();
		}
		
		TestLog.debug(TN + " BookForDownload end");
	}

	
	public void onPlannerResponse(PlannerResponseEvent responseEvent) {

		TestLog.info(TN + " [onPlannerResponse] getRequestStatus "
				+ responseEvent.getRequestStatus());

		TestLog.info(TN
				+ " [onPlannerResponse]getRequestType "
				+ responseEvent.getPlannerRequest().getRequestInfo()
						.getRequestType());

		if (responseEvent.getRequestStatus() == PlannerRequestStatus.SUCCESS
				&& responseEvent.getPlannerRequest().getRequestInfo()
						.getRequestType() == PlannerRequestType.BOOK) {
			TestLog.info(TN
					+ "[onPlannerResponse] Booking SUCCESS :  ");
			bookingSucess = true;
		} /*else if (responseEvent.getRequestStatus() == PlannerRequestStatus.FAILED
				&& responseEvent.getPlannerRequest().getRequestInfo()
						.getRequestType() == PlannerRequestType.BOOK) {
			TestLog.info(TN + "[onPlannerResponse] Booking Failed ");

		} else if (responseEvent.getRequestStatus() == PlannerRequestStatus.SUCCESS
				&& responseEvent.getPlannerRequest().getRequestInfo()
						.getRequestType() == PlannerRequestType.CANCEL_BOOKING) {
			TestLog.info(TN + "[onPlannerResponse] CANCEL SUCCESS ");

			if (xTVLocator[deleteCount] != null) {
				plannerRequest = pPMHelper1.createplannerRequestForDelete(

				(XTVEventLocator) xTVLocator[deleteCount++], this);
				try {
					plannerRequest.send();
					TestLog.info(TN
							+ " "
							+ ":onGlobalSearchRetrieval (): Sent Planner Request for delete");

					stall(PPMContantFields.WAIT_TIME_FOR_EVENT_DELETE);
				} catch (PlannerException e) {
					TestLog.info(TN + " "
							+ ":onGlobalSearchRetrieval (): PlannerException"
							+ e.getMessageId());
				}
			}

		}*/ else if (responseEvent.getRequestStatus() == PlannerRequestStatus.MAXIMUM_SESSIONS
				&& responseEvent.getPlannerRequest().getRequestInfo()
						.getRequestType() == PlannerRequestType.BOOK) {
			TestLog.info(TN
					+ "[onPlannerResponse] MAXIMUM_SESSIONS REACHED ");
			if (bookCount == 10)
				maximumSessionsReached = true;

		} else {
			TestLog.info(TN
					+ "onPlannerResponse Booking is fail : Test cases fail");
		}

		try {
			plannerRequest.destroy();
			TestLog.info(TN + "onPlannerResponse() is planner request destroyed ");
		} catch (PlannerException e) {
			TestLog.info(TN + "onPlannerResponse() is planner request destroy exception happend ");
			e.printStackTrace();
		}		
	}

	public void onPlannerEvent(PlannerEvent plannerEvent) {

		TestLog.debug(TN + "[onPlannerEvent] Entry  ");
		if (plannerEvent instanceof PlannerUpdateEvent) {

			TestLog.debug(TN + "[onPlannerEvent] getBookingType "
					+ ((PlannerUpdateEvent) plannerEvent).getBookingType());
			TestLog.debug(TN + "[onPlannerEvent]getEventType  "
					+ ((PlannerUpdateEvent) plannerEvent).getEventType());

			updateEvent = (PlannerUpdateEvent) plannerEvent;

			if (updateEvent.getBookingType() == BookingType.CONTENT_DOWNLOAD
					&& updateEvent.getEventType() == PlannerUpdateEvent.PLANNER_UPDATE_EVENT_TYPE_BOOKED) {
				bookCount++;
				TestLog.debug(TN + "[onPlannerEvent] BOOK COUNT:   " + bookCount);
				if (bookCount <= 10) {
					xTVLocator[index++] = updateEvent.getLocator();
					bookingSucess = true;

					// Create planner request
					locIPEvent = PDLLite_001_PerformSearchToListPdlAssets.globalPdlIPEvent[PDLLite_PDLSuite.multiBookingIndices[bookCount]];
					deliveryUri = PDLLite_006_GetMultipleURI.uri.uriList[bookCount];
					eventLocator = locIPEvent.getEventLocator();
					eventDuration = locIPEvent.getEventDuration();
					BookAPdlEvtToDownload(eventLocator, false); // consecutive events to get added at bottom

					TestLog.info(TN + " [init] Sent for PDL Booking");
					stall(PPMContantFields.WAIT_TIME_FOR_PDL_COMPLETE);
				}

			} else if (updateEvent.getBookingType() == BookingType.CONTENT_DOWNLOAD
					&& updateEvent.getEventType() == PlannerUpdateEvent.PLANNER_UPDATE_EVENT_TYPE_CANCELLED) {
				TestLog.debug(TN + "[onPlannerEvent] UDPATE PLANNER_UPDATE_EVENT_TYPE_CANCELLED  ");

			} else if (updateEvent.getBookingType() == BookingType.CONTENT_DOWNLOAD
					&& updateEvent.getEventType() == PlannerUpdateEvent.PLANNER_UPDATE_EVENT_TYPE_UPDATED) {
				TestLog.debug(TN + "[onPlannerEvent] UPDATE PLANNER_UPDATE_EVENT_TYPE_UPDATED");

			}

		} else if (plannerEvent instanceof PlannerRecordEvent) {

			recordEvent = (PlannerRecordEvent) plannerEvent;
			TestLog.debug(TN + "[onPlannerEvent] getNotificationType "
					+ recordEvent.getNotificationType());
			TestLog.debug(TN + "[onPlannerEvent]getRecordReasonCode  "
					+ recordEvent.getRecordReasonCode());

			if (recordEvent.getNotificationType() == PlannerRecordEvent.PLANNER_RECORD_NOTIFICATION_TYPE_RECORD_STARTED) {
				TestLog.debug(TN + "[onPlannerEvent] RECORD PLANNER_RECORD_NOTIFICATION_TYPE_RECORD_STARTED  ");

			} else if (recordEvent.getNotificationType() == PlannerRecordEvent.PLANNER_RECORD_NOTIFICATION_TYPE_RECORD_STOPPED) {
				TestLog.debug(TN + "[onPlannerEvent] RECORD PLANNER_RECORD_NOTIFICATION_TYPE_RECORD_STOPPED  ");

			} else if (recordEvent.getNotificationType() == PlannerRecordEvent.PLANNER_RECORD_NOTIFICATION_TYPE_RECORD_FAILED) {
				TestLog.debug(TN + "[onPlannerEvent] RECORD PLANNER_RECORD_NOTIFICATION_TYPE_RECORD_FAILED  ");

			}

		} else if (plannerEvent instanceof PlannerSessionEvent) {

			sessionEvent = (PlannerSessionEvent) plannerEvent;
			TestLog.debug(TN + "[onPlannerEvent] getSessionStatus "
					+ sessionEvent.getSessionStatus());
			TestLog.debug(TN + "[onPlannerEvent]getSessionType  "
					+ sessionEvent.getSessionType());

			if (sessionEvent.getSessionStatus() == PlannerParam.SessionParam.SessionStatus.SESSION_STATUS_STARTED) {

				TestLog.debug(TN + "[onPlannerEvent] SESSION_STATUS_STARTED  ");
			} else if (sessionEvent.getSessionStatus() == PlannerParam.SessionParam.SessionStatus.SESSION_STATUS_PROGRESS) {

				TestLog.debug(TN + "[onPlannerEvent] SESSION_STATUS_PROGRESS  ");
			} else if (sessionEvent.getSessionStatus() == PlannerParam.SessionParam.SessionStatus.SESSION_STATUS_COMPLETED) {

				TestLog.debug(TN + "[onPlannerEvent] SESSION_STATUS_COMPLETED  ");
			} else if (sessionEvent.getSessionStatus() == PlannerParam.SessionParam.SessionStatus.SESSION_STATUS_DESTROYED) {

				TestLog.debug(TN + "[onPlannerEvent] SESSION_STATUS_DESTROYED  ");
			}

		}
	}
}