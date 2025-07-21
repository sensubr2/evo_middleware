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
 *  File Name           :  ReminderTestCase12.java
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

/*TestCase Description - Booking conflict scenario wrt Start Time*/

public class ReminderTestCase12 extends TestCase {

    XTVManager xtvMgr = XTVManager.getInstance();

    ResourceConflictManager conMgr = ResourceConflictManager.getInstance();

    TestCaseParam tcp = null;

    ServiceList serList = null;

    private Service service1 = null;

    private Service service2 = null;

    public boolean init(String id, TestCaseParam param) {
	tcp = param;
	TestLog.debug(" Inside init ReminderTestCase12... ");

	try {

	    ReminderOperartion.deleteAllReminders();
	    TestLog.debug(" [ReminderTestCase12][init()] called ");
	    ServiceSelector serviceSelector = new ServiceSelector();
	    serList = serviceSelector.getServiceList();
	    service1 = (Service) serList.elementAt(ParameterExtractor
		    .getIntParamValue(tcp, "Service1"));
	    service2 = (Service) serList.elementAt(ParameterExtractor
		    .getIntParamValue(tcp, "Service2"));

	    TestLog.debug(" [ReminderTestCase12][init()] First service name = "
		    + service1.getServiceName());
	    TestLog
		    .debug(" [ReminderTestCase12][init()] Second service name = "
			    + service2.getServiceName());

	} catch (InvalidServiceException e) {
	    TestLog
		    .debug(" [ReminderTestCase12][init()] Exception Caught:InvalidServiceException ");
	} catch (InvalidParameterException e) {
	    TestLog
		    .debug(" [ReminderTestCase12][init()] Exception Caught:InvalidParameterException ");
	} catch (BookingException e) {
	    TestLog
		    .debug(" [ReminderTestCase12][init()] Exception Caught:BookingException ");
	}

	return true;
    }

    public void execute() {

	Event event1 = null;
	Event event2 = null;
	XTVEventLocator xtvLoc1 = null;
	XTVEventLocator xtvLoc2 = null;
	int i = 0;
	int j = 0;
	int checkConflict1 = 0;
	int conflictIdentifier = ResourceConflictManager.INVALID_CONFLICT_IDENTIFER;
	boolean testCasePass = false;
	boolean exitLoop = true;

	try {
	    TestLog.debug(" [ReminderTestCase12][execute()] called ");
	    DVBEventFilter eventFilter = (DVBEventFilter) DVBEventFilter
		    .getDVBEventFilter();
	    eventFilter.setEventFilterStartTime(EPGTime.getUTCCurrentTime());
	    eventFilter.setEventFilterDuration(12 * 60 * 60);
	    DVBEventList eventList1 = (DVBEventList) service1
		    .getServiceEventList(eventFilter);
	    DVBEventList eventList2 = (DVBEventList) service2
		    .getServiceEventList(eventFilter);
		TestLog.debug(" [ReminderTestCase12][execute()] eventList1_size " +eventList1.size());
		TestLog.debug(" [ReminderTestCase12][execute()] eventList2_size "+eventList2.size());

	    /* Find the event of same start time */
	    for (i = 0; (i < eventList1.size()) && exitLoop; i++) {
		for (j = 0; j < eventList2.size(); j++) {
		    event1 = (Event) eventList1.elementAt(i);
		    event2 = (Event) eventList2.elementAt(j);			
			TestLog.debug(" [ReminderTestCase12][execute()] event1_EventStartTime" +event1.getEventStartTime());
			TestLog.debug(" [ReminderTestCase12][execute()] event2_EventStartTime "+event2.getEventStartTime());
			
		    if (event1.getEventStartTime() == event2
			    .getEventStartTime()) {
			TestLog
				.debug(" [ReminderTestCase12][execute()] Name of event1 = "
					+ event1.getEventName());
			TestLog
				.debug(" [ReminderTestCase12][execute()] Name of event2 = "
					+ event2.getEventName());
			BookingOptions options = BookingOptions
				.getBookingOptions(BookingType.REMIND);
			xtvLoc1 = (XTVEventLocator) xtvMgr.addEventBooking(
				event1, options);
			xtvMgr.commitEventBooking(xtvLoc1,
				BookingCommitOptions.IGNORE_ALL_CONFLICT);
			xtvLoc2 = (XTVEventLocator) xtvMgr.addEventBooking(
				event2, options);
			checkConflict1 = conMgr
				.checkConflict(
					xtvLoc2,
					ResourceConflictManager.TUNER_PREDICTED_STARTTIME_REMINDERS_MASK);

			if ((checkConflict1 & ResourceConflictManager.TUNER_PREDICTED_STARTTIME_REMINDERS_MASK) == ResourceConflictManager.TUNER_PREDICTED_STARTTIME_REMINDERS_MASK) {
			    testCasePass = true;
			    exitLoop = false;
			    break;
			} else {
			    exitLoop = false;
			    break;
			}
		    } else if (event1.getEventStartTime() > event2
			    .getEventStartTime()) {
			continue;
		    }else{		    	
			break;
		    	}
		}
	    }
	    conflictIdentifier = conMgr
		    .getConflictIdentifier(
			    xtvLoc2,
			    ResourceConflictManager.TUNER_PREDICTED_STARTTIME_REMINDERS_MASK);
	    conMgr.releaseConflictIdentifier(conflictIdentifier);

	    if (testCasePass == true) {
		xtvMgr.cancelXTVEvent(xtvLoc2, CancelOption.DELETE);
		TestLog
			.debug(" [ReminderTestCase12][execute()] Testcase passed ");
		setResult(PASS);
	    } else {
		xtvMgr.cancelXTVEvent(xtvLoc2, CancelOption.DELETE);
		TestLog
			.debug(" [ReminderTestCase12][execute()] Testcase failed ");
		setResult(FAIL);
	    }
	} catch (InvalidParameterException e) {
	    TestLog
		    .debug(" [ReminderTestCase12][execute] Exception Caught:InvalidParameterException ");
	    setResult(FAIL);
	} catch (NoSuchElementException e) {
	    TestLog
		    .debug(" [ReminderTestCase12][execute] Exception Caught:NoSuchElementException ");
	    setResult(FAIL);
	} catch (InvalidEventFilterException e) {
	    TestLog
		    .debug(" [ReminderTestCase12][execute] Exception Caught:InvalidEventFilterException ");
	    setResult(FAIL);
	} catch (BookingException e) {
	    TestLog
		    .debug(" [ReminderTestCase12][execute] Exception Caught:BookingException "
			    + e.getMessage());
	    setResult(FAIL);
	} catch (ConflictException e) {
	    TestLog
		    .debug(" [ReminderTestCase12][execute] Exception Caught:ConflictException ");
	    setResult(FAIL);
	} catch (InvalidServiceException e) {
	    TestLog
		    .debug(" [ReminderTestCase12][execute] Exception Caught:InvalidServiceException ");
	    setResult(FAIL);
	} catch (Exception e) {
	    TestLog.debug(" [ReminderTestCase12][execute] Exception Caught: "
		    + e.getMessage());
	    setResult(FAIL);
	}
    }

    public void unInit() {

	TestLog.debug(" Inside uninit ReminderTestCase12...");

	try {

	    ReminderOperartion.deleteAllReminders();
	} catch (InvalidParameterException e) {
	    TestLog
		    .debug(" [ReminderTestCase12][unInit()] Exception Caught:InvalidParameterException ");
	} catch (BookingException e) {
	    TestLog
		    .debug(" [ReminderTestCase12][unInit()] Exception Caught:BookingException ");
	}
	return;
    }
}
