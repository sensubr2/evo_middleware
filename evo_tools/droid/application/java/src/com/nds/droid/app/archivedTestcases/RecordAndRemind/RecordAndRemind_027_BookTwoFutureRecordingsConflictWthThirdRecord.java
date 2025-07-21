/*************************************************************************************************
 *  Copyright (c) 2009  :  Cisco Video Technologies 
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *************************************************************************************************
 *
 *  Project Name            :  Engine DROID
 *  Task/Module Name   		:  RecordAndRemind
 *  File Name               :  RecordAndRemind_027_BookTwoFutureRecordingsConflictWthThirdRecord.java
 *  Author                  :  Asif Kamal
 *
 *************************************************************************************************/

package com.nds.droid.app.testcases.RecordAndRemind;

import com.nds.droid.app.helper.RecordHelper;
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
 *book recording with conflict 
 * 
 *Steps
 *::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::
 *book two future events for recording
 *verify events are booked for record type
 *get a conflict event with booked events
 *book for record type
 *pass the testcase if it throws conflict exception when booking conflict event
 *::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::: 
 */

public class RecordAndRemind_027_BookTwoFutureRecordingsConflictWthThirdRecord
		extends TestCase {

	private String testCaseName = "RecordAndRemind_027_BookTwoFutureRecordingsConflictWthThirdRecord";
	private RecordHelper recordHelper = null;
	private RecordAndRemindHelper recRemindHelper = null;
	private ServiceListHelper serviceListHelper = null;
	private EPGServiceList dvbEpgServiceList = null;
	private DVBService dvbServiceForRecordBooking = null;
	private DVBService serviceForConflict = null;
	private DVBEventList dvbEventList = null;
	private DVBEventList eventListForConflict = null;
	private DVBEvent eventForRecordBooking1 = null;
	private DVBEvent eventForRecordBooking2 = null;
	private DVBEvent eventForConflict = null;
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
				dvbServiceForRecordBooking = (DVBService) dvbEpgServiceList
						.get(RecordAndRemindSuite.THREE_INDEX_MASK);
				TestLog.info("dvbServiceForRemindBooking1 channel no  : "
						+ dvbServiceForRecordBooking.getServiceChannelNumber());
				dvbEventList = recRemindHelper
						.getEventList(dvbServiceForRecordBooking);
				if ((dvbEventList != null)
						&& (dvbEventList.size() > RecordAndRemindSuite.ONE_VALUE_MASK)) {
					TestLog.debug("Event list size is  : "
							+ dvbEventList.size());
					
					/*
					 * getting event for service 1st
					 * */
					eventForRecordBooking1 = (DVBEvent) dvbEventList
									.elementAt(RecordAndRemindSuite.TWO_INDEX_MASK);
					TestLog.info("eventForRemindAndRecordBooking name is : "
							+ eventForRecordBooking1.getEventName());
					recordHelper
						.deleteAllRecords();
					
					/*
					 * booking eventForRecordBooking1 for record 
					 * */
					recRemindHelper.bookForUpdateRecording(
							eventForRecordBooking1,
							BookingType.SCHEDULER_RECORD, false);
					recRemindHelper
						.commitRecord();

					/*
					 * getting booking type for eventForRecordBooking1 for BOOKING_TYPE_SCHEDULER_RECORD
					 * */
					bookingType = RecordAndRemindHelper.getBookingType(
							eventForRecordBooking1,
							BookingTypes.BOOKING_TYPE_SCHEDULER_RECORD);
					if (bookingType == BookingTypes.BOOKING_TYPE_SCHEDULER_RECORD) {
						TestLog
						.debug("Event booked for reocrd for eventForRemindAndRecordBooking1");
						
						/*
						 * getting second service for record booking
						 * */
						dvbServiceForRecordBooking = (DVBService) dvbEpgServiceList
													.get(RecordAndRemindSuite.FOUR_INDEX_MASK);
						TestLog.info("dvbServiceForRemindBooking1 channel no  : "
								+ dvbServiceForRecordBooking.getServiceChannelNumber());
						dvbEventList = recRemindHelper
									.getEventList(dvbServiceForRecordBooking);
						bookingType = BookingTypes.BOOKING_TYPE_UNKNOWN_MASK;
						if ((dvbEventList != null)
								&& (dvbEventList.size() > RecordAndRemindSuite.ONE_VALUE_MASK)) {
							TestLog
							.debug("Event list size is for 2nd service  : "
									+ dvbEventList.size());
							
							/*
							 * getting event for service 2nd
							 * */
							eventForRecordBooking2 = (DVBEvent) dvbEventList
											.elementAt(RecordAndRemindSuite.TWO_INDEX_MASK);
							TestLog.info("eventForRemindAndRecordBooking2 name is : "
									+ eventForRecordBooking2.getEventName());
							
							/*
							 * booking eventForRecordBooking2 for record 
							 * */
							recRemindHelper.bookForUpdateRecording(
									eventForRecordBooking2,
									BookingType.SCHEDULER_RECORD,
									false);
							recRemindHelper
								.commitRecord();

							/*
							 * getting booking type for eventForRecordBooking2 for BOOKING_TYPE_SCHEDULER_RECORD
							 * */
							bookingType = RecordAndRemindHelper.getBookingType(
									eventForRecordBooking2,
									BookingTypes.BOOKING_TYPE_SCHEDULER_RECORD);
						} else {
							/* FAIL THE TEST CASE */
							TestLog
							.info("dvbEventList is null or size less than one");
						}
						
						if (bookingType == BookingTypes.BOOKING_TYPE_SCHEDULER_RECORD) {
							status = true;
							TestLog
							.debug("Event booked for reminder for eventForRemindAndRecordBooking2");
						} else {
							/* FAIL THE TEST CASE */
							TestLog
							.info("event not booked for remind for eventForRemindAndRecordBooking2");
						}
					} else {
						/* FAIL THE TEST CASE */
						TestLog
						.info("event not booked for remind for eventForRemindAndRecordBooking1");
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
		int firstEventStartTime = eventForRecordBooking1.getEventStartTime();
		int firstEventEndTime = (eventForRecordBooking1.getEventStartTime() + (eventForRecordBooking1
				.getEventDuration() / RecordAndRemindSuite.THOUSAND_VALUE_MASK));
		int secondEventStartTime = eventForRecordBooking2.getEventStartTime();
		int secondEventEndTime = (eventForRecordBooking2.getEventStartTime() + (eventForRecordBooking2
				.getEventDuration() / RecordAndRemindSuite.THOUSAND_VALUE_MASK));
		try {
			/*
			 * loop for getting conflict service, starting counter from 5, because service taken for booking from 3rd and 4th index
			 */
			for (int serviceCounter = 5; serviceCounter < dvbEpgServiceList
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
									if (((eventForConflict.getEventStartTime() >= firstEventStartTime) && (eventForConflict
											.getEventStartTime() <= firstEventEndTime))
											&& ((eventForConflict
													.getEventStartTime() >= secondEventStartTime) && (eventForConflict
													.getEventStartTime() <= secondEventEndTime))) {
										TestLog
										.info("conflictEventFound is found ************************");
										conflictEventFound = true;
										recRemindHelper
												.bookForUpdateRecording(
														eventForConflict,
														BookingType.SCHEDULER_RECORD,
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
		} catch (Exception e) {
			RecordAndRemindSuite.printException(e);
			
			/*
			 * for handling booking conflict
			 * */
			if (e instanceof ConflictException) {
				try {
					XTVManager.getInstance()
					.commitEventBooking(recRemindHelper.currLocForRecord, BookingCommitOptions.DISCARD_BOOKING);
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
			recordHelper
				.deleteAllRecords();
		} catch (Exception e) {
			RecordAndRemindSuite.printException(e);
		} 
		if (dvbEpgServiceList != null) {
			dvbEpgServiceList.destroy();
			dvbEpgServiceList = null;
		}
		recRemindHelper = null;
		serviceListHelper = null;
		dvbServiceForRecordBooking = null;
		dvbEventList = null;
		eventForRecordBooking1 = null;
		eventForRecordBooking2 = null;
		serviceForConflict = null;
		eventListForConflict = null;
		eventForConflict = null;
		TestLog.debug(testCaseName + "  unInit() : end ");
	}
}
