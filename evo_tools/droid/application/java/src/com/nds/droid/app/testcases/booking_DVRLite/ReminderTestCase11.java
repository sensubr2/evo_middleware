/* ***************************************************************************
 *  Created on Feb 9, 2009
 *  Copyright (c) 2009  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  Booking
 *  File Name           :  ReminderTestCase11.java
 *  Author              :  anoops
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.booking_DVRLite;

import com.nds.droid.app.helper.ReminderOperartion;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.appbase.SortType;
import com.nds.epg.si.event.Event;
import com.nds.epg.si.event.EventList;
import com.nds.epg.si.event.InvalidEventFilterException;
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.si.service.ServiceList;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.BookingType;
import com.nds.epg.xtvsi.XTVEvent;
import com.nds.epg.xtvsi.XTVEventFilter;
import com.nds.epg.xtvsi.XTVEventList;
import com.nds.epg.xtvsi.XTVFilterType;
import com.nds.epg.xtvsi.XTVManager;
import com.nds.epg.xtvsi.rcm.ConflictException;

/*TestCase Description - Get the booked reminder list in sorted order of Event Name*/

public class ReminderTestCase11 extends TestCase {

    XTVManager xtvMgr = XTVManager.getInstance();

    TestCaseParam tcp = null;

    ServiceList serList = null;

    public boolean init(String id, TestCaseParam param) {

        tcp = param;
        TestLog.debug(" Inside init ReminderTestCase11... ");
        boolean status = false;
        status = !ReminderOperartion.isServiceListEmpty();
        if (status) {
            try {
                ReminderOperartion.deleteAllReminders();

            } catch (InvalidParameterException e) {
                TestLog
                        .debug(" [ReminderTestCase11][init()] Exception Caught:InvalidParameterException ");
            } catch (BookingException e) {
                TestLog
                        .debug(" [ReminderTestCase11][init()] Exception Caught:BookingException ");
            }
        }
        return status;
    }

    public void execute() {

        XTVEventFilter evFilter = null;
        XTVEventList xtvEventList = null;
        XTVEvent xtvEvent1 = null;
        XTVEvent xtvEvent2 = null;
        String firstEventName = null;
        String secondEventName = null;
        int bookingType = BookingType.NONE;
        int cmpResult = 0;
        int i = 0;
        int noOfEventsToBeAdded = 5;
        int currentEventIndex = 0;
        boolean testCasePassed = true;

        try {
            TestLog.debug(" [ReminderTestCase11][execute()] called ");
            Event event1 = ReminderOperartion.getFutureEventForBooking();
            int currentFutureEventIndex = ReminderOperartion
                    .getFutureEventIndex();
            EventList currentFutureEventList = ReminderOperartion
                    .getSelectedEventList();
            TestLog.debug("[ReminderTestCase11] [execute] before sorting");
            if (currentEventIndex < noOfEventsToBeAdded) {
                currentEventIndex++;
                Event event2 = (Event) currentFutureEventList
                        .elementAt(currentFutureEventIndex + 1);
                Event event3 = (Event) currentFutureEventList
                        .elementAt(currentFutureEventIndex + 2);
                Event event4 = (Event) currentFutureEventList
                        .elementAt(currentFutureEventIndex + 3);
                Event event5 = (Event) currentFutureEventList
                        .elementAt(currentFutureEventIndex + 4);
                TestLog
                        .debug(" [ReminderTestCase11][execute()] Name of Event2 = "
                                + event2.getEventName());
                TestLog
                        .debug(" [ReminderTestCase11][execute()] Name of Event3 = "
                                + event3.getEventName());
                TestLog
                        .debug(" [ReminderTestCase11][execute()] Name of Event4 = "
                                + event4.getEventName());
                TestLog
                        .debug(" [ReminderTestCase11][execute()] Name of Event5 = "
                                + event5.getEventName());
                bookingType = BookingType.REMIND;
                ReminderOperartion.addXTVBooking(event1, bookingType);
                ReminderOperartion.commit();
                ReminderOperartion.addXTVBooking(event2, bookingType);
                ReminderOperartion.commit();
                ReminderOperartion.addXTVBooking(event3, bookingType);
                ReminderOperartion.commit();
                ReminderOperartion.addXTVBooking(event4, bookingType);
                ReminderOperartion.commit();
                ReminderOperartion.addXTVBooking(event5, bookingType);
                ReminderOperartion.commit();
            }

            evFilter = (XTVEventFilter) XTVEventFilter.getXTVEventFilter();
            evFilter.setXTVFilterType(XTVFilterType.REMIND);
            xtvEventList = (XTVEventList) xtvMgr.getXTVEventList(evFilter,
                    SortType.EVENT_NAME);
            TestLog.debug("[ReminderTestCase11] [execute] After sorting");
            printList(xtvEventList);
            for (i = 0; i < xtvEventList.size() - 1; i++) {
                xtvEvent1 = (XTVEvent) xtvEventList.elementAt(i);
                xtvEvent2 = (XTVEvent) xtvEventList.elementAt(i + 1);
                firstEventName = xtvEvent1.getName();
                secondEventName = xtvEvent2.getName();
                cmpResult = firstEventName.compareTo(secondEventName);
                TestLog.debug(" [ReminderTestCase11][execute()] cmpResult="
                        + cmpResult + firstEventName + secondEventName);
                if (cmpResult <= 0) {
                    continue;
                } else {
                    testCasePassed = false;
                    break;
                }
            }

            if (testCasePassed == false) {
                TestLog
                        .debug(" [ReminderTestCase11][execute()] Testcase failed");
                setResult(FAIL);
            } else {
                TestLog
                        .debug(" [ReminderTestCase11][execute()] Testcase passed");
                setResult(PASS);
            }
        } catch (InvalidParameterException e) {
            TestLog
                    .debug(" [ReminderTestCase11][execute()] Exception Caught:InvalidParameterException ");
            setResult(FAIL);
        } catch (InvalidEventFilterException e) {
            TestLog
                    .debug(" [ReminderTestCase11][execute()] Exception Caught:InvalidEventFilterException ");
            setResult(FAIL);
        } catch (ConflictException e) {
            TestLog.debug("Err: ConflictException" + e.getMessage()
                    + e.getMessageId());
            setResult(FAIL);
        } catch (InvalidServiceException e) {
            TestLog.debug("Err: InvalidServiceException" + e.getMessage()
                    + e.getMessageId());
            setResult(FAIL);

        } catch (BookingException e) {
            TestLog.debug("Err: BookingException" + e.getMessage()
                    + e.getMessageId());
            setResult(FAIL);

        }
    }

    private void printList(EventList eventList) {
        while (eventList.hasNext()) {
            TestLog.debug("[ReminderTestCase11] [printList] "
                    + ((XTVEvent) eventList.next()).getName());
        }
    }

    public void unInit() {

        TestLog.debug(" Inside uninit ReminderTestCase11... ");

        try {
            ReminderOperartion.deleteAllReminders();
        } catch (InvalidParameterException e) {
            TestLog
                    .debug(" [ReminderTestCase11][unInit()] Exception Caught:InvalidParameterException ");
        } catch (BookingException e) {
            TestLog
                    .debug(" [ReminderTestCase11][unInit()] Exception Caught:BookingException ");
        }
    }
}
