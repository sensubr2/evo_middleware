/*****************************************************************************
 *  Copyright (c) 2009  :  Cisco Video Technologies 
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 *  Project Name            :  Engine DROID
 *  Task/Module Name   		:  RecordAndRemind
 *  File Name               :  RecordAndRemind_017_BookMoreThanMaxReminds.java
 *  Author                  :  Asif Kamal
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.RecordAndRemind;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.app.helper.RecordHelper;
import com.nds.droid.app.helper.ReminderOperartion;
import com.nds.droid.app.helper.ServiceListHelper;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.servicequery.EPGServiceList;
import com.nds.epg.si.event.DVBEvent;
import com.nds.epg.si.event.DVBEventList;
import com.nds.epg.si.service.DVBService;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.BookingType;
import com.nds.epg.xtvsi.BookingTypes;
import com.nds.epg.xtvsi.XTVEvent;
import com.nds.epg.xtvsi.XTVEventList;
import com.nds.epg.xtvsi.XTVFilterType;

/*
 *Book more than max number of reminds or records
 * 
 *Steps
 *::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::
 *book max number of reminds/records
 *try to book one extra remind/record
 *receive booking exception
 *receive booking list for remind/record
 *pass the testcase if list is equal to max booking
 *::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::: 
 */

public class RecordAndRemind_017_BookMoreThanMaxReminds extends TestCase {

	private String testCaseName = "RecordAndRemind_017_BookMoreThanMaxReminds";
	private TestCaseParam tcp = null;
	private RecordHelper recordHelper = null;
	private RecordAndRemindHelper recRemindHelper = null;
	private ServiceListHelper serviceListHelper = null;
	private EPGServiceList dvbEpgServiceList = null;
	private DVBService dvbServiceForRemindOrRecordBooking = null;
	private DVBEventList dvbEventList = null;
	private DVBEvent eventForRemindOrRecordBooking = null;
	private boolean result = false;
	private int maxEventsPlusThree = 0;
	private int remindRecordMask = 0;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.debug(testCaseName + "  init() : Start ");
		tcp = param;
		boolean status = false;
		int index = 0;
		int bookingType = BookingTypes.BOOKING_TYPE_UNKNOWN_MASK;
		try {
			recordHelper = new RecordHelper();
			recRemindHelper = new RecordAndRemindHelper();
			serviceListHelper = new ServiceListHelper();
			remindRecordMask = ParameterExtractor
							.getIntParamValue(tcp, "remindRecordMask");
			TestLog.info("remindRecordMask value is : "+remindRecordMask);
			switch (remindRecordMask) {
			case RecordAndRemindSuite.RECORD_MASK:
				recordHelper
					.deleteAllRecords();
				break;
			case RecordAndRemindSuite.REMIND_MASK:
				ReminderOperartion
					.deleteAllReminders();
				break;
			}
			dvbEpgServiceList = serviceListHelper
					.getServiceListWithAllServices();
			TestLog.debug("dvbEpgServiceList size is : "
					+ dvbEpgServiceList.size());
			index = dvbEpgServiceList
					.findService(ParameterExtractor.getIntParamValue(tcp,
							"serviceChannelForMoreThanMaxRecordOrRemind"));
			TestLog.info("index value is : " + index);
			dvbServiceForRemindOrRecordBooking = (DVBService) dvbEpgServiceList
					.get(index);
			TestLog.info("dvbServiceForRemindBooking channel no  : "
					+ dvbServiceForRemindOrRecordBooking.getServiceChannelNumber());
			maxEventsPlusThree = ParameterExtractor.getIntParamValue(tcp,
					"maxEventsPlusThree");
			TestLog.info("maxEventsPlusOne value is : " + maxEventsPlusThree);
			dvbEventList = recRemindHelper.getEventList(
					dvbServiceForRemindOrRecordBooking, maxEventsPlusThree);
			TestLog.debug("Event list size is  : " + dvbEventList.size());
			if ((dvbEventList != null)
					&& (dvbEventList.size() == maxEventsPlusThree)) {
				TestLog.debug("Event list size is  : " + dvbEventList.size());

				/*
				 * booking max+1 reminds or records, starting counter from 2, because may
				 * be 1th index event would be current event, so taking max+3
				 * events
				 */
				for (int eventCounter = 2; eventCounter < dvbEventList.size(); eventCounter++) {
					eventForRemindOrRecordBooking = (DVBEvent) dvbEventList
							.elementAt(eventCounter);
					TestLog.debug("Event name"
							+ eventForRemindOrRecordBooking.getEventName());
					switch (remindRecordMask) {
					case RecordAndRemindSuite.RECORD_MASK:
						recRemindHelper.bookForUpdateRecording(eventForRemindOrRecordBooking,
								BookingType.SCHEDULER_RECORD, false);
						recRemindHelper
							.commitRecord(); 
						bookingType = RecordAndRemindHelper.getBookingType(
								eventForRemindOrRecordBooking.getEventLocator(),
								eventForRemindOrRecordBooking.getEventStartTime(),
								BookingTypes.BOOKING_TYPE_SCHEDULER_RECORD);
						break;
					case RecordAndRemindSuite.REMIND_MASK:
						recRemindHelper.bookForUpdateRemind(eventForRemindOrRecordBooking,
								BookingType.REMIND, false);
						recRemindHelper
							.commitRemind(); 
						bookingType = RecordAndRemindHelper.getBookingType(
								eventForRemindOrRecordBooking.getEventLocator(),
								eventForRemindOrRecordBooking.getEventStartTime(),
								BookingTypes.BOOKING_TYPE_REMIND);
						break;
					}
					TestLog.info((eventCounter - 1)
							+ "th event is booked for REMIND");
					
					if ((bookingType == BookingTypes.BOOKING_TYPE_SCHEDULER_RECORD)
							|| (bookingType == BookingTypes.BOOKING_TYPE_REMIND)) {
						/*
						 * setting none mask to get next event booking type
						 * */ 
						bookingType = BookingTypes.BOOKING_TYPE_UNKNOWN_MASK;
					} else {
						TestLog.info("Booking other than record or remind mask");
						break;
					}
				}
			} else {
				TestLog
				.info("dvbEventList is null or not equal to maxEventsPlusThree");
			}
		} catch(Exception e) {
			RecordAndRemindSuite.printException(e);
			
			/*
			 * if booking more than max reminds or records, so handling exception here
			 * */
			if (e instanceof BookingException) {
				BookingException e1 = (BookingException) e;
				if (e1.getMessageId() == BookingException.EXCEEDS_MAX_BOOKINGS) {
					TestLog.debug("Exception of type EXCEEDS_MAX_BOOKINGS");
					status = true;
				} else {
					TestLog.info("Exception is other than EXCEEDS_MAX_BOOKINGS");
				}
			}
		} 
		TestLog.debug(testCaseName + "  init() : end ");
		return status;
	}

	public void execute() {
		TestLog.debug(testCaseName + "  execute() : Start ");
		XTVEventList xtvEventList = null;
		XTVEvent xtvEvent = null;
		DVBEvent dvbEventForMatch = null;
		int matchCounter = 0;
		try {
			/*
			 * getting record or remind list based on remindRecordMask
			 * */
			switch (remindRecordMask) {
			case RecordAndRemindSuite.RECORD_MASK:
				xtvEventList = recRemindHelper
							.getXTVEventListForType(XTVFilterType.RECORD);
				break;
			case RecordAndRemindSuite.REMIND_MASK:
				xtvEventList = recRemindHelper
							.getXTVEventListForType(XTVFilterType.REMIND);
				break;
			}
			TestLog.info("xtvEventList size is  : "
					+ xtvEventList.size());
			if ((xtvEventList != null)
					&& (xtvEventList.size() == (maxEventsPlusThree - 3))) {
				
				/*
				 * matching booked events with dvbEvent
				 * */
				for (int eventCounter = 0; eventCounter < xtvEventList.size(); eventCounter++) {
					xtvEvent = (XTVEvent) xtvEventList.elementAt(eventCounter);
					dvbEventForMatch = (DVBEvent) dvbEventList
							.elementAt(eventCounter + 2);
					if (xtvEvent.getName().equals(
							dvbEventForMatch.getEventName())) {
						matchCounter++;
					} else {
						TestLog
						.info("xtvEvent is not matching with dvbEventForMatch");
						break;
					}
				}
				
				/*
				 * verifying result based on matchCounter
				 * */
				if ((matchCounter == xtvEventList.size())
						&& (matchCounter == (maxEventsPlusThree - 3))) {
					TestLog.info("matchCounter is : " + matchCounter);
					result = true;
				} else {
					TestLog.info("matchCounter is : " + matchCounter
							+ " so, testcase failed");
				}
			} else {
				TestLog.info("xtvEventList is not equal to max booking");
			}
		} catch (Exception e) {
			RecordAndRemindSuite.printException(e);
		} 
		TestLog.debug(testCaseName + "  execute() : end ");
	}

	public void unInit() {
		TestLog.debug(testCaseName + "  unInit() : start ");
		if (result) {
			setResult(PASS);
		} else {
			setResult(FAIL);
		}
		if (dvbEpgServiceList != null) {
			dvbEpgServiceList.destroy();
			dvbEpgServiceList = null;
		}
		try {
			switch (remindRecordMask) {
			case RecordAndRemindSuite.RECORD_MASK:
				recordHelper
					.deleteAllRecords();
				break;
			case RecordAndRemindSuite.REMIND_MASK:
				ReminderOperartion
					.deleteAllReminders();
				break;
			}
		} catch (Exception e) {
			RecordAndRemindSuite.printException(e);
		} 
		testCaseName = null;
		tcp = null;
		recordHelper = null;
		recRemindHelper = null;
		serviceListHelper = null;
		dvbServiceForRemindOrRecordBooking = null;
		dvbEventList = null;
		eventForRemindOrRecordBooking = null;
		System.gc();
		TestLog.debug(testCaseName + "  unInit() : end ");
	}
}
