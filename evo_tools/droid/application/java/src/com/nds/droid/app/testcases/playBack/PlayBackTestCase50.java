package com.nds.droid.app.testcases.playBack;

import java.util.NoSuchElementException;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.app.helper.RecordHelper;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.EPGTime;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.servicequery.CompositeServiceFilter;
import com.nds.epg.servicequery.EPGServiceList;
import com.nds.epg.servicequery.EPGServiceListFilter;
import com.nds.epg.servicequery.ServiceListFactory;
import com.nds.epg.si.event.DVBEventFilter;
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
import com.nds.epg.system.persistentstore.PersistentStoreException;
import com.nds.epg.system.persistentstore.PersistentStoreManager;
import com.nds.epg.videoguard.CAMessage;
import com.nds.epg.videoguard.CAStatus;
import com.nds.epg.videoguard.CAStatusListener;
import com.nds.epg.videoguard.UserRestrictions;
import com.nds.epg.videoguard.VideoGuardManager;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.BookingType;
import com.nds.epg.xtvsi.CancelOption;
import com.nds.epg.xtvsi.RecordListener;
import com.nds.epg.xtvsi.RecordNotificationType;
import com.nds.epg.xtvsi.XTVEvent;
import com.nds.epg.xtvsi.XTVEventLocator;
import com.nds.epg.xtvsi.XTVManager;
import com.nds.epg.appbase.Locator;

/* Record an event of blocked service,play overriding user restrictions */

public class PlayBackTestCase50 extends TestCase implements RecordListener,
        StreamStateListener, CAStatusListener {

    private RecordHelper recordHelper;
    private DVBService service;
    private XTVEvent xtvEvent;
    private PlaybackConfig playBackConfig;
    private ServiceList serviceList;
    private TestCaseParam tcp;
    private boolean overRidden = false;
    private boolean streamStarted = false;
    private EPGServiceListFilter epgServiceListFilter;
    private CompositeServiceFilter compositeServiceFilter;
    private EPGServiceList epgServiceList;
    private boolean recordStarted;
    private PersistentStoreManager persistentStoreManager;
    private boolean removeAll;
    private boolean isAdded;
    private boolean isBlocked;
    private int index;

    public boolean init(String sequenceId, TestCaseParam param) {

        boolean retValue = false;

        try {
            tcp = param;

            epgServiceListFilter = (EPGServiceListFilter) EPGServiceListFilter
                    .getEPGServiceListFilter();
            epgServiceListFilter
                    .setListType(EPGServiceListFilter.LIST_TYPE_AUTO);
            epgServiceListFilter.setBlock(EPGServiceListFilter.BLOCK);
            compositeServiceFilter = CompositeServiceFilter
                    .getCompositeServiceFilter();
            isAdded = compositeServiceFilter.add(epgServiceListFilter);
            if (!isAdded) {
                TestLog
                        .debug("epgserviceservicefilter not added to composite filter");
                return false;
            }
            epgServiceList = ServiceListFactory.getInstance()
                    .getEPGServiceList(compositeServiceFilter);

            persistentStoreManager = PersistentStoreManager.getInstance();

            removeAll = epgServiceList.removeAll();

            if (removeAll) {
                TestLog.debug("Removed all blocked channel");

                TestLog.debug("commit");
                persistentStoreManager
                        .commit(EPGServiceList.LIST_CATEGORY_BLOCK);

            } else {
                TestLog
                        .debug("Couldnt remove all blocked channels / list is empty");
                return false;
            }

            ServiceSelector serviceSelector = new ServiceSelector();
            serviceList = serviceSelector.getServiceList();
            index = serviceList.findService(ParameterExtractor
                    .getIntParamValue(tcp, "chanelNumber"));
            TestLog.debug("channelindex is = " + index);

            serviceList = serviceSelector.getServiceList();
            service = (DVBService) serviceList.elementAt(index);
            serviceList = serviceSelector.getServiceList();

            isAdded = epgServiceList.add(service);

            if (isAdded) {
                persistentStoreManager
                        .commit(EPGServiceList.LIST_CATEGORY_BLOCK);
                TestLog.debug("Service added to blocked list");
                TestLog.debug("Service Added to blocked list, channel number :"
                        + service.getServiceChannelNumber());

                DVBEventFilter eventFilter = (DVBEventFilter) DVBEventFilter
                        .getDVBEventFilter();
                eventFilter
                        .setEventFilterStartTime(EPGTime.getUTCCurrentTime());
                eventFilter.setEventFilterDuration(6 * 60 * 60);
                DVBEventList eventList = (DVBEventList) service
                        .getServiceEventList(eventFilter);
                TestLog.debug("Size of Event List is = " + eventList.size());

                Event event = (Event) eventList.elementAt(0);

                TestLog.debug("Event name = " + event.getEventName());
                recordHelper = new RecordHelper();
                recordHelper.deleteAllRecords();
                recordHelper.registerRecordListener(this, null);
                recordHelper.addXTVBooking(event, BookingType.SCHEDULER_RECORD);
                xtvEvent = (XTVEvent) XTVManager.getInstance().getXTVEvent(
                        recordHelper.currLoc);

                if (null != xtvEvent) {
                    TestLog.debug("XTV Event for booked program ");
                    stall(40000);
                    retValue = true;
                }
            } else {
                TestLog.debug("Service not added to blocked list");
                setResult(FAIL);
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

        return retValue;

    }

    public void execute() {

        TestLog.debug("Inside execute");
        if (recordStarted) {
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
                stall(60000);
                StreamManager.getInstance().playback(
                        (XTVEventLocator) xtvEvent.getEventLocator(),
                        playBackConfig);

            } catch (InvalidParameterException e) {
                TestLog.debug("InvalidParameterException" + e.getMessageId());
                e.printStackTrace();
            } catch (StreamException e) {
                TestLog.debug("StreamException" + e.getMessageId());
                e.printStackTrace();
            } catch (Exception e) {
                TestLog.debug("Geneal Exception" + e.getMessage());
            }
        }

        else {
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
                overRidden = VideoGuardManager.getInstance()
                        .overrideUserRestrictions(
                                UserRestrictions.BLOCKED_SERVICE_MASK);
                TestLog.debug("overRidden the password: " + overRidden);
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

        if ((caStatus.getCAMessage().getNumber() == CAMessage.CHANNEL_BLOCKED)
                && !overRidden) {
            TestLog.debug("Got CAMessage as CHANNEL_BLOCKED");
            isBlocked = true;
            if (streamStarted) {
                overRidden = VideoGuardManager.getInstance()
                        .overrideUserRestrictions(
                                UserRestrictions.BLOCKED_SERVICE_MASK);
                TestLog.debug("overRidden the password: " + overRidden);
            }
        } else if (caStatus.getCAMessage().getNumber() == CAMessage.CLEAR) {
            if (overRidden) {
                TestLog.debug("testCase Passed");
                setResult(PASS);
                stall(0);
            } else {
                TestLog
                        .debug("CLEAR message withoutoverriding : TestCase failed");
                setResult(FAIL);
            }

        }

        else {
            TestLog.debug("Got UnExpected callback");

        }

    }

    public void unInit() {
        TestLog.debug("Inside uninit");

        boolean removeAll = false;

        removeAll = epgServiceList.removeAll();

        if (removeAll) {
            TestLog.debug("Removed all blocked services");
            try {
                PersistentStoreManager.getInstance().commit(
                        EPGServiceList.LIST_CATEGORY_BLOCK);
            } catch (PersistentStoreException e) {
                TestLog.debug("PersistentStoreException " + e.getExceptionID());
            } catch (InvalidParameterException e) {
                TestLog.debug("InvalidParameterException " + e.getMessageId());
            }
        }

        else {
            TestLog.debug("removeAll failed : couldnt remove blocked services");
        }

        epgServiceList.destroy();

        try {
            recordHelper.deRegisterRecordListener(this, null);
        } catch (InvalidParameterException e) {
            TestLog.debug("InvalidParameterException in uninit "
                    + e.getMessageId());
        }
        try {
            VideoGuardManager.getInstance().deRegisterCAStatusListener(this);

        } catch (InvalidParameterException e) {
            TestLog.debug("InvalidParameterException in uninit "
                    + e.getMessageId());
        }

        try {
            StreamManager.getInstance().deRegisterListener(
                    StreamListener.STREAM_STATE_LISTENER, this);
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

        recordHelper = null;
        service = null;
        xtvEvent = null;
        playBackConfig = null;
        serviceList = null;
        tcp = null;

    }

}
