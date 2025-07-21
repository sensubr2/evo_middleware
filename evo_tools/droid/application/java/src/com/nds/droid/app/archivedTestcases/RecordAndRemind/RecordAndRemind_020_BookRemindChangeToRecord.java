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
 *  File Name               :  RecordAndRemind_020_BookRemindChangeToRecord.java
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
import com.nds.epg.xtvsi.XTVManager;

/*
 *book for remind an future event then change to record
 * 
 *Steps
 *::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::
 *book remind an future event
 *receive booked notification 
 *change from remind to record booking
 *check the list for remind and record booking
 *pass the testcase if remind list is zero and record list is one
 *::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::: 
 */

public class RecordAndRemind_020_BookRemindChangeToRecord extends TestCase
		implements XTVEventListener {

	private String testCaseName = "RecordAndRemind_020_BookRemindChangeToRecord";
	private TestCaseParam tcp = null;
	private RecordHelper recordHelper = null;
	private RecordAndRemindHelper recordAndRemindHelper = null;
	private ServiceListHelper serviceListHelper = null;
	private EPGServiceList dvbEpgServiceList = null;
	private DVBService dvbServiceForRemindBooking = null;
	private DVBEventList dvbEventList = null;
	private DVBEvent eventForRemindBooking = null;
	private XTVEvent xtvEvent = null;
	private boolean result;
	private boolean bookedForRemind;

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
								"serviceChannelForRemindChangeToRecord"));
				TestLog.info("index value is : " + index);
				dvbServiceForRemindBooking = (DVBService) dvbEpgServiceList
						.get(index);
				TestLog.info("dvbServiceForRemindBooking channel no  : "
						+ dvbServiceForRemindBooking.getServiceChannelNumber());
				dvbEventList = recordAndRemindHelper
						.getEventList(dvbServiceForRemindBooking);
				if ((dvbEventList != null)
						&& (dvbEventList.size() > RecordAndRemindSuite.TWO_VALUE_MASK)) {
					TestLog.debug("Event list size is  : "
							+ dvbEventList.size());
					eventForRemindBooking = (DVBEvent) dvbEventList
											.elementAt(RecordAndRemindSuite.TWO_INDEX_MASK);
					TestLog.info("eventForRemindBooking name is : "
							+ eventForRemindBooking.getEventName());
					XTVManager.getInstance().registerXTVListener(
							XTVManager.XTV_NOTIFY_ALL_MASK, this);
					ReminderOperartion
						.deleteAllReminders();
					recordAndRemindHelper.bookForUpdateRemind(
							eventForRemindBooking,
							BookingType.REMIND, false);
					recordAndRemindHelper
						.commitRemind();
					TestLog.info("dvbEvent is booked for REMIND");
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
		 * going to update from remind to record
		 */
		int bookingType = BookingTypes.BOOKING_TYPE_UNKNOWN_MASK;
		XTVEventList xtvEventList = null;
		if (bookedForRemind) {
			try {
				recordHelper
					.deleteAllRecords();
				recordAndRemindHelper.bookForUpdateRecording(
						eventForRemindBooking,
						BookingType.SCHEDULER_RECORD, false);
				recordAndRemindHelper
					.commitRecord();
				TestLog.info("evevt is now changed from remind to record");
				
				/*
				 * getting booking type BOOKING_TYPE_SCHEDULER_RECORD as event booked for record
				 * */ 
				bookingType = RecordAndRemindHelper.getBookingType(
						eventForRemindBooking,
						BookingTypes.BOOKING_TYPE_SCHEDULER_RECORD);
				if (bookingType == BookingTypes.BOOKING_TYPE_SCHEDULER_RECORD) {
					/*
					 * getting REMIND list as this should be zero
					 * */
					xtvEventList = recordAndRemindHelper
							.getXTVEventListForType(XTVFilterType.REMIND);
					if ((xtvEventList != null)
							&& (xtvEventList.size() == RecordAndRemindSuite.ZERO_VALUE_MASK)) {
						/*
						 * getting RECORD list as this should be one
						 * */
						xtvEventList = recordAndRemindHelper
								.getXTVEventListForType(XTVFilterType.RECORD);
						if ((xtvEventList != null)
								&& (xtvEventList.size() == RecordAndRemindSuite.ONE_VALUE_MASK)) {
							xtvEvent = (XTVEvent) xtvEventList
									.elementAt(RecordAndRemindSuite.ZERO_INDEX_MASK);
							if (xtvEvent.getName().equals(
									eventForRemindBooking.getEventName())) {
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
			TestLog.info("eventForRecordBooking is not booked for remind");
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
			XTVManager.getInstance()
				.deRegisterXTVListener(XTVManager.XTV_NOTIFY_ALL_MASK, this);
		} catch (Exception e) {
			RecordAndRemindSuite.printException(e);
		} 
		tcp = null;
		recordHelper = null;
		recordAndRemindHelper = null;
		serviceListHelper = null;
		dvbServiceForRemindBooking = null;
		dvbEventList = null;
		eventForRemindBooking = null;
		xtvEvent = null;
		TestLog.debug(testCaseName + "  unInit() : end ");
	}

	public void xtvEventNotification(EventLocator eventLocator, int type,
			int eventPropertyType) {
		TestLog.debug("inside xtvEventNotification ");
		int bookingType = BookingTypes.BOOKING_TYPE_UNKNOWN_MASK;
		XTVEventList xtvEventList = null;
		if (!bookedForRemind) {
			if (type == XTVEventNotificationType.BOOKED) {
				TestLog
				.debug("xtvEventNotification: Event booked for remind. ");
				try {
					/*
					 * getting booking type BOOKING_TYPE_REMIND as event booked for remind
					 * */
					bookingType = RecordAndRemindHelper.getBookingType(
							eventForRemindBooking,
							BookingTypes.BOOKING_TYPE_REMIND);
					if (bookingType == BookingTypes.BOOKING_TYPE_REMIND) {
						xtvEventList = recordAndRemindHelper
								.getXTVEventListForType(XTVFilterType.REMIND);
						if ((xtvEventList != null)
								&& (xtvEventList.size() == RecordAndRemindSuite.ONE_VALUE_MASK)) {
							xtvEvent = (XTVEvent) xtvEventList
									.elementAt(RecordAndRemindSuite.ZERO_INDEX_MASK);
							if (xtvEvent.getName().equals(
									eventForRemindBooking.getEventName())) {
								bookedForRemind = true;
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
