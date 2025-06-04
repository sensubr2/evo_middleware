/************************************************************************************************
 *  Copyright (c) 2009  :  Cisco Video Technologies 
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ************************************************************************************************
 *
 *  Project Name            :  EPG Engine DROID
 *  Task/Module Name   		:  RecordAndRemind
 *  File Name               :  RecordAndRemind_043_BookRecordOrRemindCancelWthCompositeTypes.java
 *  Author                  :  Asif Kamal
 *
 ************************************************************************************************/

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
 *Book future event for record/remind, and canceling booking with compositeMask(BOOKING_TYPE_SCHEDULER_RECORD | BOOKING_TYPE_REMIND)
 * 
 *Steps
 *::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::
 *book an future event for record/remind
 *receive booked notification
 *get corresponding booking type
 *create corresponding list of booking
 *cancel booking with composite mask
 *pass the testcase if booking is canceled successfully with composite mask
 *::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::: 
 */

public class RecordAndRemind_043_BookRecordOrRemindCancelWthCompositeTypes
		extends TestCase implements XTVEventListener {

	private String testCaseName = "RecordAndRemind_043_BookRecordOrRemindCancelWthCompositeTypes";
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
	private boolean bookedForRecordOrRemind = false;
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
						+ dvbServiceForRecordOrRemindBooking
								.getServiceChannelNumber());
				
				dvbEventList = recordAndRemindHelper
						.getEventList(dvbServiceForRecordOrRemindBooking);
				if ((dvbEventList != null)
						&& (dvbEventList.size() > RecordAndRemindSuite.ONE_VALUE_MASK)) {
					TestLog.debug("Event list size is  : "
							+ dvbEventList.size());
					
					eventForRecordOrRemindBooking = (DVBEvent) ReminderOperartion
							.getFutureEventForBooking(dvbEventList);
					TestLog.info("eventForRecordAndRemindBooking name is : "
							+ eventForRecordOrRemindBooking.getEventName());
					
					/*
					 * booking based on recordRemindMask
					 * */
					switch (recordRemindMask) {
					case RecordAndRemindSuite.RECORD_MASK: {
						recordHelper.deleteAllRecords();
						recordAndRemindHelper.bookForUpdateRecording(
								eventForRecordOrRemindBooking,
								BookingType.SCHEDULER_RECORD,
								false);
						recordAndRemindHelper.commitRecord();
						TestLog.info("dvbEvent is booked for SCHEDULER_RECORD");
						stall(RecordAndRemindSuite.STALL_WAIT_TIME);
						break;
					}
					case RecordAndRemindSuite.REMIND_MASK: {
						ReminderOperartion.deleteAllReminders();
						recordAndRemindHelper.bookForUpdateRemind(
								eventForRecordOrRemindBooking,
								BookingType.REMIND, false);
						recordAndRemindHelper.commitRemind();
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
		int compositeMask = (BookingTypes.BOOKING_TYPE_SCHEDULER_RECORD | BookingTypes.BOOKING_TYPE_REMIND);
		if (bookedForRecordOrRemind) {
			try {
				/*
				 * canceling booking with compositeMask(BOOKING_TYPE_SCHEDULER_RECORD | BOOKING_TYPE_REMIND)
				 * */
				RecordAndRemindHelper
					.cancelBookingForType(xtvEvent, compositeMask);
				TestLog
				.info("Trying to cancel with composite mask");
				
				/*
				 * getting xtvEventList based on recordRemindMask
				 * */
				XTVEventList xtvEventList = null;
				switch (recordRemindMask) {
				case RecordAndRemindSuite.RECORD_MASK: {
					xtvEventList = recordAndRemindHelper
							.getXTVEventListForType(XTVFilterType.RECORD);
					break;
				}
				case RecordAndRemindSuite.REMIND_MASK: {
					xtvEventList = recordAndRemindHelper
							.getXTVEventListForType(XTVFilterType.REMIND);
					break;
				}
				}
				
				if ((xtvEventList != null)
						&& (xtvEventList.size() == RecordAndRemindSuite.ZERO_VALUE_MASK)) {
					TestLog
					.info("xtvEventList size is : "+xtvEventList.size());
					result = true;
				} else {
					TestLog
					.info("xtvEventList is null or greater than one");
				}
				
			} catch (Exception e) {
				RecordAndRemindSuite.printException(e);
			} 
		} else {
			TestLog.info("not booked for recording");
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
		recordHelper = null;
		recordAndRemindHelper = null;
		serviceListHelper = null;
		dvbServiceForRecordOrRemindBooking = null;
		eventForRecordOrRemindBooking = null;
		System.gc();
		TestLog.debug(testCaseName + "  unInit() : end ");
	}

	public void xtvEventNotification(EventLocator eventLocator, int type,
			int eventPropertyType) {
		TestLog.debug("inside xtvEventNotification ");
		int bookingType = BookingTypes.BOOKING_TYPE_UNKNOWN_MASK;
		switch (type) {
		case XTVEventNotificationType.BOOKED: {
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
					 * getting xtvEventList based on bookingType and validating below
					 * */
					XTVEventList xtvEventList = null;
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
			break;
		}
		}
		TestLog.debug("Leaving  xtvEventNotification ");
	}
}
