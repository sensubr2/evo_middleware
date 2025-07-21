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
 *  Project Name            :  EPG Engine DROID
 *  Task/Module Name   		:  RecordAndRemind
 *  File Name               :  RecordAndRemind_029_BookMaxRemindsReboot.java
 *  Author                  :  Asif Kamal
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.RecordAndRemind;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.app.helper.ReminderOperartion;
import com.nds.droid.app.helper.ServiceListHelper;
import com.nds.droid.framework.testapp.TestCaseEx;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.servicequery.EPGServiceList;
import com.nds.epg.si.event.DVBEvent;
import com.nds.epg.si.event.DVBEventList;
import com.nds.epg.si.service.DVBService;
import com.nds.epg.xtvsi.BookingType;
import com.nds.epg.xtvsi.BookingTypes;
import com.nds.epg.xtvsi.XTVEventList;
import com.nds.epg.xtvsi.XTVFilterType;

/*
 *Book max number of reminds, then reboot STB and check all reminds
 * 
 *Steps
 *::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::
 *book max number of reminds
 *receive booking list for remind type
 *verify that booking list for remind type is equal to max remind bookings
 *reboot the STB
 *pass the testcase if list for remind type is equal to max bookings after reboot
 *::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::: 
 */

public class RecordAndRemind_029_BookMaxRemindsReboot extends TestCaseEx {

	private String testCaseName = "RecordAndRemind_029_BookMaxRemindsReboot";
	private TestCaseParam tcp = null;
	private RecordAndRemindHelper recRemindHelper = null;
	private ServiceListHelper serviceListHelper = null;
	private EPGServiceList dvbEpgServiceList = null;
	private DVBService dvbServiceForRemindBooking = null;
	private DVBEventList dvbEventList = null;
	private DVBEvent eventForRemindBooking = null;
	private boolean result = false;
	private int maxEventsPlusTwo = 0;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.debug(testCaseName + "  init() : Start ");
		tcp = param;
		boolean status = true;
		int index = 0;
		int bookingType = BookingTypes.BOOKING_TYPE_UNKNOWN_MASK;
		try {
			ReminderOperartion
				.deleteAllReminders();
			recRemindHelper = new RecordAndRemindHelper();
			serviceListHelper = new ServiceListHelper();
			dvbEpgServiceList = serviceListHelper
					.getServiceListWithAllServices();
			TestLog.debug("dvbEpgServiceList size is : "
					+ dvbEpgServiceList.size());
			index = dvbEpgServiceList.findService(ParameterExtractor
					.getIntParamValue(tcp, "serviceChannelForMaxReminds"));
			TestLog.info("index value is : " + index);
			dvbServiceForRemindBooking = (DVBService) dvbEpgServiceList
					.get(index);
			TestLog.info("dvbServiceForRemindBooking channel no  : "
					+ dvbServiceForRemindBooking.getServiceChannelNumber());
			maxEventsPlusTwo = ParameterExtractor.getIntParamValue(tcp,
					"maxEventsPlusTwo");
			TestLog
			.info("maxEventsPlusTwo value is : " + maxEventsPlusTwo);
			dvbEventList = recRemindHelper.getEventList(
					dvbServiceForRemindBooking, maxEventsPlusTwo);
			if ((dvbEventList != null)
					&& (dvbEventList.size() == maxEventsPlusTwo)) {
				TestLog
				.debug("Event list size is  : " + dvbEventList.size());

				/*
				 * booking max reminds, starting counter from 2, because may be
				 * 1th index event would be current event, so taking max+2
				 * events
				 */
				for (int eventCounter = 2; eventCounter < dvbEventList.size(); eventCounter++) {
					eventForRemindBooking = (DVBEvent) dvbEventList
							.elementAt(eventCounter);
					TestLog.debug("Event name"
							+ eventForRemindBooking.getEventName());
					recRemindHelper.bookForUpdateRemind(eventForRemindBooking,
							BookingType.REMIND, false);
					recRemindHelper
						.commitRemind();
					TestLog.info((eventCounter - 1)
							+ "th event is booked for REMIND");

					/*
					 * getting booking type for BOOKING_TYPE_REMIND
					 * */
					bookingType = RecordAndRemindHelper.getBookingType(
							eventForRemindBooking,
							BookingTypes.BOOKING_TYPE_REMIND);
					if (bookingType != BookingTypes.BOOKING_TYPE_REMIND) {
						TestLog.info("booking type other than remind");
						status = false;
						break;
					} else {
						bookingType = BookingTypes.BOOKING_TYPE_UNKNOWN_MASK;
					}
				}
				
				if (status) {
					XTVEventList xtvEventList = null;
					xtvEventList = recRemindHelper
								.getXTVEventListForType(XTVFilterType.REMIND);
					if ((xtvEventList != null)
							&& (xtvEventList.size() == (maxEventsPlusTwo - RecordAndRemindSuite.TWO_VALUE_MASK))) {
						TestLog.info("xtvEventList size is before reboot : "
						+ xtvEventList.size());
						
						/*
						 * STB is going to reboot
						 * */
						TestLog.info("stb is going to reboot");
						setReboot();
					} else {
						TestLog.info("xtvEventList is not equal to maxsize");
					}
				}
			} else {
				TestLog
				.info("dvbEventList is null or not equal to maxEventsPlusTwo");
				status = false;
			}
		} catch (Exception e) {
			RecordAndRemindSuite.printException(e);
			status = false;
		} 
		TestLog.debug(testCaseName + "  init() : end ");
		return status;
	}

	public void execute() {
		TestLog.debug(testCaseName + "  execute() : Start ");
		XTVEventList xtvEventList = null;
		try {
			/*
			 * getting xtvEventList after reboot and checking list size
			 * */
			xtvEventList = recRemindHelper
					.getXTVEventListForType(XTVFilterType.REMIND);
			if ((xtvEventList != null)
					&& (xtvEventList.size() == (maxEventsPlusTwo - RecordAndRemindSuite.TWO_VALUE_MASK))) {
				TestLog.info("xtvEventList size is after reboot : "
						+ xtvEventList.size());
				result = true;
			} else {
				TestLog.info("xtvEventList is not equal to maxsize");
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
		} catch (Exception e) {
			RecordAndRemindSuite.printException(e);
		} 
		testCaseName = null;
		tcp = null;
		recRemindHelper = null;
		serviceListHelper = null;
		dvbServiceForRemindBooking = null;
		dvbEventList = null;
		eventForRemindBooking = null;
		System.gc();
		TestLog.debug(testCaseName + "  unInit() : end ");
	}

	public void resume(String sequenceId, TestCaseParam param) {
		TestLog.debug(testCaseName + "  resume() : start ");
		tcp = param;
		recRemindHelper = new RecordAndRemindHelper();
		maxEventsPlusTwo = ParameterExtractor.getIntParamValue(tcp,
				"maxEventsPlusTwo");
		TestLog.info("maxEventsPlusTwo value is : " + maxEventsPlusTwo);
		TestLog
		.debug(testCaseName + "  resume() : end ");
	}
}
