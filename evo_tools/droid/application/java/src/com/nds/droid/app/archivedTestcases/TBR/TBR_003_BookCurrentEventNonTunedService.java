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
 *  File Name           :  TBRTestCase3.java
 *  Author              :  PratapS
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.TBR;

import com.nds.core.epg.xtvsi.BookingOptionsImpl;
import com.nds.droid.app.helper.EventListHelper;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.EPGTime;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.si.event.Event;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.si.service.Service;
import com.nds.epg.si.service.ServiceList;
import com.nds.epg.si.service.ServiceLocator;
import com.nds.epg.si.service.ServiceNotFoundException;
import com.nds.epg.xtvsi.BookingCommitOptions;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.BookingType;
import com.nds.epg.xtvsi.ManualRecordFrequency;
import com.nds.epg.xtvsi.RecordListener;
import com.nds.epg.xtvsi.RecordNotificationType;
import com.nds.epg.xtvsi.XTVEvent;
import com.nds.epg.xtvsi.XTVEventLocator;
import com.nds.epg.xtvsi.XTVManager;

/*TestCase Description - Schedule a recording for non tuned service with current starting time.
 * 
 * Note : This TestCase always fails for zapper because Engine is not checking for event expiration */

public class TBR_003_BookCurrentEventNonTunedService extends TestCase implements
		RecordListener {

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

	public boolean init(String id, TestCaseParam param) {

		this.tcp = param;
		TestLog.info(" Inside init TBRTestCase3... ");

		ServiceSelector serviceSelector = new ServiceSelector();
		serList = serviceSelector.getServiceList();
		/*
		 * read the pseudo number or logical channel number of service from
		 * suite file
		 */
		try {
			indexOfService = serList.findService(TBRSuite.pseudoNumberService1);

			service = (Service) serList.elementAt(indexOfService);

			TestLog.info(" [TBRTestCase3][init()] Service name = "
					+ service.getServiceName());
			TestLog.info(" [TBRTestCase3][init()] pseudoNumberService1 = "
					+ TBRSuite.pseudoNumberService1);

			xtvm = XTVManager.getInstance();
			xtvm.registerRecordListener(this);

			stall(EventListHelper.WAIT_FOR_CHANGE);

		} catch (ServiceNotFoundException e1) {

			TestLog.info(" [TBRTestCase3][init()] exception caught Service Not Found Exception");

			e1.printStackTrace();
		} catch (IllegalArgumentException e1) {

			TestLog.info(" [TBRTestCase3][init()] exception caught IllegalArgumentException Exception");
			e1.printStackTrace();
		} catch (InvalidServiceException e1) {
			TestLog.info(" [TBRTestCase3][init()] exception caught InvalidServiceException");
			e1.printStackTrace();
		} catch (InvalidParameterException e1) {
			TestLog.info(" [TBRTestCase3][init()] exception caught InvalidParameterException");
			e1.printStackTrace();
		}

		return true;
	}

	public void execute() {

		TestLog.info("Inside TBRTestCase3 execute");

		BookingOptionsImpl bookingOption = new BookingOptionsImpl();

		bookingOption.setBookingType(BookingType.MANUAL_RECORD);
		startTime = EPGTime.getUTCCurrentTime();
		bookingOption.setManualRecordStartTime(startTime);
		bookingOption.setManualRecordFrequency(ManualRecordFrequency.ONCE);
		bookingOption.setManualRecordDuration(60 * 1000);
		serviceLocator = service.getServiceLocator();

		try {

			EventLocator eventLocator = xtvm.addManualBooking(serviceLocator,
					bookingOption);
			xtvm.commitEventBooking(eventLocator,
					BookingCommitOptions.IGNORE_ALL_CONFLICT);

			stall(EventListHelper.WAIT_FOR_NOTIFICATION);
		} catch (InvalidParameterException e) {

			TestLog.info(" [TBRTestCase3][execute()] Parameter Exception occured "
					+ e.getMessage());

		} catch (BookingException e) {
			TestLog.info(" [TBRTestCase3][execute()] Exception occured ---> Booking Exception "
					+ e.getMessage());
			e.printStackTrace();
		}
stall(4 * 60 * 1000);
	}

	public void unInit() {
		TestLog.info(" Inside uninit TBRTestCase3... ");

		if (starTimeValue && eventLocatorValue) {

			setResult(PASS);
		} else {
			setResult(FAIL);
		}
		try {
			xtvm.deRegisterRecordListener(this);

		} catch (InvalidParameterException e) {

		}
		xtvEvent = null;
		xtvm = null;
		serList = null;
	}

	public void recordNotification(EventLocator eventLocator, int type,
			int reason) {

		TestLog.info("TBRTestCase3 record Listener recieved "
				+ eventLocator.getType() + "  " + type + "  " + reason);

		if (type == RecordNotificationType.RECORD_STARTED) {

			System.out.println(" Recording Started");
		}

		if (type == RecordNotificationType.RECORD_FAILED) {

			System.out.println(" Recording Failed");
		}

		if (type == RecordNotificationType.RECORD_STOPED) {

			System.out.println("Recording Stopped");

			XTVEventLocator xtvEventLocator = null;
			try {

				xtvEventLocator = (XTVEventLocator) eventLocator;
				if (xtvEventLocator.getServiceLocator().equal(serviceLocator)) {

					TestLog.info("Service Locator matches");
					eventLocatorValue = true;

				} else {

					TestLog.info(" Different Servie Locator ");
				}

				Event xtvEent = xtvm.getXTVEvent(eventLocator);

				if (xtvEent.getEventStartTime() == startTime) {

					TestLog.info("Start Time Matches ");

					starTimeValue = true;
				}

			} catch (InvalidLocatorException e) {
				TestLog.info(" TBRTestCase3 Exception caught " + e.getMessage()
						+ "  " + e.getClass().getName());
			} catch (BookingException e) {
				e.printStackTrace();
				TestLog.info(e.getMessage() + "  " + e.getClass().getName());
			}
		}
	}

}
