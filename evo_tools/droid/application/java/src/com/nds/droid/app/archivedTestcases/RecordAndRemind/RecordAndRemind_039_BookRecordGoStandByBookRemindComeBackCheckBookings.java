/********************************************************************************************************
 *  Copyright (c) 2009  :  Cisco Video Technologies 
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ********************************************************************************************************
 *
 *  Project Name            :  EPG Engine DROID
 *  Task/Module Name   		:  RecordAndRemind
 *  File Name               :  RecordAndRemind_039_BookRecordGoStandByBookRemindComeBackCheckBookings.java
 *  Author                  :  Asif Kamal
 *
 *********************************************************************************************************/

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
import com.nds.epg.system.SystemManager;
import com.nds.epg.xtvsi.BookingType;
import com.nds.epg.xtvsi.BookingTypes;
import com.nds.epg.xtvsi.XTVEvent;
import com.nds.epg.xtvsi.XTVEventList;
import com.nds.epg.xtvsi.XTVFilterType;

/*
 *Book an future event for recording first, then go to standby and book same event for remind,
 *then come back from standby and check bookings
 * 
 *Steps
 *::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::
 *book an future event for recording
 *verify event is booked for record type
 *set STB in standby mode
 *book the same event for remind also
 *verify event is booked for remind type
 *set STB in normal mode 
 *create list for both booking
 *pass the testcase if both booking list size is equal to one
 *::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::: 
 */

public class RecordAndRemind_039_BookRecordGoStandByBookRemindComeBackCheckBookings
		extends TestCase {

	private String testCaseName = "RecordAndRemind_039_BookRecordGoStandByBookRemindComeBackCheckBookings";
	private TestCaseParam tcp = null;
	private RecordHelper recordHelper = null;
	private RecordAndRemindHelper recRemindHelper = null;
	private ServiceListHelper serviceListHelper = null;
	private EPGServiceList dvbEpgServiceList = null;
	private DVBService dvbServiceForRecordAndRemindBooking = null;
	private DVBEventList dvbEventList = null;
	private DVBEvent eventForRecordAndRemindBooking = null;
	private int bookingType = BookingTypes.BOOKING_TYPE_UNKNOWN_MASK;
	private boolean result;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.debug(testCaseName + "  init() : Start ");
		tcp = param;
		boolean status = false;
		boolean bookedForRecord = false;
		int index = 0;
		try {
			recordHelper = new RecordHelper();
			recRemindHelper = new RecordAndRemindHelper();
			serviceListHelper = new ServiceListHelper();
			dvbEpgServiceList = serviceListHelper
					.getServiceListWithAllServices();
			
			if ((dvbEpgServiceList != null)
					&& (dvbEpgServiceList.size() > RecordAndRemindSuite.ZERO_VALUE_MASK)) {
				TestLog.debug("dvbEpgServiceList size is : "
						+ dvbEpgServiceList.size());
				
				index = dvbEpgServiceList.findService(ParameterExtractor
						.getIntParamValue(tcp,
								"serviceChannelForRecordAndRemind"));
				TestLog.info("index value is : " + index);
				
				dvbServiceForRecordAndRemindBooking = (DVBService) dvbEpgServiceList
						.get(index);
				TestLog.info("dvbServiceForRemindBooking channel no  : "
						+ dvbServiceForRecordAndRemindBooking
								.getServiceChannelNumber());
				
				dvbEventList = recRemindHelper
						.getEventList(dvbServiceForRecordAndRemindBooking);
				if ((dvbEventList != null)
						&& (dvbEventList.size() > RecordAndRemindSuite.ONE_VALUE_MASK)) {
					TestLog.debug("Event list size is  : "
							+ dvbEventList.size());
					
					eventForRecordAndRemindBooking = (DVBEvent) ReminderOperartion
							.getFutureEventForBooking(dvbEventList);
					TestLog.info("eventForRemindBooking name is : "
							+ eventForRecordAndRemindBooking.getEventName());
					
					recordHelper
						.deleteAllRecords();
					
					/*
					 * booking for SCHEDULER_RECORD
					 * */
					recRemindHelper.bookForUpdateRecording(
							eventForRecordAndRemindBooking,
							BookingType.SCHEDULER_RECORD, false);
					recRemindHelper
						.commitRecord();
					
					
					/*
					 * getting booking type BOOKING_TYPE_SCHEDULER_RECORD
					 * */
					bookingType = RecordAndRemindHelper.getBookingType(
							eventForRecordAndRemindBooking,
							BookingTypes.BOOKING_TYPE_SCHEDULER_RECORD);
					if (bookingType == BookingTypes.BOOKING_TYPE_SCHEDULER_RECORD) {
						TestLog.info("dvbEvent is booked for SCHEDULER_RECORD");
						bookedForRecord = true;
					} else {
						/* FAIL THE TEST CASE */
						TestLog
						.info("dvbEvent is not booked for SCHEDULER_RECORD");
					}
				} else {
					/* FAIL THE TEST CASE */
					TestLog
					.info("dvbEventList is null or size less than one");
				}

			} else {
				/* FAIL THE TEST CASE */
				TestLog
				.info("dvbEpgServiceList is null or size less than one");
			}
			if (bookedForRecord) {
				/*
				 * setting STB to the standby mode
				 */
				SystemManager.getInstance().setSTBOperatingMode(
						SystemManager.OPERATING_MODE_STANDBY);
				if (SystemManager.getInstance().getSTBOperatingMode() == SystemManager.OPERATING_MODE_STANDBY) {
					TestLog.debug("now STB in OPERATING_MODE_STANDBY mode");
					status = true;
				} else {
					TestLog
					.debug("STB not set in OPERATING_MODE_STANDBY mode");
				}
			}
		} catch (Exception e) {
			RecordAndRemindSuite.printException(e);
		} 
		TestLog.debug(testCaseName + "  init() : Start ");
		return status;
	}

	public void execute() {
		TestLog.debug(testCaseName + "  execute() : Start ");
		boolean bookedForRemind = false;
		XTVEventList xtvEventList = null;
		XTVEventList xtvEventListForRemind = null;
		XTVEventList xtvEventListForRecord = null;
		XTVEvent xtvEvent = null;
		try {
			ReminderOperartion
				.deleteAllReminders();
			
			/*
			 * booking for REMIND
			 * */
			recRemindHelper.bookForUpdateRemind(eventForRecordAndRemindBooking,
					BookingType.REMIND, true);
			recRemindHelper
				.commitRemind();

			/*
			 * getting booking type BOOKING_TYPE_REMIND
			 * */
			bookingType = RecordAndRemindHelper.getBookingType(
					eventForRecordAndRemindBooking,
					BookingTypes.BOOKING_TYPE_REMIND);
			if (bookingType == BookingTypes.BOOKING_TYPE_REMIND) {
				TestLog.info("dvbEvent is booked for REMIND");
				bookedForRemind = true;
			} else {
				TestLog.info("dvbEvent is not booked for REMIND");
			}
			
			if (bookedForRemind) {
				/*
				 * setting STB to the normal mode
				 */
				SystemManager.getInstance().setSTBOperatingMode(
						SystemManager.OPERATING_MODE_NORMAL);
				
				if (SystemManager.getInstance().getSTBOperatingMode() == SystemManager.OPERATING_MODE_NORMAL) {
					TestLog
					.debug("now STB in OPERATING_MODE_NORMAL");
					
					/*
					 * getting xtvEventList for RECORD
					 * */
					xtvEventListForRecord = recRemindHelper
					.getXTVEventListForType(XTVFilterType.RECORD);
					TestLog
					.info("xtvEventListForRecord size is after booking both strategy"
									+ xtvEventListForRecord.size());
					
					/*
					 * getting xtvEventList for REMIND
					 * */
					xtvEventListForRemind = recRemindHelper
							.getXTVEventListForType(XTVFilterType.REMIND);
					TestLog
					.info("xtvEventListForRemind size is after booking both strategy"
							+ xtvEventListForRemind.size());
					
					/*
					 * getting xtvEventList for BOOKED
					 * */
					xtvEventList = recRemindHelper
							.getXTVEventListForType(XTVFilterType.BOOKED);
					if ((xtvEventList != null)
							&& (xtvEventListForRecord.size() == RecordAndRemindSuite.ONE_VALUE_MASK)
							&& (xtvEventListForRemind.size() == RecordAndRemindSuite.ONE_VALUE_MASK)
							&& (xtvEventList.size() == RecordAndRemindSuite.ONE_VALUE_MASK)) {
						
						xtvEvent = (XTVEvent) xtvEventList
								.elementAt(RecordAndRemindSuite.ZERO_INDEX_MASK);
						if (xtvEvent.getName().equals(
								eventForRecordAndRemindBooking.getEventName())) {
							result = true;
							TestLog
							.info("xtvEvent matched with eventForRecordAndRemindBooking");
						} else {
							TestLog.info("event not matching");
						}
					} else {
						TestLog
						.info("xtvEventList is null or greater than one");
					}
				} else {
					TestLog.info("STB not set in OPERATING_MODE_NORMAL mode");
				}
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
			ReminderOperartion
				.deleteAllReminders();
			recordHelper
				.deleteAllRecords();
		} catch (Exception e) {
			RecordAndRemindSuite.printException(e);
		} 
		TestLog.debug(testCaseName + "  unInit() : end ");
	}
}
