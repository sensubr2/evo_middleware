/*************************************************************************************************************
 *  Copyright (c) 2009  :  Cisco Video Technologies 
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 **************************************************************************************************************
 *
 *  Project Name            :  Engine DROID
 *  Task/Module Name   		:  RecordAndRemind
 *  File Name               :  RecordAndRemind_028_BookRemindChangeOrUpdateOtherEventFromRecordToRemindWthConflict.java
 *  Author                  :  Asif Kamal
 *
 **************************************************************************************************************/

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
import com.nds.epg.xtvsi.BookingCommitOptions;
import com.nds.epg.xtvsi.BookingType;
import com.nds.epg.xtvsi.BookingTypes;
import com.nds.epg.xtvsi.XTVEvent;
import com.nds.epg.xtvsi.XTVManager;
import com.nds.epg.xtvsi.rcm.ConflictException;

/*
 *Scenario 1:	
 *TC28: book any event for remind, find any other service event which start time is same as already booked event,
 *	  	book first for recording and then change to remind to create conflict
 *Scenario 2:
 *TC41:	book any event for remind, find any other service event which start time is same as already booked event,
 *		book first for recording and then update to remind to create conflict
 * 
 *Steps
 *::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::
 *book an event for remind
 *verify event is booked for remind type
 *get a conflict event with booked event
 *first book this conflict event for record type
 *verify event is booked for record type
 *then change/update the conflict event to remind type
 *pass the testcase if it throws conflict exception when changing/updating conflict event
 *::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::: 
 */

public class RecordAndRemind_028_BookRemindChangeOrUpdateOtherEventFromRecordToRemindWthConflict
		extends TestCase {

	private String testCaseName = "RecordAndRemind_028_BookRemindChangeOrUpdateOtherEventFromRecordToRemindWthConflict";
	private TestCaseParam tcp = null;
	private RecordHelper recordHelper = null;
	private RecordAndRemindHelper recRemindHelper = null;
	private ServiceListHelper serviceListHelper = null;
	private EPGServiceList dvbEpgServiceList = null;
	private DVBService dvbServiceForRemindBooking = null;
	private DVBService serviceForConflict = null;
	private DVBEventList dvbEventList = null;
	private DVBEventList eventListForConflict = null;
	private DVBEvent eventForRemindBooking = null;
	private DVBEvent eventForConflict = null;
	private final int STRATEGY_CHANGE_MASK = 1;
	private final int UPDATE_MASK = 2;
	private int bookingType = BookingTypes.BOOKING_TYPE_UNKNOWN_MASK;
	private boolean result;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.debug(testCaseName + "  init() : Start ");
		tcp = param;
		boolean status = false;
		boolean bookedForRemind = false;
		boolean conflictEventFound = false;
		boolean eventForConflictStatus = false;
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
				dvbServiceForRemindBooking = (DVBService) dvbEpgServiceList
						.get(RecordAndRemindSuite.THREE_INDEX_MASK);
				TestLog.info("dvbServiceForRemindBooking channel no  : "
						+ dvbServiceForRemindBooking.getServiceChannelNumber());
				dvbEventList = recRemindHelper
						.getEventList(dvbServiceForRemindBooking);
				if ((dvbEventList != null)
						&& (dvbEventList.size() > RecordAndRemindSuite.ONE_VALUE_MASK)) {
					TestLog.debug("Event list size is  : "
							+ dvbEventList.size());
					eventForRemindBooking = (DVBEvent) dvbEventList
											.elementAt(RecordAndRemindSuite.TWO_INDEX_MASK);
					TestLog.info("eventForRemindAndRecordBooking name is : "
							+ eventForRemindBooking.getEventName());
					ReminderOperartion
						.deleteAllReminders();
					
					/*
					 * booking for remind 
					 * */
					recRemindHelper.bookForUpdateRemind(eventForRemindBooking,
							BookingType.REMIND, false);
					recRemindHelper
						.commitRemind();

					/*
					 * getting booking type for BOOKING_TYPE_REMIND
					 * */
					bookingType = RecordAndRemindHelper.getBookingType(
							eventForRemindBooking,
							BookingTypes.BOOKING_TYPE_REMIND);
					if (bookingType == BookingTypes.BOOKING_TYPE_REMIND) {
						TestLog.debug("Event booked for reminder. ");
						xtvEvent = (XTVEvent) XTVManager.getInstance()
								.getXTVEvent(recRemindHelper.currLocForRemind);
						if (xtvEvent.getName().equals(
								eventForRemindBooking.getEventName())) {
							bookedForRemind = true;
							TestLog
							.info("xtvEvent is matched with eventForRemindBooking");
						}
					} else {
						/* FAIL THE TEST CASE */
						TestLog.info("event not booked for remind");
					}
				} else {
					/* FAIL THE TEST CASE */
					TestLog.info("dvbEventList is null or size less than one");
				}

				if (bookedForRemind) {
					/*
					 * loop for getting conflict service, starting counter from 4, because service taken for booking from 3 index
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
											if (eventForRemindBooking
													.getEventStartTime() == eventForConflict
													.getEventStartTime()) {
												TestLog
												.info("conflictEventFound is found");
												conflictEventFound = true;
												recordHelper
													.deleteAllRecords();
												
												/*
												 * booking for record
												 * */
												recRemindHelper
														.bookForUpdateRecording(
																eventForConflict,
																BookingType.SCHEDULER_RECORD,
																false);
												recRemindHelper
													.commitRecord();
	
												/*
												 * getting booking type for BOOKING_TYPE_SCHEDULER_RECORD
												 * */
												bookingType = BookingTypes.BOOKING_TYPE_UNKNOWN_MASK;
												bookingType = RecordAndRemindHelper
														.getBookingType(
																eventForConflict,
																BookingTypes.BOOKING_TYPE_SCHEDULER_RECORD);
												if (bookingType == BookingTypes.BOOKING_TYPE_SCHEDULER_RECORD) {
													TestLog
													.debug("Event booked for record for eventForConflict");
													xtvEvent = (XTVEvent) XTVManager
															.getInstance()
															.getXTVEvent(
																	recRemindHelper.currLocForRecord);
													if (xtvEvent
															.getName()
															.equals(
																	eventForConflict
																			.getEventName())) {
														status = true;
														TestLog
														.info("xtvEvent is matched with eventForConflict for recording");
													} else {
														/* FAIL THE TEST CASE */
														TestLog
														.info("xtvEvent not matching with eventForConflict");
													}
												} else {
													/* FAIL THE TEST CASE */
													TestLog
													.info("event not booked for record for eventForConflict");
												}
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
		int strategyChangeOrUpdateMask = 0;

		/*
		 * change from record to remind or update from record to remind to
		 * create conflict based on strategyChangeOrUpdateMask
		 */
		try {
			strategyChangeOrUpdateMask = ParameterExtractor.getIntParamValue(
					tcp, "strategyChangeOrUpdateMask");
			TestLog.info("strategyChangeOrUpdateMask value is : "
					+ strategyChangeOrUpdateMask);
			switch (strategyChangeOrUpdateMask) {
			case STRATEGY_CHANGE_MASK: {
				recRemindHelper.bookForUpdateRemind(eventForConflict,
						BookingType.REMIND, false);
				break;
			}
			case UPDATE_MASK: {
				recRemindHelper.bookForUpdateRemind(eventForConflict,
						BookingType.REMIND, true);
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
			ReminderOperartion.deleteAllReminders();
			recordHelper.deleteAllRecords();
		} catch (Exception e) {
			RecordAndRemindSuite.printException(e);
		} 
		if (dvbEpgServiceList != null) {
			dvbEpgServiceList.destroy();
			dvbEpgServiceList = null;
		}
		tcp = null;
		recRemindHelper = null;
		serviceListHelper = null;
		dvbServiceForRemindBooking = null;
		dvbEventList = null;
		eventForRemindBooking = null;
		serviceForConflict = null;
		eventListForConflict = null;
		eventForConflict = null;
		TestLog.debug(testCaseName + "  unInit() : end ");
	}
}
