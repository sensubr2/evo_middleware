/******************************************************************************************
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
 *  File Name               :  RecordAndRemind_013_CancelRecordingAndRemindFutureEvent.java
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
 *cancel recording and remind of a future event,  event should be deleted from catalog
 * 
 *Steps
 *::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::
 *book future event for recording and remind
 *receive booked notification
 *cancel booking
 *receive canceled notification
 *pass the testcase if event is canceled successfully
 *::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::: 
 */

public class RecordAndRemind_013_CancelRecordingAndRemindFutureEvent extends TestCase
	implements XTVEventListener {

	private String testCaseName = "RecordAndRemind_013_CancelRecordingAndRemindFutureEvent";
	private TestCaseParam tcp = null;
	private RecordHelper recordHelper = null;
	private RecordAndRemindHelper recRemindHelper = null;
	private ServiceListHelper serviceListHelper = null;
	private EPGServiceList dvbEpgServiceList = null;
	private DVBService dvbServiceForRemindAndRecordBooking = null;
	private DVBEventList dvbEventList = null;
	private DVBEvent eventForRemindAndRecordBooking = null;
	private boolean isCancelled = false;
	private boolean bookedForRemind = false;
	private boolean bookedForRecord = false;
	private boolean result = false;
	
	
	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog
		.debug(testCaseName + "  init() : Start ");
		tcp = param;
		boolean status = true;
		int index = 0;
		try {
			XTVManager.getInstance()
				.registerXTVListener(XTVManager.XTV_NOTIFY_ALL_MASK, this);
			recordHelper = new RecordHelper();
			recRemindHelper = new RecordAndRemindHelper();
			serviceListHelper = new ServiceListHelper();
			dvbEpgServiceList = serviceListHelper
								.getServiceListWithAllServices();
			if ((dvbEpgServiceList != null)
					&& (dvbEpgServiceList.size() > RecordAndRemindSuite.ZERO_VALUE_MASK)) {
				TestLog
				.debug("dvbEpgServiceList size is : "+dvbEpgServiceList.size());
				index = dvbEpgServiceList
						.findService(ParameterExtractor.getIntParamValue(tcp, "serviceChannelForRecordAndRemind"));
				TestLog
				.info("index value is : "+index);
				dvbServiceForRemindAndRecordBooking = (DVBService) dvbEpgServiceList
														.get(index);
				TestLog
				.info("dvbServiceForRemindBooking channel no  : "+dvbServiceForRemindAndRecordBooking.getServiceChannelNumber());
				dvbEventList = recRemindHelper
								.getEventList(dvbServiceForRemindAndRecordBooking);
				if ((dvbEventList != null) 
						&& (dvbEventList.size() > RecordAndRemindSuite.ONE_VALUE_MASK)) {
					TestLog
					.debug("Event list size is  : "+ dvbEventList.size());
					eventForRemindAndRecordBooking = (DVBEvent) ReminderOperartion
													.getFutureEventForBooking(dvbEventList);
					TestLog
					.info("eventForRemindAndRecordBooking name is : "+eventForRemindAndRecordBooking.getEventName());
					
					/*
					 * booking for remind and waiting for receiving booked notification
					 */
					recRemindHelper
						.bookForUpdateRemind(eventForRemindAndRecordBooking, BookingType.REMIND, false);
					recRemindHelper
						.commitRemind();
					TestLog
					.info("dvbEvent is booked for REMIND");
					stall(RecordAndRemindSuite.STALL_WAIT_TIME);
				} else {
					/*FAIL THE TEST CASE */
					TestLog
					.info("dvbEventList is null or size less than one");
					status = false;
				}
			} else {
				/*FAIL THE TEST CASE */
				TestLog
				.info("dvbEpgServiceList is null or size less than one");
				status = false;
			}
		} catch (Exception e) {
			RecordAndRemindSuite.printException(e);
			status = false;
		} 
		TestLog
		.debug(testCaseName + "  init() : end ");
		return status;
	}
	
	public void execute() {
		TestLog
		.debug(testCaseName + "  execute() : start ");
		XTVEventList xtvEventList = null;
		XTVEvent xtvEvent = null;
		int bookingType = BookingTypes.BOOKING_TYPE_UNKNOWN_MASK;
		boolean diskEventBookedForRemind = false;
		boolean diskEventBookedForRecord = false;
		if(bookedForRecord) {
			try { 
				xtvEventList = recRemindHelper
								.getXTVEventListForType(XTVFilterType.BOOKED);
				if((xtvEventList != null)
						&& (xtvEventList.size() == RecordAndRemindSuite.ONE_VALUE_MASK)) {
					TestLog
					.info("xtvEventList size is : "+xtvEventList.size());
					xtvEvent = (XTVEvent) xtvEventList
							.elementAt(RecordAndRemindSuite.ZERO_INDEX_MASK);
					
					/*
					 *getting booking type, BOOKING_TYPE_REMIND 
					 * */
					bookingType = RecordAndRemindHelper
								.getBookingTypeForDiskEvent(xtvEvent, BookingTypes.BOOKING_TYPE_REMIND);
					if(bookingType == BookingTypes.BOOKING_TYPE_REMIND) {
						diskEventBookedForRemind = true;
						TestLog
						.info("diskEventBookedForRemind in execute");
					} else {
						TestLog
						.info("diskEventBookedForRemind not booked in execute");
					}
					if(diskEventBookedForRemind) {
						bookingType = BookingTypes.BOOKING_TYPE_UNKNOWN_MASK;
						
						/*
						 *getting booking type, BOOKING_TYPE_SCHEDULER_RECORD 
						 * */
						bookingType = RecordAndRemindHelper
									.getBookingTypeForDiskEvent(xtvEvent, BookingTypes.BOOKING_TYPE_SCHEDULER_RECORD);
						if(bookingType == BookingTypes.BOOKING_TYPE_SCHEDULER_RECORD) {
							diskEventBookedForRecord = true;
							TestLog
							.info("diskEventBookedForRecord in execute");
						} else {
							TestLog
							.info("diskEventBookedForRecord not booked in execute");
						}
					}
					
					if(diskEventBookedForRemind && diskEventBookedForRecord) {
						if(xtvEvent.getName().equals(eventForRemindAndRecordBooking.getEventName())) {

							/*
							 * cancel xtvEvent for booking type BOOKING_TYPE_REMIND
							 * */
							 RecordAndRemindHelper
							 	.cancelBookingForType(xtvEvent, BookingTypes.BOOKING_TYPE_REMIND);
							 TestLog
							 .info("going to cancel for booking type BOOKING_TYPE_REMIND");
							 isCancelled = true;
				            stall(RecordAndRemindSuite.STALL_WAIT_TIME);
						} else {
							TestLog
							.info("xtvEvent is not matching with eventForRemindAndRecordBooking");
						}
					}
				} else {
					TestLog
					.info("xtvEventList is null or greater than one");
				}
			 } catch (Exception e) {
				 RecordAndRemindSuite.printException(e);
			 } 
		} else {
			TestLog
			.info("not booked for recording");
		}
		TestLog
		.debug(testCaseName + "  execute() : end ");
	}

	public void unInit() {
		TestLog
		.debug(testCaseName + "  unInit() : start ");
        if(result) {
            setResult(PASS);
        } else {
            setResult(FAIL);
        }
        if(dvbEpgServiceList != null) {
        	dvbEpgServiceList.destroy();
        	dvbEpgServiceList = null;
        }
        try {
        	XTVManager.getInstance()
        		.deRegisterXTVListener(XTVManager.XTV_NOTIFY_ALL_MASK, this);
        	ReminderOperartion
        		.deleteAllReminders();
        	recordHelper
        		.deleteAllRecords();
		} catch(Exception e) {
			RecordAndRemindSuite.printException(e);
		} 
		tcp = null;
		recordHelper = null;
		recRemindHelper = null;
		serviceListHelper = null;
		dvbServiceForRemindAndRecordBooking = null;
		dvbEventList = null;
		eventForRemindAndRecordBooking = null;
		TestLog
		.debug(testCaseName + "  unInit() : end ");
	}

	public void xtvEventNotification(EventLocator eventLocator, int type,
			int eventPropertyType) {
		TestLog
       	.debug("xtvEventNotification() starts");
		int bookingType = BookingTypes.BOOKING_TYPE_UNKNOWN_MASK;
		switch (type) {
		case XTVEventNotificationType.BOOKED: {
			/*
			 *checking for remind booking type 
			 */
			if(!bookedForRemind) {
				try {
					bookingType = RecordAndRemindHelper
								.getBookingType(eventForRemindAndRecordBooking, BookingTypes.BOOKING_TYPE_REMIND);
					if(bookingType == BookingTypes.BOOKING_TYPE_REMIND) {
						TestLog
						.debug("xtvEventNotification: Event booked for reminder. ");
						bookedForRemind = true;
						
						/*
						 * booking for record and waiting for receiving booked notification
						 */
						recRemindHelper
							.bookForUpdateRecording(eventForRemindAndRecordBooking, BookingType.SCHEDULER_RECORD, true);
						recRemindHelper
							.commitRecord();
						stall(RecordAndRemindSuite.STALL_WAIT_TIME);
					} else {
						TestLog
						.info("event not booked for remind");
						stall(RecordAndRemindSuite.ZERO_WAIT_TIME);
					}
				} catch (Exception e) {
					RecordAndRemindSuite.printException(e);
				} 
			}
			
			/*
			 * checking for record booking type
			 */
			if(!bookedForRecord) {
				if(bookedForRemind) {
						bookingType = RecordAndRemindHelper
									.getBookingType(eventForRemindAndRecordBooking, BookingTypes.BOOKING_TYPE_SCHEDULER_RECORD);
						if(bookingType == BookingTypes.BOOKING_TYPE_SCHEDULER_RECORD) {
							TestLog
							.debug("xtvEventNotification: Event booked for record. ");
							bookedForRecord = true;
							stall(RecordAndRemindSuite.ZERO_WAIT_TIME);
						} else {
							TestLog
							.info("event not booked for remind");
							/*
							 * Now control will go to the execute block
							 * */
							stall(RecordAndRemindSuite.ZERO_WAIT_TIME);
						}
				} else {
					/*FAIL THE TEST CASE */
					TestLog
					.info("event is not booked for remind");
					stall(RecordAndRemindSuite.ZERO_WAIT_TIME);
				}
			}
			break;
		}
		case XTVEventNotificationType.CANCELED: {
			if (isCancelled) {
				TestLog.info("event is deleted successfully");
				XTVEventList xtvEventList = null;
				XTVEvent xtvEvent = null;
				try {
					/*
					 * getting the xtvEventList for type REMIND
					 * */
					xtvEventList = recRemindHelper
							.getXTVEventListForType(XTVFilterType.REMIND);
					if ((xtvEventList != null)
							&& (xtvEventList.size() == RecordAndRemindSuite.ZERO_VALUE_MASK)) {
						TestLog
						.info("xtvEventList for reminder size is zero, after deletion : "
										+ xtvEventList.size());
						
						/*
						 * getting the xtvEventList for type RECORD
						 * */
						xtvEventList = null;
						xtvEventList = recRemindHelper
								.getXTVEventListForType(XTVFilterType.RECORD);
						if ((xtvEventList != null)
								&& (xtvEventList.size() == RecordAndRemindSuite.ONE_VALUE_MASK)) {
							TestLog
							.info("xtvEventList for record size is, after remind deletion : "
											+ xtvEventList.size());
							xtvEvent = (XTVEvent) xtvEventList
									.elementAt(RecordAndRemindSuite.ZERO_INDEX_MASK);
							if (xtvEvent.getName().equals(eventForRemindAndRecordBooking.getEventName())) {
								TestLog
								.info("xtvEvent is matching with eventForRemindAndRecordBooking for record");
				
								/*
								 * cancel xtvEvent for booking type BOOKING_TYPE_SCHEDULER_RECORD
								 * */
								RecordAndRemindHelper.cancelBookingForType(
										xtvEvent, BookingTypes.BOOKING_TYPE_SCHEDULER_RECORD);
								
								/*
								 * getting the xtvEventList for type BOOKED
								 * */
								xtvEventList = null;
								xtvEventList = recRemindHelper
											.getXTVEventListForType(XTVFilterType.BOOKED);
								if((xtvEventList != null)
										&& (xtvEventList.size() == RecordAndRemindSuite.ZERO_VALUE_MASK)) {
									TestLog
									.info("xtvEventList size is after record and remind deletion : "+xtvEventList.size());
									result = true;
									stall(RecordAndRemindSuite.ZERO_WAIT_TIME);
								} else {
									TestLog.info("xtvEventList is not zero after deleting both startegies");
									stall(RecordAndRemindSuite.ZERO_WAIT_TIME);
								}
							} else {
								TestLog
								.info("xtvEvent is not matching with eventForRemindAndRecordBooking");
								stall(RecordAndRemindSuite.ZERO_WAIT_TIME);
							}
						} else {
							TestLog
							.info("xtvEventList for record is not equal to one");
							stall(RecordAndRemindSuite.ZERO_WAIT_TIME);
						}
					} else {
						TestLog
						.info("xtvEventList for remind is greater than zero");
						stall(RecordAndRemindSuite.ZERO_WAIT_TIME);
					}
				} catch(Exception e) {
					RecordAndRemindSuite.printException(e);
					stall(RecordAndRemindSuite.ZERO_WAIT_TIME);
				} 
			}
			break;
		}
		} 
		TestLog
       	.debug("xtvEventNotification() ends");
	}
}
