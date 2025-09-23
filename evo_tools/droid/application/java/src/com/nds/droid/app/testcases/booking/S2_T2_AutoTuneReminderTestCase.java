/* ***************************************************************************
 *  Copyright (c) 2025  : Synamedia Pvt Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in Synamedia Pvt Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ***************************************************************************
 *
 *  Project Name        :  Evo Platform L3
 *  Task/Module Name    :  Booking
 *  File Name           :  S2_T2_AutoTuneReminderTestCase.java
 *  Author              :  Copilot
 *
 ***************************************************************************
 */

package com.nds.droid.app.testcases.booking;

import com.nds.droid.app.helper.ReminderOperartion;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.si.event.Event;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.si.event.InvalidEventFilterException;
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.si.service.ServiceList;
import com.nds.epg.system.DisplayControl;
import com.nds.epg.system.SystemManager;
import com.nds.epg.system.VideoControl;
import com.nds.epg.system.persistentstore.PersistentStoreException;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.BookingType;
import com.nds.epg.xtvsi.ReminderListener;
import com.nds.epg.xtvsi.ReminderNotificationType;
import com.nds.epg.xtvsi.XTVEvent;
import com.nds.epg.xtvsi.XTVManager;
import com.nds.epg.xtvsi.rcm.ConflictException;

public class S2_T2_AutoTuneReminderTestCase extends TestCase {

    private final int REMINDER_NOTIFICATION_DURATION = 300;
    private final int MILISECONDS_IN_SECOND = 1000;
    private final XTVManager xtvMgr = XTVManager.getInstance();
    private final SystemManager sysMgr = SystemManager.getInstance();
    private TestCaseParam tcp = null;
    private final ReminderListenerImpl reminderListener = new ReminderListenerImpl();
    private boolean testCasePassed = false;
    private XTVEvent xtvNotifiedEvent1 = null; // For REMINDER notification (cancel)
    private XTVEvent xtvNotifiedEvent2 = null; // For TUNE notification (accept)

    public boolean init(String id, TestCaseParam param) {
        tcp = param;
        int auto_tune = VideoControl.AUTO_TUNE_OPTION_AUTO_TUNE;
        int reminderNotificationDuration = REMINDER_NOTIFICATION_DURATION;
        int stall_time = 0;

        TestLog.debug("[init] Starting initialization of S2_T2_AutoTuneReminderTestCase");
        boolean status = !ReminderOperartion.isServiceListEmpty();
        if (status) {
            try {
                TestLog.debug("[init] Registering reminder listener and deleting all reminders");
                // Scenario 1: User cancels notification
                ReminderOperartion.registerReminderListener(reminderListener);
                ReminderOperartion.deleteAllReminders();

                DisplayControl displayControl = sysMgr.getDisplayControl();
                displayControl.setEventReminderNotificationTime(reminderNotificationDuration);
                sysMgr.setDisplayControl(displayControl);

                VideoControl videoControl = sysMgr.getVideoControl();
                videoControl.setAutoTuneOption(auto_tune);
                sysMgr.setVideoControl(videoControl);

                TestLog.debug("[init] Booking event for scenario 1 ");
                Event event1 = ReminderOperartion.getFutureEventForBookingLeastDuration();
                TestLog.debug("[init] Booking event " +event1.getEventName() + " for scenario 1");
                ReminderOperartion.addXTVBooking(event1, BookingType.REMIND);
                ReminderOperartion.commit();
                /*getWaitTime returns time in seconds, add 5 sec buffer time. Convert this to miliseconds*/
                stall_time = (ReminderOperartion.getWaitTime(event1) + 5) * MILISECONDS_IN_SECOND;
                TestLog.debug("[init] Booking committed for scenario 1. Waiting  "+ stall_time +"milisec fornotification");
                stall(stall_time);
            } catch (Exception e) {
                TestLog.debug("[init] Exception: " + e.getMessage());
                e.printStackTrace();
                TestLog.debug("[init] Exception stack: " + e.toString());
                setResult(FAIL);
            }
        } else {
            TestLog.debug("[init] Service list is empty. Initialization failed.");
        }
        return status;
    }

    public void execute() {
    	int stall_time = 0;
        TestLog.debug("[execute] Starting validation for scenario 1 (cancel notification)");
        if (xtvNotifiedEvent1 != null) {
            try {
                ReminderOperartion.deleteReminder(xtvNotifiedEvent1);
                TestLog.debug("[execute] Reminder deleted for scenario 1");
                
             // Scenario 2: User accepts notification
                TestLog.debug("[execute] Booking event for scenario 2 (accept notification)");
                Event event2 = ReminderOperartion.getFutureEventForBookingLeastDuration();
                TestLog.debug("[execute] Booking event " +event2.getEventName() + " for scenario 2 (accept notification)");
                ReminderOperartion.addXTVBooking(event2, BookingType.AUTO_TUNE_REMIND);
                ReminderOperartion.commit();
                /*getWaitTime returns time in seconds, add 5 sec buffer time. Convert this to miliseconds*/
                stall_time = (ReminderOperartion.getWaitTime(event2) + 5) * MILISECONDS_IN_SECOND;
                TestLog.debug("[execute] Booking committed for scenario 1. Waiting  "+ stall_time +"milisec fornotification");
                stall(stall_time);
            } catch (Exception e) {
                TestLog.debug("[execute] Exception deleting reminder for scenario 1: " + e.getMessage());
                e.printStackTrace();
                TestLog.debug("[execute] Exception stack: " + e.toString());
                setResult(FAIL);
            }
        } else {
            TestLog.debug("[execute] No notification received for scenario 1");
            setResult(FAIL);
        }
        TestLog.debug("[execute] Starting validation for scenario 2 (accept notification)");
        if (xtvNotifiedEvent2 != null) {
            try {
                xtvNotifiedEvent2.setEventBookingAccepted();
                TestLog.debug("[execute] Booking accepted for scenario 2");
            } catch (Exception e) {
                TestLog.debug("[execute] Exception accepting booking for scenario 2: " + e.getMessage());
                e.printStackTrace();
                TestLog.debug("[execute] Exception stack: " + e.toString());
                setResult(FAIL);
            }
        } else {
            TestLog.debug("[execute] No notification received for scenario 2");
            setResult(FAIL);
        }
    }

    private class ReminderListenerImpl implements ReminderListener {
        public void reminderNotification(EventLocator eventLocator, int notificationType) {
            TestLog.debug("[reminderNotification] Received notification. Type= " + notificationType);
            try {
                XTVEvent event = (XTVEvent) xtvMgr.getXTVEvent(eventLocator);
                TestLog.debug(("[reminderNotification] event name : " + event.getName()));
                if (notificationType == ReminderNotificationType.REMINDER) {
                    xtvNotifiedEvent1 = event;
                    testCasePassed = true;
                    TestLog.debug("[reminderNotification] REMINDER notification received. Event set for scenario 1");
                } else if (notificationType == ReminderNotificationType.TUNE) {
                    xtvNotifiedEvent2 = event;
                    testCasePassed = true;
                    TestLog.debug("[reminderNotification] TUNE notification received. Event set for scenario 2");
                    stall(ReminderOperartion.waitForActionCompletion);
                }
            } catch (Exception e) {
                TestLog.debug("[reminderNotification] Exception: " + e.getMessage());
                e.printStackTrace();
                TestLog.debug("[reminderNotification] Exception stack: " + e.toString());
                setResult(FAIL);
            }
        }
    }

    public void unInit() {
        TestLog.debug("[unInit] Starting cleanup of S2_T2_AutoTuneReminderTestCase");
        if (testCasePassed) {
            TestLog.debug("[unInit] Test case PASSED.");
            setResult(PASS);
        } else {
            TestLog.debug("[unInit] Test case FAILED.");
            setResult(FAIL);
        }
        try {
            ReminderOperartion.deRegisterReminderListener(reminderListener);
            ReminderOperartion.deleteAllReminders();
            TestLog.debug("[unInit] Reminder listener deregistered and all reminders deleted.");
        } catch (Exception e) {
            TestLog.debug("[unInit] Exception during cleanup: " + e.getMessage());
            e.printStackTrace();
            TestLog.debug("[unInit] Exception stack: " + e.toString());
        }
    }
}
