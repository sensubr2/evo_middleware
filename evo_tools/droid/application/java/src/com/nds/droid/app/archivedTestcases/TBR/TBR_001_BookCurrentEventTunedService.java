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
 *  File Name           :  "+cname+".java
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
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.si.service.Service;
import com.nds.epg.si.service.ServiceList;
import com.nds.epg.si.service.ServiceLocator;
import com.nds.epg.si.service.ServiceNotFoundException;
import com.nds.epg.stream.StreamException;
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

/*TestCase Description - Schedule a recording for currently tuned service with current starting time.
 * 
 * Note : This TestCase always fails for zapper because Engine is not checking for event expiration */

public class TBR_001_BookCurrentEventTunedService extends TestCase implements
		RecordListener, XTVEventListener {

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
	private String cname = "TBR_001_BookCurrentEventTunedService";

	public boolean init(String id, TestCaseParam param) {

		this.tcp = param;
		TestLog.info(" Inside init " + cname + "... ");

		ServiceSelector serviceSelector = new ServiceSelector();
		serList = serviceSelector.getServiceList();

		try {
			indexOfService = serList.findService(TBRSuite.pseudoNumberService1);
			recordHelper = new RecordHelper();
			recordHelper.registerRecordListener(this, this);
			recordHelper.deleteAllRecords();
			service = (Service) serList.elementAt(indexOfService);
			serviceSelector.tuneToChannel(TBRSuite.pseudoNumberService1);

			stall(EventListHelper.WAIT_FOR_CHANGE);
			TestLog.info(" [" + cname + "][init()] Service name = "
					+ service.getServiceName());
			TestLog.info(" [" + cname + "][init()] pseudoNumberService1 = "
					+ TBRSuite.pseudoNumberService1);

			stall(EventListHelper.WAIT_FOR_CHANGE);

			xtvm = XTVManager.getInstance();

		} catch (ServiceNotFoundException e1) {
			TestLog.info(" [" + cname
					+ "][init()] exception caught Service Not Found Exception");

			e1.printStackTrace();
		} catch (IllegalArgumentException e1) {

			TestLog.info(" ["
					+ cname
					+ "][init()] exception caught IllegalArgumentException Exception");
			e1.printStackTrace();
		} catch (InvalidLocatorException e1) {
			TestLog.info(" [" + cname
					+ "][init()] exception caught InvalidLocatorException");

			e1.printStackTrace();
		} catch (StreamException e1) {
			TestLog.info(" [" + cname
					+ "][init()] exception caught StreamException");
			e1.printStackTrace();
		} catch (InvalidServiceException e1) {
			TestLog.info(" [" + cname
					+ "][init()] exception caught InvalidServiceException");
			e1.printStackTrace();
		} catch (InvalidParameterException e1) {
			TestLog.info(" [" + cname
					+ "][init()] exception caught InvalidParameterException");
			e1.printStackTrace();

		} catch (BookingException e) {
			TestLog.debug(" [BookRecordingTestCase1][init()] Exception Caught:BookingException"
					+ e.getMessage());
		}
		return true;
	}

	public void execute() {

		TestLog.info("Inside " + cname + " execute");

		BookingOptionsImpl bookingOption = new BookingOptionsImpl();
		TestLog.info("[" + cname + "] execute(): Creating Booking Options");
		bookingOption.setBookingType(BookingType.MANUAL_RECORD);
		bookingOption.setManualRecordDuration(60 * 1000);
		startTime = EPGTime.getUTCCurrentTime();
		bookingOption.setManualRecordStartTime(startTime);
		bookingOption.setManualRecordFrequency(ManualRecordFrequency.ONCE);
		TestLog.info("[" + cname + "] execute(): Booking Options created ");

		serviceLocator = service.getServiceLocator();
		TestLog.info("[" + cname + "] execute(): Service Locator "
				+ serviceLocator);

		try {
			TestLog.info("[" + cname + "] execute(): Booking XTV Event...");
			EventLocator eventLocator = xtvm.addManualBooking(serviceLocator,
					bookingOption);

			System.out.println("[" + cname
					+ "] execute():  Commiting Event Booking");
			xtvm.commitEventBooking(eventLocator,
					BookingCommitOptions.IGNORE_ALL_CONFLICT);

			System.out.println(" XtvEvent Booked for Recording");
			TestLog.info("[" + cname
					+ "] XTVEvent excute(): booked for Recording ");

			System.out.println(" Stalling for 2 minute");
			stall(2 * 60 * 1000);
		} catch (InvalidParameterException e) {

			TestLog.info(" [" + cname
					+ "][execute()] Parameter Exception occured "
					+ e.getMessage());

			e.printStackTrace();
		} catch (BookingException e) {
			TestLog.info(" [" + cname
					+ "][execute()] Exception occured ---> Booking Exception "
					+ e.getMessage() + " " + e.getMessageId());
			e.printStackTrace();
		}

		TestLog.info("[" + cname + "] execute() end");
	}

	public void unInit() {
		TestLog.info(" Inside uninit " + cname + "... startimeValue "
				+ starTimeValue);
		System.out.println(" Inside uninit " + cname + "... startimeValue "
				+ starTimeValue + " eventLocatorValue " + eventLocatorValue);
		try {
			recordHelper.deRegisterRecordListener(this, this);

		} catch (InvalidParameterException e) {
			TestLog.debug(" [" + cname
					+ "][unInit()] Exception Caught:InvalidParameterException "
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

		TestLog.info("[" + cname + "]record Listener recieved "
				+ eventLocator.getType() + "  " + type + "  " + reason);

		System.out.println("[" + cname + "]record Listener recieved "
				+ eventLocator.getType() + "  " + type + "  " + reason);

		if (type == RecordNotificationType.RECORD_STARTED) {

			System.out.println(" Recording Starting");
		}

		if (type == RecordNotificationType.RECORD_FAILED) {

			System.out.println(" Recroding Failed");
		}

		if (type == RecordNotificationType.RECORD_STOPED) {

			System.out.println("Recording Stopped");

			XTVEventLocator xtvEventLocator = null;
			try {

				xtvEventLocator = (XTVEventLocator) eventLocator;
				if (xtvEventLocator.getServiceLocator().equal(serviceLocator)) {

					System.out
							.println("Record Notification(): Service Locator matches");
					eventLocatorValue = true;

				} else {

					TestLog.info(" Different Servie Locator " + serviceLocator
							+ "  " + xtvEventLocator.getServiceLocator());
				}

				Event xtvEent = xtvm.getXTVEvent(eventLocator);

				TestLog.info(" Record Notification +"
						+ xtvEent.getEventStartTime() + " " + startTime);
				if (xtvEent.getEventStartTime() == startTime) {

					TestLog.info("Start Time Matches ");

					starTimeValue = true;
				}

			} catch (InvalidLocatorException e) {
				TestLog.info(cname
						+ " Record Notification(): Exception caught "
						+ e.getMessage() + "  " + e.getClass().getName());
				e.printStackTrace();
			} catch (BookingException e) {
				e.printStackTrace();
				TestLog.info(e.getMessage() + "  " + e.getClass().getName());
			}
		}
	}

	public void xtvEventNotification(EventLocator eventLocator, int type,
			int eventPropertyType) {

		TestLog.info(" [TBRTesCase1] [ xtvEventNotification] recieved   type -> "
				+ type);

	}

}
