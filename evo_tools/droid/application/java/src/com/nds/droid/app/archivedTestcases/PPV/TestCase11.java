package com.nds.droid.app.testcases.PPV;

import com.nds.droid.app.helper.ParameterExtractor;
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
import com.nds.epg.si.SIManager;
import com.nds.epg.si.event.DVBEvent;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.si.service.Service;
import com.nds.epg.system.persistentstore.PersistentStoreException;
import com.nds.epg.system.persistentstore.PersistentStoreManager;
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

/* Purchase an event in free preview, block the channel, check  PPV history */

public class TestCase11 extends TestCase {

    private TestCaseParam tcp;

    private HistoryInfoFilter historyInfoFilter;

    public boolean purchaseRequested = false;

    public PurchaseOptionFilter purchaseOptionFilter;

    public PurchaseOptionList purchaseOptionList;

    public PurchaseOption purchaseOption;

    public Purchase purchase;

    public boolean purchaseSuccessfull = false;

    public TestCase11 curTestCase = this;

    private ServiceSelector serviceSelector;

    private CAStatusListener caListener;

    private byte[] password = new byte[4];

    private boolean passwordVerify = false;

    private boolean overrideRestriction = false;

    private HistoryInfoList historyInfoListBefore;

    private DVBEvent event;

    private int listSizeAfter = 0;

    ServiceListFactory serviceListFactory = null;

    EPGServiceList epgServiceList = null;

    EPGServiceListFilter epgServiceListFilter = null;

    CompositeServiceFilter compositeServiceFilter = null;

    PersistentStoreManager persistentStoreManager = null;

    public Service service;

    public boolean isBlocked = false;

    private HistoryInfoList historyInfoListAfter;

    public BookingOptions bookingOptions;

    public EventLocator xtvEventLocator;

    public boolean caBlocked = false;

    public boolean endOfPurchaseWindow = false;

    public boolean offerFreePreview = false;

    public boolean offerPPV = false;

    private int listSizeBefore = 0;

    public boolean init(String sequenceId, TestCaseParam param) {

        TestLog.debug("Inside init");

        boolean retValue = true;

        tcp = param;

        try {

            TestLog.debug("TestCase11: Creating epgservicelistfilter");
            epgServiceListFilter = (EPGServiceListFilter) EPGServiceListFilter
                    .getEPGServiceListFilter();

            TestLog
                    .debug("TestCase11: Setting networktype broadcaster network");
            epgServiceListFilter
                    .setNetworkType(EPGServiceListFilter.NETWORK_TYPE_BROADCASTER_NETWORK);

            TestLog.debug("TestCase11: Setting List type AUTO");
            epgServiceListFilter
                    .setListType(EPGServiceListFilter.LIST_TYPE_AUTO);

            TestLog.debug("TestCase11: Set block");
            epgServiceListFilter.setBlock(EPGServiceListFilter.BLOCK);

            TestLog.debug("TestCase11: Create composite filter");
            compositeServiceFilter = CompositeServiceFilter
                    .getCompositeServiceFilter();

            TestLog
                    .debug("TestCase11: Add epgserviceservicefilter to composite filter");
            boolean isAdded = compositeServiceFilter.add(epgServiceListFilter);

            if (!isAdded) {
                TestLog
                        .debug("TestCase11: epgservicefilter not added to compositeservicefilter");
                return false;
            }

            TestLog.debug("TestCase11: Create servicelistfactory");
            serviceListFactory = ServiceListFactory.getInstance();

            TestLog.debug("TestCase11: Get epgservicelist");
            epgServiceList = serviceListFactory
                    .getEPGServiceList(compositeServiceFilter);

            persistentStoreManager = PersistentStoreManager.getInstance();

            boolean removedAll = epgServiceList.removeAll();

            if (removedAll) {
                TestLog.debug("TestCase11: Removed all blocked channel");
                TestLog.debug("commit");
                persistentStoreManager
                        .commit(EPGServiceList.LIST_CATEGORY_BLOCK);
            } else {
                TestLog
                        .debug("TestCase11: Couldnt remove all blocked channels");
                return false;
            }

            historyInfoFilter = HistoryInfoFilter.getHistoryInfoFilter();

            historyInfoFilter
                    .setContentType(HistoryInfoFilter.CONTENT_TYPE_PPV_MASK);

            historyInfoFilter.setViewType(HistoryInfoFilter.VIEW_TYPE_VIEWED);

            historyInfoListBefore = XTVManager.getInstance()
                    .getHistoryInfoList(historyInfoFilter,
                            XTVSortType.EVENT_PURCHASE_DATE);

            listSizeBefore = historyInfoListBefore.size();

            TestLog.debug("TestCase11: History list size : " + listSizeBefore);

            serviceSelector = new ServiceSelector();

            serviceSelector.tuneToChannel(ParameterExtractor.getIntParamValue(
                    tcp, "2ndChannel"));
            TestLog.debug("TestCase11: current channel no is : "
                    + serviceSelector.getCurrentChannelNumber());

            VideoGuardManager.getInstance().registerCAStatusListener(
                    caListener = new CAStatusParentalListener());
        } catch (Exception e) {
            TestLog.debug("TestCase11: General Exception " + e.getMessage());
            retValue = false;
        }

        TestLog.debug("TestCase11: Wait for 60s");
        stall(60000);

        return retValue;

    }

    public void execute() {

        TestLog.debug("TestCase11: inside execute");

        if (caListener != null) {
            try {
                TestLog.debug("TestCase11: De-Registering CAStatusListener");
                VideoGuardManager.getInstance().deRegisterCAStatusListener(
                        caListener);
            } catch (InvalidParameterException e) {
                TestLog.debug("TestCase11: InvalidParameterException");
            }

        }
        caListener = null;

        if (purchaseSuccessfull && isBlocked) {
            try {

                historyInfoListAfter = XTVManager.getInstance()
                        .getHistoryInfoList(historyInfoFilter,
                                XTVSortType.EVENT_PURCHASE_DATE);

                if (historyInfoListAfter != null) {

                    listSizeAfter = historyInfoListAfter.size();
                    TestLog.debug("TestCase11: Historyinfolist size is : "
                            + listSizeAfter);

                    if (listSizeBefore == listSizeAfter) {
                        TestLog.debug("TestCase11: Event has not been viewed");
                        setResult(PASS);
                    } else if(listSizeBefore < listSizeAfter){
                        TestLog.debug("TestCase11: Event has been viewed");
                        setResult(FAIL);
                    }else if(listSizeBefore > listSizeAfter){
                        TestLog.debug("TestCase11: Mismatch in listsize");
                        setResult(FAIL);
                    }

                } else {
                    TestLog
                            .debug("TestCase11: History info list is not available");
                    setResult(FAIL);
                }
            } catch (Exception e) {
                TestLog.debug("TestCase11: Exception : " + e.getMessage());
                setResult(FAIL);
            }
        } else {
            TestLog
                    .debug("TestCase11: Purchase not successfull : TestCase failed");
            setResult(FAIL);
        }

    }

    public class CAStatusParentalListener implements CAStatusListener {

        public void caStatusChange(CAStatus caStatus, int purchaseStatus,
                Locator eventLocator, int notificationType) {

            TestLog.debug("TestCase11: Inside CAListener");

            if (notificationType == CANotificationType.CURRENT_EVENT) {
                TestLog
                        .debug("TestCase11: Got CA Status Change Notification For Current Event");

                try {
                    event = (DVBEvent) SIManager.getInstance().getServiceEvent(
                            eventLocator);
                } catch (Exception e) {
                    TestLog.debug("TestCase11: EXception : " + e.getMessage());

                }
                CAMessage caMsg = caStatus.getCAMessage();

                TestLog.debug("TestCase11: caMsg.getNumber()"
                        + caMsg.getNumber());

                if (caMsg.getNumber() == CAMessage.PARENTAL_RATING_EXCEEDED) {
                    TestLog
                            .debug("TestCase11: Got CA Status as PARENTAL_RATING_EXCEEDED");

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

                        TestLog.debug("TestCase11: passwordVerify = "
                                + passwordVerify);

                        if (passwordVerify) {

                            overrideRestriction = VideoGuardManager
                                    .getInstance()
                                    .overrideUserRestrictions(
                                            UserRestrictions.PARENTAL_SPENDING_LIMIT_MASK);

                            TestLog.debug("TestCase11: overrideRestriction = "
                                    + overrideRestriction);

                        } else {
                            TestLog
                                    .debug("TestCase11: Password verification failed");

                        }
                    }
                }

                if (caMsg.getNumber() == CAMessage.OFFER_FREE_PREVIEW) {
                    TestLog
                            .debug("TestCase11: Go CA Status as OFFER_FREE_PREVIEW");

                    if (!offerFreePreview) {
                        try {

                            TestLog
                                    .debug("TestCase11: Getting Purchase Option List");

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
                                                .debug("TestCase11: Got booking options");

                                        bookingOptions.setPPVData(purchase);

                                        xtvEventLocator = XTVManager
                                                .getInstance().addEventBooking(
                                                        event, bookingOptions);

                                        TestLog
                                                .debug("TestCase11: add eventbooking called");

                                        XTVManager
                                                .getInstance()
                                                .commitEventBooking(
                                                        xtvEventLocator,
                                                        BookingCommitOptions.IGNORE_ALL_CONFLICT);

                                        TestLog
                                                .debug("TestCase11: Commiteventbooking called");

                                        if (purchase != null) {
                                            TestLog
                                                    .debug("Purchase successfull");
                                            purchaseSuccessfull = true;

                                            service = event.getSerivce();

                                            TestLog
                                                    .debug("TestCase11: Block the present service");
                                            isBlocked = epgServiceList
                                                    .add(service);
                                            persistentStoreManager
                                                    .commit(EPGServiceList.LIST_CATEGORY_BLOCK);

                                            if (isBlocked) {
                                                TestLog
                                                        .debug("TestCase11: Present service has been blocked");
                                            } else {
                                                TestLog
                                                        .debug("TestCase11: Present service is not blocked");
                                            }

                                        } else {
                                            TestLog
                                                    .debug("TestCase11: Purchase failed");

                                            curTestCase.stall(50);
                                            TestLog
                                                    .debug("TestCase11: Wait for 0.05s");
                                        }

                                    } catch (VideoGuardException e) {

                                        TestLog
                                                .debug("TestCase11: ERR: Video Guard Exception : "
                                                        + e.getMessage());

                                        curTestCase.stall(50);
                                        TestLog
                                                .debug("TestCase11: Wait for 0.05s");

                                    } catch (InvalidParameterException e) {

                                        TestLog
                                                .debug("TestCase11: ERR: Invalid Parameter Exception : "
                                                        + e.getMessage());

                                        curTestCase.stall(50);
                                        TestLog
                                                .debug("TestCase11: Wait for 0.05s");

                                    }
                                } else {
                                    TestLog.debug("Not purchasable");

                                    curTestCase.stall(50);
                                    TestLog.debug("TestCase11: Wait for 0.05s");
                                }

                            } else {
                                TestLog
                                        .debug("TestCase11: Purchase Options List size is zero");

                            }

                        } catch (Exception e) {
                            TestLog.debug("TestCase11: General exception : "
                                    + e.getMessage());

                        }

                    }

                }
                if (caMsg.getNumber() == CAMessage.OFFER_PPV) {

                    TestLog.debug("Go CA Status as OFFER_PPV");

                    if (!offerPPV && !offerFreePreview) {

                        TestLog.debug("TestCase11: wait for next event");
                        offerPPV = true;

                        curTestCase.stall(event.getEventDuration());
                        TestLog.debug("Wait for (in ms):"
                                + event.getEventDuration());

                    }

                }
                if (caMsg.getNumber() == CAMessage.END_OF_PURCHASE_WINDOW) {
                    TestLog.debug("CAMessage as End of purchase window");
                    if (!endOfPurchaseWindow && !offerFreePreview) {
                        endOfPurchaseWindow = true;
                        TestLog.debug("TestCase11: wait for next event");
                        curTestCase.stall(event.getEventDuration());
                        TestLog.debug("Wait for (in ms):"
                                + event.getEventDuration());
                    }

                }

                if (caMsg.getNumber() == CAMessage.CHANNEL_BLOCKED) {
                    TestLog.debug("TestCase11: Got message as channel blocked");

                    if (!caBlocked) {
                        caBlocked = true;
                        curTestCase.stall((((event.getEventStartTime() * 1000)
                                + event.getEventDuration() - (EPGTime
                                .getUTCCurrentTime() * 1000)) + 30000));
                        TestLog.debug("TestCase11: Wait for event duration");
                        TestLog.debug("Wait for (in ms):"
                                + (((event.getEventStartTime() * 1000)
                                        + event.getEventDuration() - (EPGTime
                                        .getUTCCurrentTime() * 1000)) + 30000));
                    }

                }
                if (caMsg.getNumber() == CAMessage.NO_PURCHASE_INFO) {
                    TestLog
                            .debug("TestCase11: Got CA Status as NO_PURCHASE_INFO");

                }

            }
        }
    }

    public void unInit() {

        TestLog.debug("TestCase11: In TestCase11 unit");

        boolean removeAll = false;

        try {

            if (epgServiceList != null) {
                removeAll = epgServiceList.removeAll();

                if (removeAll) {
                    TestLog.debug("TestCase11: Removed all blocked channel");
                    persistentStoreManager
                            .commit(EPGServiceList.LIST_CATEGORY_BLOCK);
                } else {
                    TestLog
                            .debug("TestCase11: Couldnt remove all blocked channels");
                }
            }
        } catch (PersistentStoreException e) {
            TestLog.debug("TestCase11: PersistentStoreException in uninit");
        } catch (InvalidParameterException e) {

            TestLog.debug("TestCase11: ERR: Invalid Parameter : "
                    + e.getMessage());

        }

        serviceListFactory = null;

        epgServiceListFilter = null;

        compositeServiceFilter = null;

        persistentStoreManager = null;

        TestLog.debug("TestCase11: Destroying EPG service list");
        epgServiceList.destroy();

        if (caListener != null) {
            try {
                TestLog.debug("TestCase11: De-Registering CAStatusListener");
                VideoGuardManager.getInstance().deRegisterCAStatusListener(
                        caListener);
            } catch (InvalidParameterException e) {
                TestLog.debug("TestCase11: InvalidParameterException");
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

        bookingOptions = null;

        xtvEventLocator = null;

        persistentStoreManager = null;

    }
}
