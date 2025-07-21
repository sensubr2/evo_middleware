package com.nds.droid.app.testcases.playBack;

import java.util.NoSuchElementException;

import com.nds.droid.app.helper.EventListHelper;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.app.helper.RecordHelper;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.si.event.DVBEventList;
import com.nds.epg.si.event.Event;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.si.event.InvalidEventFilterException;
import com.nds.epg.si.service.DVBService;
import com.nds.epg.si.service.ServiceList;
import com.nds.epg.stream.PlaybackConfig;
import com.nds.epg.stream.StreamException;
import com.nds.epg.stream.StreamListener;
import com.nds.epg.stream.StreamManager;
import com.nds.epg.stream.StreamStateListener;
import com.nds.epg.videoguard.CAMessage;
import com.nds.epg.videoguard.CAStatus;
import com.nds.epg.videoguard.CAStatusListener;
import com.nds.epg.videoguard.VideoGuardManager;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.CancelOption;
import com.nds.epg.xtvsi.RecordListener;
import com.nds.epg.xtvsi.RecordNotificationType;
import com.nds.epg.xtvsi.XTVEvent;
import com.nds.epg.xtvsi.XTVEventLocator;
import com.nds.epg.appbase.Locator;

/* Record an event of service with high parental, play without overriding user restrictions */

public class PlayBackTestCase47 extends TestCase implements RecordListener,
        StreamStateListener, CAStatusListener {

    private RecordHelper recordHelper;
    private DVBService service;
    private XTVEvent xtvEvent;
    private PlaybackConfig playBackConfig;
    private ServiceList serviceList;
    private TestCaseParam tcp;
    private boolean streamStarted = false;
    private boolean recordStarted;
    private boolean isBlocked;
    private int index;
    private int waitForOperationCompleted;
    private EventListHelper eventListHelper = new EventListHelper();
    private boolean isRecordOperationSucess;
    private ServiceSelector serviceSelector = new ServiceSelector();
    private boolean isParentalNotificationRecieved;

    public boolean init(String sequenceId, TestCaseParam param) {


        TestLog.debug("Inside init");
            recordHelper = new RecordHelper();
            tcp = param;
            try {
            TestLog.debug("Deleted all recordings");
                recordHelper.deleteAllRecords();
            int channelNumber = ParameterExtractor.getIntParamValue(tcp,
                    "chanelNumber");
            eventListHelper.setChannel_number(channelNumber);
            serviceList = serviceSelector.getServiceList();
            index = serviceList.findService(ParameterExtractor
                    .getIntParamValue(tcp, "chanelNumber"));
            eventListHelper
                    .setDefault_service_index(index);
            DVBEventList currentEventList = EventListHelper.generateEventList();

            if (currentEventList != null && currentEventList.size() == 0) {
                waitForOperationCompleted = eventListHelper
                        .tuneToChannelWithRecording(true);
                isRecordOperationSucess = true;
                stall(waitForOperationCompleted);
            } else {
                Event eventToBeRecorded = (Event) currentEventList.elementAt(0);
                waitForOperationCompleted = eventListHelper
                        .addEventForRecordings(eventToBeRecorded);
                xtvEvent = eventListHelper.getCurrentRecordedEvent();
                if (null != xtvEvent) {
                    TestLog.debug("XTV Event for booked program ");
                    isRecordOperationSucess = true;
                    stall(waitForOperationCompleted);
                } else {
                    TestLog.debug("Failed to book event");
                }
            }

        } catch (IllegalArgumentException e) {
            TestLog.debug("IllegalArgumentException");
        } catch (InvalidParameterException e) {
            TestLog.debug("Exception Caught:InvalidParameterException "
                    + e.getMessageId());
        } catch (BookingException e) {
            TestLog.debug("Exception Caught:BookingException "
                    + e.getMessageId());
        } catch (NoSuchElementException e) {
            TestLog.debug("Exception Caught:NoSuchElementException "
                    + e.getMessage());
            setResult(FAIL);
        } catch (InvalidEventFilterException e) {
            TestLog.debug("Exception Caught:InvalidEventFilterException "
                    + e.getMessageId());
            setResult(FAIL);
        } catch (Exception e) {
            TestLog.debug("Exception Caught:" + e.getMessage());
            setResult(FAIL);
        }

        return isRecordOperationSucess;

    }

    public void execute() {

        TestLog.debug("Inside execute");
        recordStarted = eventListHelper.isRecordStarted();
        
        
        if (recordStarted) {
            
            if (xtvEvent == null) {
                xtvEvent = eventListHelper.getCurrentRecordedEvent();
            }
            
            recordHelper.cancelXTVEvent(xtvEvent,
                    CancelOption.USER_RECORD_SUSPEND);

            playBackConfig = PlaybackConfig.getPlaybackConfig();

            playBackConfig.setPosition(PlaybackConfig.PLAYBACK_OFFSET_START);

            try {

                StreamManager.getInstance().registerListener(
                        StreamListener.STREAM_STATE_LISTENER, this);
                TestLog.debug("Registered STREAM_STATE_LISTENER");
                VideoGuardManager.getInstance().registerCAStatusListener(this);
                TestLog.debug("Registered CAStatus Listener");

                StreamManager.getInstance().playback(
                        (XTVEventLocator) xtvEvent.getEventLocator(),
                        playBackConfig);
                stall(60000);
            } catch (InvalidParameterException e) {
                TestLog.debug("InvalidParameterException" + e.getMessageId());
                e.printStackTrace();
            } catch (StreamException e) {
                TestLog.debug("StreamException" + e.getMessageId());
                e.printStackTrace();
            } catch (Exception e) {
                TestLog.debug("Geneal Exception" + e.getMessage());
            }
        } else {
            TestLog.debug("Record not started");
        }

    }

    public void recordNotification(EventLocator eventLocator, int type,
            int reason) {

        TestLog.debug("Got record notification");

        if (type == RecordNotificationType.RECORD_STARTED) {
            TestLog.debug("Record Started");
            recordStarted = true;
        }
    }

    public void streamStateChanged(int streamType, int newState) {

        TestLog.debug("Callback for streamstateChanged");
        TestLog.info("StreamType : " + streamType + "and NewState : "
                + newState);

        if ((newState == StreamStateListener.STREAM_STARTED) && !streamStarted) {
            TestLog.debug("STREAM_STARTED");
            streamStarted = true;
            if (isBlocked) {
                TestLog.debug("TestCase Passed:");
                setResult(PASS);
                stall(0);
            }



        }
    }

    public void caStatusChange(CAStatus caStatus, int purchaseStatus,
            Locator eventLocator, int notificationType) {
        TestLog.debug("Got caStatusChange notifcation");
        TestLog.debug("Purchase status : " + purchaseStatus
                + "and Notification type :  " + notificationType);
        TestLog.debug("CA Message number : "
                + caStatus.getCAMessage().getNumber());

        if (streamStarted
                && (caStatus.getCAMessage().getNumber() == CAMessage.PARENTAL_RATING_EXCEEDED)) {
            TestLog.debug("Got CAMessage as PARENTAL_RATING_EXCEEDED");
            isBlocked = true;
            if (streamStarted) {
                TestLog.debug("TestCase Passed:");
                isParentalNotificationRecieved = true;
                waitForOperationCompleted = eventListHelper
                        .performSuceesfulTune();
                stall(waitForOperationCompleted);
            }

        } else {
            TestLog.debug("Got Unexpected callback");
            setResult(FAIL);
        }

    }

    public void unInit() {
        TestLog.debug("Inside uninit");

        if (isParentalNotificationRecieved && eventListHelper.isTuneSucess()) {
            setResult(PASS);
        } else {
            TestLog.debug("Failed to recieve the requried callbacks"
                    + isParentalNotificationRecieved
                    + eventListHelper.isTuneSucess());

            try {
                StreamManager.getInstance().deRegisterListener(
                        StreamListener.STREAM_STATE_LISTENER, this);
            } catch (InvalidParameterException e) {
                TestLog.debug("InvalidParameterException in uninit "
                        + e.getMessageId());
            }
        }

        try {
            StreamManager.getInstance().deRegisterListener(
                    StreamListener.STREAM_STATE_LISTENER, this);
        } catch (InvalidParameterException e) {
            TestLog.debug("InvalidParameterException in uninit "
                    + e.getMessageId());
        }

        try {
            recordHelper.deRegisterRecordListener(this, null);
            eventListHelper.clearRecordings();
            VideoGuardManager.getInstance().deRegisterCAStatusListener(this);
        } catch (InvalidParameterException e) {
            TestLog.debug("InvalidParameterException in uninit "
                    + e.getMessageId());
        }


        try {
            recordHelper.deleteAllRecords();
        } catch (InvalidParameterException e) {
            TestLog.debug("InvalidParameterException in uninit "
                    + e.getMessageId());
        } catch (BookingException e) {
            TestLog.debug("BookingException in uninit " + e.getMessageId());
        }
        eventListHelper.setChannel_number(101);
        eventListHelper.setDefault_service_index(0);
        recordHelper = null;
        service = null;
        xtvEvent = null;
        playBackConfig = null;
        serviceList = null;
        tcp = null;

    }

}
