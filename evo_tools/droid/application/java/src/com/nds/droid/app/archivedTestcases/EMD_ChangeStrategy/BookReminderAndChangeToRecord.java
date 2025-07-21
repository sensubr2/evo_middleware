/*****************************************************************************
 *
Copyright (c) 2013  : Cisco Video Technologies India Pvt Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in Cisco Video Technologies India Pvt Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 *   Project Name       :    PVR
 *   Task/Module Name   :    EMD
 *   File Name          :    BookReminderAndChangeToRecord.java
 *   Author             :    Devendhiran S
 *   Date               :    Nov 10, 2015
 *****************************************************************************/
package com.nds.droid.app.testcases.EMD_ChangeStrategy;

import com.nds.core.ObjectNotCreatedException;
import com.nds.core.content.ContentOriginType;
import com.nds.core.util.InvalidLocatorException;
import com.nds.droid.app.helper.GSAResultListener;
import com.nds.droid.app.helper.GSASearchHelper;
import com.nds.droid.app.helper.ReminderOperartion;
import com.nds.droid.app.helper.RecordHelper;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.EPGTime;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.content.management.ContentIterator;
import com.nds.epg.globalsearch.ContentFilterConstants;
import com.nds.epg.globalsearch.ContentOriginFilter;
import com.nds.epg.globalsearch.DVRFilter;
import com.nds.epg.globalsearch.GlobalSearchFilter;
import com.nds.epg.globalsearch.GlobalSearchResultList;
import com.nds.epg.globalsearch.SearchFilter;
import com.nds.epg.globalsearch.SearchResultGridItem;
import com.nds.epg.globalsearch.SearchResultItem;
import com.nds.epg.globalsearch.SortCriteria;
import com.nds.epg.globalsearch.SourceType;
import com.nds.epg.servicequery.CompositeServiceFilter;
import com.nds.epg.servicequery.EPGServiceList;
import com.nds.epg.servicequery.EPGServiceListFilter;
import com.nds.epg.servicequery.ServiceListFactory;
import com.nds.epg.si.event.Event;
import com.nds.epg.si.event.EventCategory;
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.si.service.Service;
import com.nds.epg.si.service.ServiceFilter;
import com.nds.epg.si.service.ServiceLocator;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.BookingType;
import com.nds.epg.xtvsi.CancelOption;
import com.nds.epg.xtvsi.XTVEvent;
import com.nds.epg.xtvsi.XTVManager;
import com.nds.epg.xtvsi.rcm.ConflictException;

/**
 *
 * 1) Get Event list of a Service
 * 2) Get one Future Event To book Reminder.
 * 3) Book the Event for Reminder.
 * 4) Check whether the reminder is present via GSA.
 * 5) Book the Event for Recording.
 * 6) Check whether the record is present via GSA.
 */
public class BookReminderAndChangeToRecord extends TestCase {

    private String testcaseName = "BookReminderAndChangeToRecord";
    private GSASearchHelper gsaHelper;
    private SortCriteria sortCriteria;
    private Event DVBEventForBooking;
    private XTVEvent reminderEvent;
    private XTVEvent recordEvent;
    private boolean eventBookedForReminder = false;
    private boolean eventChangedFromReminderToRecording = false;
    private int numOfRemindersAfterBookingReminder = 0;
    private int numOfRemindersAfterChangingReminderToRecord = 0;
    private int numOfRecordingAfterChangingReminderToRecord = 0;

    public boolean init(String sequenceId, TestCaseParam param) {

        sortCriteria = new SortCriteria();
        sortCriteria.setOrder(SortCriteria.SORT_ORDER_ASCENDING);
        sortCriteria.setType(SortCriteria.SORT_TYPE_START_TIME);

        gsaHelper = new GSASearchHelper();
        retrieveBroadcastEvents();
        stall(EMD_ChangeStrategySuite.WAIT_TIME_20_SEC);
        return true;
    }

    private void retrieveBroadcastEvents() {

        int startEventQueryTime = EPGTime.getUTCCurrentTime();
        int endEventQueryTime = EPGTime.getUTCCurrentTime() + (24 * 60 * 60);

        GlobalSearchFilter gsFilter = GlobalSearchFilter.getGlobalSearchFilter();
        int[] origins = new int[]{ContentOriginType.LOCAL};
        ContentOriginFilter[] originFilters = new ContentOriginFilter[]{ContentOriginFilter
                .getContentOriginFilter(SourceType.BROADCAST)};
        originFilters[0].setOrigin(origins);

        gsFilter.setContentOriginFilters(originFilters);
        gsFilter.setResultElementType(SearchFilter.RESULT_ELEMENT_TYPE_GRID_ITEM);
        gsFilter.setResultElementGridItemType(SearchFilter.RESULT_ELEMENT_GRID_ITEM_TYPE_SERVICE);
        gsFilter.setStartTime(startEventQueryTime);
        gsFilter.setEndTime(endEventQueryTime);
        gsFilter.setSource(SourceType.BROADCAST);

        try {
            gsFilter.setLocators(configureServiceLocator());
        } catch (InvalidLocatorException e) {
            log("InvalidLocatorException ");
        }

        gsaHelper.startGSASearch(gsFilter, sortCriteria, new gsaSearchListener(
                gsaSearchListener.SEARCH_TYPE_GRID), false);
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
            serviceFilter.setServiceFilterStartChannelNumber(1);
            serviceFilter.setServiceFilterEndChannelNumber(1000);
            compositeServiceFilter.add(serviceFilter);
            EPGServiceList epgServiceList = serviceListFactory
                    .getEPGServiceList(compositeServiceFilter);

            log("configureServiceLocator" + ", EpgServiceList size = "
                    + epgServiceList.size());
            log(" Service Number = " + EMD_ChangeStrategySuite.EIT_SERVICE);
            int channelIndex = epgServiceList
                    .findService(EMD_ChangeStrategySuite.EIT_SERVICE);
            log(" Channel Index = " + channelIndex);
            Service service = (Service) epgServiceList.get(channelIndex);
            locator[0] = service.getServiceLocator();
            log(service.getServiceName());

            epgServiceList.destroy();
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

    private class gsaSearchListener implements GSAResultListener {
        private static final int SEARCH_TYPE_GRID = 0;
        private static final int SEARCH_TYPE_REMINDER = 1;
        private static final int SEARCH_TYPE_RECORDING = 2;

        private int searchType;

        public gsaSearchListener(int type) {
            this.searchType = type;
        }

        public void onGSACallback(GlobalSearchResultList list) {

            if (searchType == SEARCH_TYPE_GRID) {
                // SERVICE EVENT LIST GSA SEARCH PROCESSING
                SearchResultGridItem resultItem = null;
                log(" onGSACallback " + list.size());
                if (list.size() > 0) {
                    while (list.hasNext()) {
                        resultItem = (SearchResultGridItem) list.next();
                        if (resultItem != null) {
                            SearchResultGridItem gridItem = resultItem;
                            int itemType = gridItem.getType();
                            // get the service from grid item
                            Service s1 = gridItem.getGridItem();
                            try {
                                log("service Name  = " + s1.getServiceName()
                                        + " Service type "
                                        + s1.getServiceType());

                            } catch (InvalidServiceException e) {
                                log(" onGSACallback :: InvalidServiceException "+e.getMessageId());
                            }

                            // get the event list in iterator of the service
                            ContentIterator contentIterator = gridItem
                                    .getGridItemContents();

                            DVBEventForBooking = chooseFutureEventForBooking(
                                                    gridItem.getGridItemContents());

                            bookReminder(DVBEventForBooking);
                            break;
                        }
                    }
                }
            } else if (searchType == SEARCH_TYPE_REMINDER) {
                // REMINDER FROM PLANNER GSA SEARCH PROCESSING
                SearchResultItem resultItem = null;
                log(" REMINDER FROM PLANNER GSA SEARCH PROCESSING, size = " + list.size());

                if (eventChangedFromReminderToRecording) {
                    numOfRemindersAfterChangingReminderToRecord = list.size();

                    /* Check recording (added) after recording done */
                    searchPlannerForEventsBookedForRecording();
                } else {
                    numOfRemindersAfterBookingReminder = list.size();

                    if (list.size() > 0) {
                        while (list.hasNext()) {

                            resultItem = (SearchResultItem) list.next();
                            XTVEvent event = (XTVEvent) resultItem.getContent();
                            log("GSAListener ::  Event Name = " + event.getName());
                            reminderEvent = event;
                            changeRemindToRecord(DVBEventForBooking);
                            break;
                        }
                    }
                }
            } else if (searchType == SEARCH_TYPE_RECORDING) {
                // RECORDING FROM PLANNER GSA SEARCH PROCESSING
                SearchResultItem resultItem = null;

                log(" RECORDING FROM PLANNER GSA SEARCH PROCESSING, size = " + list.size());
                numOfRecordingAfterChangingReminderToRecord = list.size();
                if (list.size() > 0) {
                    while (list.hasNext()) {
                        resultItem = (SearchResultItem) list.next();
                        XTVEvent event = (XTVEvent) resultItem.getContent();
                        log("GSAListener ::  Event Name = " + event.getName());
                        recordEvent = event;
                        break;
                    }
                }
            }
        }
    }

    private void bookReminder(Event event) {
        try {
            ReminderOperartion.addXTVBooking(event, BookingType.REMIND);

            int bookingType = XTVManager.getInstance().isEventBooked(
                                    event.getEventLocator());
            if (bookingType == BookingType.REMIND) {
                eventBookedForReminder = true;
            }
            log(" Bookind Done :: bookingType = " + bookingType +
                " eventBookedForReminder = " + eventBookedForReminder);
        } catch (InvalidParameterException e) {
            log(" InvalidParameter " + e.getMessageId());
        } catch (BookingException e) {
            log("BookingExcepion " + e.getMessageId());
        } catch (ConflictException e) {
            log(" Conflict Exc " + e.getMessageId());
        }
        /* Check reminder (added) after reminder booked */
        searchPlannerForEventsBookedForReminder();
    }

    private void changeRemindToRecord(Event event) {
        log("Enter changeRemindToRecord");

        try {
            RecordHelper recordHelper = new RecordHelper();
            recordHelper.addXTVBooking(event, BookingType.SCHEDULER_RECORD);

            int bookingType = XTVManager.getInstance().isEventBooked(
                                    event.getEventLocator());

            if (bookingType == BookingType.SCHEDULER_RECORD) {
                eventChangedFromReminderToRecording = true;
            }
            log(" Change Done :: bookingType = " + bookingType +
                " eventChangedFromReminderToRecording = " +
                    eventChangedFromReminderToRecording);
        } catch (InvalidParameterException e) {
            log("changeRemindToRecord:: InvalidParameter " + e.getMessageId());
        } catch (BookingException e) {
            log("changeRemindToRecord :: BookingException " + e.getMessageId());
        } catch (ConflictException e) {
            log("changeRemindToRecord :: Conflict Exc " + e.getMessageId());
        }
        /* Check reminder (removed) after reminder converted to record */
        searchPlannerForEventsBookedForReminder();

        log("Exit changeRemindToRecord");
        return;
    }


    public void execute() {
        boolean testCasePass = false;
        log("Enter execute");

        log("eventBookedForReminder = " +
                eventBookedForReminder);
        log("eventChangedFromReminderToRecording = " +
                eventChangedFromReminderToRecording);
        log ("numOfRemindersAfterBookingReminder = " +
                numOfRemindersAfterBookingReminder);
        log ("numOfRemindersAfterChangingReminderToRecord = " +
                numOfRemindersAfterChangingReminderToRecord);
        log("numOfRecordingAfterChangingReminderToRecord = " +
                numOfRecordingAfterChangingReminderToRecord);

        if (DVBEventForBooking != null && reminderEvent != null && recordEvent != null) {

            // XTV-ProgId should not be changed when changed from record to
            // remind. Meaning same entry should be modified from record to
            // remind.
            boolean locatorsEqual = false;
            try {
                locatorsEqual = reminderEvent.getEventLocator()
                        .compareLocator(recordEvent.getEventLocator());
            } catch (com.nds.epg.appbase.InvalidLocatorException e) {
                log("execute:: InvalidLocatorException " + e.getMessageId());
            }

            log("locatorsEqual " + locatorsEqual);
            if ((true == locatorsEqual) &&
                (true == eventBookedForReminder) &&
                (true == eventChangedFromReminderToRecording) &&
                (numOfRemindersAfterBookingReminder == 1) &&
                (numOfRemindersAfterChangingReminderToRecord == 0) &&
                (numOfRecordingAfterChangingReminderToRecord == 1)) {
                testCasePass = true;
            }
        }

        if (true == testCasePass) {
            setResult(PASS);
        } else {
            setResult(FAIL);
        }

        // cleanup
        cancelRecord();

        log("Exit execute");
        return;
    }

    private void cancelRecord() {
        RecordHelper recordHelper = new RecordHelper();
        recordHelper.cancelXTVEvent(reminderEvent, CancelOption.DELETE);
    }

    public void unInit() {
        log("Enter unInit");

        // cleanup
        cancelRecord();

        log("Exit unInit");
        return;
    }

    private void searchPlannerForEventsBookedForRecording() {
        log("Enter searchPlannerForEventsBookedForRecording");

        int sourceType = SourceType.RECORDED;
        GlobalSearchFilter globalSearchFilter = GlobalSearchFilter
                .getGlobalSearchFilter();

        DVRFilter dvrFilters[] = new DVRFilter[1];
        dvrFilters[0] = DVRFilter.getDVRFilter();
        dvrFilters[0]
                .setBookingType(ContentFilterConstants.CONTENT_BOOKING_TYPE_FILTER_EXPLICIT);
        dvrFilters[0]
                .setEventStatus(ContentFilterConstants.EVENT_STATUS_BOOKED_FOR_RECORDING_MASK);

        globalSearchFilter.setSource(sourceType);
        globalSearchFilter.setMaxResults(EMD_ChangeStrategySuite.MAX_GSA_RESULTS);
        globalSearchFilter.setThreshold(EMD_ChangeStrategySuite.GSA_THRESHOLD_LIMIT);
        globalSearchFilter.setDVRFilters(dvrFilters);

        gsaHelper.startGSASearch(globalSearchFilter, sortCriteria,
                new gsaSearchListener(gsaSearchListener.SEARCH_TYPE_RECORDING), true);

        log("Exit searchPlannerForEventsBookedForRecording");
        return;
    }

    private void searchPlannerForEventsBookedForReminder() {
        log("Enter searchPlannerForEventsBookedForReminder");

        int sourceType = SourceType.RECORDED;
        GlobalSearchFilter globalSearchFilter = GlobalSearchFilter
                .getGlobalSearchFilter();

        DVRFilter dvrFilters[] = new DVRFilter[1];
        dvrFilters[0] = DVRFilter.getDVRFilter();
        dvrFilters[0]
                .setBookingType(ContentFilterConstants.CONTENT_BOOKING_TYPE_FILTER_REMINDER);

        globalSearchFilter.setSource(sourceType);
        globalSearchFilter.setMaxResults(EMD_ChangeStrategySuite.MAX_GSA_RESULTS);
        globalSearchFilter.setThreshold(EMD_ChangeStrategySuite.GSA_THRESHOLD_LIMIT);
        globalSearchFilter.setDVRFilters(dvrFilters);
        gsaHelper.startGSASearch(globalSearchFilter, sortCriteria,
                new gsaSearchListener(gsaSearchListener.SEARCH_TYPE_REMINDER), true);

        log("Exit searchPlannerForEventsBookedForReminder");
    }

    private Event chooseFutureEventForBooking(ContentIterator eventIterator) {

        final int MIN_GAP_NEAREST_FUTURE_EVENT = (10 * 60);
        int currentTime = 0;
        int eventStartTime = 0;
        Event tempEvent = null;
        Event preferredEvent = null;

        log("Enter chooseFutureEventForBooking");

        currentTime = EPGTime.getUTCCurrentTime();

        // Events from future are booked for recording so that they can be
        // changed to reminder.
        while (eventIterator.hasNext()) {

            tempEvent = (Event) eventIterator.next();
            eventStartTime = tempEvent.getEventStartTime();

            log("Event " + tempEvent.getEventName() + " eventStartTime "
                    + tempEvent.getEventStartTime() + " currentTime "
                    + currentTime);

            if ((eventStartTime - currentTime) > MIN_GAP_NEAREST_FUTURE_EVENT) {
                preferredEvent = tempEvent;

                log(" Event Selected " + preferredEvent.getEventName());
                break;
            }
        }

        log("Exit chooseFutureEventForBooking");
        return preferredEvent;
    }

    private void log(String msg) {
        TestLog.info(testcaseName + " ::  " + msg);
    }
}

