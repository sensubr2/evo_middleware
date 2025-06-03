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
 *  File Name           :  ReminderTestCase18.java
 *  Author              :  anoops
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.booking_DVRLite;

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

/*TestCase Description - Reminder notification scenario for booking type REMIND and Auto tune disabled - User cancel the notification*/

public class ReminderTestCase18 extends TestCase {

    XTVManager xtvMgr = XTVManager.getInstance();

    SystemManager sysMgr = SystemManager.getInstance();

    TestCaseParam tcp = null;

    ServiceList serList = null;

    private ReminderListenerImpl reminderListener = new ReminderListenerImpl();

    private boolean testCasePassed = false;

    private XTVEvent xtvNotifiedEvent;

    public boolean init(String id, TestCaseParam param) {

        tcp = param;
        int auto_tune = 0;
        int reminderNotificationDuration = 240;
        TestLog.debug(" Inside init ReminderTestCase18... ");
        boolean status = false;
        status = !ReminderOperartion.isServiceListEmpty();

        if (status) {
            try {
                /* Register reminder Listener */
                ReminderOperartion.registerReminderListener(reminderListener);
                ReminderOperartion.deleteAllReminders();

                /* Setting reminder notification time in seconds */
                DisplayControl displayControl = sysMgr.getDisplayControl();
                displayControl
                        .setEventReminderNotificationTime(reminderNotificationDuration);
                sysMgr.setDisplayControl(displayControl);
                TestLog.debug(" [ReminderTestCase18][execute()] called ");

                ReminderOperartion.getFutureEventForBooking();
                Event event = (Event) ReminderOperartion
                        .getSelectedEventList()
                        .elementAt(ReminderOperartion.getFutureEventIndex() + 1);
                TestLog.debug(" [ReminderTestCase18][execute()] Event name = "
                        + event.getEventName());
                ReminderOperartion.addXTVBooking(event, BookingType.REMIND);
                ReminderOperartion.commit();
                stall((ReminderOperartion.getWaitTime(event) + 1) * 1000);
                /* Setting auto tune value. */
                VideoControl videoControl = sysMgr.getVideoControl();
                videoControl.setAutoTuneOption(auto_tune);
                sysMgr.setVideoControl(videoControl);
                TestLog.debug(" [ReminderTestCase18][init()] called ");

            } catch (InvalidParameterException e) {
                TestLog
                        .debug(" [ReminderTestCase18][init()] Exception Caught:InvalidParameterException ");
            } catch (BookingException e) {
                TestLog
                        .debug(" [ReminderTestCase18][init()] Exception Caught:BookingException ");
            } catch (PersistentStoreException e) {
                TestLog
                        .debug(" [ReminderTestCase18][init()] Exception Caught:PersistentStoreException ");
            } catch (ConflictException e) {
                TestLog.debug("Err: ConflictException" + e.getMessage()
                        + e.getMessageId());
                setResult(FAIL);
            } catch (InvalidServiceException e) {
                TestLog.debug("Err: InvalidServiceException" + e.getMessage()
                        + e.getMessageId());
                setResult(FAIL);
            } catch (InvalidEventFilterException e) {
                TestLog.debug("Err: InvalidEventFilterException"
                        + e.getMessage() + e.getMessageId());
                setResult(FAIL);
            }
        }
        return status;
    }

    public void execute() {

        if (xtvNotifiedEvent != null) {
            try {
                ReminderOperartion.deleteReminder(xtvNotifiedEvent);
            } catch (InvalidParameterException e) {
                TestLog.debug("Err: InvalidParameterException" + e.getMessage()
                        + e.getMessageId());
                setResult(FAIL);
            } catch (BookingException e) {
                TestLog.debug("Err: BookingException" + e.getMessage()
                        + e.getMessageId());
                setResult(FAIL);
            }
        } else {
            TestLog.debug("Failed to recieve reminder notification");
            setResult(FAIL);
        }

    }

    private class ReminderListenerImpl implements ReminderListener {

        public void reminderNotification(EventLocator eventLocator,
                int notificationType) {

            TestLog
                    .debug(" [ReminderTestCase18][reminderNotification()] called ");
            try {
                xtvNotifiedEvent = (XTVEvent) xtvMgr.getXTVEvent(eventLocator);
            } catch (InvalidLocatorException e1) {
                TestLog
                        .debug(" [ReminderTestCase18][reminderNotification()] Exception Caught:InvalidLocatorException ");
                setResult(FAIL);
            } catch (BookingException e1) {
                TestLog
                        .debug(" [ReminderTestCase18][reminderNotification()] Exception Caught:BookingException ");
                setResult(FAIL);
            }
            switch (notificationType) {
            case ReminderNotificationType.REMINDER:
                TestLog
                        .debug(" [ReminderTestCase18][reminderNotification()] Notification for REMINDER ");
                testCasePassed = true;
                stall(ReminderOperartion.waitForActionCompletion);
                break;

            case ReminderNotificationType.TUNE:
                TestLog
                        .debug(" [ReminderTestCase18][reminderNotification()] Notification for TUNE ");
                testCasePassed = false;
                break;
            }
        }
    }

    public void unInit() {

        TestLog.debug(" Inside uninit ReminderTestCase18... ");

        if (testCasePassed == true) {
            TestLog.debug(" [ReminderTestCase18][unInit()] Testcase passed");
            setResult(PASS);
        } else {
            TestLog.debug(" [ReminderTestCase18][unInit()] Testcase failed");
            setResult(FAIL);
        }

        try {
            ReminderOperartion.deRegisterReminderListener(reminderListener);
            ReminderOperartion.deleteAllReminders();
        } catch (InvalidParameterException e) {
            TestLog
                    .debug(" [ReminderTestCase18][unInit()] InvalidParameterException");
        } catch (BookingException e) {
            TestLog.debug(" [ReminderTestCase18][unInit()] BookingException");
        }

    }
}