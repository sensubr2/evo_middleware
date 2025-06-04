package com.nds.droid.app.testcases.booking;
import com.nds.droid.app.helper.ReminderOperartion;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.appbase.EPGTime;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.epg.appbase.SortType;
import com.nds.epg.si.event.DVBEventFilter;
import com.nds.epg.si.event.DVBEventList;
import com.nds.epg.si.event.Event;
import com.nds.epg.si.event.EventList;
import com.nds.epg.si.event.EventFilter;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.si.event.InvalidEventFilterException;
import com.nds.epg.si.service.Service;
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.si.service.ServiceList;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.BookingType;
import com.nds.epg.xtvsi.XTVEvent;
import com.nds.epg.xtvsi.XTVEventFilter;
import com.nds.epg.xtvsi.XTVEventList;
import com.nds.epg.xtvsi.XTVFilterType;
import com.nds.epg.xtvsi.XTVEventLocator;
import com.nds.epg.xtvsi.XTVManager;
import com.nds.epg.xtvsi.XTVSortType;
import com.nds.epg.xtvsi.rcm.ConflictException;
import com.nds.epg.xtvsi.CancelOption;

import java.util.NoSuchElementException;

import com.nds.epg.si.event.DVBEventFilter;
import com.nds.epg.si.event.DVBEventList;

/*TestCase Description

    1)-Book reminder for future event with bookingType REMIND and AUTO_TUNE_REMIND and commit
    2)Deletion of booked reminder
    3)Get Booked Reminders list by sortype as Event Start Time, Reverse Event Start Time and Event Name
*/
public class S2_T1_BookReminderDelSortTestCase extends TestCase {

    private XTVManager xtvMgr = XTVManager.getInstance();
    private TestCaseParam tcp = null;
    private int testCaseCounter = 0;
    public boolean init(String id, TestCaseParam param) {
        TestLog.debug(" [S2_T1_BookReminderDelSortTestCase][init()] called ");
        tcp = param;
        boolean status = false;
        status = !ReminderOperartion.isServiceListEmpty();
        if (status) {
            try {
                ReminderOperartion.deleteAllReminders();
            } catch (InvalidParameterException e) {
                TestLog
                        .debug(" [S2_T1_BookReminderDelSortTestCase][init()] Exception Caught:InvalidParameterException ");
            } catch (BookingException e) {
                TestLog
                        .debug(" [S2_T1_BookReminderDelSortTestCase][init()] Exception Caught:BookingException ");
            }
        }
        return status;
    }

public void execute() {
    try{
     // Future event Reminder booking with bookingType REMIND and Deletion
      RemindBookAndDeletion(BookingType.REMIND);
      if (getResult() == FAIL) return;
      // Future event Reminder booking with bookingType AUTO_TUNE_REMIND and Deletion
      RemindBookAndDeletion(BookingType.AUTO_TUNE_REMIND);
     if (getResult() == FAIL) return;

     // Booked Reminder list Sort order by Event Start Time
     GetBookedReminderListBasedOnSortType(SortType.EVENT_START_TIME);
    if (getResult() == FAIL) return;

     // Booked Reminder list Sort order by Reverse Event Start Time
     GetBookedReminderListBasedOnSortType(SortType.EVENT_START_TIME_REVERSE);
    if (getResult() == FAIL) return;

     // Booked Reminder list Sort order by Event Name
     GetBookedReminderListBasedOnSortType(SortType.EVENT_NAME);
     if (getResult() == FAIL) return;

     setResult(PASS); // Set overall result to PASS if all sub-tests pass
} catch (Exception e) {
    TestLog.debug(" [S2_T1_BookReminderDelSortTestCase][execute()] Exception Caught: " + e.getMessage());
}
}
private void RemindBookAndDeletion(int bookingType)
    throws InvalidParameterException, InvalidEventFilterException, InvalidServiceException, BookingException, ConflictException {
    int sizeOfReminderListBeforeDeletion = 0;
    int sizeOfReminderListAfterDeletion = 0;
    Event event = (Event) ReminderOperartion.getFutureEventForBooking();
    EventLocator evtLoc = event.getEventLocator();
    int bookedStatus = BookingType.NONE;
    testCaseCounter++;

    TestLog.debug(" [S2_T1_BookReminderDelSortTestCase][RemindBookAndDeletion()] Test Case " + testCaseCounter + " called with bookingType: " + bookingType);
    TestLog.debug(" [S2_T1_BookReminderDelSortTestCase][RemindBookAndDeletion()] Event name = " + event.getEventName());
    ReminderOperartion.addXTVBooking(event, bookingType);
    ReminderOperartion.commit();
    bookedStatus = xtvMgr.isEventBooked(evtLoc);
    TestLog.debug(" [S2_T1_BookReminderDelSortTestCase][RemindBookAndDeletion()] bookedStatus = " + bookedStatus);

    if ((bookedStatus == BookingType.REMIND) || (bookedStatus == BookingType.AUTO_TUNE_REMIND)) {
        TestLog.debug(" [S2_T1_BookReminderDelSortTestCase][RemindBookAndDeletion()] Testcase passed for bookingType: " + bookingType);
    } else {
        TestLog.debug(" [S2_T1_BookReminderDelSortTestCase][RemindBookAndDeletion()] Testcase failed for bookingType: " + bookingType);
        setResult(FAIL);
        return;
    }
    // Delete Reminder booked

    XTVEventFilter xEventFilter = (XTVEventFilter) XTVEventFilter.getXTVEventFilter();
    xEventFilter.setXTVFilterType(XTVFilterType.REMIND);
    XTVEventList xEventList1 = (XTVEventList) xtvMgr.getXTVEventList(xEventFilter, XTVSortType.EVENT_START_TIME);
    XTVEvent xtvEvent1 = (XTVEvent) xEventList1.elementAt(0);

    sizeOfReminderListBeforeDeletion = xEventList1.size();
         TestLog.debug(" [S2_T1_BookReminderDelSortTestCase][RemindBookAndDeletion()] "+ sizeOfReminderListBeforeDeletion );
    ReminderOperartion.deleteReminder(xtvEvent1);

     XTVEventList xEventList2 = (XTVEventList) xtvMgr.getXTVEventList(xEventFilter, XTVSortType.EVENT_START_TIME);
     sizeOfReminderListAfterDeletion = xEventList2.size();

     TestLog.debug(" [S2_T1_BookReminderDelSortTestCase][RemindBookAndDeletion()] " + sizeOfReminderListAfterDeletion);
     if (sizeOfReminderListBeforeDeletion <= sizeOfReminderListAfterDeletion) {
         TestLog.debug(" [S2_T1_BookReminderDelSortTestCase][RemindBookAndDeletion()] Testcase failed");
         setResult(FAIL);
     } else {
         TestLog.debug("[S2_T1_BookReminderDelSortTestCase][RemindBookAndDeletion()] Testcase passed");
     }
}

private void GetBookedReminderListBasedOnSortType(int sortType)
    throws InvalidParameterException, InvalidEventFilterException, BookingException, ConflictException, InvalidServiceException, NullPointerException {
    testCaseCounter++;
    ReminderOperartion.deleteAllReminders();
    TestLog.debug(" [S2_T1_BookReminderDelSortTestCase][GetBookedReminderListBasedOnSortType()] Test Case " + testCaseCounter + " called with sortType: " + sortType);
    XTVEventFilter evFilter = null;
    XTVEventList xtvEventList = null;
    XTVEvent xtvEvent1 = null;
    boolean isReverseSort = sortType == SortType.EVENT_START_TIME_REVERSE;
    boolean isSortByName = sortType == SortType.EVENT_NAME;

    XTVEvent xtvEvent2 = null;
    int bookingType = BookingType.NONE;
    int i = 0;
    int noOfEventsToBeAdded = 5;
    boolean testCasePassed = true;

    Event event1 = ReminderOperartion.getFutureEventForBooking();
    int currentFutureEventIndex = ReminderOperartion.getFutureEventIndex();
    EventList currentFutureEventList = ReminderOperartion.getSelectedEventList();
    if (currentFutureEventList.size() > noOfEventsToBeAdded) {
        Event event2 = (Event) currentFutureEventList.elementAt(currentFutureEventIndex + 1);
        Event event3 = (Event) currentFutureEventList.elementAt(currentFutureEventIndex + 2);
        Event event4 = (Event) currentFutureEventList.elementAt(currentFutureEventIndex + 3);
        Event event5 = (Event) currentFutureEventList.elementAt(currentFutureEventIndex + 4);
        TestLog.debug(" [S2_T1_BookReminderDelSortTestCase][GetBookedReminderListBasedOnSortType()] Name of Event2 = " + event2.getEventName());
        TestLog.debug(" [S2_T1_BookReminderDelSortTestCase][GetBookedReminderListBasedOnSortType()] Name of Event3 = " + event3.getEventName());
        TestLog.debug(" [S2_T1_BookReminderDelSortTestCase][GetBookedReminderListBasedOnSortType()] Name of Event4 = " + event4.getEventName());
        TestLog.debug(" [S2_T1_BookReminderDelSortTestCase][GetBookedReminderListBasedOnSortType()] Name of Event5 = " + event5.getEventName());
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

        evFilter = (XTVEventFilter) XTVEventFilter.getXTVEventFilter();
        evFilter.setXTVFilterType(XTVFilterType.REMIND);
        xtvEventList = (XTVEventList) xtvMgr.getXTVEventList(evFilter, sortType);
        TestLog.debug(" [S2_T1_BookReminderDelSortTestCase][GetBookedReminderListBasedOnSortType()] xtvEventList = " + xtvEventList.size());

        for (i = 0; i < xtvEventList.size() - 1; i++) {
            xtvEvent1 = (XTVEvent) xtvEventList.elementAt(i);
            xtvEvent2 = (XTVEvent) xtvEventList.elementAt(i + 1);
            boolean isOrdered = false;
            if (isSortByName) {
                String firstEventName = xtvEvent1.getName();
                String secondEventName = xtvEvent2.getName();
                int cmpResult = firstEventName.compareTo(secondEventName);
                TestLog.debug(" [S2_T1_BookReminderDelSortTestCase][GetBookedReminderListBasedOnSortType()] cmpResult=" + cmpResult + firstEventName + secondEventName);
                isOrdered = cmpResult <= 0;
            } else {
                TestLog.debug(" [S2_T1_BookReminderDelSortTestCase][GetBookedReminderListBasedOnSortType()] loop count = " + i);
                TestLog.debug(" [S2_T1_BookReminderDelSortTestCase][GetBookedReminderListBasedOnSortType()] StartTime_Current_Event = " + xtvEvent1.getEventStartTime());
                TestLog.debug(" [S2_T1_BookReminderDelSortTestCase][GetBookedReminderListBasedOnSortType()] StartTime_Next_Event = " + xtvEvent2.getEventStartTime());

                isOrdered = isReverseSort ? xtvEvent1.getEventStartTime() > xtvEvent2.getEventStartTime() : xtvEvent1.getEventStartTime() < xtvEvent2.getEventStartTime();
            }
            if (isOrdered) {
                continue;
            } else {
                testCasePassed = false;
                break;
            }
        }
        if (!testCasePassed) {
            TestLog.debug(" [S2_T1_BookReminderDelSortTestCase][GetBookedReminderListBasedOnSortType()] Testcase failed for sortType: " + sortType);
            setResult(FAIL);
        } else {
            TestLog.debug(" [S2_T1_BookReminderDelSortTestCase][GetBookedReminderListBasedOnSortType()] Testcase passed for sortType: " + sortType);
        }
    }
    else
    {
        TestLog.debug("[S2_T1_BookReminderDelSortTestCase] not enough events:");
        setResult(FAIL);
    }
}

public void unInit() {
    TestLog.debug(" Inside uninit S2_T1_BookReminderDelSortTestCase... ");
    try {
        ReminderOperartion.deleteAllReminders();
    } catch (InvalidParameterException e) {
        TestLog.debug(" [S2_T1_BookReminderDelSortTestCase][unInit()] Exception Caught:InvalidParameterException ");
    } catch (BookingException e) {
        TestLog.debug(" [S2_T1_BookReminderDelSortTestCase][unInit()] Exception Caught:BookingException ");
    }
}
}

