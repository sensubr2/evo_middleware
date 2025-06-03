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
 *  File Name           :  ReminderTestCase5.java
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
import com.nds.epg.si.event.Event;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.si.event.InvalidEventFilterException;
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.si.service.ServiceList;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.BookingType;
import com.nds.epg.xtvsi.XTVManager;
import com.nds.epg.xtvsi.rcm.ConflictException;

/*TestCase Description - Book a future event for booking type AUTO_TUNE_REMIND with commit option*/

public class ReminderTestCase5 extends TestCase {

    XTVManager xtvMgr = XTVManager.getInstance();

    TestCaseParam tcp = null;

    ServiceList serList = null;

    public boolean init(String id, TestCaseParam param) {

        tcp = param;
        TestLog.debug(" Inside init ReminderTestCase5... ");
        boolean status = false;
        status = !ReminderOperartion.isServiceListEmpty();
        if (status) {
            try {
                ReminderOperartion.deleteAllReminders();

            } catch (InvalidParameterException e) {
                TestLog
                        .debug(" [ReminderTestCase5][init()] Exception Caught:InvalidParameterException ");
            } catch (BookingException e) {
                TestLog
                        .debug(" [ReminderTestCase5][init()] Exception Caught:BookingException ");
            }
        }
        return status;
    }

    public void execute() {

        int bookedStatus = BookingType.NONE;

        try {

            Event event = ReminderOperartion.getFutureEventForBooking();
            TestLog.debug(" [ReminderTestCase5][execute()] Event name = "
                    + event.getEventName());
            ReminderOperartion.addXTVBooking(event,
                    BookingType.AUTO_TUNE_REMIND);
            ReminderOperartion.commit();
            EventLocator evtLoc = event.getEventLocator();
            bookedStatus = xtvMgr.isEventBooked(evtLoc);
            TestLog.debug(" [ReminderTestCase5][execute()] bookedStatus = "
                    + bookedStatus);

            if (bookedStatus == BookingType.NONE) {
                TestLog
                        .debug(" [ReminderTestCase5][execute()] Testcase failed");
                setResult(FAIL);
            } else {
                TestLog
                        .debug(" [ReminderTestCase5][execute()] Testcase passed");
                setResult(PASS);
            }

        } catch (InvalidParameterException e) {
            TestLog
                    .debug(" [ReminderTestCase5][execute()] Exception Caught:InvalidParameterException ");
            setResult(FAIL);
        } catch (InvalidEventFilterException e) {
            TestLog
                    .debug(" [ReminderTestCase5][execute()] Exception Caught:InvalidEventFilterException ");
            setResult(FAIL);
        } catch (BookingException e) {
            TestLog.debug("[ReminderTestCase5] [execute] BookingException"
                    + e.getMessageId() + e.getMessage());
            e.printStackTrace();
        } catch (ConflictException e) {
            TestLog.debug("[ReminderTestCase5] [execute] ConflictException"
                    + e.getMessageId() + e.getMessage());
            e.printStackTrace();
        } catch (InvalidServiceException e) {
            TestLog.debug("Err: InvalidServiceException" + e.getMessage()
                    + "ID" + e.getMessageId());
            setResult(FAIL);
        }
    }

    public void unInit() {

        TestLog.debug(" Inside uninit ReminderTestCase5... ");

        try {
            ReminderOperartion.deleteAllReminders();
        } catch (InvalidParameterException e) {
            TestLog
                    .debug(" [ReminderTestCase5][unInit()] Exception Caught:InvalidParameterException ");
        } catch (BookingException e) {
            TestLog
                    .debug(" [ReminderTestCase5][unInit()] Exception Caught:BookingException ");
        }

    }
}