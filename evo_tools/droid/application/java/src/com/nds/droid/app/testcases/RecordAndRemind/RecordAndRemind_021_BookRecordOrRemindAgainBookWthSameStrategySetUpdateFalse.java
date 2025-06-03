/***************************************************************************************************************
 *  Copyright (c) 2009  :  Cisco Video Technologies 
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ***************************************************************************************************************
 *
 *  Project Name            :  Engine DROID
 *  Task/Module Name   		:  RecordAndRemind
 *  File Name               :  RecordAndRemind_021_BookRecordOrRemindAgainBookWthSameStrategySetUpdateFalse.java
 *  Author                  :  Asif Kamal
 *
 ***************************************************************************************************************/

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
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.BookingType;
import com.nds.epg.xtvsi.BookingTypes;
import com.nds.epg.xtvsi.XTVEvent;
import com.nds.epg.xtvsi.XTVEventList;
import com.nds.epg.xtvsi.XTVEventListener;
import com.nds.epg.xtvsi.XTVEventNotificationType;
import com.nds.epg.xtvsi.XTVFilterType;
import com.nds.epg.xtvsi.XTVManager;

/*
 *Book for record/remind, then again book same event for same strategy setting false in API setupdate().
 * 
 *Steps
 *::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::
 *book record/remind an future event
 *receive booked notification 
 *create corresponding booked list and verify that the event is same which was booked
 *book the same event with same strategy setting false in API setupdate()
 *pass the testcase if it throws booking exception when booking second time
 *::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::: 
 */

public class RecordAndRemind_021_BookRecordOrRemindAgainBookWthSameStrategySetUpdateFalse
		extends TestCase implements XTVEventListener {

	private String testCaseName = "RecordAndRemind_021_BookRecordOrRemindAgainBookWthSameStrategySetUpdateFalse";
	private TestCaseParam tcp = null;
	private RecordHelper recordHelper = null;
	private RecordAndRemindHelper recordAndRemindHelper = null;
	private ServiceListHelper serviceListHelper = null;
	private EPGServiceList dvbEpgServiceList = null;
	private DVBService dvbServiceForRecordOrRemindBooking = null;
	private DVBEventList dvbEventList = null;
	private DVBEvent eventForRecordOrRemindBooking = null;
	private XTVEvent xtvEvent = null;
	private boolean result;
	private boolean bookedForRecordOrRemind;
	private int recordRemindMask = 0;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.debug(testCaseName + "  init() : Start ");
		tcp = param;
		boolean status = true;
		int index = 0;
		try {
			XTVManager.getInstance().registerXTVListener(
					XTVManager.XTV_NOTIFY_BOOKED_MASK, this);
			recordRemindMask = ParameterExtractor.getIntParamValue(tcp,
					"recordRemindMask");
			TestLog.info("recordRemindMask value is : " + recordRemindMask);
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
								"serviceChannelForRecordOrRemind"));
				TestLog.info("index value is : " + index);
				dvbServiceForRecordOrRemindBooking = (DVBService) dvbEpgServiceList
						.get(index);
				TestLog.info("dvbServiceForRemindBooking channel no  : "
						+ dvbServiceForRecordOrRemindBooking.getServiceChannelNumber());
				dvbEventList = recordAndRemindHelper
						.getEventList(dvbServiceForRecordOrRemindBooking);
				if ((dvbEventList != null)
						&& (dvbEventList.size() > RecordAndRemindSuite.TWO_VALUE_MASK)) {
					TestLog.debug("Event list size is  : "
							+ dvbEventList.size());
					eventForRecordOrRemindBooking = (DVBEvent) dvbEventList
													.elementAt(RecordAndRemindSuite.TWO_INDEX_MASK);
					TestLog.info("eventForRecordAndRemindBooking name is : "
							+ eventForRecordOrRemindBooking.getEventName());
					
					/*
					 * booking for record or remind based on recordRemindMask
					 * */
					switch (recordRemindMask) {
					case RecordAndRemindSuite.RECORD_MASK: {
						recordHelper
							.deleteAllRecords();
						recordAndRemindHelper.bookForUpdateRecording(
								eventForRecordOrRemindBooking,
								BookingType.SCHEDULER_RECORD,
								false);
						recordAndRemindHelper
							.commitRecord();
						TestLog.info("dvbEvent is booked for SCHEDULER_RECORD");
						stall(RecordAndRemindSuite.STALL_WAIT_TIME);
						break;
					}
					case RecordAndRemindSuite.REMIND_MASK: {
						ReminderOperartion
							.deleteAllReminders();
						recordAndRemindHelper.bookForUpdateRemind(
								eventForRecordOrRemindBooking,
								BookingType.REMIND, false);
						recordAndRemindHelper
							.commitRemind();
						TestLog.info("dvbEvent is booked for REMIND");
						stall(RecordAndRemindSuite.STALL_WAIT_TIME);
						break;
					}
					}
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
		if (bookedForRecordOrRemind) {
			try {
				/*
				 * going to book for same strategy again based on recordRemindMask
				 */
				switch (recordRemindMask) {
				case RecordAndRemindSuite.RECORD_MASK: {
					recordAndRemindHelper.bookForUpdateRecording(
							eventForRecordOrRemindBooking,
							BookingType.SCHEDULER_RECORD, false);
					TestLog
					.info("dvbEvent is going to be booked again for SCHEDULER_RECORD");
					break;
				}
				case RecordAndRemindSuite.REMIND_MASK: {
					recordAndRemindHelper.bookForUpdateRemind(
							eventForRecordOrRemindBooking,
							BookingType.REMIND, false);
					TestLog
					.info("dvbEvent is going to be booked again for REMIND");
					break;
				}
				}
			} catch (Exception e) {
				RecordAndRemindSuite.printException(e);
				if (e instanceof BookingException) {
					result = true;
					TestLog.info("testcase is passed");
				}
			} 
		} else {
			TestLog.info("eventForRecordBooking is not booked for record");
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
			XTVManager.getInstance().deRegisterXTVListener(
					XTVManager.XTV_NOTIFY_BOOKED_MASK, this);
			switch (recordRemindMask) {
			case RecordAndRemindSuite.RECORD_MASK: {
				recordHelper.deleteAllRecords();
				break;
			}
			case RecordAndRemindSuite.REMIND_MASK: {
				ReminderOperartion.deleteAllReminders();
				break;
			}
			}
		} catch (Exception e) {
			RecordAndRemindSuite.printException(e);
		} 
		tcp = null;
		recordHelper = null;
		recordAndRemindHelper = null;
		serviceListHelper = null;
		dvbServiceForRecordOrRemindBooking = null;
		dvbEventList = null;
		eventForRecordOrRemindBooking = null;
		xtvEvent = null;
		TestLog.debug(testCaseName + "  unInit() : end ");
	}

	public void xtvEventNotification(EventLocator eventLocator, int type,
			int eventPropertyType) {
		TestLog.debug("inside xtvEventNotification ");
		int bookingType = BookingTypes.BOOKING_TYPE_UNKNOWN_MASK;
		XTVEventList xtvEventList = null;
		if (type == XTVEventNotificationType.BOOKED) {
			if (!bookedForRecordOrRemind) {
				TestLog.debug("xtvEventNotification: Event is booked");
				try {
					/*
					 * getting booking type based on recordRemindMask
					 * */
					switch (recordRemindMask) {
					case RecordAndRemindSuite.RECORD_MASK: {
						bookingType = RecordAndRemindHelper.getBookingType(
								eventForRecordOrRemindBooking,
								BookingTypes.BOOKING_TYPE_SCHEDULER_RECORD);
						break;
					}
					case RecordAndRemindSuite.REMIND_MASK: {
						bookingType = RecordAndRemindHelper.getBookingType(
								eventForRecordOrRemindBooking,
								BookingTypes.BOOKING_TYPE_REMIND);
						break;
					}
					}
					
					/*
					 * getting xtvEventList based on bookingType
					 * */
					switch (bookingType) {
					case BookingTypes.BOOKING_TYPE_SCHEDULER_RECORD: {
						xtvEventList = recordAndRemindHelper
								.getXTVEventListForType(XTVFilterType.RECORD);
						break;
					}
					case BookingTypes.BOOKING_TYPE_REMIND: {
						xtvEventList = recordAndRemindHelper
								.getXTVEventListForType(XTVFilterType.REMIND);
						break;
					}
					}
					
					if ((xtvEventList != null)
							&& (xtvEventList.size() == RecordAndRemindSuite.ONE_VALUE_MASK)) {
						xtvEvent = (XTVEvent) xtvEventList
							.elementAt(RecordAndRemindSuite.ZERO_INDEX_MASK);
						if (xtvEvent.getName().equals(
								eventForRecordOrRemindBooking.getEventName())) {
							bookedForRecordOrRemind = true;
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
				} catch (Exception e) {
					stall(RecordAndRemindSuite.ZERO_WAIT_TIME);
					RecordAndRemindSuite.printException(e);
				} 
			}
		}
		TestLog.debug("Leaving  xtvEventNotification ");
	}
}
