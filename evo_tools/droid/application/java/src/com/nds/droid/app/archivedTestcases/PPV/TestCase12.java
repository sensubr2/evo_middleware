package com.nds.droid.app.testcases.PPV;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.app.helper.ReminderOperartion;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.EPGTime;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.si.SIManager;
import com.nds.epg.si.event.DVBEvent;
import com.nds.epg.si.event.DVBEventFilter;
import com.nds.epg.si.event.Event;
import com.nds.epg.si.event.EventList;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.si.service.DVBService;
import com.nds.epg.si.service.DVBServiceList;
import com.nds.epg.videoguard.CAMessage;
import com.nds.epg.videoguard.CANotificationType;
import com.nds.epg.videoguard.CAProblem;
import com.nds.epg.videoguard.CAStatus;
import com.nds.epg.videoguard.CAStatusListener;
import com.nds.epg.videoguard.Purchase;
import com.nds.epg.videoguard.PurchaseMode;
import com.nds.epg.videoguard.PurchaseOption;
import com.nds.epg.videoguard.PurchaseOptionFilter;
import com.nds.epg.videoguard.PurchaseOptionList;
import com.nds.epg.videoguard.PurchaseStatus;
import com.nds.epg.videoguard.UserRestrictions;
import com.nds.epg.videoguard.VideoGuardManager;
import com.nds.epg.xtvsi.BookingCommitOptions;
import com.nds.epg.xtvsi.BookingOptions;
import com.nds.epg.xtvsi.BookingType;
import com.nds.epg.xtvsi.HistoryInfoFilter;
import com.nds.epg.xtvsi.HistoryInfoList;
import com.nds.epg.xtvsi.ReminderListener;
import com.nds.epg.xtvsi.ReminderNotificationType;
import com.nds.epg.xtvsi.XTVEventFilter;
import com.nds.epg.xtvsi.XTVFilterType;
import com.nds.epg.xtvsi.XTVManager;
import com.nds.epg.xtvsi.XTVSortType;
import com.nds.epg.appbase.Locator;

/* Purchase a future event and book reminder, view it, check planner and PPV history */

public class TestCase12 extends TestCase {

    private TestCaseParam tcp;
    private ServiceSelector serviceSelector;
    private CAStatusFuture caListener;
    private DVBServiceList serviceList;
    private DVBService service;
    private DVBEventFilter eventFilter;
    private EventList eventList;
    private Event event;
    public PurchaseOption purchaseOption;
    public Purchase purchase;
    public boolean purchaseSuccessfull = false;
    private PurchaseOptionFilter purchaseOptionFilter;
    private PurchaseOptionList purchaseOptionList;
    private HistoryInfoFilter historyInfoFilter;
    private HistoryInfoList historyInfoListBefore;
    private int sizeBeforePurchase;
    private int sizeAfterViewing;
    public ReminderListener reminderListener;
    public TestCase12 curTestCase = this;
    public byte[] password = new byte[4];
    public boolean passwordVerify = false;
    public boolean overrideRestriction = false;
    private boolean freePreview = false;
    private XTVEventFilter xtvEventFilter;
    private EventList xtvEventList;
    private HistoryInfoList historyInfoListAfter;
    public boolean infoAvailable = false;
    public boolean passwordVerification;
    public boolean override;
    public boolean isPurchasable;
    public BookingOptions bookingOptions;
    public EventLocator xtvEventLocator;
    public DVBEvent dvbEvent;
    public CAStatusCurrent caCurrent;
    public boolean reminder;
    public boolean wait;

    public boolean init(String sequenceId, TestCaseParam param) {

        TestLog.debug("TestCase12: Inside init");

        boolean retValue = true;

        tcp = param;

        int index = 0;

        try {
            ReminderOperartion.deleteAllReminders();

            historyInfoFilter = HistoryInfoFilter.getHistoryInfoFilter();

            historyInfoFilter
                    .setContentType(HistoryInfoFilter.CONTENT_TYPE_PPV_MASK);

            historyInfoFilter.setViewType(HistoryInfoFilter.VIEW_TYPE_VIEWED);

            historyInfoListBefore = XTVManager.getInstance()
                    .getHistoryInfoList(historyInfoFilter,
                            XTVSortType.EVENT_PURCHASE_DATE);

            sizeBeforePurchase = historyInfoListBefore.size();
            TestLog
                    .debug("TestCase12: HistoryInfo List size before purchase : "
                            + sizeBeforePurchase);

            serviceSelector = new ServiceSelector();

            serviceSelector.tuneToChannel(ParameterExtractor.getIntParamValue(
                    tcp, "1stChannel"));
            TestLog.debug("TestCase12: current channel no is : "
                    + serviceSelector.getCurrentChannelNumber());

            serviceList = (DVBServiceList) serviceSelector.getServiceList();

            index = serviceList.findService(ParameterExtractor
                    .getIntParamValue(tcp, "2ndChannel"));

            service = (DVBService) serviceList.elementAt(index);

            TestLog.debug("Getting the EventList of "
                    + service.getServiceChannelNumber()
                    + service.getServiceName());

            eventFilter = (DVBEventFilter) DVBEventFilter.getDVBEventFilter();

            eventList = service.getServiceEventList(eventFilter);

            TestLog.debug("EventListsize is : " + eventList.size());

            if (eventList.size() < 2) {

                TestLog.debug("TestCase12: Event list size is not suffecient");
                return false;

            }

            event = (Event) eventList.elementAt(1);

            VideoGuardManager.getInstance().registerCAStatusListener(
                    caListener = new CAStatusFuture());

            VideoGuardManager.getInstance().requestPurchaseOption(
                    event.getEventLocator());

            stall(300000);
            TestLog.debug("TestCase12: Wait for 300s");

        } catch (Exception e) {

            TestLog.debug("TestCase12: ERR: General Exception: "
                    + e.getMessage());
            retValue = false;
            setResult(FAIL);
        }

        return retValue;

    }

    public void execute() {
        TestLog.debug("TestCase12: inside  execute");

        if (caListener != null) {
            TestLog.debug("TestCase12: Deregistering CAListener");

            try {
                VideoGuardManager.getInstance().deRegisterCAStatusListener(
                        caListener);
            } catch (InvalidParameterException e) {
                TestLog
                        .debug("TestCase12: Invalid PArameter eXception while deregistering");
            }
            caListener = null;
        }

        if (caCurrent != null) {
            TestLog.debug("TestCase12: Deregistering CAListener");

            try {
                VideoGuardManager.getInstance().deRegisterCAStatusListener(
                        caCurrent);
            } catch (InvalidParameterException e) {
                TestLog
                        .debug("TestCase12: Invalid PArameter eXception while deregistering");
            }
            caCurrent = null;
        }

        if (reminderListener != null) {
            try {
                TestLog.debug("TestCase12: De-Registering reminderListener");
                XTVManager.getInstance().deRegisterReminderListener(
                        reminderListener);
            } catch (InvalidParameterException e) {
                TestLog.debug("TestCase12: InvalidParameterException : "
                        + e.getMessage());
            }
        }

        reminderListener = null;

        if (freePreview) {
            try {

                historyInfoListAfter = XTVManager.getInstance()
                        .getHistoryInfoList(historyInfoFilter,
                                XTVSortType.EVENT_PURCHASE_DATE);

                sizeAfterViewing = historyInfoListAfter.size();
                TestLog.debug("TestCase12: Historyinfo list after viewing : "
                        + sizeAfterViewing);

                xtvEventFilter = (XTVEventFilter) XTVEventFilter
                        .getXTVEventFilter();

                xtvEventFilter.setXTVFilterType(XTVFilterType.BOOKED);

                xtvEventList = XTVManager.getInstance().getXTVEventList(
                        xtvEventFilter, XTVSortType.EVENT_PURCHASE_DATE);

                if (xtvEventList.isEmpty()) {

                    if (sizeBeforePurchase + 1 == sizeAfterViewing) {

                        TestLog.debug("TestCase12: TestCase passed");
                        setResult(PASS);

                    }

                    else {
                        TestLog
                                .debug("TestCase12: TestCase failed : mismatch in list size");
                        setResult(FAIL);
                    }

                } else {
                    TestLog
                            .debug("TestCase12: XTVEventList for reminder is not empty : TestCase failed");
                    setResult(FAIL);
                }

            } catch (Exception e) {
                TestLog
                        .debug("TestCase12: General Exception "
                                + e.getMessage());

            }

        } else {
            TestLog.debug("TestCase12: Not tuned to PPV channel");
            setResult(FAIL);
        }

    }

    public class CAStatusFuture implements CAStatusListener {

        private int purchaseProblem;

        public void caStatusChange(CAStatus caStatus, int purchaseStatus,
                Locator eventLocator, int notificationType) {

            TestLog.debug("TestCase12: Inside CAStatus change");

            TestLog
                    .debug("TestCase12: Notification type : "
                            + notificationType);

            if (notificationType == CANotificationType.FUTURE_EVENT) {

                TestLog.debug("TestCase12: Notification type as future event");

                if (purchaseStatus == PurchaseStatus.PURCHASE_INFO_AVAILABLE) {

                    TestLog.debug("TestCase12: Purchase info available");

                    if (!isPurchasable) {

                        try {

                            purchaseOptionFilter = PurchaseOptionFilter
                                    .getPurchaseOptionFilter();

                            purchaseOptionFilter
                                    .setPurchaseOptionType(PurchaseOptionFilter.ALL_OPTION_MASK);

                            purchaseOptionFilter.setBestOptionOnly(true);

                            purchaseOptionList = VideoGuardManager
                                    .getInstance().getPurchaseOptionList(
                                            eventLocator, purchaseOptionFilter);

                            if ((purchaseOptionList != null)
                                    && (purchaseOptionList.size() > 0)) {
                                purchaseOption = (PurchaseOption) purchaseOptionList
                                        .next();
                                TestLog
                                        .debug("TestCase12: Got Purchaseoption ");

                                purchaseProblem = purchaseOption
                                        .getPurchaseProblem();
                                TestLog.debug("Purchase problem : "
                                        + purchaseProblem);

                                if (purchaseProblem == CAProblem.PARENTAL_LIMIT_EXCEED_MASK
                                        && !override) {

                                    password[0] = (byte) (48 + ParameterExtractor
                                            .getIntParamValue(tcp,
                                                    "password[0]"));
                                    password[1] = (byte) (48 + ParameterExtractor
                                            .getIntParamValue(tcp,
                                                    "password[1]"));
                                    password[2] = (byte) (48 + ParameterExtractor
                                            .getIntParamValue(tcp,
                                                    "password[2]"));
                                    password[3] = (byte) (48 + ParameterExtractor
                                            .getIntParamValue(tcp,
                                                    "password[3]"));

                                    passwordVerification = VideoGuardManager
                                            .getInstance().verifyPassword(
                                                    password);

                                    TestLog
                                            .debug("TestCase12: passwordVerification = "
                                                    + passwordVerification);

                                    if (passwordVerification) {

                                        override = VideoGuardManager
                                                .getInstance()
                                                .overrideUserRestrictions(
                                                        UserRestrictions.PARENTAL_SPENDING_LIMIT_MASK);

                                        TestLog
                                                .debug("TestCase12: overrideRestriction = "
                                                        + override);

                                    } else {
                                        TestLog
                                                .debug("TestCase12: Password verification failed");

                                    }

                                }

                                if (purchaseOption.isPurchasable()) {
                                    TestLog
                                            .debug("TestCase12: Event is purchasable");

                                    isPurchasable = true;

                                    purchase = VideoGuardManager
                                            .getInstance()
                                            .purchase(
                                                    PurchaseMode.PURCHASE_FROM_SUBSCRIBER_ACCOUNT,
                                                    purchaseOption);

                                    if (purchase != null) {
                                        TestLog.info("Purchase successful");
                                        purchaseSuccessfull = true;

                                        bookingOptions = BookingOptions
                                                .getBookingOptions(BookingType.REMIND);

                                        TestLog
                                                .debug("TestCase12: Got booking options");

                                        bookingOptions.setPPVData(purchase);

                                        TestLog.debug("purchase object set");

                                        xtvEventLocator = XTVManager
                                                .getInstance().addEventBooking(
                                                        event, bookingOptions);

                                        TestLog
                                                .debug("TestCase12: add eventbooking called");

                                        XTVManager
                                                .getInstance()
                                                .commitEventBooking(
                                                        xtvEventLocator,
                                                        BookingCommitOptions.IGNORE_ALL_CONFLICT);

                                        TestLog
                                                .debug("TestCase12: Commiteventbooking called");

                                        TestLog
                                                .debug("TestCase12: Registered for reminder notification");

                                        XTVManager
                                                .getInstance()
                                                .registerReminderListener(
                                                        reminderListener = new BookingReminderListener());

                                        curTestCase
                                                .stall((((event
                                                        .getEventStartTime() * 1000)
                                                        + event
                                                                .getEventDuration() - (EPGTime
                                                        .getUTCCurrentTime() * 1000)) + 30000));
                                        TestLog
                                                .debug("TestCase12: Wait for reminder notification");
                                        TestLog
                                                .debug("Wait for (in ms):"
                                                        + (((event
                                                                .getEventStartTime() * 1000)
                                                                + event
                                                                        .getEventDuration() - (EPGTime
                                                                .getUTCCurrentTime() * 1000)) + 30000));

                                    } else {
                                        TestLog
                                                .debug("TestCase12: Purchase not successfull");
                                        curTestCase.stall(50);
                                        TestLog.debug("Wait for 0.05s");

                                    }
                                } else {
                                    TestLog
                                            .debug("TestCase12: Event is not purchasable");
                                }

                            } else {
                                TestLog
                                        .debug("TestCase12: Purchase optionlistsize is zero");

                            }

                        } catch (Exception e) {
                            TestLog.debug("TestCase12: Exception : "
                                    + e.getMessage());
                        }
                    }
                } else {
                    TestLog.debug("TestCase12: Purchase info not available");

                }
            }

        }
    }

    public class CAStatusCurrent implements CAStatusListener {

        public void caStatusChange(CAStatus caStatus, int purchaseStatus,
                Locator eventLocator, int notificationType) {

            if (notificationType == CANotificationType.CURRENT_EVENT) {
                TestLog.debug("TestCase12: Notification type as current event");

                try {
                    dvbEvent = (DVBEvent) SIManager.getInstance()
                            .getServiceEvent(eventLocator);
                } catch (Exception e) {
                    TestLog.debug("TestCase12: EXception : " + e.getMessage());

                }
                CAMessage caMsg = caStatus.getCAMessage();

                TestLog.debug("TestCase12: caMsg.getNumber()"
                        + caMsg.getNumber());

                if (caMsg.getNumber() == CAMessage.PARENTAL_RATING_EXCEEDED) {
                    TestLog.debug("Got CA Status as PARENTAL_RATING_EXCEEDED");

                    if (!overrideRestriction) {

                        password[0] = (byte) (48 + ParameterExtractor
                                .getIntParamValue(tcp, "password[0]"));
                        password[1] = (byte) (48 + ParameterExtractor
                                .getIntParamValue(tcp, "password[1]"));
                        password[2] = (byte) (48 + ParameterExtractor
                                .getIntParamValue(tcp, "password[2]"));
                        password[3] = (byte) (48 + ParameterExtractor
                                .getIntParamValue(tcp, "password[3]"));

                        passwordVerify = VideoGuardManager.getInstance()
                                .verifyPassword(password);

                        TestLog.debug("TestCase12: passwordVerify = "
                                + passwordVerify);

                        if (passwordVerify) {

                            overrideRestriction = VideoGuardManager
                                    .getInstance()
                                    .overrideUserRestrictions(
                                            UserRestrictions.PARENTAL_SPENDING_LIMIT_MASK);

                            TestLog.debug("TestCase12: overrideRestriction = "
                                    + overrideRestriction);

                            curTestCase.stall(ParameterExtractor
                                    .getIntParamValue(tcp, "reminder") + 30000);
                            TestLog.debug("Wait for reminder time (in ms):"
                                    + (ParameterExtractor.getIntParamValue(tcp,
                                            "reminder") + 30000));

                        } else {
                            TestLog
                                    .debug("TestCase12: Password verification failed");

                        }
                    }
                }

                if (caMsg.getNumber() == CAMessage.OFFER_FREE_PREVIEW) {
                    TestLog
                            .debug("TestCase12: Got CA Status as OFFER_FREE_PREVIEW");

                    if (!freePreview && purchaseSuccessfull) {

                        freePreview = true;

                        curTestCase.stall((dvbEvent.getEventDuration() + 30000));
                        TestLog
                                .debug("TestCase12: wait for the event expiration");
                        TestLog.debug("Wait for (in ms):"
                                + (dvbEvent.getEventDuration() + 30000));

                    }
                }
            }

        }

    }

    public class BookingReminderListener implements ReminderListener {

        public void reminderNotification(EventLocator eventLocator,
                int notificationType) {

            TestLog.debug("TestCase12: Inside reminder listener");

            if (notificationType == ReminderNotificationType.REMINDER) {

                TestLog.debug("TestCase12: Notification type as REMINDER");

                if (!reminder) {

                    try {
                        serviceSelector.tuneToChannel(ParameterExtractor
                                .getIntParamValue(tcp, "2ndChannel"));

                        reminder = true;
                        VideoGuardManager.getInstance()
                                .registerCAStatusListener(
                                        caCurrent = new CAStatusCurrent());
                        TestLog.debug("Registered for CAListener");
                    } catch (Exception e) {
                        TestLog.debug("TestCase12: Exception while tuning : "
                                + e.getMessage());
                    }
                }
            }

            if (notificationType == ReminderNotificationType.REMINDER) {
                TestLog.debug("TestCase12: Reminder notification as TUNE");
            }
        }
    }

    public void unInit() {

        TestLog.debug("TestCase12: Entering uninit");

        if (caListener != null) {
            TestLog.debug("TestCase12: Deregistering CAListener");

            try {
                VideoGuardManager.getInstance().deRegisterCAStatusListener(
                        caListener);
            } catch (InvalidParameterException e) {
                TestLog
                        .debug("TestCase12: Invalid PArameter eXception while deregistering");
            }
            caListener = null;
        }

        if (caCurrent != null) {
            TestLog.debug("TestCase12: Deregistering CAListener");

            try {
                VideoGuardManager.getInstance().deRegisterCAStatusListener(
                        caCurrent);
            } catch (InvalidParameterException e) {
                TestLog
                        .debug("TestCase12: Invalid PArameter eXception while deregistering");
            }
            caCurrent = null;
        }

        if (reminderListener != null) {
            try {
                TestLog.debug("TestCase12: De-Registering reminderListener");
                XTVManager.getInstance().deRegisterReminderListener(
                        reminderListener);
            } catch (InvalidParameterException e) {
                TestLog.debug("TestCase12: InvalidParameterException : "
                        + e.getMessage());
            }
        }

        reminderListener = null;

        try {
            ReminderOperartion.deleteAllReminders();
        } catch (Exception e) {
            TestLog.debug("Exception while deleting reminders");
        }

        tcp = null;

        serviceList = null;

        service = null;

        eventFilter = null;

        eventList = null;

        event = null;

        dvbEvent = null;

        reminderListener = null;

        serviceSelector = null;

        purchaseOptionFilter = null;

        purchaseOptionList = null;

        purchaseOption = null;

        purchase = null;

        historyInfoFilter = null;

        historyInfoListBefore = null;

        historyInfoListAfter = null;

        curTestCase = null;
    }

}
