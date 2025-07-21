/*****************************************************************************
 *  
Copyright (c) 2015  : Cisco Video Technologies India Pvt Ltd.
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
 *   File Name          :    PDL_PVRRecordHelper.java            
 *   Author             :    V B S Ravi R                   
 *   Date               :    Dec 08, 2015           
 *****************************************************************************/

package com.nds.droid.app.testcases.PDL_PVR;

import com.nds.core.ObjectNotCreatedException;
import com.nds.core.content.ContentOriginType;
import com.nds.core.util.InvalidLocatorException;
import com.nds.droid.app.helper.Constants;
import com.nds.droid.app.helper.GSAResultListener;
import com.nds.droid.app.helper.GSASearchHelper;
import com.nds.droid.app.helper.RecordHelper;
import com.nds.droid.app.helper.TimerListener;
import com.nds.droid.app.helper.TimerManager;
import com.nds.droid.app.testcases.PPM.PPMHelper.PPMContantFields;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.EPGTime;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.content.management.ContentIterator;
import com.nds.epg.globalsearch.ContentFilterConstants;
import com.nds.epg.globalsearch.ContentOriginFilter;
import com.nds.epg.globalsearch.DVRFilter;
import com.nds.epg.globalsearch.GlobalSearchFilter;
import com.nds.epg.globalsearch.GlobalSearchResultList;
import com.nds.epg.globalsearch.SearchFields;
import com.nds.epg.globalsearch.SearchFilter;
import com.nds.epg.globalsearch.SearchResultGridItem;
import com.nds.epg.globalsearch.SearchResultItem;
import com.nds.epg.globalsearch.SortCriteria;
import com.nds.epg.globalsearch.SourceType;
import com.nds.epg.servicequery.CompositeServiceFilter;
import com.nds.epg.servicequery.EPGServiceList;
import com.nds.epg.servicequery.EPGServiceListFilter;
import com.nds.epg.servicequery.ServiceListFactory;
import com.nds.epg.si.event.DVBEvent;
import com.nds.epg.si.event.Event;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.si.service.Service;
import com.nds.epg.si.service.ServiceFilter;
import com.nds.epg.si.service.ServiceLocator;
import com.nds.epg.stream.StreamException;
import com.nds.epg.stream.StreamManager;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.BookingType;
import com.nds.epg.xtvsi.CancelOption;
import com.nds.epg.xtvsi.RecordListener;
import com.nds.epg.xtvsi.RecordNotificationType;
import com.nds.epg.xtvsi.XTVEvent;
import com.nds.epg.xtvsi.XTVEventListener;
import com.nds.epg.xtvsi.XTVEventNotificationType;
import com.nds.epg.xtvsi.XTVManager;
import com.nds.epg.xtvsi.rcm.ConflictException;

/**
 * Title: This class books a future event of a specified series id for
 * recording, after recoding is started it wait for 2 mins and stops recording,
 * the queries planner event. Validate it is getting collapsed result or not.
 * 
 * 
 * 
 * 1) Book future event of series ID from config for recording 2) On recording
 * started notification, wait for 2 MIN 4)
 * 
 * 
 * 
 * 1) Stop the recording. 3) On recording stopped notification query for Planner
 * event (which should be collapsed)
 * 
 * 
 * 
 * 1) Validate record of event started. 2) Validate record stopped. 3) Validate
 * collapse happened. 4) planner group title is matching with GSA query group
 * title.
 * 
 * 
 * 
 * 
 */

public class PDL_PVRRecordHelper implements TimerListener {

    private String TN;
    private int SEARCH_TYPE_GRID = 0;
    private int SEARCH_TYPE_RECORDING = 1;
   

    private GSASearchHelper gsaHelper;
    private SortCriteria sortCriteria;
    private Event broadcastEvent;
    private XTVEvent plannerEvent;
    private RecNotifyHelper notifyHelper;
    private RecordHelper recordHelper;
    private StallInterface stallInterface;
    private EPGServiceList epgServiceList;
    private TimerManager timerManager;

    private boolean recordNotificationReceived;
    private boolean isRecordStarted = false;
    private boolean isRecordStoped = false;
    private boolean eventBookedForRecording;
    private DVBEvent event = null;

    public PDL_PVRRecordHelper(String testCaseName, StallInterface stallInf) {
        this.TN = testCaseName;
        this.stallInterface = stallInf;
    }

    /**
     * 1) Tune to a channel read from the configuration 2) Search for event of
     * tuned channel. 3) Book future event of series ID from config for
     * recording 4) On recording started notification, wait for 2 MIN 4)
     * 
     * @return is preparation successful.
     */
    public boolean prepareForRecording() {

        log(TN + " init Started");

        recordHelper = new RecordHelper();
        notifyHelper = new RecNotifyHelper();

        try {

            recordHelper.registerRecordListener(notifyHelper, notifyHelper);
            log("bookRecord:: notifyHelper registered for record listener ");
        } catch (InvalidParameterException e) {
            log("invalid parameter exception occured" + e.getMessage());
            e.printStackTrace();
        }

       

        sortCriteria = new SortCriteria();
        sortCriteria.setOrder(SortCriteria.SORT_ORDER_ASCENDING);
        sortCriteria.setType(SortCriteria.SORT_TYPE_START_TIME);

        gsaHelper = new GSASearchHelper();
        getServiceItemGrid();

        timerManager = new TimerManager();

        try {
            timerManager.registerTimerListener(this);
        } catch (InvalidParameterException e) {
            TestLog
                    .info(TN
                            + "init, InvalidParameterException for registerTimerListener");
            e.printStackTrace();
        }

        return true;
    }

    private void getServiceItemGrid() {

        int startEventQueryTime = EPGTime.getUTCCurrentTime();
        int endEventQueryTime = EPGTime.getUTCCurrentTime() + (24 * 60 * 60);

        GlobalSearchFilter gsFilter = GlobalSearchFilter
                .getGlobalSearchFilter();
        int[] origins = new int[] { ContentOriginType.LOCAL };
        ContentOriginFilter[] originFilters = new ContentOriginFilter[] { ContentOriginFilter
                .getContentOriginFilter(SourceType.BROADCAST) };
        originFilters[0].setOrigin(origins);

        gsFilter.setContentOriginFilters(originFilters);
        gsFilter
                .setResultElementType(SearchFilter.RESULT_ELEMENT_TYPE_GRID_ITEM);
        gsFilter
                .setResultElementGridItemType(SearchFilter.RESULT_ELEMENT_GRID_ITEM_TYPE_SERVICE);
        gsFilter.setStartTime(startEventQueryTime);
        gsFilter.setEndTime(endEventQueryTime);
        gsFilter.setSource(SourceType.BROADCAST);

        try {
            gsFilter.setLocators(configureServiceLocator());
        } catch (InvalidLocatorException e) {
            log("InvalidLocatorException " + e.getMessage());
        }

        gsaHelper.startGSASearch(gsFilter, sortCriteria, new gsaSearchListener(
                SEARCH_TYPE_GRID), false);
    }

    private ServiceLocator[] configureServiceLocator() {

        log("configureServiceLocator start");
        ServiceFilter serviceFilter = EPGServiceListFilter
                .getEPGServiceListFilter();
        ServiceListFactory serviceListFactory = ServiceListFactory
                .getInstance();
        CompositeServiceFilter compositeServiceFilter = CompositeServiceFilter
                .getCompositeServiceFilter();
        ServiceLocator[] locator = new ServiceLocator[1];
        try {
            serviceFilter
                    .setServiceFilterStartChannelNumber(PDL_PVRSuite.serviceNumber);
            serviceFilter
                    .setServiceFilterEndChannelNumber(PDL_PVRSuite.serviceNumber);
            compositeServiceFilter.add(serviceFilter);
            epgServiceList = serviceListFactory
                    .getEPGServiceList(compositeServiceFilter);
            log("configureServiceLocator" + ", EpgServiceList size = "
                    + epgServiceList.size());

            // int channelIndex = epgServiceList.findService(200);
            // log(" Channel Index = " + channelIndex);
            Service service = (Service) epgServiceList.get(0);
            locator[0] = service.getServiceLocator();

            log(" Service Name " + service.getServiceName());
            locator[0] = service.getServiceLocator();
            log(service.getServiceName());

            tuneToChannel(service);

        } catch (InvalidParameterException e) {

            log("init" + ", IllegalArgumentException is occured !!!!!"
                    + e.getMessageId());

        } catch (ObjectNotCreatedException e) {

            log("init" + ", ObjectNotCreatedException is occured !!!!!"
                    + e.getMessage());

        } catch (InvalidServiceException e) {

            log("init" + ", InvalidServiceException is occured !!!!!"
                    + e.getMessageId());

        }
        log("configureServiceLocator ends");
        return locator;
    }

    private void tuneToChannel(Service service) {

        try {
            StreamManager.getInstance().tune(service.getServiceLocator(), true);
        } catch (com.nds.epg.appbase.InvalidLocatorException e) {
            e.printStackTrace();
            log("tuneToChannel:: InvalidLocatorException " + e.getMessageId());
        } catch (StreamException e) {
            e.printStackTrace();
            log("tuneToChannel:: Streamexception " + e.getMessageId());
        }
    }

    private class RecNotifyHelper implements RecordListener, XTVEventListener {

        private boolean eventCancelFromRecording;
        private boolean recordingUpdated;

        public void recordNotification(EventLocator eventLocator, int type,
                int reason) {
            log(" recordNotification callback received type = " + type
                    + " reason code = " + reason);
            recordNotificationReceived = true;

            if (type == RecordNotificationType.RECORD_STARTED
                    && !isRecordStarted) {
                log("record started");
                isRecordStarted = true;
                recordGSASearch();

                TestLog.info(TN
                        + "init, before setWaitTime getUTCCurrentTime = "
                        + EPGTime.getUTCCurrentTime());

                timerManager.setWaitTime(Constants.WAIT_TIME_120_SEC);
                TestLog.info(TN
                        + "init, after  setWaitTime getUTCCurrentTime = "
                        + EPGTime.getUTCCurrentTime());

            }
            if (type == RecordNotificationType.RECORD_STOPED && !isRecordStoped) {

                isRecordStoped = true;
                log("record stopped");
                log("pre.getEventName() = " + plannerEvent.getName());
                log("postevent.getEventName() = "
                        + broadcastEvent.getEventName());
                log("Stalling for 120 sec");
                stallInterface.stallForTime(Constants.WAIT_TIME_120_SEC);

            }
        }

        public void xtvEventNotification(EventLocator eventLocator, int type,
                int eventPropertyType) {

            log(" xtvEventNotification callback received  type = " + type
                    + " eventPropertyType = " + eventPropertyType);
            log("recordingUpdated = " + recordingUpdated);
            log("eventCancelFromRecording = " + eventCancelFromRecording);
            if (type == XTVEventNotificationType.BOOKED) {
                log("[xtvEventNotification] Recording booked ");
                eventBookedForRecording = true;
            }
            if (type == XTVEventNotificationType.CANCELED) {
                log("[xtvEventNotification] Recording canceled ");
                eventCancelFromRecording = true;
            }
            if (type == XTVEventNotificationType.UPDATED) {
                log("[xtvEventNotification] Recording updated ");
                recordingUpdated = true;
            }
        }
    }

    private class gsaSearchListener implements GSAResultListener {

        private int searchType;

        public gsaSearchListener(int type) {
            this.searchType = type;
        }

        public void onGSACallback(GlobalSearchResultList list) {

            log("  onGSACallback search type  " + searchType);
            if (searchType == SEARCH_TYPE_GRID) {
                // SERVICE EVENT LIST GSA SEARCH PROCESSING
                SearchResultGridItem resultItem = null;
                log(" onGSACallback " + list.size());
                if (list.size() > 0) {
                    while (list.hasNext()) {
                        resultItem = (SearchResultGridItem) list.next();
                        if (resultItem != null) {
                            SearchResultGridItem gridItem = resultItem;
                            // get the service from grid item
                            Service s1 = gridItem.getGridItem();
                            try {
                                log("service Name  = " + s1.getServiceName()
                                        + " Service type "
                                        + s1.getServiceType());

                            } catch (InvalidServiceException e) {
                                log(" onGSACallback :: InvalidServiceException "
                                        + e.getMessageId());
                            }

                            log(" onGSACallback :: service type = "
                                    + s1.getServiceType());
                            // get the event list in iterator of the service
                            ContentIterator contentIterator = gridItem
                                    .getGridItemContents();

                            boolean isEventFound = false;

                            log(" onGSACallback :: condition check = "
                                    + (contentIterator.hasNext() && !isEventFound));

                            while (contentIterator.hasNext() && !isEventFound) {

                                event = (DVBEvent) contentIterator.next();

                                log(" Iteration Event name "
                                        + event.getEventName()
                                        + " Event Series ID is "
                                        + event.getSeriesId());
                                if (event.getSeriesId() == PDL_PVRSuite.seriesID) {
                                    int eventEndTime = event
                                            .getEventStartTime()
                                            + event.getEventDuration();

                                    if ((eventEndTime - EPGTime
                                            .getUTCCurrentTime()) > Constants.WAIT_TIME_120_SEC) {
                                        log(" Event Selected "
                                                + event.getEventName());
                                        isEventFound = true;
                                    }
                                }
                            }
                            log(" Event Selected " + event.getEventName());
                            if (null != event) {
                                log(" Event Selected " + event.getEventName());
                                broadcastEvent = event;
                                log("event start time = "
                                        + EPGTime.getMinute(event
                                                .getEventStartTime()));
                                log("current time = "
                                        + EPGTime.getMinute(EPGTime
                                                .getUTCCurrentTime()));
                                bookRecord(event);
                            }
                            break;
                        }
                    }
                }
            } else if (searchType == SEARCH_TYPE_RECORDING) {
                // PLANNER GSA SEARCH PROCESSING
                SearchResultItem resultItem = null;
                log(" getPDLAssetsList " + list.size());
                boolean foundEvent = false;
                XTVEvent event;
                try {
                    if (list.size() > 0) {
                        while (list.hasNext() && !foundEvent) {

                            resultItem = (SearchResultItem) list.next();

                            if (resultItem.getContent() instanceof XTVEvent) {
                                event = (XTVEvent) resultItem.getContent();
                                log("GSAListener ::  Event " + event.getName()
                                        + " Resolution "
                                        + event.getEventResolutionType());
                                log(" Planner Event Series ID  "
                                        + event.getSeriesId());
                                if (PDL_PVRSuite.seriesID == event
                                        .getSeriesId()) {
                                    plannerEvent = event;
                                    foundEvent = true;
                                }
                                log(" postEvent Selected " + event.getName());
                                log("event start time = "
                                        + EPGTime.getMinute(event
                                                .getEventStartTime()));
                                log("current time = "
                                        + EPGTime.getMinute(EPGTime
                                                .getUTCCurrentTime()));
                            } else {
                                log("Content is not of Event type ");
                            }
                        }
                    }
                } catch (Exception e) {
                    log(" onGSACallback :: InvalidServiceException "
                            + e.getMessage());
                }
            }

        }
    }

    private void bookRecord(Event event) {
        try {
            recordHelper.addXTVBooking(event, BookingType.SCHEDULER_RECORD);
            recordHelper.commit();
            log("commit successful");
        } catch (InvalidParameterException e) {
            log("bookRecord:: InvalidParameter " + e.getMessageId());
        } catch (BookingException e) {
            log("bookRecord :: BookingException " + e.getMessageId());
        } catch (ConflictException e) {
            log("bookRecord::  Conflict Exc " + e.getMessageId());
        }
    }

    /**
     * 1) Stop the recording. 3) On recording stopped notification query for
     * Planner event (which should be collapsed)
     */
    public void cancelRecording() {
        log("  cancelRecording started ");
        log("xtvEvent.getEventName() = " + plannerEvent.getName());
        XTVManager xtvMgr = XTVManager.getInstance();
        try {
            xtvMgr.cancelXTVEvent(plannerEvent.getEventLocator(),
                    CancelOption.USER_RECORD_SUSPEND);
            log("  cancelRecording record suspended");
        } catch (InvalidParameterException e) {
            log("cancelRecording :: InvalidParameterException "
                    + e.getMessageId());
            e.printStackTrace();
        } catch (BookingException e) {
            log("cancelRecording :: BookingException " + e.getMessageId());
            e.printStackTrace();
        } catch (Exception e) {
            log("cancelRecording :: Exception " + e.getMessage());
            e.printStackTrace();
        }
        log("  cancelRecording ended ");
    }

    private void recordGSASearch() {
        log(" record GSA Search  started ");
        int sourceType = SourceType.RECORDED;
        int searchField = SearchFields.TITLE;
        String languageCode = "eng";

        GlobalSearchFilter globalSearchFilter = getGSPlannerFilter(sourceType,
                searchField, languageCode);
        DVRFilter dvrFilters[] = new DVRFilter[1];
        dvrFilters[0] = DVRFilter.getDVRFilter();
        dvrFilters[0]
                .setBookingType(ContentFilterConstants.EVENT_STATUS_BOOKED_FOR_RECORDING_MASK);

        globalSearchFilter.setDVRFilters(dvrFilters);
        gsaHelper.startGSASearch(globalSearchFilter, sortCriteria,
                new gsaSearchListener(SEARCH_TYPE_RECORDING), true);

        log(" record GSA Search  ended ");
    }

    public GlobalSearchFilter getGSPlannerFilter(int sourceType,
            int searchField, String languageCode) {

        GlobalSearchFilter globalSearchFilter = GlobalSearchFilter
                .getGlobalSearchFilter();
        globalSearchFilter.setSource(sourceType);
        // globalSearchFilter.setSearchField(searchField);
        globalSearchFilter.setMaxResults(PPMContantFields.MAX_GSA_RESULTS);
        // globalSearchFilter.setSearchLanguage(languageCode);
        globalSearchFilter.setThreshold(PPMContantFields.GSA_THRESHOLD_LIMIT);

        return globalSearchFilter;
    }

    public boolean validate() {
        boolean result = false;
        log("Validate Starated >>>>>>>");
        log("isRecordBooking = " + eventBookedForRecording);
        log("recordNotificationReceived = " + recordNotificationReceived);
        log("isRecordStarted = " + isRecordStarted);
        log("isRecordStoped = " + isRecordStoped);
        if (isRecordStoped && isRecordStarted && eventBookedForRecording) {
            result = true;
        }

        log("Validate Ended >>>>>>>  " + result);
        return result;
    }

    /**
     * 1) Validate record of event started. 2) Validate record stopped. 3)
     * Validate collapse happened. 4) planner group title is matching with GSA
     * query group title.
     * 
     * @return is Validation successful
     */
    public boolean cleanup() {

        boolean result = false;

        try {
            if (plannerEvent != null) {
                XTVManager xtvMgr = XTVManager.getInstance();
                xtvMgr.cancelXTVEvent(plannerEvent.getEventLocator(),
                        CancelOption.DELETE);
                log(" Uninit :: CleanUp done event deleted successfully");
            } else {
                log(" Uninit :: Event not deleted from planner");
            }
        } catch (InvalidParameterException e) {
            log("InvalidParameterException occured " + e.getMessageId());
            e.printStackTrace();
        } catch (BookingException e) {
            log("BookingException occured " + e.getMessageId());
            e.printStackTrace();
        }

        try {
            recordHelper.deleteAllRecords();
            recordHelper.deleteAllSeriesRecords();
        } catch (InvalidParameterException e1) {
            log("InvalidParameterException occured " + e1.getMessageId());
            e1.printStackTrace();
        } catch (BookingException e1) {
            log("BookingException occured " + e1.getMessageId());
            e1.printStackTrace();
        }

        if (notifyHelper != null && recordHelper != null) {
            try {
                recordHelper.deRegisterRecordListener(notifyHelper,
                        notifyHelper);
                log(" Uninit :: record listener deregistered ");
            } catch (InvalidParameterException e) {
                log("InvalidParameterException occured " + e.getMessageId());
                e.printStackTrace();
            }
        }

        if (gsaHelper != null) {
            gsaHelper = null;
        }

        if (null != epgServiceList) {
            epgServiceList.destroy();
        }
        return result;
    }

    private void log(String msg) {        
        TestLog.info(TN + " ::  " + msg);
    }

    public void waitTimeComplete() {
        log(" Timer got fired,   waitTimeComplete started  ");
        cancelRecording();
        log(" waitTimeComplete ended    ");
    }

}
