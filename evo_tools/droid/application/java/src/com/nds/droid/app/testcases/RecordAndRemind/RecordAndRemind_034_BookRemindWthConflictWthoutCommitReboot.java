/**********************************************************************************************
 *  Copyright (c) 2009  :  Cisco Video Technologies 
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 **********************************************************************************************
 *
 *  Project Name            :  Engine DROID
 *  Task/Module Name   		:  RecordAndRemind
 *  File Name               :  RecordAndRemind_034_BookRemindWthConflictWthoutCommitReboot.java
 *  Author                  :  Asif Kamal
 *
 **********************************************************************************************/

package com.nds.droid.app.testcases.RecordAndRemind;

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
import com.nds.epg.xtvsi.BookingCommitOptions;
import com.nds.epg.xtvsi.BookingType;
import com.nds.epg.xtvsi.BookingTypes;
import com.nds.epg.xtvsi.XTVEvent;
import com.nds.epg.xtvsi.XTVEventList;
import com.nds.epg.xtvsi.XTVFilterType;
import com.nds.epg.xtvsi.XTVManager;
import com.nds.epg.xtvsi.rcm.ConflictException;

/*
 *Book remind with conflict but don't commit and reboot STB, then check planner for booked events
 * 
 *Steps
 *::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::
 *book an future event for remind
 *verify event is booked for remind type
 *book same event for record
 *verify event is booked for record type 
 *get a conflict event with booked events and book for remind type without commit
 *reboot STB
 *create list for booked events 
 *pass the testcase if booked list for both type is equal to one after reboot
 *::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::: 
 */

public class RecordAndRemind_034_BookRemindWthConflictWthoutCommitReboot extends
		TestCaseEx {

	private String testCaseName = "RecordAndRemind_034_BookRemindWthConflictWthoutCommitReboot";
	private RecordHelper recordHelper = null;
	private RecordAndRemindHelper recRemindHelper = null;
	private ServiceListHelper serviceListHelper = null;
	private EPGServiceList dvbEpgServiceList = null;
	private DVBService dvbServiceForRemindAndRecordBooking = null;
	private DVBService serviceForConflict = null;
	private DVBEventList dvbEventList = null;
	private DVBEventList eventListForConflict = null;
	private DVBEvent eventForRemindAndRecordBooking = null;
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
						.get(RecordAndRemindSuite.THREE_INDEX_MASK);
				TestLog.info("dvbServiceForRemindBooking channel no  : "
						+ dvbServiceForRemindAndRecordBooking
								.getServiceChannelNumber());
				
				dvbEventList = recRemindHelper
						.getEventList(dvbServiceForRemindAndRecordBooking);
				if ((dvbEventList != null)
						&& (dvbEventList.size() > RecordAndRemindSuite.ONE_VALUE_MASK)) {
					TestLog.debug("Event list size is  : "
							+ dvbEventList.size());
					
					eventForRemindAndRecordBooking = (DVBEvent) ReminderOperartion
							.getFutureEventForBooking(dvbEventList);
					TestLog.info("eventForRemindAndRecordBooking name is : "
							+ eventForRemindAndRecordBooking.getEventName());
					ReminderOperartion
						.deleteAllReminders();
					
					/*
					 * booking event for REMIND
					 * */
					recRemindHelper.bookForUpdateRemind(
							eventForRemindAndRecordBooking,
							BookingType.REMIND, false);
					recRemindHelper
						.commitRemind();

					/*
					 * get event booking type for type BOOKING_TYPE_REMIND as booked for remind
					 * */
					bookingType = RecordAndRemindHelper.getBookingType(
							eventForRemindAndRecordBooking,
							BookingTypes.BOOKING_TYPE_REMIND);
					if (bookingType == BookingTypes.BOOKING_TYPE_REMIND) {
						TestLog.debug("Event booked for reminder. ");
						bookedForRemind = true;
					} else {
						TestLog.info("event not booked for remind");
					}

					if (bookedForRemind) {
						recordHelper
							.deleteAllRecords();
						
						/*
						 * booking for SCHEDULER_RECORD
						 * */
						recRemindHelper.bookForUpdateRecording(
								eventForRemindAndRecordBooking,
								BookingType.SCHEDULER_RECORD,
								true);
						recRemindHelper
							.commitRecord();
						
						/*
						 * get event booking type for type BOOKING_TYPE_SCHEDULER_RECORD as booked for record
						 * */
						bookingType = BookingTypes.BOOKING_TYPE_UNKNOWN_MASK;
						bookingType = RecordAndRemindHelper.getBookingType(
								eventForRemindAndRecordBooking,
								BookingTypes.BOOKING_TYPE_SCHEDULER_RECORD);
						if (bookingType == BookingTypes.BOOKING_TYPE_SCHEDULER_RECORD) {
							TestLog.debug("Event booked for record");
							bookedForRecord = true;
						} else {
							TestLog.info("event not booked for record");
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
			 * loop for getting conflict service, starting counter from 4, because service taken for booking from 3rd index
			 */
			for (int serviceCounter = 4; serviceCounter < dvbEpgServiceList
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
									if (eventForRemindAndRecordBooking
											.getEventStartTime() == eventForConflict
											.getEventStartTime()) {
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
		} catch (Exception e) {
			RecordAndRemindSuite.printException(e);
			
			/*
			 * for handling booking conflict
			 * */
			if (e instanceof ConflictException) {
				try {
					XTVManager.getInstance()
						.commitEventBooking(recRemindHelper.currLocForRemind, BookingCommitOptions.DISCARD_BOOKING);
					
					/*
					 * STB is going to reboot
					 */
					setReboot();
					TestLog
					.info("rebooting started");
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
			ReminderOperartion
				.deleteAllReminders();
		} catch (Exception e) {
			RecordAndRemindSuite.printException(e);
		} 
		if (dvbEpgServiceList != null) {
			dvbEpgServiceList.destroy();
			dvbEpgServiceList = null;
		}
		recordHelper = null;
		recRemindHelper = null;
		serviceListHelper = null;
		serviceForConflict = null;
		dvbServiceForRemindAndRecordBooking = null;
		dvbEventList = null;
		eventForRemindAndRecordBooking = null;
		eventListForConflict = null;
		eventForConflict = null;
		System.gc();
		TestLog.debug(testCaseName + "  unInit() : end ");
	}

	public void resume(String sequenceId, TestCaseParam param) {
		XTVEventList xtvEventList = null;
		XTVEvent xtvEvent = null;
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
						.get(RecordAndRemindSuite.THREE_INDEX_MASK);
				TestLog.info("dvbServiceForRemindBooking channel no  : "
						+ dvbServiceForRemindAndRecordBooking
								.getServiceChannelNumber());
				
				/*
				 * getting xtvEventList for type BOOKED
				 * */
				xtvEventList = recRemindHelper
							.getXTVEventListForType(XTVFilterType.BOOKED);
				if ((xtvEventList != null)
						&& (xtvEventList.size() == RecordAndRemindSuite.ONE_VALUE_MASK)) {
					TestLog
					.info("xtvEventList size is after booking both strategy "
									+ xtvEventList.size());
					xtvEvent = (XTVEvent) xtvEventList
							.elementAt(RecordAndRemindSuite.ZERO_INDEX_MASK);
					if (xtvEvent.getEventChannelNumber()
							== dvbServiceForRemindAndRecordBooking
									.getServiceChannelNumber()) {
						result = true;
						TestLog
						.info("xtvEvent is matched with eventForRemindAndRecordBooking");
					} else {
						TestLog
						.info("xtvEvent is not matched with eventForRemindAndRecordBooking");
					}
				} else {
					TestLog
					.info("xtvEventList is null or greater than one");
				}
			} else {
				TestLog
				.info("dvbEpgServiceList is null or not greater than zero");
			}
		} catch (Exception e) {
			RecordAndRemindSuite.printException(e);
		} 
	}
}
