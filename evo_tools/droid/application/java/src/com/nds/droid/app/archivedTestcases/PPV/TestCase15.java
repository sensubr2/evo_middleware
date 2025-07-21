package com.nds.droid.app.testcases.PPV;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.app.helper.ReminderOperartion;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.si.event.DVBEvent;
import com.nds.epg.si.event.DVBEventFilter;
import com.nds.epg.si.event.EventList;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.si.service.DVBService;
import com.nds.epg.si.service.DVBServiceList;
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
import com.nds.epg.videoguard.VideoGuardException;
import com.nds.epg.videoguard.VideoGuardManager;
import com.nds.epg.xtvsi.BookingCommitOptions;
import com.nds.epg.xtvsi.BookingOptions;
import com.nds.epg.xtvsi.BookingType;
import com.nds.epg.xtvsi.CancelOption;
import com.nds.epg.xtvsi.XTVManager;
import com.nds.epg.appbase.Locator;

/* Purchase a future event and cancel it */

public class TestCase15 extends TestCase {

    private TestCaseParam tcp;
    private ServiceSelector serviceSelector;
    private CAStatusParentalListener caListener;
    private DVBServiceList serviceList;
    private DVBService service;
    private DVBEventFilter eventFilter;
    private EventList eventList;
    private DVBEvent event;
    public PurchaseOption purchaseOption;
    public Purchase purchase;
    public boolean purchaseSuccessfull = false;
    public boolean isPurchasable = false;
    public TestCase15 curTestCase = this;
    public BookingOptions bookingOptions;
    public EventLocator xtvEventLocator;
    private boolean isCancelled = false;
    public boolean override;
    public byte[] password = new byte[4];
    public boolean passwordVerification;

    public boolean init(String sequenceId, TestCaseParam param) {

        TestLog.debug("TestCase15: Inside init");

        boolean retValue = true;

        tcp = param;

        int index = 0;

        try {
            ReminderOperartion.deleteAllReminders();

            serviceSelector = new ServiceSelector();

            serviceSelector.tuneToChannel(ParameterExtractor.getIntParamValue(
                    tcp, "1stChannel"));
            TestLog.debug("TestCase15: current channel no is : "
                    + serviceSelector.getCurrentChannelNumber());

            serviceList = (DVBServiceList) serviceSelector.getServiceList();

            index = serviceList.findService(ParameterExtractor
                    .getIntParamValue(tcp, "2ndChannel"));

            service = (DVBService) serviceList.elementAt(index);

            eventFilter = (DVBEventFilter) DVBEventFilter.getDVBEventFilter();

            eventList = service.getServiceEventList(eventFilter);

            if (eventList.size() < 3) {

                TestLog.debug("TestCase15: Event list size is not suffecient");
                return false;

            }

            event = (DVBEvent) eventList.elementAt(2);

            VideoGuardManager.getInstance().registerCAStatusListener(
                    caListener = new CAStatusParentalListener());

            VideoGuardManager.getInstance().requestPurchaseOption(
                    event.getEventLocator());

            stall(120000);
            TestLog.debug("TestCase15: Wait for 120s");

        } catch (Exception e) {

            TestLog.debug("TestCase15: ERR: General Exception: "
                    + e.getMessage());
            retValue = false;
            setResult(FAIL);
        }

        TestLog.debug("TestCase15: Return value : " + retValue);
        return retValue;

    }

    public void execute() {
        TestLog.debug("TestCase15: inside  execute");

        if (caListener != null) {
            TestLog.debug("TestCase15: Deregistering CAListener");

            try {
                VideoGuardManager.getInstance().deRegisterCAStatusListener(
                        caListener);
            } catch (InvalidParameterException e) {
                TestLog
                        .debug("TestCase15: Invalid PArameter eXception while deregistering");
            }

        }

        caListener = null;

        if (isCancelled) {
            TestLog.debug("TestCase15: Purchased event has been cancelled");
            setResult(PASS);

        } else {
            TestLog.debug("TestCase15: Purchase not purchased/cancelled");
            setResult(FAIL);
        }

    }

    public class CAStatusParentalListener implements CAStatusListener {

        private PurchaseOptionFilter purchaseOptionFilter;
        private PurchaseOptionList purchaseOptionList;
        private int purchaseProblem;

        public void caStatusChange(CAStatus caStatus, int purchaseStatus,
                Locator eventLocator, int notificationType) {

            TestLog.debug("TestCase15: Inside CAStatus change");

            TestLog
                    .debug("TestCase15: Notification type : "
                            + notificationType);

            if (notificationType == CANotificationType.FUTURE_EVENT) {

                TestLog.debug("TestCase15: Notification type as future event");

                if (purchaseStatus == PurchaseStatus.PURCHASE_INFO_AVAILABLE) {

                    TestLog.debug("TestCase15: Purchase info available");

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
                                        .debug("TestCase15: Got Purchaseoption ");

                                purchaseProblem = purchaseOption
                                        .getPurchaseProblem();
                                TestLog.debug("TestCase15: Purchase problem : "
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
                                            .debug("TestCase15: passwordVerification = "
                                                    + passwordVerification);

                                    if (passwordVerification) {

                                        override = VideoGuardManager
                                                .getInstance()
                                                .overrideUserRestrictions(
                                                        UserRestrictions.PARENTAL_SPENDING_LIMIT_MASK);

                                        TestLog
                                                .debug("TestCase15: overrideRestriction = "
                                                        + override);

                                    } else {
                                        TestLog
                                                .debug("TestCase15: Password verification failed");

                                    }

                                }

                                if (purchaseOption.isPurchasable()) {

                                    isPurchasable = true;

                                    try {
                                        purchase = VideoGuardManager
                                                .getInstance()
                                                .purchase(
                                                        PurchaseMode.PURCHASE_FROM_SUBSCRIBER_ACCOUNT,
                                                        purchaseOption);

                                        if (purchase != null) {

                                            TestLog
                                                    .debug("TestCase15: Event Purchased");

                                            bookingOptions = BookingOptions
                                                    .getBookingOptions(BookingType.REMIND);

                                            TestLog
                                                    .debug("TestCase15: Got booking options");

                                            bookingOptions.setPPVData(purchase);

                                            xtvEventLocator = XTVManager
                                                    .getInstance()
                                                    .addEventBooking(event,
                                                            bookingOptions);

                                            TestLog
                                                    .debug("TestCase15: add eventbooking called");

                                            XTVManager
                                                    .getInstance()
                                                    .commitEventBooking(
                                                            xtvEventLocator,
                                                            BookingCommitOptions.IGNORE_ALL_CONFLICT);

                                            TestLog
                                                    .debug("TestCase15: Commiteventbooking called");

                                            TestLog
                                                    .debug("TestCase15: Cancelling the purchase");

                                            VideoGuardManager.getInstance()
                                                    .cancelPurchase(purchase);

                                            XTVManager
                                                    .getInstance()
                                                    .cancelXTVEvent(
                                                            xtvEventLocator,
                                                            CancelOption.DELETE);
                                            TestLog
                                                    .debug("TestCase15: cancelled XTVEvent");

                                            isCancelled = true;

                                            curTestCase.stall(2000);
                                            TestLog
                                                    .debug("TestCase15: Wait for 2s");
                                        } else {
                                            TestLog
                                                    .debug("Purchase object is null");
                                            curTestCase.stall(500);
                                        }

                                    } catch (VideoGuardException e) {

                                        TestLog
                                                .debug("ERR: Video Guard Exception : "
                                                        + e.getMessage());

                                        curTestCase.stall(50);
                                        TestLog
                                                .debug("TestCase15: wait for 0.05 seconds");

                                    } catch (InvalidParameterException e) {

                                        TestLog
                                                .debug("TestCase15: ERR: Invalid Parameter Exception : "
                                                        + e.getMessage());

                                        curTestCase.stall(50);
                                        TestLog
                                                .debug("TestCase15: wait for 0.05 seconds");

                                    }
                                } else {
                                    TestLog
                                            .debug("TestCase15: Event is not purchasable");

                                }

                            } else {
                                TestLog
                                        .debug("TestCase15: TestCase15: Purchase optionlistsize is zero");

                            }

                        } catch (Exception e) {
                            TestLog.debug("TestCase15: Exception : "
                                    + e.getMessage());

                        }
                    }
                } else {
                    TestLog.debug("TestCase15: Purchase info not available");

                }
            } else if (notificationType == CANotificationType.CURRENT_EVENT) {
                TestLog.debug("TestCase15: Notification type as current event");

            }

        }
    }

    public void unInit() {

        TestLog.debug("TestCase15: Entering uninit");

        if (caListener != null) {
            TestLog.debug("TestCase15: Deregistering CAListener");

            try {
                VideoGuardManager.getInstance().deRegisterCAStatusListener(
                        caListener);
            } catch (InvalidParameterException e) {
                TestLog
                        .debug("TestCase15: Invalid PArameter eXception while deregistering");
            }

        }

        caListener = null;

        serviceSelector = null;

        serviceList = null;

        service = null;

        eventFilter = null;

        event = null;

        eventList = null;

        purchaseOption = null;

        purchase = null;

        bookingOptions = null;

        xtvEventLocator = null;

        curTestCase = null;

    }

}
