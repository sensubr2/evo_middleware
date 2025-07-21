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
 *  File Name               :  RecordAndRemind_019_BookRecordChangeToRemind.java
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
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.si.service.DVBService;
import com.nds.epg.xtvsi.BookingType;
import com.nds.epg.xtvsi.BookingTypes;
import com.nds.epg.xtvsi.XTVEvent;
import com.nds.epg.xtvsi.XTVEventList;
import com.nds.epg.xtvsi.XTVEventListener;
import com.nds.epg.xtvsi.XTVEventNotificationType;
import com.nds.epg.xtvsi.XTVFilterType;

/*
 *book for record an future event, then change to remind
 * 
 *Steps
 *::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::
 *book record an future event
 *receive booked notification 
 *change from record to remind booking
 *check the list for record and remind booking
 *pass the testcase if record list is zero and remind list is one
 *::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::: 
 */

public class RecordAndRemind_019_BookRecordChangeToRemind extends TestCase
		implements XTVEventListener {

	private String testCaseName = "RecordAndRemind_019_BookRecordChangeToRemind";
	private TestCaseParam tcp = null;
	private RecordHelper recordHelper = null;
	private RecordAndRemindHelper recordAndRemindHelper = null;
	private ServiceListHelper serviceListHelper = null;
	private EPGServiceList dvbEpgServiceList = null;
	private DVBService dvbServiceForRecordBooking = null;
	private DVBEventList dvbEventList = null;
	private DVBEvent eventForRecordBooking = null;
	private XTVEvent xtvEvent = null;
	private boolean result;
	private boolean bookedForRecord;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.debug(testCaseName + "  init() : Start ");
		tcp = param;
		boolean status = true;
		int index = 0;
		try {
			recordHelper = new RecordHelper();
			recordAndRemindHelper = new RecordAndRemindHelper();
			serviceListHelper = new ServiceListHelper();
			dvbEpgServiceList = serviceListHelper
					.getServiceListWithAllServices();
			if ((dvbEpgServiceList != null)
					&& (dvbEpgServiceList.size() > RecordAndRemindSuite.ZERO_VALUE_MASK)) {
				TestLog.debug("dvbEpgServiceList size is : "
						+ dvbEpgServiceList.size());
				index = dvbEpgServiceList.findService(ParameterExtractor
						.getIntParamValue(tcp,
								"serviceChannelForRecordChangeToRemind"));
				TestLog.info("index value is : " + index);
				dvbServiceForRecordBooking = (DVBService) dvbEpgServiceList
						.get(index);
				TestLog.info("dvbServiceForRemindBooking channel no  : "
						+ dvbServiceForRecordBooking.getServiceChannelNumber());
				dvbEventList = recordAndRemindHelper
						.getEventList(dvbServiceForRecordBooking);
				if ((dvbEventList != null)
						&& (dvbEventList.size() > RecordAndRemindSuite.TWO_VALUE_MASK)) {
					TestLog.debug("Event list size is  : "
							+ dvbEventList.size());
					eventForRecordBooking = (DVBEvent) dvbEventList
										.elementAt(RecordAndRemindSuite.TWO_INDEX_MASK);
					TestLog.info("eventForRemindBooking name is : "
							+ eventForRecordBooking.getEventName());
					recordHelper
						.registerRecordListener(null, this);
					recordHelper
						.deleteAllRecords();
					recordAndRemindHelper.bookForUpdateRecording(
							eventForRecordBooking,
							BookingType.SCHEDULER_RECORD, false);
					recordAndRemindHelper
						.commitRecord();
					TestLog.info("dvbEvent is booked for SCHEDULER_RECORD");
					stall(RecordAndRemindSuite.STALL_WAIT_TIME);
				} else {
					/* FAIL THE TEST CASE */
					status = false;
					TestLog.info("dvbEventList is null or size less than one");
				}
			}
		} catch (Exception e) {
			status = false;
			RecordAndRemindSuite.printException(e);
		} 
		return status;
	}

	public void execute() {
		TestLog.debug(testCaseName + "  execute() : start ");

		/*
		 * going to update from record to remind
		 */
		int bookingType = BookingTypes.BOOKING_TYPE_UNKNOWN_MASK;
		XTVEventList xtvEventList = null;
		if (bookedForRecord) {
			try {
				ReminderOperartion
					.deleteAllReminders();
				recordAndRemindHelper.bookForUpdateRemind(
						eventForRecordBooking,
						BookingType.REMIND, false);
				recordAndRemindHelper
					.commitRemind();
				TestLog
				.info("evevt is now changed from record to remind");
					/*
					 * getting booking type BOOKING_TYPE_REMIND as event booked for remind
					 * */ 
				bookingType = RecordAndRemindHelper.getBookingType(
						eventForRecordBooking,
						BookingTypes.BOOKING_TYPE_REMIND);
				if (bookingType == BookingTypes.BOOKING_TYPE_REMIND) {
					/*
					 * getting RECORD list as this should be zero
					 * */
					xtvEventList = recordAndRemindHelper
							.getXTVEventListForType(XTVFilterType.RECORD);
					if ((xtvEventList != null)
							&& (xtvEventList.size() == RecordAndRemindSuite.ZERO_VALUE_MASK)) {
						/*
						 * getting REMIND list as this should be one
						 * */
						xtvEventList = recordAndRemindHelper
							.getXTVEventListForType(XTVFilterType.REMIND);
						if ((xtvEventList != null)
								&& (xtvEventList.size() == RecordAndRemindSuite.ONE_VALUE_MASK)) {
							xtvEvent = (XTVEvent) xtvEventList
									.elementAt(RecordAndRemindSuite.ZERO_INDEX_MASK);
							if (xtvEvent.getName().equals(
									eventForRecordBooking.getEventName())) {
								result = true;
								TestLog
								.info("xtvEvent matched with eventForRecordBooking");
							} else {
								TestLog.info("event not matching");
							}
						} else {
							TestLog
							.info("xtvEventList is null or greater than one");
						}
					} else {
						TestLog
						.info("xtvEventList is null or greater than zero");
					}
				} else {
					TestLog.info("bookingType is not SCHEDULER_RECORD");
				}
			} catch (Exception e) {
				RecordAndRemindSuite.printException(e);
			} 
		} else {
			TestLog.info("eventForRecordBooking is not booked for record");
		}
		TestLog.debug(testCaseName + "  execute() : start ");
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
			recordHelper.deleteAllRecords();
			ReminderOperartion.deleteAllReminders();
			recordHelper.deRegisterRecordListener(null, this);
		} catch (Exception e) {
			RecordAndRemindSuite.printException(e);
		} 
		tcp = null;
		recordHelper = null;
		recordAndRemindHelper = null;
		serviceListHelper = null;
		dvbServiceForRecordBooking = null;
		dvbEventList = null;
		eventForRecordBooking = null;
		xtvEvent = null;
		TestLog.debug(testCaseName + "  unInit() : end ");
	}

	public void xtvEventNotification(EventLocator eventLocator, int type,
			int eventPropertyType) {
		TestLog.debug("inside xtvEventNotification ");
		int bookingType = BookingTypes.BOOKING_TYPE_UNKNOWN_MASK;
		XTVEventList xtvEventList = null;
		if (!bookedForRecord) {
			if (type == XTVEventNotificationType.BOOKED) {
				TestLog
				.debug("xtvEventNotification: Event booked for record. ");
				try {
					/*
					 * getting booking type BOOKING_TYPE_SCHEDULER_RECORD as event booked for record
					 * */ 
					bookingType = RecordAndRemindHelper.getBookingType(
							eventForRecordBooking,
							BookingTypes.BOOKING_TYPE_SCHEDULER_RECORD);
					if (bookingType == BookingTypes.BOOKING_TYPE_SCHEDULER_RECORD) {
						xtvEventList = recordAndRemindHelper
								.getXTVEventListForType(XTVFilterType.RECORD);
						if ((xtvEventList != null)
								&& (xtvEventList.size() == RecordAndRemindSuite.ONE_VALUE_MASK)) {
							xtvEvent = (XTVEvent) xtvEventList
									.elementAt(RecordAndRemindSuite.ZERO_INDEX_MASK);
							if (xtvEvent.getName().equals(
									eventForRecordBooking.getEventName())) {
								bookedForRecord = true;
								TestLog
								.info("xtvEvent matched with eventForRecordBooking");
								stall(RecordAndRemindSuite.ZERO_WAIT_TIME);
							} else {
								TestLog.info("event not matching");
								stall(RecordAndRemindSuite.ZERO_WAIT_TIME);
							}
						} else {
							TestLog
							.info("xtvEventList is null or greater than one");
							stall(RecordAndRemindSuite.ZERO_WAIT_TIME);
						}
					} else {
						TestLog.info("bookingType is not SCHEDULER_RECORD");
						stall(RecordAndRemindSuite.ZERO_WAIT_TIME);
					}
				} catch (Exception e) {
					RecordAndRemindSuite.printException(e);
				} 
			}
		}
		TestLog.debug("Leaving  xtvEventNotification ");
	}
}
