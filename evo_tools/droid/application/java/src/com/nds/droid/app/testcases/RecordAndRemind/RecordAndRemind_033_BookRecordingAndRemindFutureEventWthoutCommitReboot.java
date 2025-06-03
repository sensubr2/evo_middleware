/*********************************************************************************************************
 *  Copyright (c) 2009  :  Cisco Video Technologies 
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *********************************************************************************************************
 *
 *  Project Name            :  Engine DROID
 *  Task/Module Name   		:  RecordAndRemind
 *  File Name               :  RecordAndRemind_033_BookRecordingAndRemindFutureEventWthoutCommitReboot.java
 *  Author                  :  Asif Kamal
 *
 *********************************************************************************************************/

package com.nds.droid.app.testcases.RecordAndRemind;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.app.helper.RecordHelper;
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
import com.nds.epg.xtvsi.XTVEventList;
import com.nds.epg.xtvsi.XTVFilterType;

/*
 *Book for recording and remind an future event without commit reboot STB
 * 
 *Steps
 *::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::
 *book an future event for record without commit 
 *book same event for remind without commit
 *reboot STB
 *create list for record and remind type  
 *pass the testcase if booked list for both type is equal to zero after reboot
 *::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::: 
 */

public class RecordAndRemind_033_BookRecordingAndRemindFutureEventWthoutCommitReboot
		extends TestCaseEx {

	private String testCaseName = "RecordAndRemind_033_BookRecordingAndRemindFutureEventWthoutCommitReboot";
	private TestCaseParam tcp = null;
	private RecordHelper recordHelper = null;
	private RecordAndRemindHelper recordAndRemindHelper = null;
	private ServiceListHelper serviceListHelper = null;
	private EPGServiceList dvbEpgServiceList = null;
	private DVBService dvbServiceForRecordAndRemindBooking = null;
	private DVBEventList dvbEventList = null;
	private DVBEvent eventForRecordAndRemindBooking = null;
	private boolean result;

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
								"serviceChannelForRecordAndRemind"));
				TestLog
				.info("index value is : " + index);
				dvbServiceForRecordAndRemindBooking = (DVBService) dvbEpgServiceList
						.get(index);
				TestLog.info("dvbServiceForRemindBooking channel no  : "
						+ dvbServiceForRecordAndRemindBooking
								.getServiceChannelNumber());
				dvbEventList = recordAndRemindHelper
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
					 * booking for SCHEDULER_RECORD without commit
					 * */
					recordAndRemindHelper.bookForUpdateRecording(
							eventForRecordAndRemindBooking,
							BookingType.SCHEDULER_RECORD, false);
					TestLog
					.info("eventForRecordBooking is going to be booked for SCHEDULER_RECORD without commit");

					/*
					 * booking same event for REMIND without commit
					 * */
					ReminderOperartion
						.deleteAllReminders();
					recordAndRemindHelper.bookForUpdateRemind(
							eventForRecordAndRemindBooking,
							BookingType.REMIND, true);
					TestLog
					.info("eventForRecordBooking is going to be booked for REMIND without commit");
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
		TestLog.debug(testCaseName + "  init() : end ");
		return status;
	}

	public void execute() {
		TestLog.debug(testCaseName + "  execute() : end ");

		/*
		 * STB is going to reboot 
		 */
		TestLog.debug("stb is going to reboot");
		setReboot();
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
			recordHelper.deleteAllRecords();
			ReminderOperartion.deleteAllReminders();
		} catch (Exception e) {
			RecordAndRemindSuite.printException(e);
		} 
		recordHelper = null;
		recordAndRemindHelper = null;
		serviceListHelper = null;
		TestLog.debug(testCaseName + "  unInit() : end ");
	}

	public void resume(String sequenceId, TestCaseParam param) {
		TestLog.debug(testCaseName + "  resume() : Start ");
		XTVEventList xtvEventList = null;
		try {
			recordHelper = new RecordHelper();
			recordAndRemindHelper = new RecordAndRemindHelper();
			
			/*
			 * getting xtvEventList for type RECORD and validating
			 * */
			xtvEventList = recordAndRemindHelper
						.getXTVEventListForType(XTVFilterType.RECORD);
			TestLog
			.info("record size is after booking both strategy without commit"
							+ xtvEventList.size());
			
			
			/*
			 * getting xtvEventList for type REMIND and validating
			 * */
			xtvEventList = null;
			xtvEventList = recordAndRemindHelper
					.getXTVEventListForType(XTVFilterType.REMIND);
			TestLog
			.info("remind size is after booking both strategy without commit"
							+ xtvEventList.size());
			
			/*
			 * getting xtvEventList for type BOOKED and validating
			 * */
			xtvEventList = null;
			xtvEventList = recordAndRemindHelper
					.getXTVEventListForType(XTVFilterType.BOOKED);
			if ((xtvEventList != null)
					&& (xtvEventList.size() == RecordAndRemindSuite.ZERO_VALUE_MASK)) {
				TestLog.info("xtvEventList size is after reboot : "
						+ xtvEventList.size());
				result = true;
			} else {
				TestLog.info("xtvEventList is not zero after reboot for record and remind");
			}
		} catch (Exception e) {
			RecordAndRemindSuite.printException(e);
		} 
		TestLog.debug(testCaseName + "  resume() : end ");
	}
}
