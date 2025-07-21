/**
 * **************************************************************************
 * <p/>
 * Copyright (c) 2013  : Cisco Video Technologies India Pvt Ltd.
 * <p/>
 * P R O P R I E T A R Y        C O N F I D E N T I A L
 * <p/>
 * The copyright of this document is vested in Cisco Video Technologies India Pvt Ltd. without
 * whose prior written permission its contents must not be published,adapted
 * or reproduced in any form or disclosed or issued to any third party.
 * ****************************************************************************
 * <p/>
 * Project Name   	:	 PDLLite
 * Task/Module Name 	:	 PDL
 * File Name			:	 PDL_BookPauseResumedownld.java
 * Author				:	 Basawaraj B
 * Date				:	 Feb 25, 2015
 * ***************************************************************************
 */
package com.nds.droid.app.testcases.PVR_PDL;

import java.util.Hashtable;


import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.ppm.*;
import com.nds.epg.ppm.PlannerParam.BookingType;

import com.nds.epg.xtvsi.IPEvent;
import com.nds.epg.xtvsi.XTVEventLocator;

/**
 * Title: Test to Book one PDL asset to download, Pause download and Resume Download
 * <p/>
 * validation: 1) asset booking should be success
 * 2) session start should be posted/success
 * 3) session in progress should be posted/success
 * 4) session complete should be posted/success
 */

public class PDL_BookPauseResumedownld extends TestCase implements
        PlannerRequestListener, PlannerEventListener {

    private PlannerDownloadSessionConfig sesConfig;

    private PlannerManager plannerManager = null;
    private boolean deliveryUriAvailable;
    private String deliveryUri;
    private boolean pvrModeReady = false;
    private IPEvent locIPEvent;

    public static boolean bookingSucess = false;
    private boolean sessionStarted;
    private boolean sessionProgress;
    private boolean sessionCompleted;
    XTVEventLocator locator;
    private boolean paused;
    private boolean resume;

    public boolean init(String sequenceId, TestCaseParam param) {
        log("init start");
        boolean initFlag = false;
        locIPEvent = PDL_PerformSearchToListPdlAssets.globalPdlIPEvent[2];// First asset is not downloadable. Booking second asset(Aladin)
        deliveryUriAvailable = PDL_ReqDeliveryUrlForAnOffer.globalDeliveryUriAvailable;
        deliveryUri = PDL_ReqDeliveryUrlForAnOffer.globalDeliveryUri;

        pvrModeReady = PVR_PDLSuite.pdlliteSetupReady;


        log("init Event to be booked : " + locIPEvent.getEventName());
        log("init deliveryUriAvailable: " + deliveryUriAvailable);
        log("init deliveryUri: " + deliveryUri);
        log("init pvrModeReady: " + pvrModeReady);

        if ((deliveryUriAvailable == true) && (deliveryUri != null)) {

            BookAPdlEvtToDownload();
            initFlag = true;
        }

        log("init end");
        return initFlag;
    }

    public void execute() {
        log("execute start");

        if (plannerManager != null) {
            plannerManager.removePlannerEventListener(PlannerManager.PLANNER_EVENT_NOTIFY_ALL_MASK, this);
        }
        log("execute bookingSucess " + bookingSucess);
        log("execute sessionStarted "
                + sessionStarted);
        log("execute sessionProgress "
                + sessionProgress);
        log("execute sessionCompleted "
                + sessionCompleted);

        if (bookingSucess && sessionStarted && sessionProgress
                && sessionCompleted && paused && resume) {
            log("execute Test case PASS");
            setResult(PASS);
        } else {
            log("execute Test case FAIL");
            setResult(FAIL);
        }

        log("execute end");
    }

    public void unInit() {
        log("unInit start");


        log("unInit end");
    }


    public void BookAPdlEvtToDownload() {
        plannerManager = PlannerManager.getInstance();
        plannerManager.addPlannerEventListener(
                PlannerManager.PLANNER_EVENT_NOTIFY_ALL_MASK, this);

        log("BookAPdlEvtToDownload start");

        // Create Session Config Info
        sesConfig = (PlannerDownloadSessionConfig) PlannerSessionConfig
                .getPlannerSessionConfig(PlannerParam.SessionParam.SessionType.DOWNLOAD);

        sesConfig
                .setSessionStartType(PlannerParam.SessionParam.SessionStartType.IMMEDIATE);
        sesConfig
                .setSessionQueueOption(PlannerParam.SessionParam.SessionQueueOption.ADD_TO_TOP);

        sesConfig
                .setSessionConfigInfo(PlannerParam.SessionParam.SessionConfigInfo.RESERVE_DISK_ON_START_FLAG);

        Hashtable reqTable = new Hashtable();

        reqTable.put(new Integer(PlannerRequestParamType.LOCATOR),
                locIPEvent.getEventLocator());

        try {
            locIPEvent.setEventURL(deliveryUri);
            log("BookAPdlEvtToDownload globalPdlIPEvent[1].getEventURL : " +
                    locIPEvent.getEventURL());
        } catch (InvalidParameterException e1) {
            log("InvalidParameterException for setEventURL, e.getMessage:"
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
        log(" BookForDownload plannerManager.createPlannerRequestInfo called");
        PlannerRequestInfo plannerRequestInfo = plannerManager
                .createPlannerRequestInfo(PlannerRequestType.BOOK);
        log(" BookForDownload plannerManager.setRequestParams called");
        plannerRequestInfo.setRequestParams(reqTable);
        log(" BookForDownload plannerManager.setRequestParams after called");

        try {
            log(" BookForDownload plannerManager.createPlannerRequest called");
            PlannerRequest plannerRequest = plannerManager
                    .createPlannerRequest(plannerRequestInfo);

            plannerRequest.registerPlannerRequestListener(this);


            log(" BookForDownload plannerRequest.send called");
            plannerRequest.send();
            stall(PVR_PDLSuite.WAIT_TIME_90_SEC);
        } catch (PlannerException e) {
            log("PlannerException for plannerRequest.send, e.getMessage:"
                    + e.getMessage());
            e.printStackTrace();
        }

        log(" BookForDownload end");
    }

    public void onPlannerResponse(PlannerResponseEvent responseEvent) {
        log("onPlannerResponse start");
        log(" [onPlannerResponse] getRequestStatus "
                + responseEvent.getRequestStatus());

        log(" [onPlannerResponse]getRequestType "
                + responseEvent.getPlannerRequest().getRequestInfo()
                .getRequestType());

        if (responseEvent.getRequestStatus() == PlannerRequestStatus.SUCCESS) {
            if (responseEvent.getPlannerRequest().getRequestInfo()
                    .getRequestType() == PlannerRequestType.BOOK) {
                log("[onPlannerResponse] Booking SUCCESS :  ");

                bookingSucess = true;
                pauseDownload(responseEvent);
            } else if (responseEvent.getPlannerRequest().getRequestInfo()
                    .getRequestType() == PlannerRequestType.SESSION_CONTROL) {

                log(" onPlannerResponse :: paused ? " + paused);
                if (!paused) {
                    log(" Pause Success ");
                    paused = true;
                    resumeDownload(responseEvent);
                } else {
                    resume = true;
                    log(" Resume Sucess");
                }
            }
        } else if (responseEvent.getRequestStatus() == PlannerRequestStatus.FAILED) {
            if (responseEvent.getPlannerRequest().getRequestInfo().getRequestType() == PlannerRequestType.BOOK) {
                log("[onPlannerResponse] Booking FAIL :  ");
            } else {

                log("Pause failed");
            }
        }
        log("onPlannerResponse end");
    }

    public void onPlannerEvent(PlannerEvent plannerEvent) {

        log("[onPlannerEvent] start");
        if (plannerEvent instanceof PlannerUpdateEvent) {
            log("onPlannerEvent-PlannerUpdateEvent start");

            log("[onPlannerEvent] getBookingType "
                    + ((PlannerUpdateEvent) plannerEvent).getBookingType());
            log("[onPlannerEvent]getEventType  "
                    + ((PlannerUpdateEvent) plannerEvent).getEventType());

            PlannerUpdateEvent updateEvent = (PlannerUpdateEvent) plannerEvent;

            if (updateEvent.getBookingType() == BookingType.CONTENT_DOWNLOAD
                    && updateEvent.getEventType() == PlannerUpdateEvent.PLANNER_UPDATE_EVENT_TYPE_BOOKED) {
                log("[onPlannerEvent] UPDATE PLANNER_UPDATE_EVENT_TYPE_BOOKED  ");

            } else if (updateEvent.getBookingType() == BookingType.CONTENT_DOWNLOAD
                    && updateEvent.getEventType() == PlannerUpdateEvent.PLANNER_UPDATE_EVENT_TYPE_CANCELLED) {
                log("[onPlannerEvent] UDPATE PLANNER_UPDATE_EVENT_TYPE_CANCELLED  ");

            } else if (updateEvent.getBookingType() == BookingType.CONTENT_DOWNLOAD
                    && updateEvent.getEventType() == PlannerUpdateEvent.PLANNER_UPDATE_EVENT_TYPE_UPDATED) {
                log("[onPlannerEvent] UPDATE PLANNER_UPDATE_EVENT_TYPE_UPDATED");

            }
            log("onPlannerEvent-PlannerUpdateEvent end");
        } else if (plannerEvent instanceof PlannerRecordEvent) {
            log("onPlannerEvent-PlannerRecordEvent start");
            PlannerRecordEvent recordEvent = (PlannerRecordEvent) plannerEvent;
            log("[onPlannerEvent] getNotificationType "
                    + recordEvent.getNotificationType());
            log("[onPlannerEvent]getRecordReasonCode  "
                    + recordEvent.getRecordReasonCode());

            if (recordEvent.getNotificationType() == PlannerRecordEvent.PLANNER_RECORD_NOTIFICATION_TYPE_RECORD_STARTED) {
                log("[onPlannerEvent] RECORD PLANNER_RECORD_NOTIFICATION_TYPE_RECORD_STARTED  ");

            } else if (recordEvent.getNotificationType() == PlannerRecordEvent.PLANNER_RECORD_NOTIFICATION_TYPE_RECORD_STOPPED) {
                log("[onPlannerEvent] RECORD PLANNER_RECORD_NOTIFICATION_TYPE_RECORD_STOPPED  ");

            } else if (recordEvent.getNotificationType() == PlannerRecordEvent.PLANNER_RECORD_NOTIFICATION_TYPE_RECORD_FAILED) {
                log("[onPlannerEvent] RECORD PLANNER_RECORD_NOTIFICATION_TYPE_RECORD_FAILED  ");

            }
            log("onPlannerEvent-PlannerRecordEvent end");

        } else if (plannerEvent instanceof PlannerSessionEvent) {
            log("onPlannerEvent-PlannerSessionEvent start");
            PlannerSessionEvent sessionEvent = (PlannerSessionEvent) plannerEvent;
            log("[onPlannerEvent] getSessionStatus "
                    + sessionEvent.getSessionStatus());
            log("[onPlannerEvent] getSessionLastError  "
                    + sessionEvent.getSessionLastError());
            log("[onPlannerEvent]getSessionType  "
                    + sessionEvent.getSessionType());

            if (sessionEvent.getSessionStatus() == PlannerParam.SessionParam.SessionStatus.SESSION_STATUS_STARTED) {

                log("[onPlannerEvent] SESSION_STATUS_STARTED  ");
                sessionStarted = true;
            } else if (sessionEvent.getSessionStatus() == PlannerParam.SessionParam.SessionStatus.SESSION_STATUS_PROGRESS) {

                log("[onPlannerEvent] SESSION_STATUS_PROGRESS  ");
                sessionProgress = true;
                stall(PVR_PDLSuite.WAIT_TIME_90_SEC);
            } else if (sessionEvent.getSessionStatus() == PlannerParam.SessionParam.SessionStatus.SESSION_STATUS_COMPLETED) {

                log("[onPlannerEvent] SESSION_STATUS_COMPLETED  ");
                sessionCompleted = true;
                stall(PVR_PDLSuite.WAIT_TIME_3_SEC);
            } else if (sessionEvent.getSessionStatus() == PlannerParam.SessionParam.SessionStatus.SESSION_STATUS_DESTROYED) {

                log(" [onPlannerEvent] SESSION_STATUS_DESTROYED  ");
            } else if (sessionEvent.getSessionStatus() == PlannerParam.SessionParam.SessionStatus.SESSION_STATUS_ERROR_OCCURED) {

                log(" [onPlannerEvent] SESSION_STATUS_ERROR_OCCURED  ");
            }
            log("onPlannerEvent-PlannerSessionEvent end");
        }
        log("[onPlannerEvent] end");
    }


    private void pauseDownload(PlannerResponseEvent responseEvent) {

        PlannerSessionControlData plannerSessionControlData = PlannerSessionControlData
                .getPlannerSessionControlData();
        plannerSessionControlData
                .setOperationType(PlannerParam.SessionParam.SessionOperationType.SUSPEND);
        plannerSessionControlData
                .setSuspendReason(PlannerParam.SessionParam.SessionSuspendReason.STOPPED_BY_USER);

        Hashtable reqTable = new Hashtable();
        reqTable.put(new Integer(PlannerRequestParamType.LOCATOR),
                (XTVEventLocator) responseEvent.getExtraData().getValue(PlannerResponseExtraData.DESTINATION_LOCATOR));
        reqTable.put(
                new Integer(PlannerRequestParamType.SESSION_CONTROL_DATA),
                plannerSessionControlData);

        PlannerRequestInfo plannerRequestInfo = plannerManager
                .createPlannerRequestInfo(PlannerRequestType.SESSION_CONTROL);
        plannerRequestInfo.setRequestParams(reqTable);

        log(" pauseDownload called");
        try {
            PlannerRequest req = plannerManager.createPlannerRequest(plannerRequestInfo);
            req.registerPlannerRequestListener(this);
            req.send();
        } catch (PlannerException e) {
            log(" pauseDownload PlannerException " + e.getMessageId());

        }
        locator = (XTVEventLocator) responseEvent.getExtraData().getValue(PlannerResponseExtraData.DESTINATION_LOCATOR);
        stall(2 * 60 * 1000);
    }

    private void resumeDownload(PlannerResponseEvent responseEvent) {

        log("resumeDownload called");
        PlannerSessionControlData plannerSessionControlData = PlannerSessionControlData
                .getPlannerSessionControlData();
        log(" resume :: planner session data created");
        plannerSessionControlData
                .setOperationType(PlannerParam.SessionParam.SessionOperationType.RESUME);
        plannerSessionControlData
                .setStartOption(PlannerParam.SessionParam.SessionStartOption.START_NOW);
        log(" resume :: planne Session data put ");
        Hashtable reqTable = new Hashtable();

        log(" resume " + responseEvent);
        log(" resume :: hashtable craeted " + (responseEvent instanceof PlannerResponseEvent));
        log(" resume :: extra data " + responseEvent.getExtraData().getValue(PlannerResponseExtraData.DESTINATION_LOCATOR));
        log(" resume :: locator " + locator);
        reqTable.put(new Integer(PlannerRequestParamType.LOCATOR),
                locator);
        log(" resume :: locator added");
        reqTable.put(
                new Integer(PlannerRequestParamType.SESSION_CONTROL_DATA),
                plannerSessionControlData);

        log(" Resume :: creating Request ");
        PlannerRequestInfo plannerRequestInfo = plannerManager
                .createPlannerRequestInfo(PlannerRequestType.SESSION_CONTROL);
        plannerRequestInfo.setRequestParams(reqTable);

        log("resumeDownload request sent");
        try {
            PlannerRequest req = plannerManager.createPlannerRequest(plannerRequestInfo);
            req.registerPlannerRequestListener(this);
            req.send();
        } catch (PlannerException e) {
            log(" resumeDownload PlannerException " + e.getMessageId());

        }
        log(" resume end");
    }

    private void log(String msg) {

        TestLog.info(" PDLLite_Booke :: " + msg);
    }
}