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
 *  File Name           :  ReminderTestCase13.java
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
import com.nds.epg.xtvsi.BookingCommitOptions;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.BookingOptions;
import com.nds.epg.xtvsi.BookingType;
import com.nds.epg.xtvsi.CancelOption;
import com.nds.epg.xtvsi.XTVEventLocator;
import com.nds.epg.xtvsi.XTVManager;
import com.nds.epg.xtvsi.rcm.ConflictException;
import com.nds.epg.xtvsi.rcm.ResourceConflictManager;

/*TestCase Description - Booking conflict scenario wrt Event overlapping */

public class ReminderTestCase13 extends TestCase {

    XTVManager xtvMgr = XTVManager.getInstance();

    TestCaseParam tcp = null;

    ServiceList serList = null;

    private Service service1 = null;

    private Service service2 = null;

    public boolean init(String id, TestCaseParam param) {
	tcp = param;
	TestLog.debug(" Inside init ReminderTestCase13... ");

	try {

	    ReminderOperartion.deleteAllReminders();
	    TestLog.debug(" [ReminderTestCase13][init()] called ");
	    ServiceSelector serviceSelector = new ServiceSelector();
	    serList = serviceSelector.getServiceList();
	    service1 = (Service) serList.elementAt(ParameterExtractor
		    .getIntParamValue(tcp, "Service1"));
	    service2 = (Service) serList.elementAt(ParameterExtractor
		    .getIntParamValue(tcp, "Service2"));

	    TestLog.debug(" [ReminderTestCase13][init()] First service name = "
		    + service1.getServiceName());
	    TestLog
		    .debug(" [ReminderTestCase13][init()] Second service name = "
			    + service2.getServiceName());

	} catch (InvalidServiceException e) {
	    TestLog
		    .debug(" [ReminderTestCase13][init()] Exception Caught:InvalidServiceException ");
	} catch (InvalidParameterException e) {
	    TestLog
		    .debug(" [ReminderTestCase13][init()] Exception Caught:InvalidParameterException ");
	} catch (BookingException e) {
	    TestLog
		    .debug(" [ReminderTestCase13][init()] Exception Caught:BookingException ");
	}

	return true;
    }

    public void execute() {

	Event firstEventOfService1 = null;
	Event secondEventOfService1 = null;
	Event eventOfService2 = null;
	XTVEventLocator xtvLoc1 = null;
	XTVEventLocator xtvLoc2 = null;
	XTVEventLocator xtvLoc3 = null;
	int checkConflict = 0;
	boolean testCasePassed = false;

	try {
	    TestLog.debug(" [ReminderTestCase13][execute()] called ");
	    DVBEventFilter eventFilter = (DVBEventFilter) DVBEventFilter
		    .getDVBEventFilter();
	    eventFilter.setEventFilterStartTime(EPGTime.getUTCCurrentTime());
	    eventFilter.setEventFilterDuration(12 * 60 * 60);
	    DVBEventList eventList1 = (DVBEventList) service1
		    .getServiceEventList(eventFilter);
	    DVBEventList eventList2 = (DVBEventList) service2
		    .getServiceEventList(eventFilter);

	    firstEventOfService1 = (Event) eventList1
		    .elementAt(ParameterExtractor.getIntParamValue(tcp,
			    "Event1"));
	    secondEventOfService1 = (Event) eventList1
		    .elementAt(ParameterExtractor.getIntParamValue(tcp,
			    "Event2"));
	    eventOfService2 = (Event) eventList2.elementAt(ParameterExtractor
		    .getIntParamValue(tcp, "EventOfService2"));
	    TestLog.debug(" [ReminderTestCase13][execute()] Name of event1 = "
		    + firstEventOfService1.getEventName());
	    TestLog.debug(" [ReminderTestCase13][execute()] Name of event2 = "
		    + secondEventOfService1.getEventName());
	    TestLog.debug(" [ReminderTestCase13][execute()] Name of event3 = "
		    + eventOfService2.getEventName());

	    BookingOptions options = BookingOptions
		    .getBookingOptions(BookingType.REMIND);
	    xtvLoc1 = (XTVEventLocator) xtvMgr.addEventBooking(
		    firstEventOfService1, options);
	    xtvMgr.commitEventBooking(xtvLoc1,
		    BookingCommitOptions.IGNORE_ALL_CONFLICT);
	    xtvLoc2 = (XTVEventLocator) xtvMgr.addEventBooking(
		    secondEventOfService1, options);
	    xtvMgr.commitEventBooking(xtvLoc2,
		    BookingCommitOptions.IGNORE_ALL_CONFLICT);

	    if (((eventOfService2.getEventStartTime() != firstEventOfService1
		    .getEventStartTime()) || (eventOfService2
		    .getEventStartTime() != secondEventOfService1
		    .getEventStartTime()))
		    && (eventOfService2.getEventStartTime() < (secondEventOfService1
			    .getEventStartTime() + secondEventOfService1
			    .getEventDuration()))) {

		xtvLoc3 = (XTVEventLocator) xtvMgr.addEventBooking(
			eventOfService2, options);
		ResourceConflictManager conMgr = ResourceConflictManager
			.getInstance();
		checkConflict = conMgr.checkConflict(xtvLoc3,
			ResourceConflictManager.TUNER_PREDICTED_MASK);

		if ((checkConflict & ResourceConflictManager.TUNER_PREDICTED_MASK) == ResourceConflictManager.TUNER_PREDICTED_MASK) {
		    testCasePassed = true;
		}

	    } else {
		TestLog
			.debug(" [ReminderTestCase13][execute()] Event not Found matching the cretaria ");
	    }
	    if (testCasePassed == true) {
		xtvMgr.cancelXTVEvent(xtvLoc3, CancelOption.DELETE);
		TestLog
			.debug(" [ReminderTestCase13][execute()] Testcase passed ");
		setResult(PASS);
	    } else {
		xtvMgr.cancelXTVEvent(xtvLoc3, CancelOption.DELETE);
		TestLog
			.debug(" [ReminderTestCase13][execute()] Testcase failed ");
		setResult(FAIL);
	    }

	} catch (InvalidParameterException e) {
	    TestLog
		    .debug(" [ReminderTestCase13][execute] Exception Caught:InvalidParameterException "
			    + e.getMessage());
	    setResult(FAIL);
	} catch (NoSuchElementException e) {
	    TestLog
		    .debug(" [ReminderTestCase13][execute] Exception Caught:NoSuchElementException ");
	    setResult(FAIL);
	} catch (InvalidEventFilterException e) {
	    TestLog
		    .debug(" [ReminderTestCase13][execute] Exception Caught:InvalidEventFilterException ");
	    setResult(FAIL);
	} catch (BookingException e) {
	    TestLog
		    .debug(" [ReminderTestCase13][execute] Exception Caught:BookingException "
			    + e.getMessage());
	    setResult(FAIL);
	} catch (ConflictException e) {
	    TestLog
		    .debug(" [ReminderTestCase13][execute] Exception Caught:ConflictException ");
	    setResult(FAIL);
	} catch (InvalidServiceException e) {
	    TestLog
		    .debug(" [ReminderTestCase13][execute] Exception Caught:InvalidServiceException ");
	    setResult(FAIL);
	} catch (Exception e) {
	    TestLog.debug(" [ReminderTestCase13][execute] Exception Caught: "
		    + e.getMessage());
	    setResult(FAIL);
	}
    }

    public void unInit() {

	TestLog.debug(" Inside uninit ReminderTestCase13...");

	try {
	    ReminderOperartion.deleteAllReminders();
	} catch (InvalidParameterException e) {
	    TestLog
		    .debug(" [ReminderTestCase13][unInit()] Exception Caught:InvalidParameterException ");
	} catch (BookingException e) {
	    TestLog
		    .debug(" [ReminderTestCase13][unInit()] Exception Caught:BookingException ");
	}
	return;
    }
}
