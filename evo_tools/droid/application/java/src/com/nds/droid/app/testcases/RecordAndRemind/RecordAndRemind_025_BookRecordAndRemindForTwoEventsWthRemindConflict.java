/*******************************************************************************************************
 *  Copyright (c) 2009  :  Cisco Video Technologies 
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *******************************************************************************************************
 *
 *  Project Name            :  Engine DROID
 *  Task/Module Name   		:  RecordAndRemind
 *  File Name               :  RecordAndRemind_025_BookRecordAndRemindForTwoEventsWthRemindConflict.java
 *  Author                  :  Asif Kamal
 *
 *******************************************************************************************************/

package com.nds.droid.app.testcases.RecordAndRemind;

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
import com.nds.epg.xtvsi.BookingCommitOptions;
import com.nds.epg.xtvsi.BookingType;
import com.nds.epg.xtvsi.BookingTypes;
import com.nds.epg.xtvsi.XTVManager;
import com.nds.epg.xtvsi.rcm.ConflictException;

/*
 *book for remind with conflict 
 * 
 *Steps
 *::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::
 *book two events for remind
 *verify events are booked for remind type
 *book same events for record
 *verify events are booked for record type
 *get a conflict event with booked event
 *book for remind type
 *pass the testcase if it throws conflict exception when booking conflict event
 *::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::: 
 */

public class RecordAndRemind_025_BookRecordAndRemindForTwoEventsWthRemindConflict
		extends TestCase {

	private String testCaseName = "RecordAndRemind_025_BookRecordAndRemindForTwoEventsWthRemindConflict";
	private RecordHelper recordHelper = null;
	private RecordAndRemindHelper recRemindHelper = null;
	private ServiceListHelper serviceListHelper = null;
	private EPGServiceList dvbEpgServiceList = null;
	private DVBService dvbServiceForRemindAndRecordBooking = null;
	private DVBService serviceForConflict = null;
	private DVBEventList dvbEventList = null;
	private DVBEventList eventListForConflict = null;
	private DVBEvent eventForRemindAndRecordBooking1 = null;
	private DVBEvent eventForRemindAndRecordBooking2 = null;
	private DVBEvent eventForConflict = null;

	private boolean bookedForRemind = false;
	private boolean bookedForRecord = false;
	private boolean result;
	private int bookingType = BookingTypes.BOOKING_TYPE_UNKNOWN_MASK;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.debug(testCaseName + "  init() : Start ");
		boolean status = false;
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
				dvbServiceForRemindAndRecordBooking = (DVBService) dvbEpgServiceList
						.get(RecordAndRemindSuite.ZERO_INDEX_MASK);
				TestLog.info("dvbServiceForRemindBooking1 channel no  : "
						+ dvbServiceForRemindAndRecordBooking
								.getServiceChannelNumber());
				dvbEventList = recRemindHelper
						.getEventList(dvbServiceForRemindAndRecordBooking);
				if ((dvbEventList != null)
						&& (dvbEventList.size() > RecordAndRemindSuite.ONE_VALUE_MASK)) {
					TestLog.debug("Event list size is  : "
							+ dvbEventList.size());
					eventForRemindAndRecordBooking1 = (DVBEvent) ReminderOperartion
							.getFutureEventForBooking(dvbEventList);
					TestLog.info("eventForRemindAndRecordBooking name is : "
							+ eventForRemindAndRecordBooking1.getEventName());
					ReminderOperartion
						.deleteAllReminders();
					
					/*
					 * booking eventForRemindAndRecordBooking1 for remind 
					 * */
					recRemindHelper.bookForUpdateRemind(
							eventForRemindAndRecordBooking1,
							BookingType.REMIND, false);
					recRemindHelper.commitRemind();

					/*
					 * getting booking type for eventForRemindAndRecordBooking1 for BOOKING_TYPE_REMIND
					 * */
					bookingType = RecordAndRemindHelper.getBookingType(
							eventForRemindAndRecordBooking1,
							BookingTypes.BOOKING_TYPE_REMIND);
					if (bookingType == BookingTypes.BOOKING_TYPE_REMIND) {
						TestLog
						.debug("Event booked for reminder for eventForRemindAndRecordBooking1");

						/*
						 * getting second event for booking
						 * */
						eventForRemindAndRecordBooking2 = (DVBEvent) dvbEventList
								.elementAt(RecordAndRemindSuite.FOUR_INDEX_MASK);
						TestLog
						.info("eventForRemindAndRecordBooking2 name is : "
								+ eventForRemindAndRecordBooking2
												.getEventName());
						
						/*
						 * booking eventForRemindAndRecordBooking2 for remind 
						 * */
						recRemindHelper.bookForUpdateRemind(
								eventForRemindAndRecordBooking2,
								BookingType.REMIND, false);
						recRemindHelper.commitRemind();

						/*
						 * getting booking type for eventForRemindAndRecordBooking2 for BOOKING_TYPE_REMIND
						 * */
						bookingType = BookingTypes.BOOKING_TYPE_UNKNOWN_MASK;
						bookingType = RecordAndRemindHelper.getBookingType(
								eventForRemindAndRecordBooking2,
								BookingTypes.BOOKING_TYPE_REMIND);
						if (bookingType == BookingTypes.BOOKING_TYPE_REMIND) {
							bookedForRemind = true;
							TestLog
							.debug("Event booked for reminder for eventForRemindAndRecordBooking2");
						} else {
							TestLog
							.info("event not booked for remind for eventForRemindAndRecordBooking2");
						}
					} else {
						TestLog
						.info("event not booked for remind for eventForRemindAndRecordBooking1");
					}

					if (bookedForRemind) {
						recordHelper
							.deleteAllRecords();
						
						/*
						 * booking eventForRemindAndRecordBooking1 for record 
						 * */
						recRemindHelper.bookForUpdateRecording(
								eventForRemindAndRecordBooking1,
								BookingType.SCHEDULER_RECORD,
								true);
						recRemindHelper
							.commitRecord();
						
						/*
						 * getting booking type for eventForRemindAndRecordBooking1 for BOOKING_TYPE_SCHEDULER_RECORD
						 * */
						bookingType = BookingTypes.BOOKING_TYPE_UNKNOWN_MASK;
						bookingType = RecordAndRemindHelper.getBookingType(
								eventForRemindAndRecordBooking1,
								BookingTypes.BOOKING_TYPE_SCHEDULER_RECORD);
						if (bookingType == BookingTypes.BOOKING_TYPE_SCHEDULER_RECORD) {
							TestLog
							.debug("Event booked for record for eventForRemindAndRecordBooking1");
							
							/*
							 * booking eventForRemindAndRecordBooking2 for record 
							 * */
							recRemindHelper.bookForUpdateRecording(
									eventForRemindAndRecordBooking2,
									BookingType.SCHEDULER_RECORD,
									true);
							recRemindHelper
								.commitRecord();

							/*
							 * getting booking type for eventForRemindAndRecordBooking2 for BOOKING_TYPE_SCHEDULER_RECORD
							 * */
							bookingType = BookingTypes.BOOKING_TYPE_UNKNOWN_MASK;
							bookingType = RecordAndRemindHelper.getBookingType(
									eventForRemindAndRecordBooking2,
									BookingTypes.BOOKING_TYPE_SCHEDULER_RECORD);
							if (bookingType == BookingTypes.BOOKING_TYPE_SCHEDULER_RECORD) {
								bookedForRecord = true;
								TestLog
								.debug("Event booked for record for eventForRemindAndRecordBooking2");
							} else {
								TestLog
								.info("event not booked for record for eventForRemindAndRecordBooking2");
							}
						} else {
							TestLog
							.info("event not booked for record eventForRemindAndRecordBooking2");
						}
					}

					if (bookedForRemind && bookedForRecord) {
						status = true;
						TestLog
						.info("eventForRemindAndRecordBooking is booked for both strategies");
					} else {
						/* FAIL THE TEST CASE */
						TestLog
						.info("eventForRemindAndRecordBooking is not booked for both strategies");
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
		} catch (Exception e) {
			RecordAndRemindSuite.printException(e);
		} 
		TestLog.debug(testCaseName + "  init() : end ");
		return status;
	}

	public void execute() {
		TestLog.debug(testCaseName + "  execute() : start ");
		boolean conflictEventFound = false;
		boolean eventForConflictStatus = false;
		try {
			/*
			 * loop for getting conflict service, starting counter from 1, because service taken for booking from 0 index
			 */
			for (int serviceCounter = 1; serviceCounter < dvbEpgServiceList
					.size(); serviceCounter++) {
				serviceForConflict = (DVBService) dvbEpgServiceList
						.get(serviceCounter);
				if (serviceForConflict != null) {
					eventListForConflict = recRemindHelper
							.getEventList(serviceForConflict);
					if (eventListForConflict != null) {
						if(eventListForConflict.size() > RecordAndRemindSuite.ZERO_VALUE_MASK) {
							TestLog.debug("Event list size is  : "
									+ eventListForConflict.size());
	
							/*
							 * loop for getting conflict event
							 */
							for (int eventCounter = 1; eventCounter < eventListForConflict
									.size(); eventCounter++) {
								eventForConflict = (DVBEvent) eventListForConflict
										.elementAt(eventCounter);
								if (eventForConflict != null) {
									if ((eventForRemindAndRecordBooking1
											.getEventStartTime() == eventForConflict
											.getEventStartTime())
											|| (eventForRemindAndRecordBooking2
													.getEventStartTime() == eventForConflict
													.getEventStartTime())) {
										TestLog
										.info("conflictEventFound is found");
										conflictEventFound = true;
										recRemindHelper.bookForUpdateRemind(
												eventForConflict,
												BookingType.REMIND,
												false);
										break;
									}
								} else {
									/* FAIL THE TEST CASE */
									TestLog
									.debug("eventForConflict is null so test case failed");
									eventForConflictStatus = true;
									break;
								}
							}
							if (eventForConflictStatus) {
								/* FAIL THE TEST CASE */
								TestLog
								.info("eventForConflict is null so taking control out of second loop");
								break;
							}
						} else {
							TestLog
							.debug("eventListForConflict size not greater than zero");
							TestLog.debug("Event list size is  : "
									+ eventListForConflict.size());
						}
					} else {
						/* FAIL THE TEST CASE */
						TestLog.info("eventListForConflict is null, so testcase failed");
						break;
					}
				} else {
					/* FAIL THE TEST CASE */
					TestLog
					.debug("serviceForConflict is null so test case failed");
					break;
				}
				if (conflictEventFound) {
					TestLog
					.info("eventForConflict is found");
					break;
				}
			}
		} catch(Exception e) {
			RecordAndRemindSuite.printException(e);
			
			/*
			 * for handling booking conflict
			 * */
			if (e instanceof ConflictException) {
				try {
					XTVManager.getInstance()
						.commitEventBooking(recRemindHelper.currLocForRemind, BookingCommitOptions.DISCARD_BOOKING);
					result = true;
					TestLog
					.debug("booking discard is succeeded");
				} catch (Exception e1) {
					RecordAndRemindSuite.printException(e1);
				} 
			}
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
		try {
			recordHelper.deleteAllRecords();
			ReminderOperartion.deleteAllReminders();
		} catch (Exception e) {
			RecordAndRemindSuite.printException(e);
		} 
		if (dvbEpgServiceList != null) {
			dvbEpgServiceList.destroy();
			dvbEpgServiceList = null;
		}
		recRemindHelper = null;
		serviceListHelper = null;
		dvbServiceForRemindAndRecordBooking = null;
		dvbEventList = null;
		eventForRemindAndRecordBooking1 = null;
		eventForRemindAndRecordBooking2 = null;
		serviceForConflict = null;
		eventListForConflict = null;
		eventForConflict = null;
		TestLog.debug(testCaseName + "  unInit() : end ");
	}
}
