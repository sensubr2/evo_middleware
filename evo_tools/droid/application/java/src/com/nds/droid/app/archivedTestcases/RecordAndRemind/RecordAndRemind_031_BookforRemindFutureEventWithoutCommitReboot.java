/***************************************************************************************************
 *  Copyright (c) 2009  :  Cisco Video Technologies 
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 **************************************************************************************************
 *
 *  Project Name            :  Engine DROID
 *  Task/Module Name   		:  RecordAndRemind
 *  File Name               :  RecordAndRemind_031_BookforRemindFutureEventWithoutCommitReboot.java
 *  Author                  :  Asif Kamal
 *
 **************************************************************************************************/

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
import com.nds.epg.xtvsi.XTVEventList;
import com.nds.epg.xtvsi.XTVFilterType;

/*
 *Book for remind an future event  without commit reboot STB 
 * 
 *Steps
 *::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::
 *book an event for remind without commit
 *reboot STB
 *create list for remind type  
 *pass the testcase if booked list for remind type is equal to zero after reboot
 *::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::: 
 */

public class RecordAndRemind_031_BookforRemindFutureEventWithoutCommitReboot
		extends TestCaseEx {

	private String testCaseName = "RecordAndRemind_031_BookforRemindFutureEventWithoutCommitReboot";
	private TestCaseParam tcp = null;
	private RecordAndRemindHelper recordAndRemindHelper = null;
	private ServiceListHelper serviceListHelper = null;
	private EPGServiceList dvbEpgServiceList = null;
	private DVBService dvbServiceForRemindBooking = null;
	private DVBEventList dvbEventList = null;
	private DVBEvent eventForRemindBooking = null;
	private boolean result;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.debug(testCaseName + "  init() : Start ");
		tcp = param;
		boolean status = true;
		int index = 0;
		try {
			recordAndRemindHelper = new RecordAndRemindHelper();
			serviceListHelper = new ServiceListHelper();
			dvbEpgServiceList = serviceListHelper
					.getServiceListWithAllServices();
			if ((dvbEpgServiceList != null)
					&& (dvbEpgServiceList.size() > RecordAndRemindSuite.ZERO_VALUE_MASK)) {
				TestLog.debug("dvbEpgServiceList size is : "
						+ dvbEpgServiceList.size());
				index = dvbEpgServiceList.findService(ParameterExtractor
						.getIntParamValue(tcp, "serviceChannelForRemind"));
				TestLog.info("index value is : " + index);
				dvbServiceForRemindBooking = (DVBService) dvbEpgServiceList
						.get(index);
				TestLog.info("dvbServiceForRemindBooking channel no  : "
						+ dvbServiceForRemindBooking.getServiceChannelNumber());
				dvbEventList = recordAndRemindHelper
						.getEventList(dvbServiceForRemindBooking);
				if ((dvbEventList != null)
						&& (dvbEventList.size() > RecordAndRemindSuite.ONE_VALUE_MASK)) {
					TestLog.debug("Event list size is  : "
							+ dvbEventList.size());
					
					eventForRemindBooking = (DVBEvent) dvbEventList
									.elementAt(RecordAndRemindSuite.TWO_INDEX_MASK);
					TestLog.info("eventForRemindBooking name is : "
							+ eventForRemindBooking.getEventName());
					ReminderOperartion
						.deleteAllReminders();
					
					/*
					 * booking for remind without commit
					 * */
					recordAndRemindHelper.bookForUpdateRemind(
							eventForRemindBooking,
							BookingType.REMIND, false);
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
			ReminderOperartion
				.deleteAllReminders();
		} catch (Exception e) {
			RecordAndRemindSuite.printException(e);
		} 
		testCaseName = null;
		tcp = null;
		recordAndRemindHelper = null;
		serviceListHelper = null;
		dvbEventList = null;
		dvbServiceForRemindBooking = null;
		eventForRemindBooking = null;
		System.gc();
		TestLog.debug(testCaseName + "  unInit() : end ");
	}

	public void resume(String sequenceId, TestCaseParam param) {
		TestLog.debug(testCaseName + "  resume() : Start ");
		XTVEventList xtvEventList = null;
		try {
			recordAndRemindHelper = new RecordAndRemindHelper();
			
			/*
			 * getting xtvEventList for type REMIND and validating
			 * */
			xtvEventList = recordAndRemindHelper
					.getXTVEventListForType(XTVFilterType.REMIND);
			if ((xtvEventList != null)
					&& (xtvEventList.size() == RecordAndRemindSuite.ZERO_VALUE_MASK)) {
				TestLog.info("xtvEventList size is after reboot : "
						+ xtvEventList.size());
				result = true;
			} else {
				TestLog.info("xtvEventList is not equal to maxsize");
			}
		} catch (Exception e) {
			RecordAndRemindSuite.printException(e);
		} 
		TestLog.debug(testCaseName + "  resume() : end ");
	}
}
