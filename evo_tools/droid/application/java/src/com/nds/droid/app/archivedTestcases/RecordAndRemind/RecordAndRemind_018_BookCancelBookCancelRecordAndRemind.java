/*******************************************************************************************
 *  Copyright (c) 2009  :  Cisco Video Technologies 
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *******************************************************************************************
 *
 *  Project Name            :  Engine DROID
 *  Task/Module Name   		:  RecordAndRemind
 *  File Name               :  RecordAndRemind_018_BookCancelBookCancelRecordAndRemind.java
 *  Author                  :  Asif Kamal
 *
 ******************************************************************************************/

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
import com.nds.epg.xtvsi.BookingType;
import com.nds.epg.xtvsi.BookingTypes;
import com.nds.epg.xtvsi.CancelOption;
import com.nds.epg.xtvsi.XTVEvent;
import com.nds.epg.xtvsi.XTVEventList;
import com.nds.epg.xtvsi.XTVFilterType;
import com.nds.epg.xtvsi.XTVManager;

/*
 *book for record and remind then cancel both strategy and again book for record and remind then cancel again
 * 
 *Steps
 *::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::
 *book record/remind
 *cancel both strategy 
 *again book record/remind
 *again cancel both strategy
 *pass the testcase if both strategies are canceled successfully
 *::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::: 
 */

public class RecordAndRemind_018_BookCancelBookCancelRecordAndRemind extends
		TestCase {

	private String testCaseName = "RecordAndRemind_018_BookCancelBookCancelRecordAndRemind";
	private TestCaseParam tcp = null;
	private RecordHelper recordHelper = null;
	private RecordAndRemindHelper recRemindHelper = null;
	private ServiceListHelper serviceListHelper = null;
	private EPGServiceList dvbEpgServiceList = null;
	private DVBService dvbServiceForRemindAndRecordBooking = null;
	private DVBEventList dvbEventList = null;
	private DVBEvent eventForRemindAndRecordBooking = null;
	private XTVEventList xtvEventList = null;
	private XTVEvent xtvEvent = null;

	private boolean bookedForRemind1 = false;
	private boolean bookedForRecord1 = false;
	private boolean bookedForRemind2 = false;
	private boolean bookedForRecord2 = false;
	private boolean result = false;
	private int unKnownOrWithoutBookingType = 0;
	private static final int UNKNOWN_BOOKINGTYPE_MASK  = 1;
	private static final int WITHOUT_BOOKINGTYPE_MASK  = 2;
	private int bookingType = BookingTypes.BOOKING_TYPE_UNKNOWN_MASK;
	
	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.debug(testCaseName + "  init() : Start ");
		tcp = param;
		boolean status = false;
		int index = 0;
		try {
			unKnownOrWithoutBookingType = ParameterExtractor
										.getIntParamValue(tcp, "unKnownOrWithoutBookingType");
			TestLog
			.info("unKnownOrWithoutBookingType vlaue is : "+unKnownOrWithoutBookingType);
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
				dvbServiceForRemindAndRecordBooking = (DVBService) dvbEpgServiceList
						.get(index);
				TestLog.info("dvbServiceForRemindBooking channel no  : "
						+ dvbServiceForRemindAndRecordBooking
								.getServiceChannelNumber());
				dvbEventList = recRemindHelper
						.getEventList(dvbServiceForRemindAndRecordBooking);
				if ((dvbEventList != null)
						&& (dvbEventList.size() > RecordAndRemindSuite.ONE_VALUE_MASK)) {
					TestLog.debug("Event list size is  : "
							+ dvbEventList.size());
					eventForRemindAndRecordBooking = (DVBEvent) dvbEventList
													.elementAt(RecordAndRemindSuite.TWO_INDEX_MASK);
					TestLog.info("eventForRemindAndRecordBooking name is : "
							+ eventForRemindAndRecordBooking.getEventName());
					ReminderOperartion
						.deleteAllReminders();
					recRemindHelper.bookForUpdateRemind(
							eventForRemindAndRecordBooking,
							BookingType.REMIND, false);
					recRemindHelper.commitRemind();
					
					/*
					 * getting booking type BOOKING_TYPE_REMIND
					 * */ 
					bookingType = RecordAndRemindHelper.getBookingType(
							eventForRemindAndRecordBooking,
							BookingTypes.BOOKING_TYPE_REMIND);
					if (bookingType == BookingTypes.BOOKING_TYPE_REMIND) {
						TestLog.debug("Event booked for reminder 1st time");
						bookedForRemind1 = true;
					} else {
						TestLog.info("event not booked for remind");
					}

					if (bookedForRemind1) {
						recordHelper
							.deleteAllRecords();
						recRemindHelper.bookForUpdateRecording(
								eventForRemindAndRecordBooking,
								BookingType.SCHEDULER_RECORD,
								true);
						recRemindHelper.commitRecord();
						
						/*
						 * getting booking type BOOKING_TYPE_SCHEDULER_RECORD
						 * */ 
						bookingType = RecordAndRemindHelper.getBookingType(
								eventForRemindAndRecordBooking,
								BookingTypes.BOOKING_TYPE_SCHEDULER_RECORD);
						if (bookingType == BookingTypes.BOOKING_TYPE_SCHEDULER_RECORD) {
							TestLog.debug("Event booked for record 1st time");
							bookedForRecord1 = true;
						} else {
							TestLog.info("event not booked for record");
						}
					}

					if (bookedForRemind1 && bookedForRecord1) {
						xtvEventList = recRemindHelper
								.getXTVEventListForType(XTVFilterType.BOOKED);
						if ((xtvEventList != null)
								&& (xtvEventList.size() == RecordAndRemindSuite.ONE_VALUE_MASK)) {
							TestLog
							.info("xtvEventList size is after booking both strategy "
											+ xtvEventList.size());
							xtvEvent = (XTVEvent) xtvEventList
									.elementAt(RecordAndRemindSuite.ZERO_INDEX_MASK);
							if (xtvEvent.getName().equals(
									eventForRemindAndRecordBooking
											.getEventName())) {
								
								/*
								 *canceling booking based on unKnownOrWithoutBookingType
								 * */
								switch (unKnownOrWithoutBookingType) {
								case UNKNOWN_BOOKINGTYPE_MASK:
									RecordAndRemindHelper
									.cancelBookingForType(xtvEvent, BookingTypes.BOOKING_TYPE_UNKNOWN_MASK); 
									break;
								case WITHOUT_BOOKINGTYPE_MASK:
									XTVManager.getInstance()
									.cancelXTVEvent(xtvEvent.getEventLocator(), CancelOption.DELETE);
									break;
								}
								TestLog
								.info("deleting event from catalouge for 1st time*******************");
								
								/*
								 * getting xtvEventList after deleting both strategy
								 * */
								xtvEventList = recRemindHelper
										.getXTVEventListForType(XTVFilterType.BOOKED);
								if ((xtvEventList != null)
										&& (xtvEventList.size() == RecordAndRemindSuite.ZERO_VALUE_MASK)) {
									TestLog
									.info("xtvEventList size, after deletion both staretegy for 1st time : "
													+ xtvEventList.size());
									status = true;
								} else {
									/* FAIL THE TEST CASE */
									TestLog
									.info("xtvEventList size is not zero after deleting both strategy");
								}
							} else {
								/* FAIL THE TEST CASE */
								TestLog
								.info("xtvEvent is not matching with eventForRemindAndRecordBooking");
							}
						} else {
							/* FAIL THE TEST CASE */
							TestLog.info("xtvEventList is othrer than one");
						}
					}
				} else {
					/* FAIL THE TEST CASE */
					TestLog.info("dvbEventList is null or size less than one");
				}
			} else {
				/* FAIL THE TEST CASE */
				TestLog.info("dvbEpgServiceList is null or size less than one");
			}
		} catch (Exception e) {
			RecordAndRemindSuite.printException(e);
		} 
		TestLog.debug(testCaseName + "  init() : end ");
		return status;
	}

	public void execute() {
		TestLog.debug(testCaseName + "  execute() : starts ");
		try {
			/*
			 * second time booking for REMIND
			 * */
			recRemindHelper.bookForUpdateRemind(eventForRemindAndRecordBooking,
					BookingType.REMIND, false);
			recRemindHelper.commitRemind();
			
			/*
			 * getting booking type BOOKING_TYPE_REMIND
			 * */ 
			bookingType = RecordAndRemindHelper.getBookingType(
					eventForRemindAndRecordBooking,
					BookingTypes.BOOKING_TYPE_REMIND);
			if (bookingType == BookingTypes.BOOKING_TYPE_REMIND) {
				TestLog.debug("Event booked for reminder for 2nd time");
				bookedForRemind2 = true;
			} else {
				TestLog.info("event not booked for remind for second time");
			}

			if (bookedForRemind2) {
				/*
				 * second time booking for SCHEDULER_RECORD
				 * */
				recRemindHelper.bookForUpdateRecording(
						eventForRemindAndRecordBooking,
						BookingType.SCHEDULER_RECORD, true);
				recRemindHelper.commitRecord();
				
				/*
				 * getting booking type BOOKING_TYPE_SCHEDULER_RECORD
				 * */ 
				bookingType = RecordAndRemindHelper.getBookingType(
						eventForRemindAndRecordBooking,
						BookingTypes.BOOKING_TYPE_SCHEDULER_RECORD);
				if (bookingType == BookingTypes.BOOKING_TYPE_SCHEDULER_RECORD) {
					TestLog.debug("Event booked for record 2nd time");
					bookedForRecord2 = true;
				} else {
					TestLog.info("event not booked for record for second time");
				}
			}

			if (bookedForRemind2 && bookedForRecord2) {
				xtvEventList = recRemindHelper
						.getXTVEventListForType(XTVFilterType.BOOKED);
				if ((xtvEventList != null)
						&& (xtvEventList.size() == RecordAndRemindSuite.ONE_VALUE_MASK)) {
					TestLog
					.info("xtvEventList size is after booking both strategy "
									+ xtvEventList.size());
					xtvEvent = (XTVEvent) xtvEventList
							.elementAt(RecordAndRemindSuite.ZERO_INDEX_MASK);
					if (xtvEvent.getName().equals(
							eventForRemindAndRecordBooking.getEventName())) {
						
						/*
						 *canceling booking based on unKnownOrWithoutBookingType
						 * */
						switch (unKnownOrWithoutBookingType) {
						case UNKNOWN_BOOKINGTYPE_MASK:
							RecordAndRemindHelper
							.cancelBookingForType(xtvEvent, BookingTypes.BOOKING_TYPE_UNKNOWN_MASK); 
							break;
						case WITHOUT_BOOKINGTYPE_MASK:
							XTVManager.getInstance()
							.cancelXTVEvent(xtvEvent.getEventLocator(), CancelOption.DELETE);
							break;
						}
						TestLog
						.info("deleting event from catalouge 2nd time");
						
						/*
						 * getting xtvEventList after deleting both strategy
						 * */
						xtvEventList = recRemindHelper
								.getXTVEventListForType(XTVFilterType.BOOKED);
						if ((xtvEventList != null)
								&& (xtvEventList.size() == RecordAndRemindSuite.ZERO_VALUE_MASK)) {
							TestLog
							.info("xtvEventList size is after deletion both staretegy 2nd time : "
											+ xtvEventList.size());
							result = true;
						} else {
							TestLog
							.info("xtvEventList size is not zero after deleting both strategy second time");
						}
					} else {
						TestLog
						.info("xtvEvent is not matching with eventForRemindAndRecordBooking for second time");
					}
				} else {
					TestLog
					.info("xtvEventList is othrer than one for second time");
				}
			}
		} catch (Exception e) {
			RecordAndRemindSuite.printException(e);
		} 
		TestLog.debug(testCaseName + "  execute() : ends ");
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
		testCaseName = null;
		tcp = null;
		recordHelper = null;
		recRemindHelper = null;
		serviceListHelper = null;
		dvbServiceForRemindAndRecordBooking = null;
		dvbEventList = null;
		eventForRemindAndRecordBooking = null;
		xtvEventList = null;
		xtvEvent = null;
		TestLog.debug(testCaseName + "  unInit() : end ");
	}
}
