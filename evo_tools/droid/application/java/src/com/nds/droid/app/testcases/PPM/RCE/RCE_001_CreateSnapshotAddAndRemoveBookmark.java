/*****************************************************************************
 *  
Copyright (c) 2014  : Cisco Video Technologies India Pvt Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in Cisco Video Technologies India Pvt Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 *   Project Name       :    PPM         
 *   Task/Module Name   :    Personal  Planner Management
 *   File Name          :    RCE_001_CreateSnapshotAddAndRemoveBookmark.java            
 *   Author             :    Akshay R                  
 *   Date               :    12 Dec, 2014           
 *****************************************************************************
 */
package com.nds.droid.app.testcases.PPM.RCE;

import java.util.Hashtable;

import com.nds.droid.app.helper.RecordHelper;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.app.helper.TimerListener;
import com.nds.droid.app.helper.TimerManager;
import com.nds.droid.app.testcases.PPM.PPMHelper.PPMContantFields;
import com.nds.droid.app.testcases.PPM.PPMHelper.PPMHelper1;
import com.nds.droid.framework.util.TestLog;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.epg.droid.NativeTestCaseExecutor;
import com.nds.droid.framework.testapp.TestCaseParam;
    
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.ppm.PlannerEvent;
import com.nds.epg.ppm.PlannerEventListener;
import com.nds.epg.ppm.PlannerException;
import com.nds.epg.ppm.PlannerParam;
import com.nds.epg.ppm.PlannerParam.BookingCancellationType;
import com.nds.epg.ppm.PlannerParam.BookingStrategy;
import com.nds.epg.ppm.PlannerParam.BookingType;
import com.nds.epg.ppm.PlannerParam.TargetType;
import com.nds.epg.ppm.PlannerRecordEvent;
import com.nds.epg.ppm.PlannerUpdateEvent;
import com.nds.epg.ppm.PlannerRequest;
import com.nds.epg.ppm.PlannerRequestInfo;
import com.nds.epg.ppm.PlannerRequestListener;
import com.nds.epg.ppm.PlannerRequestParamType;
import com.nds.epg.ppm.PlannerRequestStatus;
import com.nds.epg.ppm.PlannerRequestType;
import com.nds.epg.ppm.PlannerResponseEvent;
import com.nds.epg.si.event.DVBEvent;
import com.nds.epg.si.event.Event;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.si.service.Service;
import com.nds.epg.si.service.ServiceList;
import com.nds.epg.stream.StreamException;
import com.nds.epg.stream.StreamManager;
import com.nds.epg.stream.StreamState;
import com.nds.epg.stream.StreamStateListener;
import com.nds.epg.stream.StreamType;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.XTVEventLocator;
import com.nds.epg.stream.PlaybackConfig;
import com.nds.epg.stream.StreamSpeedListener;
import com.nds.epg.stream.StreamListener;
    
/**
 *  1. Tune to a PPMContantFields.SERVICE_NUMBER_101
 *  2. Book the current event for recording
 *  3. Perform Playback of the content
 *  4. Pause the content
 *  5. Execute RCE-PPM Native Test Cases
 *  6. Terminate
 */
public class RCE_001_CreateSnapshotAddAndRemoveBookmark extends TestCase
        implements PlannerRequestListener, StreamStateListener,
        PlannerEventListener, TimerListener, StreamSpeedListener  {

    /* Timer Usage contants */
    private static final int TIMER_UNUSED = 0;
    private static final int TIMER_USAGE_BOOK_FOR_RECORD = 1;
    private static final int TIMER_USAGE_START_PLAYBACK = 2;

    /* Wait Timer Constants in Milli-Seconds */
    private static final int WAIT_TIME_TO_START_PLAYBACK = (5 * 1000);

    /* Stall Time Constants in Milli-Seconds */
    private static final int PLAYBACK_SPEED_CHANGE_STALL_TIME = (3*1000);   
    private static final int INITIALIZATION_STALL_TIME = (180*1000);

    /* Native Testcase IDs to Execute */
    private static final int NATIVE_TESTCASE_ID_1  = (29001);

    private static final String mainClassName = "RCE_001_CreateSnapshotAddAndRemoveBookmark ";

    private NativeTestCaseExecutor droidTestExecutor;
    private PlaybackConfig playBackConfig;
    private TimerManager timerManager;
    private Event currEvent;
    private XTVEventLocator xtvLocator;
    private PPMHelper1 pPMHelper1;
    private PlannerRequest plannerRequest;
    private Hashtable reqTable;
    private EventLocator dvbEventLocator;
    private int timerUsage = TIMER_UNUSED;
    private Service service;

    /* Test Variables */
    private boolean isPlaybackSuccess = false;
    private boolean isPauseSuccess = false;
    private boolean isTuneSucess = false;
    private boolean bookingSucess = false;
    private boolean recordStarted = false;
    private boolean nativeTestsPassed = false;


    /**
     * <li>Get service list</li> <li>tune to required service from service list</li>
     * <li>wait for notification</li>
     * */
    public boolean init(String sequenceId, TestCaseParam param) {
        ServiceList serList;
        int indexOfService;
        boolean status = false;
        RecordHelper recordHelper = new RecordHelper();
        ServiceSelector serviceSelector = new ServiceSelector();

        TestLog.info(mainClassName + " init() entry");

        /* Class Initializations */
        droidTestExecutor = new NativeTestCaseExecutor();
        timerManager = TimerManager.getInstace();
        try {
            timerManager.registerTimerListener(this);
        } catch (InvalidParameterException e1) {
            TestLog.info(mainClassName
                    + " init() registerTimerListener. Invalid Parameter exception"
                    + e1.getMessage());
        }
        
        /* Delete All existing records */
        try {
            recordHelper.deleteAllRecords();
        } catch (InvalidParameterException e1) {
            TestLog.info(mainClassName
                    + " init() Delete Record Invalid Parameter exception"
                    + e1.getMessage());
        } catch (BookingException e1) {
            TestLog.info(mainClassName
                    + " init() Delete Record Booking exception"
                    + e1.getMessage());
        }

        /* Tune to 101 Channel */
        serList = serviceSelector.getServiceList();
        TestLog.info(mainClassName + " init() service List size "
                + serList.size());
        try {
            indexOfService = serList
                    .findService(PPMContantFields.SERVICE_NUMBER_101);
            service = (Service) serList.elementAt(indexOfService);
            StreamManager.getInstance().registerListener(
                    StreamStateListener.STREAM_STATE_LISTENER, this);
            serviceSelector.tuneToChannelByIndex(indexOfService);
            TestLog.info(mainClassName + " init()  Service name = "
                    + service.getServiceName());
            status = true;
        } catch (Exception e) {
            TestLog.info(mainClassName + " init() Exception");
            PPMHelper1.PrintException(e, mainClassName);
        }

        /* Stall initialization for carrying out: Tune, Record Booking, Playback and Pause operations */
        TestLog.info(mainClassName + " init(). stalling initialization for: " + INITIALIZATION_STALL_TIME + "ms");
        stall(INITIALIZATION_STALL_TIME);
   
        TestLog.info(mainClassName + " init exit");
        return status;
    }

    /**
     * <li>if if playback-pause is success, execute native test-cases </li>
     * */
    public void execute() {
        int retValue;

        TestLog.info(mainClassName + " execute() entry "
                + isTuneSucess);

        if (isPauseSuccess == true) {
            TestLog.info(mainClassName + " execute() Executing native testcase id: "
                    + NATIVE_TESTCASE_ID_1);
            try {
                retValue = droidTestExecutor.executeNativeTestCase(NATIVE_TESTCASE_ID_1);

                if(retValue == PASS) {
                    nativeTestsPassed = true;
                    TestLog.info(mainClassName + " unInit() - NativeTestCase Passed");
                }
                else if (retValue == FAIL) {
                    nativeTestsPassed = false;
                    TestLog.info(mainClassName + " unInit() - NativeTestCase Failed");
                }
                else {
                    nativeTestsPassed = false;
                    TestLog.info(mainClassName + " unInit() Unknown Native return value: " + retValue);
                }
            }
            catch (Exception e) {

                TestLog.logResult(mainClassName + " unInit() General Exception: "+e.getMessage());
                complete(FAIL);
            }
        }
        else {
            TestLog.info(mainClassName + " execute() Playback not paused. Not calling native testcases.");
        }
        
        TestLog.info(mainClassName + " execute exit");
    }

    /**
     * <li>destroy all instance which is used in test case</li> <li>set the
     * result</li> <li>initialize all object which is used in test cases to NULL
     * </li>
     *** */

    public void unInit() {
        TestLog.info(mainClassName + " unInit() Entry");
        TestLog.info(mainClassName + " unInit() isTuneSucess " + isTuneSucess);
        TestLog.info(mainClassName + " unInit() bookingSucess " + bookingSucess);
        TestLog.info(mainClassName + " unInit() recordStarted " + recordStarted);
        TestLog.info(mainClassName + " unInit() isPlaybackSuccess " + isPlaybackSuccess);
        TestLog.info(mainClassName + " unInit() isPauseSuccess " + isPauseSuccess);
        TestLog.info(mainClassName + " unInit() nativeTestsPassed " + nativeTestsPassed);

        boolean status = pPMHelper1.destroyInstances(this);
        timerManager.deRegisterTimerListener(this);

        try {
            StreamManager.getInstance().deRegisterListener(
                    StreamStateListener.STREAM_STATE_LISTENER, this);
            StreamManager.getInstance().deRegisterListener(
                    StreamListener.STREAM_SPEED_LISTENER, this);
            StreamManager.getInstance().getStream().stop();
        } catch (InvalidParameterException e) {
            TestLog.info(mainClassName + " unInit()  InvalidParameterException"
                    + e.getMessageId());
        } catch (StreamException e) {
            TestLog.info(mainClassName + " unInit() StreamException"
                    + e.getMessageId());
        }

        TestLog.info(mainClassName + " unInit() status " + status);
        if (isTuneSucess && recordStarted && bookingSucess && 
            isPlaybackSuccess && isPauseSuccess && nativeTestsPassed) {
            TestLog.info(mainClassName + " unInit() Test case PASS");
            setResult(PASS);
        } else {
            TestLog.info(mainClassName + " unInit() Test case FAIL");
            setResult(FAIL);
        }

        /* Dereference */
        reqTable = null;
        pPMHelper1 = null;
        xtvLocator = null;
        dvbEventLocator = null;
        plannerRequest = null;
        timerManager = null;
        droidTestExecutor = null;
        service = null;
        currEvent = null;
        System.gc();
        TestLog.info(mainClassName + " unInit() Exit");
    }

    /**
     * Call-back method that notifies application with the planner request
     * status.
     * 
     * @param responseEvent
     *            response event object i.e. {@link PlannerResponseEvent}
     * 
     *            On receiving the call-back, application need to get the status
     *            object via {@link PlannerResponseEvent#getRequestStatus()}. <br>
     *            If the request status returned by
     *            {@link PlannerResponseEvent#getRequestStatus()} method is
     *            {@link PlannerRequestStatus#SUCCESS}, it indicate the request
     *            sent previously for the planner operation is completed and the
     *            expected out data is available. <br>
     * @see PlannerResponseEvent
     * 
     * 
     */
    public void onPlannerResponse(PlannerResponseEvent respEvent) {

        TestLog.info(mainClassName
                + " onPlannerResponse() planner response Event "
                + respEvent.getRequestStatus());
        TestLog.info(mainClassName + " notifyPlannerResponse() Event locator: "
                + respEvent.getExtraData().getDestinationLocator());
        TestLog.info(mainClassName
                + " onPlannerResponse() planner request Type "
                + respEvent.getPlannerRequest().getRequestInfo().getRequestType());

        if (respEvent.getRequestStatus() == PlannerRequestStatus.SUCCESS
                && ((respEvent.getPlannerRequest()).getRequestInfo()
                        .getRequestType()) == PlannerRequestType.BOOK) {
            TestLog.info(mainClassName
                    + "onPlannerResponse Booking is sucess :  ");
            bookingSucess = true;
        } 
        else {
            TestLog.info(mainClassName
                    + "onPlannerResponse Booking is fail : Test cases fail");
        }

        boolean isDestroyed = pPMHelper1.destroyPlannerRequest(respEvent
                .getPlannerRequest());
        TestLog.info(mainClassName
                + "onPlannerResponse() is planner request destroyed "
                + isDestroyed);
    }

    /* Notification for a new Planner Event - Update, Record Start etc. */
    public void onPlannerEvent(PlannerEvent plannerEvent) {
        TestLog.info(mainClassName + " onPlannerEvent() Entry ");
        TestLog.info(mainClassName + " onPlannerEvent() Event Locator "
                + plannerEvent.getLocator());

        if (plannerEvent instanceof PlannerUpdateEvent) {
            PlannerUpdateEvent updateEvent = (PlannerUpdateEvent) plannerEvent;
            TestLog.info(mainClassName
                    + " onPlannerEvent() Event update notificaiton: Booking Type: " + updateEvent.getBookingType() + 
                      "Event Type: " + updateEvent.getEventType());
        }
        else {
            /* We are not checking for PlannerRecordEvent because PPM currently does not send  
               this notification. */
            return;
        }

        try {
            if (dvbEventLocator.compareLocator(((XTVEventLocator) plannerEvent
                    .getLocator()).getEventLocator())) {
                TestLog.info(mainClassName
                        + " onPlannerEvent() Same event locator");
                
                /* Assume that record has started as we are not getting RECORD_START notification */
                xtvLocator = (XTVEventLocator) ((XTVEventLocator) plannerEvent.getLocator());
                recordStarted = true;
            } 
            else {
                TestLog.info(mainClassName
                        + " onPlannerEvent() NOT Same event locator");
                return;
            }
        } catch (InvalidLocatorException e1) {
            TestLog.info(mainClassName
                    + " onPlannerEvent() InvalidLocatorException"
                    + e1.getMessage());
            return;
        }

        /* Initiate playback of the content being recorded using timer */
        timerUsage = TIMER_USAGE_START_PLAYBACK;
        TestLog.info(mainClassName + " onPlannerEvent() Timer for Initiating Playback");
        timerManager.setWaitTime(WAIT_TIME_TO_START_PLAYBACK);
    }

    /**
     * Notification whenever there is a change in the stream state. For e.g, a
     * new stream has just been started or stopped. NOTE: The application MUST
     * get a new instance of the stream from the StreamManager upon receiving
     * STREAM_STARTED notification.
     * 
     * STREAM_STARTED notification is sent, when: - LIVE StreamType is started
     * as a result of the successful call to StreamManager.tune - PLAYBACK
     * StreamType is started as a result of the successful call to
     * StreamManager.tune or StreamManager.playback - RB_PLAYBACK StreamType is
     * started as a result of a successful call to StreamManager.tune or
     * Stream.setSpeed
     * 
     * 
     * @param streamType
     *            type of the stream (LIVE or PLAYBACK or RB_PLAYBACK)
     * @see com.nds.epg.stream.StreamType
     * @param newState
     *            the new state of the stream (STARTED or STOPPED or
     *            START_FAILED or PAUSED)
     * 
     */
    public void streamStateChanged(int streamType, int newState) {

        TestLog.info(mainClassName + " streamStateChanged() streamtype "
                + streamType + " newState " + newState);

        /* If Stream-Type is Live, prepare for Record */
        if (streamType == StreamType.LIVE
                && newState == StreamState.STREAM_STATE_STARTED) {

            boolean isFutureEvent = false;
            boolean isSeriesEvent = false;

            isTuneSucess = true;
            pPMHelper1 = PPMHelper1.getInstance(this);
            currEvent = pPMHelper1.getEvent(service, isFutureEvent, isSeriesEvent);

            /* Check Event Boundary and Start Timer for record-booking */
            timerUsage = TIMER_USAGE_BOOK_FOR_RECORD;
            try {
                if (pPMHelper1.checkForBoundaryCondition(currEvent) == -1) {
                    
                    timerManager.setWaitTime(30 * 1000);
                } else {
                    timerManager.setWaitTime(10);
                }
            } catch (InvalidParameterException e) {
                TestLog.info(mainClassName
                        + " streamStateChanged() Exception checkForBoundaryCondition");
            }
        }
        else if (streamType == StreamType.PLAYBACK)
        {
            /* If Stream-Type is Playback, initiate Pause */
            isPlaybackSuccess = true;
            try {
                TestLog.debug(mainClassName + " streamStateChanged() Setting Playback speed to 0 (Pause)");
                StreamManager.getInstance().registerListener(
                        StreamListener.STREAM_SPEED_LISTENER, this);
                StreamManager.getInstance().getStream().setSpeed(0);
                stall(PLAYBACK_SPEED_CHANGE_STALL_TIME);
            }
            catch (StreamException e) {
                TestLog.debug(mainClassName + " streamStateChanged() StreamException " + e.getMessageId());
                setResult(FAIL);
            }   
            catch (InvalidParameterException e) {
                TestLog.debug(mainClassName + " streamStateChanged() InvalidParameterException " + e.getMessageId());
                setResult(FAIL);
            }
        }
        else {
            TestLog.info(mainClassName
                    + " streamStateChanged() Unhandled Stream-Type");
        }
    }

    /* Notification when there is a change is play-speed of the stream */
    public void streamSpeedChanged(int streamType, int newSpeed) {

        TestLog.debug(mainClassName + " streamSpeedChanged() streamtype : " + streamType
                + "and new speed : " + newSpeed);
        try {
            if ((StreamManager.getInstance().getStream().getSpeed() == 0)
                    && isPlaybackSuccess) {
                TestLog.debug(mainClassName + " streamSpeedChanged() Xtv Event has been paused");
                isPauseSuccess = true;
            }
        } catch (StreamException e) {
            TestLog.debug(" streamSpeedChanged() StreamException " + e.getMessageId());
            setResult(FAIL);
        }
    }

    /* Notification when Timer expires */
    public void waitTimeComplete() {
        String dvbEventName;
        PlannerRequestInfo plannerRequestInfo;

        TestLog.info(mainClassName + " waitTimeComplete() entry ");

        /* If the timer was set for record, prepare and send PPM record request. */
        if (timerUsage == TIMER_USAGE_BOOK_FOR_RECORD) {
            dvbEventName = currEvent.getEventName();
            TestLog.info(mainClassName + " waitTimeComplete. dvbEventName: " + dvbEventName);
            dvbEventLocator = currEvent.getEventLocator();

            TestLog.info(mainClassName + " Preparing PPM request for record");
            reqTable = new Hashtable();
            if (dvbEventLocator != null)
                // set the Locator
                reqTable.put(new Integer(
                        PlannerRequestParamType.DVB_EVENT_INFORMATION),
                        (DVBEvent) currEvent);

            reqTable.put(new Integer(PlannerRequestParamType.LOCATOR),
                    dvbEventLocator);
            // set the target type
            reqTable.put(new Integer(PlannerRequestParamType.TARGET_TYPE),
                    new Integer(PlannerParam.TargetType.LOCAL_PVR));

            reqTable.put(new Integer(PlannerRequestParamType.BOOKING_STRATEGY),
                    new Integer(BookingStrategy.SCHEDULE));

            // set the booking type
            reqTable.put(new Integer(PlannerRequestParamType.BOOKING_TYPE),
                    new Integer(BookingType.RECORD));

            // get planner request info from helper class
            plannerRequestInfo = pPMHelper1.getPlannerRequestInfo(
                    PlannerRequestType.BOOK, reqTable);

            // get planner request from helper class
            plannerRequest = pPMHelper1.getPlannerRequestInstance(this,
                    plannerRequestInfo);

            try {
                // send planner request
                plannerRequest.send();
                TestLog.info(mainClassName + " waitTimeComplete() Sent planner request. Wait for event to book");
                stall(PPMContantFields.WAIT_TIME_FOR_EVENT_BOOK);
            } catch (PlannerException e) {
                TestLog.info(mainClassName
                        + " waitTimeComplete() PlannerException while sending request  "
                        + e.getMessageId());
            }
        }
        else if (timerUsage == TIMER_USAGE_START_PLAYBACK) {
            /* Start playback */
            TestLog.info(mainClassName
                    + " waitTimeComplete() Starting Playback ");
            playBackConfig = PlaybackConfig.getPlaybackConfig();
            playBackConfig.setPosition(PlaybackConfig.PLAYBACK_OFFSET_START);
            try {
                StreamManager.getInstance().playback(
                         xtvLocator,
                        playBackConfig);
                stall(PPMContantFields.WAIT_TIME_FOR_TUNE);
            } catch (InvalidParameterException e) {
                TestLog.debug(" waitTimeComplete() InvalidParameterException" + e.getMessageId());
                e.printStackTrace();
                setResult(FAIL);
            } catch (StreamException e) {
                TestLog.debug(" waitTimeComplete() StreamException" + e.getMessageId());
                e.printStackTrace();
                setResult(FAIL);
            } catch (Exception e) {
                TestLog.debug(" waitTimeComplete() Geneal Exception" + e.getMessage());
                setResult(FAIL);
            }
        }
        else {
            TestLog.info(mainClassName + " waitTimeComplete() Invalid Timer usage: " + timerUsage);
        }
        TestLog.info(mainClassName + " waitTimeComplete() exit ");
    }
}


