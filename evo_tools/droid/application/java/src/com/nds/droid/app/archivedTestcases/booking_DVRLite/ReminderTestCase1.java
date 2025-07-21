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
 *  File Name           :  ReminderTestCase1.java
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
import com.nds.epg.appbase.EPGTime;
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
import com.nds.epg.xtvsi.XTVEvent;
import com.nds.epg.xtvsi.XTVManager;

/*TestCase Description - Book a current event for booking type REMIND
 * 
 * Note : This TestCase always fails for zapper because Engine is not checking for event expiration */

public class ReminderTestCase1 extends TestCase {

    TestCaseParam tcp = null;

    ServiceList serList = null;

    private Service service = null;

    public boolean init(String id, TestCaseParam param) {

	tcp = param;
	TestLog.debug(" Inside init ReminderTestCase1... ");

	try {

	    ReminderOperartion.deleteAllReminders();
	    ServiceSelector serviceSelector = new ServiceSelector();
	    serList = serviceSelector.getServiceList();
	    service = (Service) serList.elementAt(ParameterExtractor
		    .getIntParamValue(tcp, "Service1"));
	    TestLog.debug(" [ReminderTestCase1][init()] Service name = "
		    + service.getServiceName());

	} catch (InvalidServiceException e) {
	    TestLog
		    .debug(" [ReminderTestCase1][init()] Exception Caught:InvalidServiceException ");
	} catch (InvalidParameterException e) {
	    TestLog
		    .debug(" [ReminderTestCase1][init()] Exception Caught:InvalidParameterException ");
	} catch (BookingException e) {
	    TestLog
		    .debug(" [ReminderTestCase1][init()] Exception Caught:BookingException ");
	}

	return true;
    }

    public void execute() {

	XTVEvent xtvEvent = null;

	try {

	    TestLog.debug(" [ReminderTestCase1][execute()] called ");
	    DVBEventFilter eventFilter = (DVBEventFilter) DVBEventFilter
		    .getDVBEventFilter();
	    eventFilter.setEventFilterStartTime(EPGTime.getUTCCurrentTime());
	    eventFilter.setEventFilterDuration(6 * 60 * 60);
	    DVBEventList eventList = (DVBEventList) service
		    .getServiceEventList(eventFilter);
	    TestLog
		    .debug(" [ReminderTestCase1][execute()] Size of Event List is = "
			    + eventList.size());
	    Event event = (Event) eventList.elementAt(ParameterExtractor
		    .getIntParamValue(tcp, "Event1"));

	    TestLog.debug(" [ReminderTestCase1][execute()] Event name = "
		    + event.getEventName());
	    ReminderOperartion.addXTVBooking(event, BookingType.REMIND);
	    xtvEvent = (XTVEvent) XTVManager.getInstance().getXTVEvent(
		    ReminderOperartion.currLoc);
	    ReminderOperartion.deleteReminder(xtvEvent);
	    TestLog.debug(" [ReminderTestCase1][execute()] Testcase failed");
	    setResult(FAIL);

	} catch (InvalidParameterException e) {
	    TestLog
		    .debug(" [ReminderTestCase1][execute()] Exception Caught:InvalidParameterException ");
	    setResult(FAIL);
	} catch (NoSuchElementException e) {
	    TestLog
		    .debug(" [ReminderTestCase1][execute()] Exception Caught:NoSuchElementException ");
	    setResult(FAIL);
	} catch (InvalidEventFilterException e) {
	    TestLog
		    .debug(" [ReminderTestCase1][execute()] Exception Caught:InvalidEventFilterException ");
	    setResult(FAIL);
	} catch (BookingException e) {
	    TestLog
		    .debug(" [ReminderTestCase1][execute()] Exception Caught: BookingException");

	    try {
		ReminderOperartion.deleteReminder(xtvEvent);
	    } catch (InvalidParameterException e1) {
		TestLog
			.debug(" [ReminderTestCase1][execute()] Exception Caught:InvalidParameterException ");
	    } catch (BookingException e1) {
		TestLog
			.debug(" [ReminderTestCase1][execute()] Exception Caught:BookingException ");
	    }
	    TestLog.debug(" [ReminderTestCase1][execute()] Testcase passed");
	    setResult(PASS);
	} catch (Exception e) {
	    TestLog.debug(" [ReminderTestCase1][execute()] Exception Caught:"
		    + e.getMessage());
	    setResult(FAIL);
	}
    }

    public void unInit() {

	TestLog.debug(" Inside uninit ReminderTestCase1... ");
	try {
	    ReminderOperartion.deleteAllReminders();
	} catch (InvalidParameterException e) {
	    TestLog
		    .debug(" [ReminderTestCase1][unInit()] Exception Caught:InvalidParameterException ");
	} catch (BookingException e) {
	    TestLog
		    .debug(" [ReminderTestCase1][unInit()] Exception Caught:BookingException ");
	}
	return;
    }
}
