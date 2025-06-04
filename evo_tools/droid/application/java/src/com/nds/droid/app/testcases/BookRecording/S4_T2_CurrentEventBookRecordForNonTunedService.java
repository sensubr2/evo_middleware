/* ***************************************************************************
 *  Created on May 22, 2025
 *  Copyright (c) 2025  : SYNAMEDIA Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in SYNAMEDIA Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  SYNAMEDIA Core EPG Engine
 *  Task/Module Name    :  recording
 *  File Name           :  S4_T2_CurrentEventBookRecordForNonTunedService.java
 *  Author              :  rdhanesh
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.BookRecording;

import com.nds.droid.app.helper.EventListHelper;
import com.nds.droid.app.helper.RecordHelper;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.EPGTime;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.si.event.DVBEventFilter;
import com.nds.epg.si.event.DVBEventList;
import com.nds.epg.si.event.Event;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.si.event.InvalidEventFilterException;
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.si.service.Service;
import com.nds.epg.si.service.ServiceList;
import com.nds.epg.si.service.ServiceNotFoundException;
import com.nds.epg.stream.StreamException;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.BookingType;
import com.nds.epg.xtvsi.RecordListener;
import com.nds.epg.xtvsi.RecordNotificationType;
import com.nds.epg.xtvsi.XTVEvent;
import com.nds.epg.xtvsi.XTVEventListener;
import com.nds.epg.xtvsi.XTVEventNotificationType;
import com.nds.epg.xtvsi.XTVManager;

import java.util.NoSuchElementException;
import com.nds.epg.stream.Stream;
import com.nds.epg.stream.StreamListener;
import com.nds.epg.stream.StreamManager;
import com.nds.epg.stream.StreamStateListener;
import com.nds.epg.stream.StreamType;

/*
 * TestCase Description: This class combines two test scenarios:
 * 1. Book a current event of a non-tuned and tuned service for RECORD.
 * 2. Book a future event of a non-tuned and tuned service for RECORD.
  */
public class S4_T2_CurrentEventBookRecordForNonTunedService extends TestCase implements RecordListener, XTVEventListener {

    // Common fields from original test cases
    private TestCaseParam tcp = null;
    private ServiceList serList = null;
    private Service service = null;
    private Service service_tunedService = null;
    private int indexOfService = 0;
    private int indexOfTunedService = 0;
    private RecordHelper recordHelper = null;
    private XTVEvent xtvEvent1 = null;
    private Event event1 = null;
    private XTVEvent xtvEvent2 = null;
    private Event event2 = null;
    private XTVEvent xtvEvent3 = null;
    private Event event3 = null;
    ServiceSelector serviceSelector = new ServiceSelector();
    private StreamManager streamManager = null;
    Listener listener = null;

    // Generalized flags for test outcomes
    private boolean recordNotificationRecieved = false;
    private boolean isCurrentEventRecordStarted_NonTunedService = false;
    private boolean isFutureEventBooked_NonTunedService = false;
    private boolean isFutureEventBooked_TunedService = false;
    private boolean isCurrentEventBooked_NonTunedService = false;
    private boolean isBookedServiceTuned = false;

    public boolean init(String id, TestCaseParam param) {
        this.tcp = param;

        TestLog.debug(" Inside init S4_T2_CurrentEventBookRecordForNonTunedService... ");

        try {
            recordHelper = new RecordHelper();
            recordHelper.deleteAllRecords(); // Common setup: clear existing records

            streamManager = StreamManager.getInstance();
            listener = new Listener();
            streamManager.registerListener(StreamListener.STREAM_STATE_LISTENER, listener);

            /* For the non tuned service */
            serList = serviceSelector.getServiceList();
            indexOfService = serList.findService(BookRecordingSuite.pseudoNumberService1);
            service = (Service) serList.elementAt(indexOfService);

            /* For the tuned service */
            indexOfTunedService = serList.findService(BookRecordingSuite.pseudoNumberService2);
            service_tunedService = (Service) serList.elementAt(indexOfTunedService);
            serviceSelector.tuneToChannel(BookRecordingSuite.pseudoNumberService2);

            TestLog.debug("[init] Service for booking (service1): " + service.getServiceName() + " (PseudoNum: " + BookRecordingSuite.pseudoNumberService1 + ")");
            TestLog.debug("[init] Currently tuned to service (service2) (PseudoNum: " + BookRecordingSuite.pseudoNumberService2 + ")");

            stall(EventListHelper.WAIT_FOR_TUNE);

        } catch (InvalidLocatorException e) {
        TestLog.debug(" [S4_T2_CurrentEventBookRecordForNonTunedService][init()] InvalidLocatorException"
                +e.getMessage());
    } catch (StreamException e) {
        TestLog.debug(" [S4_T2_CurrentEventBookRecordForNonTunedService][init()] StreamException"
                +e.getMessage());
    } catch (IllegalArgumentException e){
        TestLog.debug(" [S4_T2_CurrentEventBookRecordForNonTunedService][init()] IllegalArgumentException"
                +e.getMessage());
    } catch (ServiceNotFoundException e) {
        TestLog.debug(" [S4_T2_CurrentEventBookRecordForNonTunedService][init()] Exception Caught:ServiceNotFoundException"
                +e.getMessage());
    } catch (InvalidServiceException e) {
        TestLog.debug(" [S4_T2_CurrentEventBookRecordForNonTunedService][init()] Exception Caught:InvalidServiceException"
                +e.getMessage());
    }catch (InvalidParameterException e) {
        TestLog.debug(" [S4_T2_CurrentEventBookRecordForNonTunedService][init()] Exception Caught:InvalidParameterException"
                +e.getMessage());
    } catch (BookingException e) {
        TestLog.debug(" [S4_T2_CurrentEventBookRecordForNonTunedService][init()] Exception Caught:BookingException"
                +e.getMessage());
    }
        return true;
    }

    public void execute() {

        TestLog.debug(" Inside execute S4_T2_CurrentEventBookRecordForNonTunedService... ");

        try {
                recordHelper.registerRecordListener(this, this);

                DVBEventFilter eventFilter = (DVBEventFilter) DVBEventFilter.getDVBEventFilter();
                eventFilter.setEventFilterStartTime(EPGTime.getUTCCurrentTime());
                eventFilter.setEventFilterMaxEvent(EventListHelper.EVENT_FILTER_MAX_EVENT_SIZE);

                DVBEventList eventList1 = (DVBEventList) service.getServiceEventList(eventFilter);
                DVBEventList eventList2 = (DVBEventList) service.getServiceEventList(eventFilter);
                DVBEventList eventList3 = (DVBEventList) service_tunedService.getServiceEventList(eventFilter);

                TestLog.debug("[execute] Size of Event List >> eventList1 = " + eventList1.size() + " eventList2 = " + eventList2.size() + " eventList3 = " + eventList3.size() );

            /* Booking current event for the non tuned service */
            if ( (eventList1 != null) && (eventList1.size() > 0) ) {

                event1 = (Event) recordHelper.getCurrentEvent(eventList1);
                TestLog.debug(" [S4_T2_CurrentEventBookRecordForNonTunedService][execute()] Book CURRENT Event name for Non Tuned Service = " + event1.getEventName());

                /* Book the Current Event for non tuned service */
                recordHelper.addXTVBooking(event1, BookingType.SCHEDULER_RECORD);
                xtvEvent1 = (XTVEvent) XTVManager.getInstance().getXTVEvent(recordHelper.currLoc);

                if (null != xtvEvent1) {
                    TestLog.debug(" [S4_T2_CurrentEventBookRecordForNonTunedService][execute()] XTV Event for booked program");
                }
                stall(EventListHelper.WAIT_FOR_RECORDINGS);
            } else {
                TestLog.debug(" [S4_T2_CurrentEventBookRecordForNonTunedService][execute()] Event list not puplated for the service ");
            }

            /* Booking future event for the non tuned service and checking for future event. Event list should be minimum 3 as future event is booked */
            if ( (eventList2 != null) && (eventList2.size() >= EventListHelper.FUTURE_EVENT_LIST_SIZE) ) {

                event2 = (Event) eventList2.elementAt(EventListHelper.FUTURE_EVENT_POSITION);
                TestLog.debug(" [S4_T2_CurrentEventBookRecordForNonTunedService][execute()] Book FUTURE Event name for Non Tuned Service = " + event2.getEventName());

                /* Book the Future Event for non tuned service */
                recordHelper.addXTVBooking(event2, BookingType.SCHEDULER_RECORD);
                xtvEvent2 = (XTVEvent) XTVManager.getInstance().getXTVEvent(recordHelper.currLoc);

                if (null != xtvEvent2) {
                    TestLog.debug(" [S4_T2_CurrentEventBookRecordForNonTunedService][execute()] XTV Event for booked program");
                }
                stall(EventListHelper.WAIT_FOR_RECORDINGS);
            } else {
                TestLog.debug("Not enough events to perform bookings");
            }

            /* Booking future event for the tuned service and checking for future event. Event list should be minimum 3 as future event is booked */
            if ( (eventList3 != null) && (eventList3.size() >= EventListHelper.FUTURE_EVENT_LIST_SIZE) )  {

                event3 = (Event) eventList3.elementAt(EventListHelper.FUTURE_EVENT_POSITION);
                TestLog.debug(" [S4_T2_CurrentEventBookRecordForNonTunedService][execute()] Book FUTURE Event name for Tuned Service = " + event3.getEventName());

                /* Book the Future Event for tuned service */
                recordHelper.addXTVBooking(event3, BookingType.SCHEDULER_RECORD);
                xtvEvent3 = (XTVEvent) XTVManager.getInstance().getXTVEvent(recordHelper.currLoc);

                if (null != xtvEvent3) {
                    TestLog.debug(" [S4_T2_CurrentEventBookRecordForNonTunedService][execute()] XTV Event for booked program");
                }
                /* Max wait time for notification 5 seconds */
                stall(EventListHelper.WAIT_FOR_RECORDINGS);
            } else {
                TestLog.debug("Not enough events to perform bookings");
            }
            } catch (InvalidParameterException e) {
            TestLog.debug(" [S4_T2_CurrentEventBookRecordForNonTunedService][execute()] Exception Caught:InvalidParameterException " +e.getMessage());
        } catch (NoSuchElementException e) {
            TestLog.debug(" [S4_T2_CurrentEventBookRecordForNonTunedService][execute()] Exception Caught:NoSuchElementException " +e.getMessage());
        } catch (InvalidEventFilterException e) {
            TestLog.debug(" [S4_T2_CurrentEventBookRecordForNonTunedService][execute()] Exception Caught:InvalidEventFilterException " +e.getMessage());
        } catch (BookingException e) {
            TestLog.debug(" [S4_T2_CurrentEventBookRecordForNonTunedService][execute()] Exception Caught: BookingException " +e.getMessage());
        } catch (Exception e) {
            TestLog.debug(" [S4_T2_CurrentEventBookRecordForNonTunedService][execute()] Exception Caught: " + e.getMessage());
        }
        }

    public void xtvEventNotification(EventLocator eventLocator, int type, int eventPropertyType) {
        /* This notification happens when an event is booked for recording either current or future*/

        TestLog.debug(" [S4_T2_CurrentEventBookRecordForNonTunedService][xtvEventNotification] Received notification type " + type);

        if (type == XTVEventNotificationType.BOOKED) {

            try {
                /* Booked notification for the Future Event for non tuned service */
                if ( (xtvEvent1 != null) && (xtvEvent1.getEventLocator().compareLocator(eventLocator)) && (xtvEvent1.getEventName()== event1.getEventName())) {
                    TestLog.debug("BOOKED >> CURRENT EVENT FOR NON TUNED SERVICE >> xtvEvent1.getEventName() = " + xtvEvent1.getEventName());
                    TestLog.debug("event1.getEventName() = " + event1.getEventName());
                    isCurrentEventBooked_NonTunedService = true;
                } else {
                    TestLog.debug(" [S4_T2_CurrentEventBookRecordForNonTunedService][xtvEventNotification] xtvEvent1 >> Event locator are NOT SAME ");
                }

                if ( (xtvEvent2 != null) && (xtvEvent2.getEventLocator().compareLocator(eventLocator)) && (xtvEvent2.getEventName()== event2.getEventName()) ) {
                    TestLog.debug("BOOKED >> FUTURE EVENT FOR NON TUNED SERVICE >> xtvEvent2.getEventName() = " + xtvEvent2.getEventName());
                    TestLog.debug("event2.getEventName() = " + event2.getEventName());
                    isFutureEventBooked_NonTunedService = true;
                } else {
                    TestLog.debug(" [S4_T2_CurrentEventBookRecordForNonTunedService][xtvEventNotification] xtvEvent2 >> Event locator are NOT SAME ");
                }

                /* Booked notification for the Future Event for tuned service */
                if ((xtvEvent3 != null) && (xtvEvent3.getEventLocator().compareLocator(eventLocator)) && (xtvEvent3.getEventName()== event3.getEventName())) {
                    TestLog.debug("BOOKED >> FUTURE EVENT FOR TUNED SERVICE >> xtvEvent3.getEventName() = " + xtvEvent3.getEventName());
                    TestLog.debug("event3.getEventName() = " + event3.getEventName());
                    isFutureEventBooked_TunedService = true;

                    TestLog.debug("isCurrentEventBooked_NonTunedService = " + isCurrentEventBooked_NonTunedService);
                    if ( isCurrentEventBooked_NonTunedService )
                    {
                        try {
                            TestLog.debug("Tune to Booked Service : " + service.getServiceName() + " (PseudoNum: " + BookRecordingSuite.pseudoNumberService1 + ")");
                            serviceSelector.tuneToChannel(BookRecordingSuite.pseudoNumberService1);
                            stall(EventListHelper.WAIT_FOR_TUNE);
                        } catch (InvalidServiceException e) {
                            TestLog.debug(" [S4_T2_CurrentEventBookRecordForNonTunedService][init()] Exception Caught:InvalidServiceException"
                                    +e.getMessage());
                        } catch (InvalidLocatorException e) {
                            TestLog.debug(" [S4_T2_CurrentEventBookRecordForNonTunedService][xtvEventNotification()] Exception Caught:InvalidLocatorException"
                                    +e.getMessage());
                        } catch (StreamException e) {
                            TestLog.debug(" [S4_T2_CurrentEventBookRecordForNonTunedService][xtvEventNotification()] Exception Caught:StreamException"
                                    +e.getMessage());
                        } catch (IllegalArgumentException e) {
                            TestLog.debug(" [S4_T2_CurrentEventBookRecordForNonTunedService][xtvEventNotification()] Exception Caught:IllegalArgumentException"
                                    +e.getMessage());
                        } catch (ServiceNotFoundException e) {
                            TestLog.debug(" [S4_T2_CurrentEventBookRecordForNonTunedService][xtvEventNotification()] Exception Caught:ServiceNotFoundException"
                                    +e.getMessage());
                        }
                    }
                } else {
                    TestLog.debug(" [S4_T2_CurrentEventBookRecordForNonTunedService][xtvEventNotification] xtvEvent3 >> Event locator are NOT SAME ");
                }
            } catch (com.nds.epg.appbase.InvalidLocatorException e) {
                TestLog.debug(" [S4_T2_CurrentEventBookRecordForNonTunedService][xtvEventNotification] InvalidLocatorException " + e.getMessageId());
            }
        } else {
                TestLog.debug("[S4_T2_CurrentEventBookRecordForNonTunedService][xtvEventNotification] " + type);
            }
    }

    public void recordNotification(EventLocator eventLocator, int type, int reason) {
        /* This notification happens when a current event is booked for recording */
        TestLog.debug(" [S4_T2_CurrentEventBookRecordForNonTunedService][recordNotification] Received notification type " + type);

        recordNotificationRecieved = true;

        if (type == RecordNotificationType.RECORD_STARTED) {
            /* check if same booked event is getting recorded or not */
            try {
                if ( (xtvEvent1 != null) && (xtvEvent1.getEventLocator().compareLocator(eventLocator)) && (xtvEvent1.getEventName()== event1.getEventName()) ) {
                    TestLog.debug("RECORD_STARTED >> CURRENT EVENT FOR NON TUNED SERVICE >> xtvEvent1.getEventName() = " + xtvEvent1.getEventName());
                    TestLog.debug("event1.getEventName() = " + event1.getEventName());
                    isCurrentEventRecordStarted_NonTunedService = true;
                } else {
                    TestLog.debug(" [S4_T2_CurrentEventBookRecordForNonTunedService][recordNotification] xtvEvent1 >> Event locator are NOT SAME ");
                }
            } catch (com.nds.epg.appbase.InvalidLocatorException e) {
                TestLog.debug(" [S4_T2_CurrentEventBookRecordForNonTunedService][recordNotification] InvalidLocatorException " + e.getMessageId());
            }
        } else {
            TestLog.debug("[S4_T2_CurrentEventBookRecordForNonTunedService][recordNotification] " + type);
            }
    }

    public class Listener implements StreamStateListener {
        public void streamStateChanged(int streamType, int newState) {
                TestLog.debug("Inside listner");
            TestLog.debug("streamType " +  streamType + "newState " +  newState);

            if ((newState == STREAM_STARTED) && (streamType == StreamType.LIVE)) {
                TestLog.debug("STREAM_STARTED and  StreamType LIVE");
                TestLog.debug(" [S4_T2_CurrentEventBookRecordForNonTunedService][streamStateChanged] isCurrentEventBooked_NonTunedService " + isCurrentEventBooked_NonTunedService + " isFutureEventBooked_TunedService " + isFutureEventBooked_TunedService);
                if (isCurrentEventBooked_NonTunedService && isFutureEventBooked_TunedService)
                {
                    isBookedServiceTuned = true;
                }
            }
        }
    }

    public void unInit() {
        TestLog.debug("Inside unInit ");

        try {
            if (recordHelper != null) {
                recordHelper.deRegisterRecordListener(this, this);
            }

        if (streamManager != null) {
            streamManager.deRegisterListener(StreamListener.STREAM_STATE_LISTENER, listener);
        }
        } catch (InvalidParameterException e) {
            TestLog.debug(" [S4_T2_CurrentEventBookRecordForNonTunedService][unInit()] Exception Caught:InvalidParameterException " + e.getMessage());
        }

        TestLog.debug("[unInit()] "  + "recordNotificationRecieved : " + recordNotificationRecieved + " isCurrentEventRecordStarted_NonTunedService : " + isCurrentEventRecordStarted_NonTunedService + " isFutureEventBooked_NonTunedService : " + isFutureEventBooked_NonTunedService +
                                                        " isFutureEventBooked_TunedService : " + isFutureEventBooked_TunedService + " isCurrentEventBooked_NonTunedService : " + isCurrentEventBooked_NonTunedService + " isBookedServiceTuned : " + isBookedServiceTuned );

        if (recordNotificationRecieved && isCurrentEventRecordStarted_NonTunedService && isFutureEventBooked_NonTunedService && isFutureEventBooked_TunedService && isBookedServiceTuned ) {
            TestLog.info("[unInit()] Testcase PASS for scenario");
            setResult(PASS);
        } else {
            TestLog.debug("[unInit()] Testcase FAIL for scenario");
            setResult(FAIL);
        }

        if (listener != null) {
        listener = null;
        }

        // Nullify fields to clean up
        tcp = null;
        recordHelper = null;
        serList = null;
        service = null;
        service_tunedService = null;
        xtvEvent1 = null;
        event1 = null;
        xtvEvent2 = null;
        event2 = null;
        xtvEvent3 = null;
        event3 = null;
        streamManager = null;
        recordNotificationRecieved = false;
        isCurrentEventRecordStarted_NonTunedService = false;
        isFutureEventBooked_NonTunedService = false;
        isFutureEventBooked_TunedService = false;
        isCurrentEventBooked_NonTunedService = false;
        isBookedServiceTuned = false;
    }
}
