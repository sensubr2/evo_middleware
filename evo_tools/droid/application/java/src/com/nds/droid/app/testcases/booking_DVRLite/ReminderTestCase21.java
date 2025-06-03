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
 *  File Name           :  ReminderTestCase21.java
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

/*TestCase Description - Reminder notification scenario for booking type AUTO TUNE REMIND and Auto tune disabled - User accept the notification*/

public class ReminderTestCase21 extends TestCase {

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
        int reminderNotificationDuration = 180;
        TestLog.debug(" Inside init ReminderTestCase21... ");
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

                /* Setting auto tune value. */
                VideoControl videoControl = sysMgr.getVideoControl();
                videoControl.setAutoTuneOption(auto_tune);
                sysMgr.setVideoControl(videoControl);
                TestLog.debug(" [ReminderTestCase21][init()] called ");
                TestLog.debug(" [ReminderTestCase21][execute()] called ");
                Event event = ReminderOperartion.getFutureEventForBooking();
                TestLog.debug(" [ReminderTestCase21][execute()] Event name = "
                        + event.getEventName());
                ReminderOperartion.addXTVBooking(event,
                        BookingType.AUTO_TUNE_REMIND);
                ReminderOperartion.commit();
                stall((ReminderOperartion.getWaitTime(event) + 1) * 1000);

            } catch (InvalidParameterException e) {
                TestLog
                        .debug(" [ReminderTestCase21][init()] Exception Caught:InvalidParameterException ");
            } catch (BookingException e) {
                TestLog
                        .debug(" [ReminderTestCase21][init()] Exception Caught:BookingException ");
            } catch (PersistentStoreException e) {
                TestLog
                        .debug(" [ReminderTestCase21][init()] Exception Caught:PersistentStoreException ");
            } catch (InvalidServiceException e) {
                TestLog.debug("Err: InvalidServiceException" + e.getMessage()
                        + e.getMessageId());
                setResult(FAIL);
            } catch (InvalidEventFilterException e) {
                TestLog.debug("Err: InvalidEventFilterException"
                        + e.getMessage() + e.getMessageId());
                setResult(FAIL);
            } catch (ConflictException e) {
                TestLog.debug("Err: ConflictException" + e.getMessage()
                        + e.getMessageId());
                setResult(FAIL);
            }
        }
        return status;
    }

    public void execute() {
        if (xtvNotifiedEvent != null) {
            try {
                TestLog
                        .debug(" [ReminderTestCase21][reminderNotification()] Notification for REMINDER ");
                xtvNotifiedEvent.setEventBookingAccepted();
                TestLog
                        .debug(" [ReminderTestCase21][reminderNotification()]Booking accepted by user ");
            } catch (BookingException e1) {
                TestLog
                        .debug(" [ReminderTestCase21][reminderNotification()] Exception Caught:BookingException ");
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
                    .debug(" [ReminderTestCase21][reminderNotification()] called ");
            try {
                xtvNotifiedEvent = (XTVEvent) xtvMgr.getXTVEvent(eventLocator);
            } catch (InvalidLocatorException e1) {
                TestLog
                        .debug(" [ReminderTestCase21][reminderNotification()] Exception Caught:InvalidParameterException ");
                setResult(FAIL);
            } catch (BookingException e1) {
                TestLog
                        .debug(" [ReminderTestCase21][reminderNotification()] Exception Caught:BookingException ");
                setResult(FAIL);
            }
            switch (notificationType) {
            case ReminderNotificationType.REMINDER:
                break;

            case ReminderNotificationType.TUNE:
                TestLog
                        .debug(" [ReminderTestCase21][reminderNotification()] Notification for TUNE ");
                testCasePassed = true;
                stall(ReminderOperartion.waitForActionCompletion);
                break;
            }
        }
    }

    public void unInit() {

        TestLog.debug(" Inside uninit ReminderTestCase21... ");

        if (testCasePassed == true) {
            TestLog.debug(" [ReminderTestCase21][execute()] Testcase passed");
            setResult(PASS);
        } else {
            TestLog.debug(" [ReminderTestCase21][execute()] Testcase failed");
            setResult(FAIL);
        }

        try {

            ReminderOperartion.deRegisterReminderListener(reminderListener);
            ReminderOperartion.deleteAllReminders();
        } catch (InvalidParameterException e) {
            TestLog
                    .debug(" [ReminderTestCase21][unInit()] InvalidParameterException");
        } catch (BookingException e) {
            TestLog.debug(" [ReminderTestCase21][unInit()] BookingException");
        }
        return;
    }
}
