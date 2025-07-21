/*****************************************************************************
 * Copyright (c) 2015  : Cisco Video Technologies India Pvt Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in Cisco Video Technologies India Pvt Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 *   Project Name       :    PVR         
 *   Task/Module Name   :    PDL_PVR
 *   File Name          :    PDL_PVR_DownloadGroupAssetHelper.java            
 *   Author             :    V B S Ravi R                   
 *   Date               :    DEC 08, 2015           
 *****************************************************************************/

package com.nds.droid.app.testcases.PDL_PVR;

import java.util.Hashtable;
import java.util.Vector;

import com.nds.core.content.Content;
import com.nds.core.content.ContentOriginType;
import com.nds.core.content.ContentSourceType;
import com.nds.droid.app.helper.Constants;
import com.nds.droid.app.helper.TimerListener;
import com.nds.droid.app.helper.TimerManager;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.EPGTime;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.appbase.Locator;
import com.nds.epg.globalsearch.ContentFilterConstants;
import com.nds.epg.globalsearch.ContentOriginFilter;
import com.nds.epg.globalsearch.DVRFilter;
import com.nds.epg.globalsearch.GlobalSearchException;
import com.nds.epg.globalsearch.GlobalSearchFilter;
import com.nds.epg.globalsearch.GlobalSearchListener;
import com.nds.epg.globalsearch.GlobalSearchManager;
import com.nds.epg.globalsearch.GlobalSearchProvider;
import com.nds.epg.globalsearch.GlobalSearchResultList;
import com.nds.epg.globalsearch.RetrievalConfig;
import com.nds.epg.globalsearch.RetrievalDirection;
import com.nds.epg.globalsearch.SearchFields;
import com.nds.epg.globalsearch.SearchFilter;
import com.nds.epg.globalsearch.SearchResultItem;
import com.nds.epg.globalsearch.SearchStatus;
import com.nds.epg.globalsearch.SortCriteria;
import com.nds.epg.globalsearch.SourceType;
import com.nds.epg.metadata.BaseOffer;
import com.nds.epg.metadata.ContentDelivery;
import com.nds.epg.metadata.ExtendedDescription;
import com.nds.epg.metadata.MetadataDescriptor;
import com.nds.epg.metadata.MetadataDescriptorList;
import com.nds.epg.metadata.MetadataException;
import com.nds.epg.metadata.MetadataFilterTypes;
import com.nds.epg.metadata.MetadataList;
import com.nds.epg.metadata.MetadataManager;
import com.nds.epg.metadata.MetadataPropertyType;
import com.nds.epg.metadata.MetadataRequest;
import com.nds.epg.metadata.MetadataRequestListener;
import com.nds.epg.metadata.MetadataRequestStatus;
import com.nds.epg.metadata.MetadataResponseEvent;
import com.nds.epg.metadata.ParamBag;
import com.nds.epg.metadata.RequestInfo;
import com.nds.epg.session.Session;
import com.nds.epg.session.SessionConfig;
import com.nds.epg.session.SessionException;
import com.nds.epg.session.SessionListener;
import com.nds.epg.session.SessionManager;
import com.nds.epg.session.SessionStatus;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.si.event.GroupContent;
import com.nds.epg.stream.StreamException;
import com.nds.epg.stream.StreamManager;
import com.nds.epg.xtvsi.BookingCommitOptions;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.BookingOptions;
import com.nds.epg.xtvsi.BookingType;
import com.nds.epg.xtvsi.CancelOption;
import com.nds.epg.xtvsi.IPEvent;
import com.nds.epg.xtvsi.PDLEvent;
import com.nds.epg.xtvsi.XTVEventLocator;
import com.nds.epg.xtvsi.XTVManager;

/**
 * Title: Download group asset of a group read from config,
 * 
 * 
 * 1) List Group asset required from config 2) Extract the Group title. 3) List
 * episodes of Group asset along with Title, Start time and Duration for
 * episodes. 4) Extract the series ID of Group event. 5) Set series id of group
 * to the group asset and down load the asset. Note: here search string(for eg.
 * "group21") will be configured in droid.cfg as per viasat CMDC config
 * 
 * 
 * 
 * 1) Start downloading theGroup episode.
 * 
 * 
 * 
 * validation: 1) Search for group is successful 2) Search for retrieval of
 * Group successful 3) Search for events of Group successful. 4) Query for
 * series ID successful. 5) Download of group asset successful.
 * 
 * 
 * 
 */
public class PDL_PVR_DownloadGroupAssetHelper implements GlobalSearchListener,
        SessionListener, MetadataRequestListener, TimerListener {

    private String TN;

    public static final int MAX_RESULTS = 100;
    private static final int PAGE_SIZE = 50;

    private GlobalSearchFilter gsFilter;
    private GlobalSearchFilter gsFilter1;
    private SortCriteria sortCriteria;
    private ContentOriginFilter[] originFilters = null;

    private GlobalSearchManager gsManger;
    private GlobalSearchProvider gsProvider;
    private GlobalSearchResultList gsResultList;

    private TimerManager timerManager;

    private DVRFilter[] dvrFilterArray;
    private int gsTotalResultCount = 0;

    private Locator groupLocator;
    private boolean groupListAvailable = false;
    private boolean groupEpisodesAvailable = false;
    private boolean nonNullEpisodeName = true;
    private boolean nonZeroEpisodeStartTime = true;
    private boolean nonZeroEpisodeDuration = true;
    private IPEvent requiredIPEvent = null;
    private SessionManager sessionMangr;
    private XTVManager xtvManager;
    private String deliveryURI;
    private BookingOptions bookingOptions;
    private PDLEvent pdlEvent;
    private IPEvent ipEvent;
    private SessionConfig sessionCfg;
    private Session session;
    private boolean noExceptionInBookingFlow = false;
    private IPEvent globalPdlIPEvent = null;
    private EventLocator requiredLocator = null;
    private long requiredOfferID;
    private MetadataManager mMgr;
    private RequestInfo requestInfo;
    private Hashtable hashtable;
    private ParamBag paramBag;
    private MetadataRequest metadataRequest;
    int sStatus = -1;
    private boolean downloadCompleted;
    private MetadataDescriptor metadataDescriptor;
    private boolean offerIdgot;
    private BaseOffer baseOffer;
    private boolean contentURLGot;
    private EventLocator pdlDownloadedEventLoc;
    private String groupTitle = null; // Group Title of Playback event
    private String gSeriesString;
    private int gSeriesId;
    private boolean gSeriesIdSuccess = false;
    private boolean queriedForSeriesId = false;
    private final static String SERIES_CLIENT_KEY = "ltvSeriesID";
    private boolean isGroupTitleFound = false;

    public PDL_PVR_DownloadGroupAssetHelper(String testCaseName) {

        this.TN = testCaseName;
    }

    /**
     * 1) List Group asset required from config 2) Extract the Group title. 3)
     * List episodes of Group asset along with Title, Start time and Duration
     * for episodes. 4) Extract the series ID of Group event. 5) Set series id
     * of group to the group asset and down load the asset. Note: here search
     * string(for eg. "group21") will be configured in droid.cfg as per viasat
     * CMDC config
     * 
     * @return is preparation successful.
     */
    public boolean prepareDownLoad() {
        boolean status = false;
        log(TN + " init started  ");

        timerManager = new TimerManager();

        try {
            timerManager.registerTimerListener(this);
        } catch (InvalidParameterException e) {
            TestLog
                    .info(TN
                            + "init, InvalidParameterException for registerTimerListener");
            e.printStackTrace();
        }

        // set origin filters
        originFilters = new ContentOriginFilter[1];
        setOriginFilter(originFilters);

        // set global search filters
        gsFilter = GlobalSearchFilter.getGlobalSearchFilter();
        gsFilterForGroup(gsFilter, originFilters);

        // set sort filters
        sortCriteria = new SortCriteria();
        setSortCriteria(sortCriteria);

        // perform search for listing group assets
        log(TN + " init, performSearch for Group List");
        performSearch(gsFilter, sortCriteria);

        status = true;

        log(TN + " init, end");

        return status;
    }

    /**
     * 1) Start downloading theGroup episode.
     */

    public void download() {
        log("download, entry");

        log("performDownloadAssets");
        log("requiredIPEvent" + requiredIPEvent);

        if (requiredIPEvent != null) {
            performDownloadAssets(requiredIPEvent);

        } else {
            log("requiredIPEvent is NULL");
        }

        log("download, end");
    }

    /**
     * validation: 1) Search for group is successful 2) Search for retrieval of
     * Group successful 3) Search for events of Group successful. 4) Query for
     * series ID successful. 5) Download of group asset successful.
     * 
     * @return is validation successful
     */
    public boolean validation() {
        boolean validationPassed = false;
        log("validation, start");

        log("validation, groupListAvailable = " + groupListAvailable);
        log("validation, groupEpisodesAvailable = " + groupEpisodesAvailable);
        log("validation, nonNullEpisodeName = " + nonNullEpisodeName);
        log("validation, nonZeroEpisodeStartTime = " + nonZeroEpisodeStartTime);
        log("validation, nonZeroEpisodeDuration = " + nonZeroEpisodeDuration);
        log("validation, gSeriesIdSuccess = " + gSeriesIdSuccess);

        log(" downloadCompleted = " + downloadCompleted);

        log(" groupTitle  = " + groupTitle);

        if (groupListAvailable && groupEpisodesAvailable && nonNullEpisodeName
                && nonZeroEpisodeStartTime && nonZeroEpisodeDuration
                && gSeriesIdSuccess && downloadCompleted && isGroupTitleFound) {
            log(" validation,  PASS");
            validationPassed = true;
        } else {
            log(" validation,  FAIL");

        }
        log("validation, end");
        return validationPassed;
    }

    private void setFilterForPlannerAsset() {
        log("setFilterForPlannerAsset, start");
        originFilters = new ContentOriginFilter[1];
        int[] origins = new int[1];

        // set origin filters to list pdl downloaded assets
        originFilters[0] = ContentOriginFilter
                .getContentOriginFilter(SourceType.RECORDED);
        origins[0] = ContentOriginType.LOCAL;
        originFilters[0].setOrigin(origins);
        log("origin filters set");

        dvrFilterArray = new DVRFilter[1];
        dvrFilterArray[0] = DVRFilter.getDVRFilter();
        dvrFilterArray[0]
                .setBookingType(ContentFilterConstants.CONTENT_BOOKING_TYPE_FILTER_DOWNLOAD);
        dvrFilterArray[0]
                .setEventStatus(ContentFilterConstants.EVENT_STATUS_DOWNLOADED_MASK
                        | ContentFilterConstants.EVENT_STATUS_FAILED_DOWNLOAD_MASK);
        dvrFilterArray[0]
                .setClassificationType(ContentFilterConstants.CONTENT_CLASSIFICATION_FILTER_MASK_REGULAR);
        log("dvrFilterArray set");

        gsFilter = GlobalSearchFilter.getGlobalSearchFilter();
        gsFilter.setContentOriginFilters(originFilters);
        gsFilter.setDVRFilters(dvrFilterArray);
        gsFilter.setSource(SourceType.ALL);
        gsFilter.setSearchLanguage("eng");
        gsFilter.setTimeLimit(Constants.WAIT_TIME_6_SEC);
        gsFilter.setMaxResults(MAX_RESULTS);
        gsFilter.setThreshold(MAX_RESULTS);
        sortCriteria = new SortCriteria();
        sortCriteria.setOrder(SortCriteria.SORT_ORDER_ASCENDING);
        sortCriteria.setType(SortCriteria.SORT_TYPE_START_TIME);

        log("setFilterForPlannerAsset, end");
    }

    private void setOriginFilter(ContentOriginFilter[] originFilters) {
        log("setOriginFilter, start");

        int[] origins = new int[1];

        // set origin filters
        originFilters[0] = ContentOriginFilter
                .getContentOriginFilter(SourceType.VOD);
        origins[0] = ContentOriginType.REMOTE_NETWORK;
        originFilters[0].setOrigin(origins);

        log(TN + " setOriginFilter, end");
    }

    /*
     * Set filters for doing group search
     */
    private void gsFilterForGroup(GlobalSearchFilter gsFilter,
            ContentOriginFilter[] originFilters) {
        log("gsFilterForGroup, start");

        gsFilter.setContentOriginFilters(originFilters);
        gsFilter.setResultElementType(SearchFilter.RESULT_ELEMENT_TYPE_GROUP);
        gsFilter.setSource(SourceType.ALL);
        gsFilter.setSearchLanguage("eng");
        gsFilter.setRegionId(PDL_PVRSuite.regionID);
        gsFilter.setCatalogueId(PDL_PVRSuite.catalogueID);
        gsFilter.setClassificationId(PDL_PVRSuite.classificationID);
        gsFilter.setTimeLimit(Constants.WAIT_TIME_3_SEC);
        gsFilter.setMaxResults(MAX_RESULTS);
        gsFilter.setThreshold(MAX_RESULTS);
        gsFilter.setSearchString(PDL_PVRSuite.searchString);
        gsFilter.setSearchField(SearchFields.TITLE);

        log(TN + " gsFilterForGroup, end");
    }

    /*
     * Set filters for doing group episode search
     */
    private void gsFilterForGroupEpisodes(GlobalSearchFilter gsFilter,
            ContentOriginFilter[] originFilters) {
        log(TN + " gsFilterForGroupEpisodes, start");

        gsFilter.setContentOriginFilters(originFilters);
        gsFilter
                .setResultElementType(SearchFilter.RESULT_ELEMENT_TYPE_INDIVIDUAL
                        | SearchFilter.RESULT_ELEMENT_TYPE_GROUP);
        gsFilter.setSource(SourceType.ALL);
        gsFilter.setSearchLanguage("eng");
        gsFilter.setRegionId(PDL_PVRSuite.regionID);
        gsFilter.setCatalogueId(PDL_PVRSuite.catalogueID);
        gsFilter.setTimeLimit(Constants.WAIT_TIME_3_SEC);
        gsFilter.setMaxResults(MAX_RESULTS);
        gsFilter.setThreshold(MAX_RESULTS);
        gsFilter.setSearchField(SearchFields.TITLE);
        try {
            gsFilter.setGroupContentLocator(groupLocator);
        } catch (IllegalArgumentException e) {
            log(TN
                    + "gsFilterForGroupEpisodes, IllegalArgumentException while setGroupContentLocator getMessage = "
                    + e.getMessage());

            e.printStackTrace();
        } catch (InvalidLocatorException e) {
            log(TN
                    + "gsFilterForGroupEpisodes, InvalidLocatorException while setGroupContentLocator getMessage = "
                    + e.getMessage());

            e.printStackTrace();
        }

        log(TN + " gsFilterForGroupEpisodes, end");
    }

    /*
     * Set filters for playing back group Episodes
     */
    private void gsFilterForPlaybackGroupEpisodes(GlobalSearchFilter gsFilter,
            ContentOriginFilter[] originFilters) {
        log(TN + "gsFilterForPlaybackGroupEpisodes, start");

        gsFilter.setContentOriginFilters(originFilters);
        gsFilter.setResultElementType(SearchFilter.RESULT_ELEMENT_TYPE_GROUP);
        gsFilter.setGroupType(GroupContent.GROUP_TYPE_SERIES
                | GroupContent.GROUP_TYPE_PRESENTATION);
        gsFilter.setSource(SourceType.ALL);
        gsFilter.setSearchLanguage("eng");
        gsFilter.setRegionId(PDL_PVRSuite.regionID);
        gsFilter.setCatalogueId(PDL_PVRSuite.catalogueID);
        gsFilter.setTimeLimit(Constants.WAIT_TIME_3_SEC);
        gsFilter.setMaxResults(MAX_RESULTS);
        gsFilter.setThreshold(MAX_RESULTS);
        gsFilter.setSearchField(SearchFields.TITLE);

        try {
            Locator[] locArr = new Locator[1];
            if (null != StreamManager.getInstance()) {
                if (null != StreamManager.getInstance().getStream()) {
                    if (null == StreamManager.getInstance().getStream()
                            .getCurrentDecoderEvent()) {
                        log(TN + " gsFilterForGroupEpisodes() Event is null");
                    }
                }
            }

            locArr[0] = StreamManager.getInstance().getStream()
                    .getCurrentDecoderEvent().getEventLocator();
            gsFilter.setLocators(locArr);
        } catch (IllegalArgumentException e) {
            log(TN
                    + "gsFilterForPlaybackGroupEpisodes, IllegalArgumentException while setGroupContentLocator getMessage = "
                    + e.getMessage());

            e.printStackTrace();
        } catch (com.nds.core.util.InvalidLocatorException e) {
            log(TN
                    + "gsFilterForPlaybackGroupEpisodes, InvalidLocatorException while setGroupContentLocator getMessage = "
                    + e.getMessage());

            e.printStackTrace();
        } catch (StreamException e) {
            log(TN
                    + "gsFilterForPlaybackGroupEpisodes, StreamException while setGroupContentLocator getMessage = "
                    + e.getMessage());

            e.printStackTrace();
        } catch (Exception e) {
            log(TN
                    + "gsFilterForPlaybackGroupEpisodes, Exception while setGroupContentLocator getMessage = "
                    + e.getMessage());

            e.printStackTrace();
        }

        log("gsFilterForPlaybackGroupEpisodes, end");
    }

    private void setSortCriteria(SortCriteria sortCriteria) {
        log("setSortCriteria, start");

        sortCriteria.setOrder(SortCriteria.SORT_ORDER_ASCENDING);
        sortCriteria.setType(SortCriteria.SORT_TYPE_SERIES_FIRST);

        log("setSortCriteria, end");
    }

    private void performSearch(GlobalSearchFilter gsFilter,
            SortCriteria sortCriteria) {
        log(TN + " performSearch, start");

        try {
            gsManger = GlobalSearchManager.getInstance();
            gsProvider = gsManger.getGlobalSearchProvider(gsFilter,
                    sortCriteria, this);

            log(TN + " performSearch, startSearch called");
            gsProvider.startSearch();

        } catch (GlobalSearchException e) {
            log(TN
                    + "performSearch, GlobalSearchException while startSearch = "
                    + e.getMessageId() + "e.getMessage: " + e.getMessage());
        } catch (IllegalArgumentException e) {
            log(TN
                    + "performSearch, IllegalArgumentException on getGlobalSearchProvider = "
                    + e.getMessage());
        }

        log(TN + " performSearch, end");
    }

    private void performDownloadAssets(IPEvent ipEvent) {
        log(TN + " performDownloadAssets, start");

        sessionMangr = SessionManager.getInstance();
        log(TN + " performDownloadAssets, registerSessionListener called");
        try {
            sessionMangr.registerSessionListener(this);
            xtvManager = XTVManager.getInstance();
        } catch (InvalidParameterException e) {
            log(TN
                    + ", InvalidParameterException while register session listener: "
                    + e.getMessageId() + "e.getMessage: " + e.getMessage());
        }
        try {

            // set catalogueID
            log(TN
                    + " performDownloadAssets, setEventCatalogID called, catalogueID = "
                    + PDL_PVRSuite.catalogueID);
            ipEvent.setEventCatalogID(PDL_PVRSuite.catalogueID);

            // set delivery URL
            log(TN + " performDownloadAssets, setEventURL called, URL = "
                    + deliveryURI);
            if (deliveryURI != null) {
                log(TN + " Setting event URL");
                ipEvent.setEventURL(deliveryURI);
            }

            log(TN + " Booking option");
            // set booking option and add event for booking
            bookingOptions = BookingOptions.getBookingOptions();

            log(TN + " Event Locator");
            EventLocator xtvEvtLoc = null;

            log(TN + " performDownloadAssets, setting booking options");
            bookingOptions.setProgressivePlaybackOption(true);
            bookingOptions.setBookingType(BookingType.CONTENT_DOWNLOAD);
            bookingOptions
                    .setOfferType(BookingOptions.PURCHASED_OFFER_TYPE_NONE);

            log(TN + " performDownloadAssets, ip event name = "
                    + ipEvent.getEventName());
            log(TN + " performDownloadAssets, ip event duration = "
                    + ipEvent.getEventDuration());
            log(TN + " performDownloadAssets, iP event rating = "
                    + ipEvent.getEventRating());
            log(TN + " performDownloadAssets, iP event rating = "
                    + ipEvent.getEventRating());

            log(TN + " performDownloadAssets, Booking Type = "
                    + bookingOptions.getBookingType());

            log(TN + " performDownloadAssets, Locator Type = "
                    + ipEvent.getEventLocator().getType());

            log(TN
                    + " performDownloadAssets, xtvManager.addEventBooking called");
            xtvEvtLoc = xtvManager.addEventBooking(ipEvent, bookingOptions);

            log(TN + " performDownloadAssets, addEventBooking, xtvEvtLoc = "
                    + xtvEvtLoc);

            log(TN + " performDownloadAssets, xtvManager.getXTVEvent called");
            pdlEvent = (PDLEvent) xtvManager.getXTVEvent(xtvEvtLoc);

            log(TN + " performDownloadAssets, PDL event name = "
                    + pdlEvent.getName());
            log(TN + " performDownloadAssets, PDL event duration = "
                    + pdlEvent.getEventDuration());
            log(TN + " performDownloadAssets, PDL event descriptor = "
                    + pdlEvent.getEventDescription());
            log(TN + " performDownloadAssets, PDL event rating = "
                    + pdlEvent.getEventRating());

            log(TN
                    + " performDownloadAssets, xtvManager.commitEventBooking called");
            xtvManager.commitEventBooking(pdlEvent.getEventLocator(),
                    BookingCommitOptions.IGNORE_DISK_CONFLICT);

            // configure session
            sessionCfg = SessionConfig.getSessionConfig();

            if (sessionCfg != null) {
                log(TN + " performDownloadAssets, setStartType called");
                sessionCfg.setStartType(SessionConfig.START_TYPE_IMMEDIATE);
            } else {
                log(TN + " performDownloadAssets, sessionCfg is null !!!!!");
            }

            // queue option
            log(TN + " performDownloadAssets, setQueueOption called");
            sessionCfg.setQueueOption(SessionConfig.QUEUE_OPTION_ADD_TO_BOTTOM);

            log(TN + " performDownloadAssets, setXTVEventLocator called");
            sessionCfg.setXTVEventLocator((XTVEventLocator) pdlEvent
                    .getEventLocator());

            log(TN
                    + " performDownloadAssets, createSession called >>>>>>>>>>>>>>>>>>>>");
            session = sessionMangr.createSession(sessionCfg);

            if (session != null) {
                log(TN
                        + " performDownloadAssets, session.start called >>>>>>>>>>>>>>>>>>>>>>");
                session.start(Session.START_OPTION_START_NOW);

            } else {
                log(TN
                        + " performDownloadAssets, createSession returned with NULL session !!!!!");
            }
            noExceptionInBookingFlow = true;
        } catch (InvalidParameterException e) {
            log(TN
                    + "performDownloadAssets, !!!!! InvalidParameterException = "
                    + e.getMessage());
        } catch (BookingException e) {
            log(TN + "performDownloadAssets, !!!!! BookingException = "
                    + e.getMessage() + "Id = " + e.getMessageId());
        } catch (IllegalArgumentException e) {
            log(TN + "performDownloadAssets, !!!!! IllegalArgumentException = "
                    + e.getMessage());
        } catch (InvalidLocatorException e) {
            log(TN + "performDownloadAssets, !!!!! InvalidLocatorException = "
                    + e.getMessage());
        } catch (SessionException e) {
            log(TN + "performDownloadAssets, !!!!! SessionException = "
                    + e.getMessage() + "ID = " + e.getExceptionId());
        }
        log(TN + " performDownloadAssets, end");
    }

    /*
     * When the event is triggered for Play back will get the stream change
     * notification. Call the filter settings for doing GS of playback episode
     * parameters.
     */
    public void streamStateChanged(int streamType, int newState) {

        log("Callback for streamstateChanged");
        log("StreamType : " + streamType + "and NewState : " + newState);

        log("Global search for getting episodes parent Name");

        // Get this episodes parent Name
        gsFilter1 = GlobalSearchFilter.getGlobalSearchFilter();
        gsFilterForPlaybackGroupEpisodes(gsFilter1, originFilters);

        // perform search for listing group episodes
        log("streamStateChanged, performSearch for Group Episodes");
        performSearch(gsFilter1, sortCriteria);

    }

    public void onGlobalSearchClose(GlobalSearchProvider globalSearchProvider,
            int status) {
        log("onGlobalSearchClose, start, status = " + status);

        if (status == SearchStatus.DISPOSE_SUCCESS) {
            log("onGlobalSearchClose, Search DISPOSE_SUCCESS");
        }

        log("onGlobalSearchClose, end");
    }

    public void onGlobalSearchError(GlobalSearchProvider globalSearchProvider,
            int status) {
        log("onGlobalSearchError, start, status = " + status);
    }

    public void onGlobalSearchExpand(GlobalSearchProvider globalSearchProvider,
            int status) {
        log("onGlobalSearchExpand, start, status = " + status);
    }

    public void onGlobalSearchRetrieval(
            GlobalSearchProvider globalSearchProvider, int status) {
        SearchResultItem gsResult;
        boolean episodeFetched = false;

        log("onGlobalSearchRetrieval, start, status = " + status);

        try {
            gsResultList = globalSearchProvider.getSearchResultList();
        } catch (GlobalSearchException e) {
            log(TN
                    + " onGlobalSearchRetrieval, GlobalSearchException getSearchResultList, id = "
                    + e.getMessageId());
        }

        if (gsResultList != null) {
            log("onGlobalSearchRetrieval, gsResultList.size = "
                    + gsResultList.size());
        }

        if ((gsResultList != null) && (gsResultList.size() > 0)) {

            for (int i = 0; i < gsResultList.size() && !episodeFetched; i++) {
                gsResult = (SearchResultItem) gsResultList.elementAt(i);

                if (gsResult != null) {
                    Content content = gsResult.getContent();

                    if (content != null) {
                        // enable below TestLog.info on failure to debug
                        log(TN + "onGlobalSearchRetrieval, Content Source = "
                                + content.getSource());

                        switch (content.getSource()) {

                        case ContentSourceType.TYPE_DOWNLOADED:
                            PDLEvent locPDLEvent = (PDLEvent) content;

                            log(TN
                                    + "onGlobalSearchRetrieval, <<<<<<< list of PDL downloaded assets >>>>>>>");

                            if (locPDLEvent.getName() != null) {
                                log(TN
                                        + "onGlobalSearchRetrieval, pdl downloaded event name = "
                                        + locPDLEvent.getName());
                                pdlDownloadedEventLoc = locPDLEvent
                                        .getEventLocator();

                            }
                            break;

                        case ContentSourceType.TYPE_GROUP:
                            groupListAvailable = true;

                            try {
                                GroupContent event = (GroupContent) content;
                                groupLocator = event.getLocator();

                                log(TN
                                        + "onGlobalSearchRetrieval, groupLocator = "
                                        + groupLocator);
                                if (null != event.getTitle()) {
                                    log(TN
                                            + "onGlobalSearchRetrieval, group title["
                                            + i + "] = " + event.getTitle());
                                    groupTitle = event.getTitle();

                                    if (null != groupTitle) {
                                        isGroupTitleFound = true;
                                    }

                                }
                            } catch (Exception e) {
                                log(TN
                                        + "onGlobalSearchRetrieval, execption onGlobalSearchRetrieval "
                                        + e.getMessage());
                            }

                            log(TN
                                    + "onGlobalSearchRetrieval, start, groupListAvailable = "
                                    + groupListAvailable);

                            // perform search to get episodes of group if group
                            // list is available

                            // set global search filters
                            gsFilter1 = GlobalSearchFilter
                                    .getGlobalSearchFilter();
                            gsFilterForGroupEpisodes(gsFilter1, originFilters);

                            // perform search for listing group episodes
                            log(TN
                                    + "onGlobalSearchRetrieval, performSearch for Group Episodes");
                            performSearch(gsFilter1, sortCriteria);

                            break;

                        case ContentSourceType.TYPE_VOD:
                            log(TN + "onGlobalSearchRetrieval, TYPE_VOD ");
                            episodeFetched = true;
                            groupEpisodesAvailable = true;

                            IPEvent event = (IPEvent) content;
                            try {
                                globalPdlIPEvent = event;
                                requiredIPEvent = globalPdlIPEvent;
                                locPDLEvent = (PDLEvent) content;
                                if (locPDLEvent.getName() != null) {
                                    log(TN
                                            + "onGlobalSearchRetrieval, pdl downloaded event name = "
                                            + locPDLEvent.getName());
                                    pdlDownloadedEventLoc = locPDLEvent
                                            .getEventLocator();

                                }
                            } catch (Exception e) {
                                log(TN
                                        + "onGlobalSearchRetrieval, execption onGlobalSearchRetrieval in first Try "
                                        + e.getMessage());
                            }
                            try {

                                // gIpEvent = event; // later used for booking
                                requiredLocator = globalPdlIPEvent
                                        .getEventLocator(); // later used for
                                // booking
                                log("onGlobalSearchRetrieval, IP requiredLocator = "
                                        + requiredLocator);

                                // get episodes title
                                if (null != event.getEpisodeTitle()) {
                                    log(TN
                                            + "onGlobalSearchRetrieval, Episode title = "
                                            + event.getEpisodeTitle());
                                } else {
                                    nonNullEpisodeName = false;
                                }

                                // get episodes start time
                                if (event.getEventStartTime() != 0) {
                                    log(TN
                                            + "onGlobalSearchRetrieval, Episode start time = "
                                            + event.getEventStartTime()
                                            + "[hrs:min:sec]["
                                            + EPGTime.getHour(event
                                                    .getEventStartTime())
                                            + ":"
                                            + EPGTime.getMinute(event
                                                    .getEventStartTime())
                                            + ":"
                                            + EPGTime.getSecond(event
                                                    .getEventStartTime())
                                            + "]"
                                            + "[doy:dom:dow]["
                                            + EPGTime.getDayOfYear(event
                                                    .getEventStartTime())
                                            + ":"
                                            + EPGTime.getDayOfMonth(event
                                                    .getEventStartTime())
                                            + ":"
                                            + EPGTime.getDayOfWeek(event
                                                    .getEventStartTime()) + "]");

                                } else {
                                    log(TN
                                            + "onGlobalSearchRetrieval, ZERO :( Episode start time = "
                                            + event.getEventStartTime());
                                    nonZeroEpisodeStartTime = false;
                                }

                                // get episodes duration
                                if (event.getEventDuration() != 0) {
                                    log(TN
                                            + " onGlobalSearchRetrieval, Episode duration = "
                                            + event.getEventDuration());
                                } else {
                                    log(TN
                                            + " onGlobalSearchRetrieval, ZERO :( Episode duration = "
                                            + event.getEventDuration());
                                    nonZeroEpisodeDuration = false;
                                }

                            } catch (Exception e) {
                                log(TN
                                        + " onGlobalSearchRetrieval, execption onGlobalSearchRetrieval "
                                        + e.getMessage());
                            }

                            if (requiredLocator != null) {
                                log(TN
                                        + " onGlobalSearchRetrieval, starts RMD Query for offer and content url");
                                performRmdQueryToGetOfferID(requiredLocator);

                                cleanupRmdQuery();
                                this.queriedForSeriesId = true;
                                performRmdQueryToGetSeriesID(requiredLocator);
                            }

                            break;

                        default:
                            log(TN + " onGlobalSearchRetrieval, default case");
                            break;
                        }
                    }
                } else {
                    log(TN + " onGlobalSearchRetrieval, NULL gsResult");
                }
            }
        }
    }

    private void performRmdQueryToGetOfferID(EventLocator eventLocator) {
        log(TN + " performRmdQueryToGetOfferID, start");
        log(TN + " performRmdQueryToGetOfferID, gEventLoc = " + eventLocator);

        if (eventLocator != null) {
            mMgr = MetadataManager.getInstance();
            requestInfo = mMgr.createRequestInfo();
            int[] paramArr = new int[1];
            hashtable = new Hashtable();

            log(TN + " performRmdQueryToGetOfferID, regionID = "
                    + PDL_PVRSuite.regionID);
            log(TN + " performRmdQueryToGetOfferID, catalogueID = "
                    + PDL_PVRSuite.catalogueID);
            log(TN + " performRmdQueryToGetOfferID, currency = "
                    + PDL_PVRSuite.currency);
            log(TN + " performRmdQueryToGetOfferID, ca_system_id = "
                    + PDL_PVRSuite.caSystemID);

            hashtable.put(new Integer(MetadataFilterTypes.REGION_ID),
                    PDL_PVRSuite.regionID);
            hashtable.put(new Integer(MetadataFilterTypes.TYPE_CATALOGUE_ID),
                    new Integer(PDL_PVRSuite.catalogueID).toString());
            hashtable.put(new Integer(MetadataFilterTypes.CURRENCY),
                    new String(PDL_PVRSuite.currency));
            hashtable.put(new Integer(MetadataFilterTypes.CA_SYSTEM_ID),
                    new Long(PDL_PVRSuite.caSystemID));
            hashtable.put(new Integer(MetadataFilterTypes.LOCATOR),
                    eventLocator);

            try {
                log(TN + " performRmdQueryToGetOfferID, setRequestData called");
                requestInfo.setRequestData(RequestInfo.CONTENT_OFFER_LIST,
                        hashtable);

                paramArr[0] = MetadataPropertyType.PROPERTY_BASE_OFFER;

                log(TN + " performRmdQueryToGetOfferID, createParamBag called");
                paramBag = mMgr.createParamBag(paramArr);

                log(TN
                        + " performRmdQueryToGetOfferID, createMetadataRequest called");
                metadataRequest = mMgr.createMetadataRequest(requestInfo,
                        paramBag);

                log(TN
                        + " performRmdQueryToGetOfferID, registerMetadataRequestListener called");
                metadataRequest.registerMetadataRequestListener(this);

                log(TN
                        + " performRmdQueryToGetOfferID, metadataRequest.send called >>>>>>>>>>>>>>>>>>>>>>>");
                metadataRequest.send();

            } catch (IllegalArgumentException e) {
                log(TN
                        + " performRmdQueryToGetOfferID, !!!!! IllegalArgumentException = "
                        + e.getMessage());
            } catch (MetadataException e) {
                log(TN
                        + " performRmdQueryToGetOfferID, !!!!! MetadataException = "
                        + e.getMessageId());
            }

        } else {
            log(TN
                    + " performRmdQueryToGetOfferID, event locatore is null !!!!!");
        }

        log(TN + " performRmdQueryToGetOfferID, end");
    }

    public void onGlobalSearchStart(GlobalSearchProvider globalSearchProvider,
            int status) {
        log("onGlobalSearchStart start, status = " + status);

        if (status == SearchStatus.INITIATED) {
            log("onGlobalSearchStart, Search INITIATED");
        }

        if (status == SearchStatus.IN_PROGRESS) {
            log("onGlobalSearchStart, Search IN_PROGRESS");
        }

        if (status == SearchStatus.COMPLETED) {
            log("onGlobalSearchStart, Search COMPLETED");

            try {
                gsTotalResultCount = globalSearchProvider.getResultCount();
                log("onGlobalSearchStart, gsTotalResultCount = "
                        + gsTotalResultCount);

                if (gsTotalResultCount > 0) {
                    RetrievalConfig retrievalConfig = new RetrievalConfig();
                    retrievalConfig.setSize(PAGE_SIZE);
                    retrievalConfig.setDirection(RetrievalDirection.FIRST_PAGE);

                    globalSearchProvider.retrievePage(retrievalConfig);
                } else {
                    log("onGlobalSearchStart, ZERO result count");

                    // stop incase result = 0
                    try {
                        log(TN
                                + "onGlobalSearchRetrieval, gsProvider.stopSearch called");
                        gsProvider.stopSearch();
                    } catch (GlobalSearchException e) {
                        log(TN
                                + "onGlobalSearchRetrieval, GlobalSearchException for gsProvider.stopSearch = "
                                + e.getMessage());
                    }
                }
            } catch (GlobalSearchException e) {
                log(TN
                        + "onGlobalSearchStart, GlobalSearchException : while gsTotalResultCount or retrievePage "
                        + e.getMessageId() + " message " + e.getMessage());
            } catch (IllegalArgumentException e) {
                log(TN
                        + "onGlobalSearchStart, IllegalArgumentException : while retrievePage "
                        + e.getMessage());
            }
        }
    }

    public void onGlobalSearchStop(GlobalSearchProvider globalSearchProvider,
            int status) {

        log("onGlobalSearchStop, start status = " + status);

        if (status == SearchStatus.STOP_SUCCESS) {
            log("onGlobalSearchStop, Search STOP_SUCCESS");
        }

        if (status == SearchStatus.STOP_FAILED) {
            log("onGlobalSearchStop, Search STOP_FAILED");
        }

        try {
            log("onGlobalSearchStop, gsProvider.dispose called");
            gsProvider.dispose();
        } catch (GlobalSearchException e) {
            log(TN
                    + "onGlobalSearchStop, GlobalSearchException for gsProvider.dispose = "
                    + e.getMessage());
        }

        log("onGlobalSearchStop, end");
    }

    public void cleanup() {
        log("cleanup, start");

        if (gsProvider != null) {
            try {
                log("cleanup, gsProvider.dispose called");
                gsProvider.dispose();
            } catch (GlobalSearchException e) {
                log("cleanup, GlobalSearchException" + e.getMessageId());
            }
        }

        gsFilter = null;
        gsFilter1 = null;
        sortCriteria = null;
        originFilters = null;
        gsManger = null;
        gsProvider = null;
        gsResultList = null;
        cleanupRmdSeriesIDQuery();
        deletePdlDownloadedAsset();

        System.gc();

        log("cleanup, end");
    }

    private void cleanupRmdSeriesIDQuery() {
        log("cleanupRmdSeriesIDQuery, start");

        cleanupRmdQuery();

        log("cleanupRmdSeriesIDQuery, end");
    }

    public void sessionStatusChanged(Session session,
            SessionStatus sessionStatus) {
        log(TN + "sessionStatusChanged, start <<<<<<<<<<<<<<<<<<<<<<<<<");

        printSessionStatus(sessionStatus);

        if ((sessionStatus.getSessionStatus() == SessionStatus.DESTROYED)
                && (noExceptionInBookingFlow == true)) {
            cleanupBooking();

            ipEvent = (IPEvent) requiredIPEvent;
            log(" ipEvent.getEventName " + ipEvent.getEventName());
            setFilterForPlannerAsset();
            performSearch(gsFilter, sortCriteria);
            if (ipEvent.getEventName() != null) {
                log("sessionStatusChanged, pdl downloaded event name = "
                        + ipEvent.getEventName());
                pdlDownloadedEventLoc = ipEvent.getEventLocator();

            }

        }

        log("sessionStatusChanged, end");

    }

    private void cleanupBooking() {
        bookingOptions = null;
        sessionCfg = null;
    }

    private void printSessionStatus(SessionStatus sessionStatus) {
        log(TN + " printSessionStatus, sessionStatus = "
                + sessionStatus.getSessionStatus());

        if (sStatus == sessionStatus.getSessionStatus()) {
            return;
        }
        sStatus = sessionStatus.getSessionStatus();
        switch (sessionStatus.getSessionStatus()) {
        case SessionStatus.PENDING:
            log(TN + " printSessionStatus, SessionStatus.PENDING = "
                    + SessionStatus.PENDING);
            break;

        case SessionStatus.STARTED:
            log(TN + " printSessionStatus, SessionStatus.STARTED = "
                    + SessionStatus.STARTED);
            break;

        case SessionStatus.STOPPED:
            sStatus = -1;
            log(TN + " printSessionStatus, SessionStatus.STOPPED = "
                    + SessionStatus.STOPPED);
            break;

        case SessionStatus.DOWNLOAD_PROGRESS:
            log(TN + " printSessionStatus, SessionStatus.DOWNLOAD_PROGRESS = "
                    + SessionStatus.DOWNLOAD_PROGRESS);
            break;

        case SessionStatus.ERROR_OCCURED:
            sStatus = -1;
            log(TN + "printSessionStatus, SessionStatus.ERROR_OCCURED = "
                    + SessionStatus.ERROR_OCCURED);
            break;

        case SessionStatus.WAITING_FOR_RETRY:
            sStatus = -1;
            log(TN + " printSessionStatus, SessionStatus.WAITING_FOR_RETRY = "
                    + SessionStatus.WAITING_FOR_RETRY);
            break;

        case SessionStatus.RETRY_ATTEMPT:
            sStatus = -1;
            log(TN + " printSessionStatus, SessionStatus.RETRY_ATTEMPT = "
                    + SessionStatus.RETRY_ATTEMPT);
            break;

        case SessionStatus.TRANSFER_COMPLETED:
            sStatus = -1;
            log(TN + " printSessionStatus, SessionStatus.TRANSFER_COMPLETED = "
                    + SessionStatus.TRANSFER_COMPLETED);

            break;

        case SessionStatus.DESTROYED:
            sStatus = -1;
            log(TN + " printSessionStatus, SessionStatus.DESTROYED = "
                    + SessionStatus.DESTROYED);
            break;

        case SessionStatus.REDIRECT_ATTEMPT:
            sStatus = -1;
            log(TN + " printSessionStatus, SessionStatus.REDIRECT_ATTEMPT = "
                    + SessionStatus.REDIRECT_ATTEMPT);
            break;

        case SessionStatus.TRANSFER_SUMMARY:
            sStatus = -1;
            log(TN + " printSessionStatus, SessionStatus.TRANSFER_SUMMARY = "
                    + SessionStatus.TRANSFER_SUMMARY);
            downloadCompleted = true;
            break;

        default:
            sStatus = -1;
            log(TN + " printSessionStatus, default value !!!!!");
            break;

        }
    }

    public void notifyMetadataResponse(MetadataResponseEvent responseEvent) {
        MetadataRequestStatus reqStatus = null;
        MetadataDescriptorList mdList = null;

        log(TN + "notifyMetadataResponse, start <<<<<<<<<<<<<<<<<<<<<<<<");

        if (responseEvent != null) {
            reqStatus = responseEvent.getRequestStatus();

            if (reqStatus != null) {
                log(TN + "notifyMetadataResponse, reqStatus.getStatus = "
                        + reqStatus.getStatus());

                switch (reqStatus.getStatus()) {
                case MetadataRequestStatus.SUCCESS:
                    // Get the metadatadescriptor list.
                    mdList = responseEvent.getDescriptorList();
                    if (mdList != null) {
                        log(TN + "notifyMetadataResponse, mdList.Size = "
                                + mdList.size());
                        if (mdList.size() > 0) {
                            try {
                                metadataDescriptor = (MetadataDescriptor) mdList
                                        .elementAt(0);

                                if (queriedForSeriesId) {
                                    log("notifyMetadataResponse, <<<<<< for Series ID request >>>>>>");
                                    // synopsis & short synopsis
                                    getSeriesIdMetadata(metadataDescriptor);

                                }
                                // cleanup Series ID RMD request
                                // cleanupRmdSeriesIDQuery();

                                if (offerIdgot == false) {
                                    log(TN
                                            + "notifyMetadataResponse, <<<<<< for OfferId request >>>>>>");
                                    // offer id
                                    getOfferIdMetadata(metadataDescriptor);
                                } else if (offerIdgot == true) {
                                    log(TN
                                            + "notifyMetadataResponse, <<<<<< for OfferId request >>>>>>");
                                    // delivery id
                                    getDeliveryUrlMetadata(metadataDescriptor);
                                }

                            } catch (IllegalArgumentException e) {
                                log(TN
                                        + "notifyMetadataResponse, !!!!! IllegalArgumentException = "
                                        + e.getMessage());
                            }
                        } else {
                            log(TN
                                    + "notifyMetadataResponse, mdList.size() ise ZERO !!!!!");
                        }
                    } else {
                        log(TN + "notifyMetadataResponse, mdList is null !!!!!");
                    }
                    break;

                case MetadataRequestStatus.FAILURE:
                    log(TN
                            + "notifyMetadataResponse, FAILURE mdReqSt.getStatus = "
                            + reqStatus.getStatus());
                    break;

                case MetadataRequestStatus.PARTIAL:
                    log(TN
                            + "notifyMetadataResponse, PARTIAL mdReqSt.getStatus = "
                            + reqStatus.getStatus());
                    break;

                case MetadataRequestStatus.TIMEDOUT:
                    log(TN
                            + "notifyMetadataResponse, TIMEDOUT mdReqSt.getStatus = "
                            + reqStatus.getStatus());
                    break;

                default:
                    log(TN
                            + "notifyMetadataResponse, !!!!! default mdReqSt.getStatus = "
                            + reqStatus.getStatus());
                    break;
                }
            } else {
                log(TN + "notifyMetadataResponse, reqStatus is null !!!!!");
            }
        } else {
            log(TN + "notifyMetadataResponse, responseEvent is null !!!!!");
        }

        log("notifyMetadataResponse, end");
    }

    private void getOfferIdMetadata(MetadataDescriptor metadataDescriptor) {
        try {
            baseOffer = (BaseOffer) metadataDescriptor
                    .getProperty(MetadataPropertyType.PROPERTY_BASE_OFFER);
            offerIdgot = true;
            requiredOfferID = baseOffer.getOfferId();
            cleanupOfferRequest();
            log(TN
                    + "getOfferIdMetadata, performRmdQueryToGetContentUrl called");
            performRmdQueryToGetContentUrl();

        } catch (IllegalArgumentException e) {
            e.printStackTrace();
        } catch (MetadataException e) {
            e.printStackTrace();
        }
    }

    private void performRmdQueryToGetContentUrl() {
        log("performRmdQueryToGetContentUrl, start");
        log("performRmdQueryToGetContentUrl, gOfferId = " + requiredOfferID);

        if (requiredLocator != null) {
            mMgr = MetadataManager.getInstance();
            requestInfo = mMgr.createRequestInfo();
            int[] paramArr = new int[1];
            hashtable = new Hashtable();

            log("performRmdQueryToGetContentUrl, regionID = "
                    + PDL_PVRSuite.regionID);
            log("performRmdQueryToGetContentUrl, catalogueID = "
                    + PDL_PVRSuite.catalogueID);
            log("performRmdQueryToGetContentUrl, currency = "
                    + PDL_PVRSuite.currency);
            log("performRmdQueryToGetContentUrl, ca_system_id = "
                    + PDL_PVRSuite.caSystemID);

            hashtable.put(new Integer(MetadataFilterTypes.REGION_ID),
                    PDL_PVRSuite.regionID);
            hashtable.put(new Integer(MetadataFilterTypes.TYPE_CATALOGUE_ID),
                    new Integer(PDL_PVRSuite.catalogueID).toString());
            hashtable.put(new Integer(MetadataFilterTypes.CURRENCY),
                    new String(PDL_PVRSuite.currency));
            hashtable.put(new Integer(MetadataFilterTypes.CA_SYSTEM_ID),
                    new Long(PDL_PVRSuite.caSystemID));
            hashtable.put(new Integer(MetadataFilterTypes.LOCATOR),
                    requiredLocator);
            hashtable.put(new Integer(MetadataFilterTypes.OFFER_ID), new Long(
                    requiredOfferID));

            try {
                log(TN
                        + " performRmdQueryToGetContentUrl, setRequestData called");
                requestInfo.setRequestData(RequestInfo.CONTENT_DELIVERY,
                        hashtable);

                paramArr[0] = MetadataPropertyType.PROPERTY_CONTENT_URI;

                log(TN
                        + " performRmdQueryToGetContentUrl, createParamBag called");
                paramBag = mMgr.createParamBag(paramArr);

                log(TN
                        + " performRmdQueryToGetContentUrl, createMetadataRequest called");
                metadataRequest = mMgr.createMetadataRequest(requestInfo,
                        paramBag);

                log(TN
                        + " performRmdQueryToGetContentUrl, registerMetadataRequestListener called");
                metadataRequest.registerMetadataRequestListener(this);

                log(TN
                        + " performRmdQueryToGetContentUrl, metadataRequest.send called >>>>>>>>>>>>>>>>>>>>>>>");
                metadataRequest.send();

            } catch (IllegalArgumentException e) {
                log(TN
                        + " performRmdQueryToGetContentUrl, !!!!! IllegalArgumentException = "
                        + e.getMessage());
            } catch (MetadataException e) {
                log(TN
                        + " performRmdQueryToGetContentUrl, !!!!! MetadataException = "
                        + e.getMessageId());
            }

        } else {
            log(TN
                    + " performRmdQueryToGetContentUrl, event locatore is null !!!!!");
        }

        log(TN + " performRmdQueryToGetContentUrl, end");
    }

    private void performRmdQueryToGetSeriesID(EventLocator eventLocator) {
        log(TN + " performRmdQueryToGetSeriesID, start");
        log(TN + " performRmdQueryToGetSeriesID, eventLocator = "
                + eventLocator);

        if (eventLocator != null) {
            mMgr = MetadataManager.getInstance();
            requestInfo = mMgr.createRequestInfo();
            int[] paramArr = new int[1];
            hashtable = new Hashtable();

            log(TN + " performRmdQueryToGetSeriesID, regionID = "
                    + PDL_PVRSuite.regionID);
            log(TN + " performRmdQueryToGetSeriesID, catalogueID = "
                    + PDL_PVRSuite.catalogueID);
            log(TN + " performRmdQueryToGetSeriesID, currency = "
                    + PDL_PVRSuite.currency);
            log(TN + " performRmdQueryToGetSeriesID, ca_system_id = "
                    + PDL_PVRSuite.caSystemID);

            hashtable.put(new Integer(MetadataFilterTypes.REGION_ID),
                    PDL_PVRSuite.regionID);
            hashtable.put(new Integer(MetadataFilterTypes.TYPE_CATALOGUE_ID),
                    new Integer(PDL_PVRSuite.catalogueID).toString());
            hashtable.put(new Integer(MetadataFilterTypes.CURRENCY),
                    new String(PDL_PVRSuite.currency));
            hashtable.put(new Integer(MetadataFilterTypes.CA_SYSTEM_ID),
                    new Long(PDL_PVRSuite.caSystemID));
            hashtable.put(new Integer(MetadataFilterTypes.LOCATOR),
                    eventLocator);

            try {
                log(TN + " performRmdQueryToGetSeriesID, setRequestData called");
                requestInfo.setRequestData(RequestInfo.CONTENT_DETAIL,
                        hashtable);

                paramArr[0] = MetadataPropertyType.PROPERTY_EXTENDED_DESCRIPTION_LIST;

                log(TN + " performRmdQueryToGetSeriesID, createParamBag called");
                paramBag = mMgr.createParamBag(paramArr);

                log(TN
                        + " performRmdQueryToGetSeriesID, createMetadataRequest called");
                metadataRequest = mMgr.createMetadataRequest(requestInfo,
                        paramBag);

                log(TN
                        + " performRmdQueryToGetSeriesID, registerMetadataRequestListener called");
                metadataRequest.registerMetadataRequestListener(this);

                log(TN
                        + " performRmdQueryToGetSeriesID, metadataRequest.send called >>>>>>>>>>>>>>>>>>>>>>>");
                metadataRequest.send();

            } catch (IllegalArgumentException e) {
                log(TN
                        + " performRmdQueryToGetSeriesID, !!!!! IllegalArgumentException = "
                        + e.getMessage());
            } catch (MetadataException e) {
                log(TN
                        + " performRmdQueryToGetSeriesID, !!!!! MetadataException = "
                        + e.getMessageId());
            }

        } else {
            log(TN
                    + " performRmdQueryToGetSeriesID, event locatore is null !!!!!");
        }

        log(TN + " performRmdQueryToGetSeriesID, end");
    }

    private String extractSeriesId(Vector extendedDes) {
        String strSeriesId = null;

        String clientConfiguredSeriesIdKey = SERIES_CLIENT_KEY;

        if (clientConfiguredSeriesIdKey != null) {
            for (int i = 0; i < extendedDes.size(); i++) {
                ExtendedDescription description = (ExtendedDescription) extendedDes
                        .elementAt(i);
                String key = (String) description.getKey();

                if (clientConfiguredSeriesIdKey.equals(key)
                        && description.getValue() != null) {
                    strSeriesId = description.getValue();
                }
            }
        }
        return strSeriesId;
    }

    private void getSeriesIdMetadata(MetadataDescriptor metadataDescriptor) {
        ExtendedDescription extDesc = null;

        Vector extendedDesList = new Vector();
        // IModel iModel = (IModel) metadataDescriptor;

        log(TN + "  getSeriesIdMetadata, start");

        try {
            log(TN + "  getSeriesIdMetadata, 1 metadataDescriptor: "
                    + metadataDescriptor);

            // eventLocator = (EventLocator) metadataDescriptor.getLocator();

            log(TN
                    + "   meta data list "
                    + metadataDescriptor
                            .getProperty(MetadataPropertyType.PROPERTY_EXTENDED_DESCRIPTION_LIST));

            MetadataList meataDataList = (MetadataList) metadataDescriptor
                    .getProperty(MetadataPropertyType.PROPERTY_EXTENDED_DESCRIPTION_LIST);

            for (int i = 0; i < meataDataList.size(); i++) {
                extendedDesList.addElement(meataDataList.get(i));
            }

            log(TN + " getSeriesIdMetadata, 2.111  extDesc: " + extDesc);
            gSeriesString = extractSeriesId(extendedDesList);

            log(TN + " getSeriesIdMetadata, 3  gSeriesString: " + gSeriesString);
            gSeriesId = Integer.parseInt(gSeriesString);
            log(TN + " getSeriesIdMetadata, 4");
            log(TN + " getSeriesIdMetadata, gSeriesId after conversion "
                    + gSeriesId);

            if ((gSeriesId != 0)) {
                log(TN + " getSeriesIdMetadata, gSeriesId = " + gSeriesId);
                gSeriesIdSuccess = true;
                this.queriedForSeriesId = false;
                requiredIPEvent.setSeriesID(gSeriesId);
                // call Series id rmd query dispose here
                log(TN + " getSeriesIdMetadata, cleanupRmdSeriesIDQuery called");
                cleanupRmdSeriesIDQuery();

                log(TN + " getSeriesIdMetadata, waiting for 60 sec");

                timerManager.setWaitTime(Constants.WAIT_TIME_60_SEC);

            }
        } catch (IllegalArgumentException e) {
            log(TN
                    + " IllegalArgumentException on getProperty for Series ID !!!!! = "
                    + e.getMessage());
        } catch (MetadataException e) {
            log(TN + " MetadataException on getProperty for Series ID !!!!! = "
                    + e.getMessageId());
        } catch (Exception e) {
            log(TN + " Exception on getProperty for Series ID !!!!! = "
                    + e.getMessage());
        }

        log(TN + " getSeriesIdMetadata, end");
    }

    private void cleanupOfferRequest() {
        log(TN + " cleanupOfferRequest, start");

        cleanupRmdQuery();

        log(TN + " cleanupOfferRequest, end");
    }

    private void cleanupRmdQuery() {
        log(TN + " cleanupRmdQuery, start");

        if (metadataRequest != null) {
            try {
                log(TN + "cleanupRmdQuery, metadataRequest.destroy called");
                metadataRequest.destroy();
            } catch (MetadataException e) {
                log(TN
                        + "cleanupRmdQuery, !!!!! MetadataException on destroy = "
                        + e.getMessageId());
            }
        }

        if (paramBag != null) {
            log(TN + " cleanupRmdQuery, parambag.destroy called");
            paramBag.destroy();
        }

        mMgr = null;
        metadataRequest = null;
        requestInfo = null;
        hashtable = null;
        paramBag = null;
        metadataDescriptor = null;

        log(TN + " cleanupRmdQuery, end");
    }

    private void getDeliveryUrlMetadata(MetadataDescriptor metadataDescriptor2) {
        ContentDelivery deliveryList = null;

        log(TN + " getDeliveryUrlMetadata, start");

        try {
            deliveryList = (ContentDelivery) metadataDescriptor
                    .getProperty(MetadataPropertyType.PROPERTY_CONTENT_INSTANCE_DELIVERY);

            if (deliveryList != null) {
                log(TN
                        + "getDeliveryUrlMetadata, deliveryList.getDeliveryType = "
                        + deliveryList.getDeliveryType());
                deliveryURI = deliveryList.getUri();
                contentURLGot = true;

                log(TN + "getDeliveryUrlMetadata, deliveryList getUri = "
                        + deliveryList.getUri() + ", contentURLGot = "
                        + contentURLGot);

                log(TN
                        + "getDeliveryUrlMetadata, cleanupRmdDeliveryURLQuery called");
                cleanupRmdDeliveryURLQuery();

                log(TN
                        + " onGlobalSearchRetrieval, onGlobalSearchRetrieval,calling performRmdQueryToGetSeriesID");

            } else {
                log(TN + "getDeliveryUrlMetadata, deliveryList is null !!!!!");
            }
        } catch (IllegalArgumentException e) {
            log(TN
                    + "IllegalArgumentException on getProperty for delivery url !!!!! = "
                    + e.getMessage());
        } catch (MetadataException e) {
            log(TN
                    + "MetadataException on getProperty for delivery url !!!!! = "
                    + e.getMessageId());
        }

        log(TN + "  getDeliveryUrlMetadata, end");
    }

    private void cleanupRmdDeliveryURLQuery() {
        log(TN + " cleanupRmdDeliveryURLQuery, start");

        cleanupRmdQuery();

        log(TN + "  cleanupRmdDeliveryURLQuery, end");

    }

    private void deletePdlDownloadedAsset() {

        log(TN + "  deletePdlDownloadedAsset, start");

        if (xtvManager != null) {
            try {
                log(TN + "deletePdlDownloadedAsset, cancelXTVEvent called");

                if (null != StreamManager.getInstance()) {

                    StreamManager.getInstance().stopAVDecoding(
                            StreamManager.VIDEO_STOP_MODE_DEFAULT);

                }
                log(TN + " deletePdlDownloadedAsset, Deleting PDL Event "
                        + pdlEvent);
                log(TN + " deletePdlDownloadedAsset, Deleting PDL Event Name "
                        + pdlEvent.getName());
                log(TN + " deletePdlDownloadedAsset, PDL Event Locator "
                        + pdlEvent.getEventLocator());
                log(TN
                        + " deletePdlDownloadedAsset, PDL Event pdlDownloadedEventLoc "
                        + pdlDownloadedEventLoc);

                xtvManager.cancelXTVEvent(pdlEvent.getEventLocator(),
                        CancelOption.DELETE);
                xtvManager.cancelXTVEvent(pdlDownloadedEventLoc,
                        CancelOption.DELETE);
            } catch (InvalidParameterException e) {
                log(TN
                        + " deletePdlDownloadedAsset, !!!!! InvalidParameterException on cancelXTVEvent  = "
                        + e.getMessage());
            } catch (BookingException e) {
                log(TN
                        + "  deletePdlDownloadedAsset, !!!!! BookingException on cancelXTVEvent = "
                        + e.getMessage());
            } catch (StreamException e) {
                log(TN
                        + " deletePdlDownloadedAsset, !!!!! StreamException on stopAVDecoding = "
                        + e.getMessage());
            } catch (Exception e) {
                log(TN + " deletePdlDownloadedAsset, !!!!! GeneralException "
                        + e.getMessage());
            }
        } else {
            log(TN + " deletePdlDownloadedAsset, xtvManager is null !!!!!");
        }

        log(TN + " deletePdlDownloadedAsset, end");
    }

    public String getGroupTitle() {
        return groupTitle;
    }

    private void log(String msg) {       
        TestLog.debug(msg);
    }

    public void waitTimeComplete() {

        log(" Timer got fired,   waitTimeComplete started  ");
        download();
        log(" waitTimeComplete ended    ");

    }

}
