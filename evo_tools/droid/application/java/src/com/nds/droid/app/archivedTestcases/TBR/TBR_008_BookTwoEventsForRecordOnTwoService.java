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
 *  File Name           :  TBRTestCase8.java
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
import com.nds.epg.xtvsi.XTVEventLocator;
import com.nds.epg.xtvsi.XTVManager;
import com.nds.epg.xtvsi.rcm.ConflictException;
import com.nds.epg.xtvsi.rcm.ResourceConflictManager;
import com.nds.droid.framework.util.TestLog;

/*TestCase Description - Schedule  recording of two events on two services.
 * 
 * Note : This TestCase always fails for zapper because Engine is not checking for event expiration */

public class TBR_008_BookTwoEventsForRecordOnTwoService extends TestCase
		implements RecordListener {

	TestCaseParam tcp = null;
	ServiceList serList = null;

	XTVManager xtvm;
	private Service service1 = null;
	int indexOfService1 = 0;
	boolean recordNotificationRecieved = false;
	boolean isRecordStarted = false;
	XTVEvent xtvEvent = null;

	int boundaryTime = 0;
	Event event = null;
	private ServiceLocator serviceLocator;
	private int startTime;
	private int starTime2;
	boolean starTimeValue, eventLocatorValue, starTimeValue2,
			eventLocatorValue2;
	private Service service2;
	private int indexOfService2;
	private ServiceLocator serviceLocator2;
	private RecordHelper recordHelper;
	private boolean isConflictHappen;

	public boolean init(String id, TestCaseParam param) {

		this.tcp = param;
		TestLog.info(" Inside init TBRTestCase8... ");

		ServiceSelector serviceSelector = new ServiceSelector();
		serList = serviceSelector.getServiceList();
		/*
		 * read the pseudo number or logical channel number of service from
		 * suite file
		 */
		try {

			indexOfService1 = serList
					.findService(TBRSuite.pseudoNumberService1);
			indexOfService2 = serList
					.findService(TBRSuite.pseudoNumberService1);

			service1 = (Service) serList.elementAt(indexOfService1);
			// serviceSelector.tuneToChannel(TBRSuite.pseudoNumberService1);

			service2 = (Service) serList.elementAt(indexOfService1);

			// stall(EventListHelper.WAIT_FOR_CHANGE);
			TestLog.info(" [TBRTestCase8][init()] Service name = "
					+ service1.getServiceName());
			TestLog.info(" [TBRTestCase8][init()] pseudoNumberService1 = "
					+ TBRSuite.pseudoNumberService1);

			stall(EventListHelper.WAIT_FOR_CHANGE);

			recordHelper = new RecordHelper();
			recordHelper.deleteAllRecords();

			xtvm = XTVManager.getInstance();

			xtvm.registerRecordListener(this);

		} catch (ServiceNotFoundException e1) {
			// TODO Auto-generated catch block
			TestLog.info(" [TBRTestCase8][init()] exception caught Service Not Found Exception");

			e1.printStackTrace();
		} catch (IllegalArgumentException e1) {

			TestLog.info(" [TBRTestCase8][init()] exception caught IllegalArgumentException Exception");
			e1.printStackTrace();
		} catch (InvalidServiceException e1) {
			TestLog.info(" [TBRTestCase8][init()] exception caught InvalidServiceException");
			e1.printStackTrace();
		} catch (InvalidParameterException e1) {
			TestLog.info(" [TBRTestCase8][init()] exception caught InvalidParameterException");
			e1.printStackTrace();
		} catch (BookingException e) {

			TestLog.info("[TBRTestCase8][init()] Exception occured : Booking Exception");
		}

		return true;
	}

	public void execute() {

		TestLog.info("Inside TBRTestCase8 execute");

		BookingOptionsImpl bookingOption1 = new BookingOptionsImpl();

		bookingOption1.setBookingType(BookingType.MANUAL_RECORD);
		startTime = EPGTime.getUTCCurrentTime();
		bookingOption1.setManualRecordStartTime(startTime);
		bookingOption1.setManualRecordFrequency(ManualRecordFrequency.ONCE);
		bookingOption1.setManualRecordDuration(60 * 1000);

		BookingOptionsImpl bookingOption2 = new BookingOptionsImpl();
		starTime2 = EPGTime.getUTCCurrentTime();
		bookingOption2.setBookingType(BookingType.MANUAL_RECORD);
		bookingOption2.setManualRecordStartTime(starTime2);
		bookingOption2.setManualRecordFrequency(ManualRecordFrequency.ONCE);
		bookingOption2.setManualRecordDuration(60 * 1000);
		serviceLocator = service1.getServiceLocator();
		serviceLocator2 = service2.getServiceLocator();

		try {

			EventLocator eventLocator1 = xtvm.addManualBooking(serviceLocator,
					bookingOption1);
			EventLocator eventLocator2 = xtvm.addManualBooking(serviceLocator2,
					bookingOption2);

			xtvm.commitEventBooking(eventLocator1,
					BookingCommitOptions.IGNORE_ALL_CONFLICT);
			xtvm.commitEventBooking(eventLocator2,
					BookingCommitOptions.IGNORE_ALL_CONFLICT);

			ResourceConflictManager conMgr = ResourceConflictManager
					.getInstance();
			int checkConflict = conMgr.checkConflict(eventLocator2,
					ResourceConflictManager.MASK_ALL);

			if (0 != checkConflict) {
				isConflictHappen = true;
			} else {
				isConflictHappen = false;
			}
			TestLog.debug(" [RecordHelper][hasRecordConflicts()] isConflictHappen = "
					+ isConflictHappen);

			stall(4 * 60 * 1000);

		} catch (InvalidParameterException e) {

			TestLog.info(" [TBRTestCase8][execute()] Parameter Exception occured "
					+ e.getMessage());

			e.printStackTrace();
		} catch (BookingException e) {
			TestLog.info(" [TBRTestCase8][execute()] Exception occured ---> Booking Exception "
					+ e.getMessage());
			e.printStackTrace();
		} catch (ConflictException e) {

			TestLog.info("[TBRTestCase8][execute()] Exception occured : Conflict Exception");
		}

	}

	public void unInit() {
		TestLog.info(" Inside uninit TBRTestCase8... ");

		if (isConflictHappen) {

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

		TestLog.info("TBRTestCase8 record Listener recieved "
				+ eventLocator.getType() + "  " + type + "  " + reason);

		if (type == RecordNotificationType.RECORD_STARTED) {

			System.out.println(" Recording Started");
		}

		if (type == RecordNotificationType.RECORD_FAILED) {

			System.out.println(" Recording Failed");
		}

		if (type == RecordNotificationType.RECORD_STOPED) {
			XTVEventLocator xtvEventLocator = null;
			try {

				xtvEventLocator = (XTVEventLocator) eventLocator;
				if (xtvEventLocator.getServiceLocator().equal(serviceLocator)) {

					TestLog.info("Service Locator matches");
					eventLocatorValue = true;
					System.out.println(" Event One Locator matched");

				} else if (xtvEventLocator.getServiceLocator().equal(
						serviceLocator2)) {

					TestLog.info("Service Locator2 matches");
					System.out.println(" Event two Locator matched");
					eventLocatorValue2 = true;

				}

				Event xtvEvent = xtvm.getXTVEvent(eventLocator);

				if (xtvEvent.getEventStartTime() == startTime) {

					TestLog.info("Start Time Matches ");

					starTimeValue = true;
				} else if (xtvEvent.getEventStartTime() == starTime2) {

					TestLog.info("Start Time2 Matches ");

					starTimeValue2 = true;
				}

			} catch (InvalidLocatorException e) {
				TestLog.info(" TBRTestCase8 Exception caught " + e.getMessage()
						+ "  " + e.getClass().getName());
				e.printStackTrace();
			} catch (BookingException e) {
				e.printStackTrace();
				TestLog.info(e.getMessage() + "  " + e.getClass().getName());
			}
		}
	}

}
