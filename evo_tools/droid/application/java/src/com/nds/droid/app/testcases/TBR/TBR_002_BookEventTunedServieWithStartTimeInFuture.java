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
 *  Task/Module Name    :  Time Based Recording
 *  File Name           :  TBRTestCase2.java
 *  Author              :  PratapS
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.TBR;

import com.nds.core.epg.xtvsi.BookingOptionsImpl;
import com.nds.droid.app.helper.EventListHelper;
import com.nds.droid.app.helper.RecordHelper;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.EPGTime;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.si.event.Event;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.si.service.Service;
import com.nds.epg.si.service.ServiceList;
import com.nds.epg.si.service.ServiceLocator;
import com.nds.epg.xtvsi.BookingCommitOptions;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.BookingType;
import com.nds.epg.xtvsi.ManualRecordFrequency;
import com.nds.epg.xtvsi.RecordListener;
import com.nds.epg.xtvsi.RecordNotificationType;
import com.nds.epg.xtvsi.XTVEvent;
import com.nds.epg.xtvsi.XTVEventListener;
import com.nds.epg.xtvsi.XTVEventLocator;
import com.nds.epg.xtvsi.XTVManager;

/*TestCase Description - Schedule a recording for currently tuned service with starting time in future.
 * 
 * Note : This TestCase always fails for zapper because Engine is not checking for event expiration */

public class TBR_002_BookEventTunedServieWithStartTimeInFuture extends TestCase
		implements RecordListener, XTVEventListener {

	TestCaseParam tcp = null;
	ServiceList serList = null;

	XTVManager xtvm;
	private Service service = null;
	int indexOfService = 0;
	boolean recordNotificationRecieved = false;
	boolean isRecordStarted = false;
	XTVEvent xtvEvent = null;

	int boundaryTime = 0;
	Event event = null;
	private ServiceLocator serviceLocator;
	private int startTime;

	boolean starTimeValue, eventLocatorValue;
	private RecordHelper recordHelper;

	// private String cnam =
	// "TBR_002_BookEventTunedServieWithStartTimeInFuture";
	public boolean init(String id, TestCaseParam param) {

		this.tcp = param;
		TestLog.info(" Inside init TBRTestCase2... ");

		try {
			ServiceSelector serviceSelector = new ServiceSelector();
			serList = serviceSelector.getServiceList();
			/*
			 * read the pseudo number or logical channel number of service from
			 * suite file
			 */
			indexOfService = serList.findService(TBRSuite.pseudoNumberService1);
			service = (Service) serList.elementAt(indexOfService);
			serviceSelector.tuneToChannel(TBRSuite.pseudoNumberService1);
			TestLog.info(" [TBRTestCase2][init()] Service name = "
					+ service.getServiceName());
			TestLog.info(" [TBRTestCase2][init()] pseudoNumberService1 = "
					+ TBRSuite.pseudoNumberService1);
			stall(EventListHelper.WAIT_FOR_CHANGE);

			recordHelper = new RecordHelper();

			recordHelper.deleteAllRecords();
			xtvm = XTVManager.getInstance();
			recordHelper.registerRecordListener(this, this);

		} catch (Exception e) {
			TestLog.info(" [TBRTestCase2][init()] Exception Caught:"
					+ e.getMessage());
		}
		return true;
	}

	public void execute() {

		TestLog.info("Inside TBRTestCase2 execute");

		BookingOptionsImpl bookingOption = new BookingOptionsImpl();

		bookingOption.setBookingType(BookingType.MANUAL_RECORD);

		startTime = EPGTime.getUTCCurrentTime() + 1 * 60;

		System.out.println(EPGTime.getUTCCurrentTime() + "  StartTime ->  "
				+ startTime);
		bookingOption.setManualRecordStartTime(startTime);
		bookingOption.setManualRecordTitle("" + startTime);
		bookingOption.setManualRecordFrequency(ManualRecordFrequency.ONCE);
		bookingOption.setManualRecordDuration(60 * 1000);
		serviceLocator = service.getServiceLocator();

		try {

			EventLocator eventLocator = xtvm.addManualBooking(serviceLocator,
					bookingOption);
			xtvm.commitEventBooking(eventLocator,
					BookingCommitOptions.IGNORE_ALL_CONFLICT);
			TestLog.info(" XTVEvent booked for Recording ");

			System.out.println(" TBR_2 Event booked for Recording");
		} catch (InvalidParameterException e) {

			TestLog.info(" TBRTestCase2 Invalid Parameter Exception occured "
					+ e.getMessage());

			e.printStackTrace();
		} catch (BookingException e) {
			TestLog.info(" TBRTestCase2 Exception occured ---> Booking Exception");
			e.printStackTrace();
		}
		System.out.println(" TBR_2 stalling for 4 min.");
		stall(4 * 60 * 1000);
	}

	public void unInit() {
		TestLog.info(" Inside uninit TBRTestCase2... ");

		try {
			recordHelper.deRegisterRecordListener(this, this);

		} catch (InvalidParameterException e) {
			TestLog.debug(" [TBR_2][unInit()] Exception Caught:InvalidParameterException "
					+ e.getMessage());
		}

		if (starTimeValue && eventLocatorValue) {

			setResult(PASS);
		} else {
			setResult(FAIL);
		}

		xtvEvent = null;
		xtvm = null;
		serList = null;
	}

	public void recordNotification(EventLocator eventLocator, int type,
			int reason) {

		TestLog.info("TBRTestCase2 record Listener recieved "
				+ eventLocator.getType() + "  " + type + "  " + reason);

		XTVEventLocator xtvEventLocator = null;
		if (type == RecordNotificationType.RECORD_STARTED) {

			System.out.println(" Recording Started");
		}

		if (type == RecordNotificationType.RECORD_FAILED) {

			System.out.println(" Recording Failed");
		}

		if (type == RecordNotificationType.RECORD_STOPED) {

			System.out.println("Recording Stopped");

			try {

				xtvEventLocator = (XTVEventLocator) eventLocator;
				if (xtvEventLocator.getServiceLocator().equal(serviceLocator)) {

					TestLog.info("Service Locator matches");
					eventLocatorValue = true;

				} else {

					TestLog.info(" Different Service Locator ");
				}

				Event xtvEent = xtvm.getXTVEvent(eventLocator);

				if (xtvEent.getEventStartTime() == startTime) {

					TestLog.info("Start Time Matches ");

					starTimeValue = true;
				}

			} catch (InvalidLocatorException e) {
				TestLog.info(" TBRTestCase2 Exception caught " + e.getMessage()
						+ "  " + e.getClass().getName());
				e.printStackTrace();
			} catch (BookingException e) {
				e.printStackTrace();
				TestLog.info(e.getMessage() + "  " + e.getClass().getName());
			}

		}

	}

	public void xtvEventNotification(EventLocator eventLocator, int type,
			int eventPropertyType) {

		TestLog.info(" [TBRTesCase2] [ xtvEventNotification] recieved   type -> "
				+ type);
	}

}
