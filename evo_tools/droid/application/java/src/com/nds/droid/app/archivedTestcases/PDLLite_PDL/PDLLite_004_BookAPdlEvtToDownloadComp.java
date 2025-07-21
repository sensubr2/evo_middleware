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
 * 	 File Name			:	 PDLLite_004_BookAPdlEvtToDownloadComp.java            
 * 	 Author				:	 Basawaraj B                  
 * 	 Date				:	 Feb 25, 2015           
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

/**
 * Title: Test to Book one PDL asset to download complete(using valid delivery uri) 
 *		
 * validation: 1) asset booking should be success 
 * 2) session start should be posted/success 
 * 3) session inprogress should be posted/success  
 * 4) session complete should be posted/success 
 *
 */

public class PDLLite_004_BookAPdlEvtToDownloadComp extends TestCase implements
		PlannerRequestListener, PlannerEventListener {

	private String TN = "PDLLite_004_BookAPdlEvtToDownloadComp, ";	

	private PlannerRecordEvent recordEvent;
	private PlannerSessionEvent sessionEvent;
	private PlannerUpdateEvent updateEvent;
	private PlannerDownloadSessionConfig sesConfig;
	private PlannerRequest plannerRequest = null;
	private PlannerRequestInfo plannerRequestInfo = null;
	private Hashtable reqTable = null;
	private PlannerManager plannerManager = null;
	
	private EventLocator eventLocator;
	private int eventDuration;
	private boolean deliveryUriAvailable;
	private String deliveryUri;
	private boolean initFlag = false;
	private boolean pvrModeReady = false;
	private IPEvent locIPEvent;

	private boolean bookingSucess = false;
	private boolean sessionStarted;
	private boolean sessionProgress;
	private boolean sessionCompleted;
	
	
	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info(TN + "init start");
		
		locIPEvent = PDLLite_001_PerformSearchToListPdlAssets.globalPdlIPEvent[4];// has free asset, assuming HE is fixed
		deliveryUriAvailable = PDLLite_003_ReqDeliveryUrlForAnOffer.globalDeliveryUriAvailable;
		deliveryUri = PDLLite_003_ReqDeliveryUrlForAnOffer.globalDeliveryUri;
		eventLocator = locIPEvent.getEventLocator();
		eventDuration = locIPEvent.getEventDuration();
		pvrModeReady = PDLLite_PDLSuite.pdlliteSetupReady;
		
		
		TestLog.debug(TN + "init deliveryUriAvailable: " + deliveryUriAvailable);
		TestLog.debug(TN + "init deliveryUri: " + deliveryUri);
		TestLog.debug(TN + "init eventLocator: " + eventLocator);
		TestLog.debug(TN + "init eventDuration: " + (eventDuration/(60 * 1000)) + " mins");
		TestLog.info(TN + "init pvrModeReady: " + pvrModeReady);
		
		if((deliveryUriAvailable == true) && (deliveryUri != null) && (pvrModeReady == true)){
			
			BookAPdlEvtToDownload();			
			
			initFlag = true;
		}	
		
		TestLog.info(TN + "init end");
		return initFlag;
	}

	public void execute() {
		TestLog.info(TN + "execute start");

		if(plannerManager != null){
			plannerManager.removePlannerEventListener(PlannerManager.PLANNER_EVENT_NOTIFY_ALL_MASK, this);
		}
		reqTable = null;
		plannerRequest = null;
		plannerRequestInfo = null;
		
		TestLog.info(TN + "execute bookingSucess " + bookingSucess);
		TestLog.info(TN + "execute sessionStarted "
				+ sessionStarted);
		TestLog.info(TN + "execute sessionProgress "
				+ sessionProgress);
		TestLog.info(TN + "execute sessionCompleted "
				+ sessionCompleted);

		if (bookingSucess && sessionStarted && sessionProgress
				&& sessionCompleted) {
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

	
		TestLog.info(TN + "unInit end");
	}


	public void BookAPdlEvtToDownload() {
		plannerManager = PlannerManager.getInstance();
		plannerManager.addPlannerEventListener(
				PlannerManager.PLANNER_EVENT_NOTIFY_ALL_MASK, this);

		TestLog.debug(TN + "BookAPdlEvtToDownload start");

		// Create Session Config Info
		sesConfig = (PlannerDownloadSessionConfig) PlannerSessionConfig
				.getPlannerSessionConfig(PlannerParam.SessionParam.SessionType.DOWNLOAD);
		
		sesConfig
				.setSessionStartType(PlannerParam.SessionParam.SessionStartType.IMMEDIATE);
		sesConfig
				.setSessionQueueOption(PlannerParam.SessionParam.SessionQueueOption.ADD_TO_TOP);
		
		sesConfig
				.setSessionConfigInfo(PlannerParam.SessionParam.SessionConfigInfo.RESERVE_DISK_ON_START_FLAG);		
			
		reqTable = new Hashtable();

		reqTable.put(new Integer(PlannerRequestParamType.LOCATOR),
				eventLocator);
		
		try {
			locIPEvent.setEventURL(deliveryUri);
			TestLog
			.debug(TN
					+ "BookAPdlEvtToDownload globalPdlIPEvent[1].getEventURL : " + 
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
			TestLog.debug(TN
					+ "PlannerException for plannerRequest.send, e.getMessage:"
					+ e.getMessage());
			e.printStackTrace();
		}
		
		TestLog.debug(TN + " BookForDownload end");
	}

	public void onPlannerResponse(PlannerResponseEvent responseEvent) {
		TestLog.debug(TN + "onPlannerResponse start");
		TestLog.info(TN + " [onPlannerResponse] getRequestStatus "
				+ responseEvent.getRequestStatus());

		TestLog.info(TN
				+ " [onPlannerResponse]getRequestType "
				+ responseEvent.getPlannerRequest().getRequestInfo()
						.getRequestType());

		if (responseEvent.getRequestStatus() == PlannerRequestStatus.SUCCESS
				&& responseEvent.getPlannerRequest().getRequestInfo()
						.getRequestType() == PlannerRequestType.BOOK) {
			TestLog.info(TN + "[onPlannerResponse] Booking SUCCESS :  ");
			bookingSucess = true;
		} else if (responseEvent.getRequestStatus() == PlannerRequestStatus.FAILED
				&& responseEvent.getPlannerRequest().getRequestInfo()
						.getRequestType() == PlannerRequestType.BOOK) {
			TestLog.info(TN + "[onPlannerResponse] Booking FAIL :  ");
		}
		TestLog.debug(TN + "onPlannerResponse end");
	}

	public void onPlannerEvent(PlannerEvent plannerEvent) {

		TestLog.info(TN + "[onPlannerEvent] start");
		if (plannerEvent instanceof PlannerUpdateEvent) {
			TestLog.info(TN + "onPlannerEvent-PlannerUpdateEvent start");
			
			TestLog.info(TN + "[onPlannerEvent] getBookingType "
					+ ((PlannerUpdateEvent) plannerEvent).getBookingType());
			TestLog.info(TN + "[onPlannerEvent]getEventType  "
					+ ((PlannerUpdateEvent) plannerEvent).getEventType());

			updateEvent = (PlannerUpdateEvent) plannerEvent;

			if (updateEvent.getBookingType() == BookingType.CONTENT_DOWNLOAD
					&& updateEvent.getEventType() == PlannerUpdateEvent.PLANNER_UPDATE_EVENT_TYPE_BOOKED) {
				TestLog.info(TN + "[onPlannerEvent] UPDATE PLANNER_UPDATE_EVENT_TYPE_BOOKED  ");				
				updateEvent.getLocator();
				
			} else if (updateEvent.getBookingType() == BookingType.CONTENT_DOWNLOAD
					&& updateEvent.getEventType() == PlannerUpdateEvent.PLANNER_UPDATE_EVENT_TYPE_CANCELLED) {
				TestLog.info(TN + "[onPlannerEvent] UDPATE PLANNER_UPDATE_EVENT_TYPE_CANCELLED  ");

			} else if (updateEvent.getBookingType() == BookingType.CONTENT_DOWNLOAD
					&& updateEvent.getEventType() == PlannerUpdateEvent.PLANNER_UPDATE_EVENT_TYPE_UPDATED) {
				TestLog.info(TN + "[onPlannerEvent] UPDATE PLANNER_UPDATE_EVENT_TYPE_UPDATED");

			}
			TestLog.info(TN + "onPlannerEvent-PlannerUpdateEvent end");
		} else if (plannerEvent instanceof PlannerRecordEvent) {
			TestLog.info(TN + "onPlannerEvent-PlannerRecordEvent start");
			recordEvent = (PlannerRecordEvent) plannerEvent;
			TestLog.info(TN + "[onPlannerEvent] getNotificationType "
					+ recordEvent.getNotificationType());
			TestLog.info(TN + "[onPlannerEvent]getRecordReasonCode  "
					+ recordEvent.getRecordReasonCode());

			if (recordEvent.getNotificationType() == PlannerRecordEvent.PLANNER_RECORD_NOTIFICATION_TYPE_RECORD_STARTED) {
				TestLog.info(TN + "[onPlannerEvent] RECORD PLANNER_RECORD_NOTIFICATION_TYPE_RECORD_STARTED  ");

			} else if (recordEvent.getNotificationType() == PlannerRecordEvent.PLANNER_RECORD_NOTIFICATION_TYPE_RECORD_STOPPED) {
				TestLog.info(TN + "[onPlannerEvent] RECORD PLANNER_RECORD_NOTIFICATION_TYPE_RECORD_STOPPED  ");

			} else if (recordEvent.getNotificationType() == PlannerRecordEvent.PLANNER_RECORD_NOTIFICATION_TYPE_RECORD_FAILED) {
				TestLog.info(TN + "[onPlannerEvent] RECORD PLANNER_RECORD_NOTIFICATION_TYPE_RECORD_FAILED  ");

			}
			TestLog.info(TN + "onPlannerEvent-PlannerRecordEvent end");

		} else if (plannerEvent instanceof PlannerSessionEvent) {
			TestLog.info(TN + "onPlannerEvent-PlannerSessionEvent start");
			sessionEvent = (PlannerSessionEvent) plannerEvent;
			TestLog.info(TN + "[onPlannerEvent] getSessionStatus "
					+ sessionEvent.getSessionStatus());
			TestLog.info(TN + "[onPlannerEvent] getSessionLastError  "
					+ sessionEvent.getSessionLastError());
			TestLog.info(TN + "[onPlannerEvent]getSessionType  "
					+ sessionEvent.getSessionType());
			
			if (sessionEvent.getSessionStatus() == PlannerParam.SessionParam.SessionStatus.SESSION_STATUS_STARTED) {

				TestLog.info(TN + "[onPlannerEvent] SESSION_STATUS_STARTED  ");
				sessionStarted = true;
			} else if (sessionEvent.getSessionStatus() == PlannerParam.SessionParam.SessionStatus.SESSION_STATUS_PROGRESS) {

				TestLog.info(TN + "[onPlannerEvent] SESSION_STATUS_PROGRESS  ");
				sessionProgress = true;				
				stall(PDLLite_PDLSuite.WAIT_TIME_90_SEC);
			} else if (sessionEvent.getSessionStatus() == PlannerParam.SessionParam.SessionStatus.SESSION_STATUS_COMPLETED) {

				TestLog.info(TN + "[onPlannerEvent] SESSION_STATUS_COMPLETED  ");
				sessionCompleted = true;
				stall(PDLLite_PDLSuite.WAIT_TIME_3_SEC);
			} else if (sessionEvent.getSessionStatus() == PlannerParam.SessionParam.SessionStatus.SESSION_STATUS_DESTROYED) {

				TestLog.info(TN + "[onPlannerEvent] SESSION_STATUS_DESTROYED  ");
			} else if (sessionEvent.getSessionStatus() == PlannerParam.SessionParam.SessionStatus.SESSION_STATUS_ERROR_OCCURED) {

				TestLog.info(TN + "[onPlannerEvent] SESSION_STATUS_ERROR_OCCURED  ");
			}
			TestLog.info(TN + "onPlannerEvent-PlannerSessionEvent end");
		}
		TestLog.info(TN + "[onPlannerEvent] end");
	}
}