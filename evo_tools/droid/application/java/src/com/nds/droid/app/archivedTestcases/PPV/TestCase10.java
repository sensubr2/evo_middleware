package com.nds.droid.app.testcases.PPV;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.EPGTime;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.si.SIManager;
import com.nds.epg.si.event.Event;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.videoguard.CAMessage;
import com.nds.epg.videoguard.CANotificationType;
import com.nds.epg.videoguard.CAStatus;
import com.nds.epg.videoguard.CAStatusListener;
import com.nds.epg.videoguard.Purchase;
import com.nds.epg.videoguard.PurchaseMode;
import com.nds.epg.videoguard.PurchaseOption;
import com.nds.epg.videoguard.PurchaseOptionFilter;
import com.nds.epg.videoguard.PurchaseOptionList;
import com.nds.epg.videoguard.UserRestrictions;
import com.nds.epg.videoguard.VideoGuardException;
import com.nds.epg.videoguard.VideoGuardManager;
import com.nds.epg.xtvsi.BookingCommitOptions;
import com.nds.epg.xtvsi.BookingOptions;
import com.nds.epg.xtvsi.BookingType;
import com.nds.epg.xtvsi.HistoryInfoFilter;
import com.nds.epg.xtvsi.HistoryInfoList;
import com.nds.epg.xtvsi.XTVManager;
import com.nds.epg.xtvsi.XTVSortType;
import com.nds.epg.appbase.Locator;

/* Purchase an event, do not view the event and check  PPV history */

public class TestCase10 extends TestCase {

    private TestCaseParam tcp;

    private HistoryInfoFilter historyInfoFilter;

    public boolean purchaseRequested = false;

    public PurchaseOptionFilter purchaseOptionFilter;

    public PurchaseOptionList purchaseOptionList;

    public PurchaseOption purchaseOption;

    public Purchase purchase;

    public boolean purchaseSuccessfull = false;

    public TestCase10 curTestCase = this;

    private ServiceSelector serviceSelector;

    private CAStatusListener caListener;

    private byte[] password = new byte[4];

    private boolean passwordVerify = false;

    private boolean overrideRestriction = false;

    private HistoryInfoList historyInfoListBefore;

    private Event event;

    private int listSizeAfter;

    private HistoryInfoList historyInfoListAfter;

    public BookingOptions bookingOptions;

    public EventLocator xtvEventLocator;

    private int listSizeBefore;

    public boolean endOfPurchaseWindow = false;

    public boolean offerFreePreview = false;

    public boolean offerPPV = false;

    public boolean init(String sequenceId, TestCaseParam param) {

        TestLog.debug("Inside init");

        boolean retValue = true;

        tcp = param;

        try {
            historyInfoFilter = HistoryInfoFilter.getHistoryInfoFilter();

            historyInfoFilter
                    .setContentType(HistoryInfoFilter.CONTENT_TYPE_PPV_MASK);

            historyInfoFilter.setViewType(HistoryInfoFilter.VIEW_TYPE_VIEWED);

            historyInfoListBefore = XTVManager.getInstance()
                    .getHistoryInfoList(historyInfoFilter,
                            XTVSortType.EVENT_PURCHASE_DATE);

            listSizeBefore = historyInfoListBefore.size();

            TestLog.debug("historyinfolist size is :" + listSizeBefore);

            serviceSelector = new ServiceSelector();

            serviceSelector.tuneToChannel(ParameterExtractor.getIntParamValue(
                    tcp, "2ndChannel"));
            TestLog.debug("TestCase10: current channel no is : "
                    + serviceSelector.getCurrentChannelNumber());

            VideoGuardManager.getInstance().registerCAStatusListener(
                    caListener = new CAStatusParentalListener());
        } catch (Exception e) {
            TestLog.debug("General Exception " + e.getMessage());
            retValue = false;
        }

        TestLog.debug("Wait for 1 min");
        stall(60000);

        return retValue;

    }

    public void execute() {

        TestLog.debug("Inside execute");
        if (caListener != null) {
            try {
                TestLog.debug("TestCase10: De-Registering CAStatusListener");
                VideoGuardManager.getInstance().deRegisterCAStatusListener(
                        caListener);
            } catch (InvalidParameterException e) {
                TestLog.debug("InvalidParameterException");
            }

        }
        caListener = null;

        if (purchaseSuccessfull) {
            try {

                historyInfoListAfter = XTVManager.getInstance()
                        .getHistoryInfoList(historyInfoFilter,
                                XTVSortType.EVENT_PURCHASE_DATE);

                if (historyInfoListAfter != null) {

                    listSizeAfter = historyInfoListAfter.size();

                    TestLog.debug("Historyinfolist size is : " + listSizeAfter);

                    if (listSizeBefore == listSizeAfter) {
                        TestLog.debug("Event has not been viewed");
                        setResult(PASS);
                    } else if(listSizeBefore < listSizeAfter){
                        TestLog.debug("TestCase11: Event has been viewed");
                        setResult(FAIL);
                    }else if(listSizeBefore > listSizeAfter){
                        TestLog.debug("TestCase11: Mismatch in listsize");
                        setResult(FAIL);
                    }
                } else {
                    TestLog.debug("History info list is not available");
                    setResult(FAIL);
                }
            } catch (Exception e) {
                TestLog.debug("Exception : " + e.getMessage());
                setResult(FAIL);
            }
        } else {
            TestLog.debug("Purchase not successfull : TestCase failed");
            setResult(FAIL);
        }

    }

    public class CAStatusParentalListener implements CAStatusListener {

        public void caStatusChange(CAStatus caStatus, int purchaseStatus,
                Locator eventLocator, int notificationType) {

            TestLog.debug("TestCase10: Inside CAListener");

            if (notificationType == CANotificationType.CURRENT_EVENT) {
                TestLog
                        .debug("TestCase10: Got CA Status Change Notification For Current Event");

                try {
                    event = SIManager.getInstance().getServiceEvent(
                            eventLocator);
                } catch (Exception e) {
                    TestLog.debug("TestCase10: EXception : " + e.getMessage());

                }
                CAMessage caMsg = caStatus.getCAMessage();

                TestLog.debug("TestCase10: caMsg.getNumber()"
                        + caMsg.getNumber());

                if (caMsg.getNumber() == CAMessage.PARENTAL_RATING_EXCEEDED) {
                    TestLog
                            .debug("TestCase10: Got CA Status as PARENTAL_RATING_EXCEEDED");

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

                        TestLog.debug("TestCase10: passwordVerify = "
                                + passwordVerify);

                        if (passwordVerify) {

                            overrideRestriction = VideoGuardManager
                                    .getInstance()
                                    .overrideUserRestrictions(
                                            UserRestrictions.PARENTAL_SPENDING_LIMIT_MASK);

                            TestLog.debug("TestCase10: overrideRestriction = "
                                    + overrideRestriction);

                        } else {
                            TestLog
                                    .debug("TestCase10: Password verification failed");

                        }
                    }
                }

                if (caMsg.getNumber() == CAMessage.OFFER_FREE_PREVIEW) {
                    TestLog
                            .debug("TestCase10: Go CA Status as OFFER_FREE_PREVIEW");

                    if (!offerFreePreview) {
                        try {

                            TestLog
                                    .debug("TestCase10: Getting Purchase Option List");

                            purchaseOptionFilter = PurchaseOptionFilter
                                    .getPurchaseOptionFilter();

                            purchaseOptionFilter
                                    .setPurchaseOptionType(PurchaseOptionFilter.VIEWING_OPTION_MASK);
                            purchaseOptionFilter.setBestOptionOnly(true);

                            purchaseOptionList = VideoGuardManager
                                    .getInstance().getPurchaseOptionList(
                                            eventLocator, purchaseOptionFilter);

                            if ((purchaseOptionList != null)
                                    && (purchaseOptionList.size() > 0)) {

                                offerFreePreview = true;
                                purchaseOption = (PurchaseOption) purchaseOptionList
                                        .next();

                                if (purchaseOption.isPurchasable()) {
                                    try {
                                        purchase = VideoGuardManager
                                                .getInstance()
                                                .purchase(
                                                        PurchaseMode.PURCHASE_FROM_SUBSCRIBER_ACCOUNT,
                                                        purchaseOption);

                                        bookingOptions = BookingOptions
                                                .getBookingOptions(BookingType.REMIND);

                                        TestLog
                                                .debug("TestCase10: Got booking options");

                                        bookingOptions.setPPVData(purchase);

                                        xtvEventLocator = XTVManager
                                                .getInstance().addEventBooking(
                                                        event, bookingOptions);

                                        TestLog
                                                .debug("TestCase10: add eventbooking called");

                                        XTVManager
                                                .getInstance()
                                                .commitEventBooking(
                                                        xtvEventLocator,
                                                        BookingCommitOptions.IGNORE_ALL_CONFLICT);

                                        TestLog
                                                .debug("TestCase10: Commiteventbooking called");

                                        if (purchase != null) {
                                            TestLog
                                                    .debug("Purchase successfull");
                                            purchaseSuccessfull = true;

                                            serviceSelector
                                                    .tuneToChannel(ParameterExtractor
                                                            .getIntParamValue(
                                                                    tcp,
                                                                    "1stChannel"));
                                            TestLog
                                                    .debug("Tune to channel "
                                                            + serviceSelector
                                                                    .getCurrentChannelNumber());
                                            curTestCase
                                                    .stall((((event
                                                            .getEventStartTime() * 1000)
                                                            + event
                                                                    .getEventDuration() - (EPGTime
                                                            .getUTCCurrentTime() * 1000)) + 30000));
                                            TestLog
                                                    .debug("TestCase10: Wait for event duration");
                                            TestLog
                                                    .debug("Wait for (in ms):"
                                                            + (((event
                                                                    .getEventStartTime() * 1000)
                                                                    + event
                                                                            .getEventDuration() - (EPGTime
                                                                    .getUTCCurrentTime() * 1000)) + 30000));

                                        } else {
                                            TestLog
                                                    .debug("TestCase10: Purchase failed");

                                            curTestCase.stall(50);
                                            TestLog
                                                    .debug("TestCase10: wait for 0.05s");
                                        }

                                    } catch (VideoGuardException e) {

                                        TestLog
                                                .debug("TestCase10: ERR: Video Guard Exception : "
                                                        + e.getMessage());

                                        curTestCase.stall(50);
                                        TestLog
                                                .debug("TestCase10: wait for 0.05s");

                                    } catch (InvalidParameterException e) {

                                        TestLog
                                                .debug("TestCase10: ERR: Invalid Parameter Exception : "
                                                        + e.getMessage());

                                        curTestCase.stall(50);
                                        TestLog
                                                .debug("TestCase10: wait for 0.05s");

                                    }
                                } else {
                                    TestLog
                                            .debug("TestCase10: Not purchasable");

                                    curTestCase.stall(50);
                                    TestLog.debug("TestCase10: wait for 0.05s");
                                }

                            } else {
                                TestLog
                                        .debug("TestCase10: Purchase Options List size is zero");

                            }

                        } catch (Exception e) {
                            TestLog.debug("TestCase10: General exception : "
                                    + e.getMessage());

                        }

                    }

                }
                if (caMsg.getNumber() == CAMessage.OFFER_PPV) {

                    TestLog.debug("TestCase10: Go CA Status as OFFER_PPV");

                    if (!offerPPV && !offerFreePreview) {

                        TestLog.debug("TestCase10: wait for next event event");
                        offerPPV = true;
                        TestLog.debug("Wait for (in ms):"
                                + event.getEventDuration());
                        curTestCase.stall(event.getEventDuration());

                    }

                }
                if (caMsg.getNumber() == CAMessage.END_OF_PURCHASE_WINDOW) {
                    TestLog
                            .debug("TestCase10: CAMessage as End of purchase window");
                    if (!endOfPurchaseWindow && !offerFreePreview) {
                        endOfPurchaseWindow = true;
                        TestLog.debug("TestCase10: wait for next event");
                        curTestCase.stall(event.getEventDuration());
                        TestLog.debug("Wait for (in ms):"
                                + event.getEventDuration());
                    }

                }
                if (caMsg.getNumber() == CAMessage.NO_PURCHASE_INFO) {
                    TestLog
                            .debug("TestCase10: Got CA Status as NO_PURCHASE_INFO");

                }

            }
        }
    }

    public void unInit() {

        TestLog.debug("TestCase10: In TestCase10 unit");

        if (caListener != null) {
            try {
                TestLog.debug("TestCase10: De-Registering CAStatusListener");
                VideoGuardManager.getInstance().deRegisterCAStatusListener(
                        caListener);
            } catch (InvalidParameterException e) {
                TestLog.debug("TestCase10: InvalidParameterException");
            }

        }
        caListener = null;

        tcp = null;

        historyInfoFilter = null;

        purchaseOptionFilter = null;

        purchaseOptionList = null;

        purchaseOption = null;

        purchase = null;

        serviceSelector = null;

        historyInfoListBefore = null;

        historyInfoListAfter = null;

        event = null;

        curTestCase = null;

    }
}
