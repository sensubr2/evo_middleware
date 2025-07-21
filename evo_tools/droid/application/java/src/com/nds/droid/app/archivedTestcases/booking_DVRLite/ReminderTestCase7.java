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
 *  File Name           :  ReminderTestCase7.java
 *  Author              :  anoops
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.booking_DVRLite;

import java.util.NoSuchElementException;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.app.helper.ReminderOperartion;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.si.event.DVBEventFilter;
import com.nds.epg.si.event.DVBEventList;
import com.nds.epg.si.event.Event;
import com.nds.epg.si.event.InvalidEventFilterException;
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.si.service.Service;
import com.nds.epg.si.service.ServiceList;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.BookingType;

/*TestCase Description - Maximum Reminder booking scenario*/

public class ReminderTestCase7 extends TestCase {

    TestCaseParam tcp = null;

    ServiceList serList = null;

    private Service service = null;

    public boolean init(String id, TestCaseParam param) {
	tcp = param;
	TestLog.debug(" Inside init ReminderTestCase7... ");

	try {

	    ReminderOperartion.deleteAllReminders();
	    TestLog.debug(" [ReminderTestCase7][init()] called ");
	    ServiceSelector serviceSelector = new ServiceSelector();
	    serList = serviceSelector.getServiceList();
	    service = (Service) serList.elementAt(ParameterExtractor
		    .getIntParamValue(tcp, "Service1"));
	    TestLog.debug(" [ReminderTestCase2][init()] Service name = "
		    + service.getServiceName());

	} catch (InvalidServiceException e) {
	    TestLog
		    .debug(" [ReminderTestCase7][init()] Exception Caught:InvalidServiceException ");
	} catch (InvalidParameterException e) {
	    TestLog
		    .debug(" [ReminderTestCase7][init()] Exception Caught:InvalidParameterException ");
	} catch (BookingException e) {
	    TestLog
		    .debug(" [ReminderTestCase7][init()] Exception Caught:BookingException ");
	}
	return true;
    }

    public void execute() {

	Event event = null;
	int bookingType = BookingType.NONE;
	int i = 0;

	try {
	    DVBEventFilter eventFilter = (DVBEventFilter) DVBEventFilter
		    .getDVBEventFilter();
	    eventFilter.setEventFilterMaxEvent(ParameterExtractor
		    .getIntParamValue(tcp, "Max_Event"));
	    DVBEventList eventList = (DVBEventList) service
		    .getServiceEventList(eventFilter);
	    TestLog
		    .debug(" [ReminderTestCase7][execute()] Size of Event List is = "
			    + eventList.size());

	    for (i = 0; i <= eventList.size(); i++) {
		event = (Event) eventList.elementAt(i);
		TestLog.debug("Event name" + event.getEventName());
		bookingType = BookingType.REMIND;
		ReminderOperartion.addXTVBooking(event, bookingType);
		TestLog.debug("Booked event no" + i);
		ReminderOperartion.commit();
	    }

	    TestLog.debug(" [ReminderTestCase7][execute()] Testcase passed ");
	    setResult(FAIL);

	} catch (InvalidParameterException e) {
	    TestLog
		    .debug(" [ReminderTestCase7][execute()] Exception Caught:InvalidParameterException ");
	    setResult(FAIL);
	} catch (NoSuchElementException e) {
	    TestLog
		    .debug(" [ReminderTestCase7][execute()] Exception Caught:NoSuchElementException ");
	    setResult(FAIL);
	} catch (InvalidEventFilterException e) {
	    TestLog
		    .debug(" [ReminderTestCase7][execute()] Exception Caught:InvalidEventFilterException ");
	    setResult(FAIL);
	} catch (BookingException e) {
	    TestLog
		    .debug(" [ReminderTestCase4][execute()] Exception Caught: BookingException");
	    if (e.getMessageId() == BookingException.EXCEEDS_MAX_BOOKINGS) {
		TestLog
			.debug(" [ReminderTestCase4][execute()] Testcase passed");
		setResult(PASS);
	    } else {
		setResult(FAIL);
	    }
	} catch (Exception e) {
	    TestLog.debug(" [ReminderTestCase7][execute() Exception Caught:] "
		    + e.getMessage());
	    setResult(FAIL);
	}
    }

    public void unInit() {

	TestLog.debug(" Inside uninit ReminderTestCase7...");

	try {

	    ReminderOperartion.deleteAllReminders();
	} catch (InvalidParameterException e) {
	    TestLog
		    .debug(" [ReminderTestCase7][unInit()] Exception Caught:InvalidParameterException ");
	} catch (BookingException e) {
	    TestLog
		    .debug(" [ReminderTestCase7][unInit()] Exception Caught:BookingException ");
	}
	return;
    }
}
