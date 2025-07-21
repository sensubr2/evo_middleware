/**************************************************************************************************
 *  Copyright (c) 2009  :  Cisco Video Technologies 
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 **************************************************************************************************
 *
 *  Project Name            :  EPG Engine DROID
 *  Task/Module Name   		:  RecordAndRemind
 *  File Name               :  RecordAndRemind_006_BookRemindAndRecordStopRecordingAndPlayBack.java
 *  Author                  :  Asif Kamal
 *
 **************************************************************************************************/

package com.nds.droid.app.testcases.RecordAndRemind;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.app.helper.RecordHelper;
import com.nds.droid.app.helper.ReminderOperartion;
import com.nds.droid.app.helper.ServiceListHelper;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.EPGTime;
import com.nds.epg.servicequery.EPGServiceList;
import com.nds.epg.si.event.DVBEvent;
import com.nds.epg.si.event.DVBEventList;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.si.service.DVBService;
import com.nds.epg.stream.Stream;
import com.nds.epg.stream.StreamListener;
import com.nds.epg.stream.StreamManager;
import com.nds.epg.stream.StreamStateListener;
import com.nds.epg.stream.StreamType;
import com.nds.epg.xtvsi.BookingType;
import com.nds.epg.xtvsi.BookingTypes;
import com.nds.epg.xtvsi.RecordListener;
import com.nds.epg.xtvsi.RecordNotificationType;
import com.nds.epg.xtvsi.ReminderListener;
import com.nds.epg.xtvsi.ReminderNotificationType;
import com.nds.epg.xtvsi.XTVEvent;
import com.nds.epg.xtvsi.XTVEventList;
import com.nds.epg.xtvsi.XTVEventListener;
import com.nds.epg.xtvsi.XTVEventNotificationType;
import com.nds.epg.xtvsi.XTVFilterType;
import com.nds.epg.xtvsi.XTVManager;

/*
 *book remind and record of future event , after receiving remind and record started notification,
 *stop recording and start playback
 * 
 *Steps
 *::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::
 *book future event for remind and recording 
 *receive booked notification and wait till event start time
 *receive remind notification
 *receive record started notification
 *after 1 min of recording stop recording
 *start playback and receive playback started notification
 *pass the testcase if playback started
 *::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::: 
 */

public class RecordAndRemind_006_BookRemindAndRecordStopRecordingAndPlayBack extends TestCase
	implements XTVEventListener, ReminderListener, RecordListener, StreamStateListener {

	private String testCaseName = "RecordAndRemind_006_BookRemindAndRecordStopRecordingAndPlayBack";
	private TestCaseParam tcp = null;
	private RecordHelper recordHelper = null;
	private RecordAndRemindHelper recRemindHelper = null;
	private ServiceListHelper serviceListHelper = null;
	private EPGServiceList dvbEpgServiceList = null;
	private DVBService dvbServiceForRemindAndRecordBooking = null;
	private StreamManager streamManager = null;
	private DVBEventList dvbEventList = null;
	private DVBEvent eventForRemindAndRecordBooking = null;
	private XTVEvent xtvEvent = null;
	private boolean bookedForRemind = false;
	private boolean bookedForRecord = false;
	private boolean isRecordingStarted = false;
	private boolean gotReminderNotification = false;
	private boolean result = false;
	
	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog
		.debug(testCaseName + "  init() : Start ");
		tcp = param;
		boolean status = true;
		int index = 0;
		try {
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
					
					XTVManager.getInstance()
						.registerXTVListener(XTVManager.XTV_NOTIFY_BOOKED_MASK, this);
					
					ReminderOperartion
						.registerReminderListener(this);
					ReminderOperartion
						.deleteAllReminders();
					
					/*
					 * booking for REMIND
					 * */
					recRemindHelper
						.bookForUpdateRemind(eventForRemindAndRecordBooking,
						 BookingType.REMIND, false);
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
		if(isRecordingStarted 
				&& gotReminderNotification) {
			TestLog.info("recording started");
			int bookingType = BookingTypes.BOOKING_TYPE_UNKNOWN_MASK;
			boolean diskEventBookedForRemind = false;
			boolean diskEventBookedForRecord = false;
			try {
				/*
				 * getting xtvEventList for BOOKED
				 * */
				XTVEventList xtvEventList = recRemindHelper
											.getXTVEventListForType(XTVFilterType.BOOKED);
			
				if((xtvEventList != null)
						&& (xtvEventList.size() == RecordAndRemindSuite.ONE_VALUE_MASK)) {
					TestLog
					.info("xtvEventList for BOOKED mask : "+xtvEventList.size());
					xtvEvent = (XTVEvent) xtvEventList
							.elementAt(RecordAndRemindSuite.ZERO_INDEX_MASK);
					
					/*
					 * getting booking type BOOKING_TYPE_REMIND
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
					
					/*
					 * getting booking type BOOKING_TYPE_SCHEDULER_RECORD
					 * */
					if(diskEventBookedForRemind) {
						bookingType = BookingTypes.BOOKING_TYPE_UNKNOWN_MASK;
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
					
					/*
					 * going to start playback for booked event
					 * */
					if(diskEventBookedForRemind && diskEventBookedForRecord) {
						if(xtvEvent.getName().equals(eventForRemindAndRecordBooking.getEventName())) {
							streamManager = StreamManager.getInstance();
							streamManager
								.registerListener(StreamListener.STREAM_STATE_LISTENER, this);
							TestLog
							.debug("registering the streamStateListener");
							streamManager
								.playback(xtvEvent.getEventLocator(), 0);
							stall(RecordAndRemindSuite.STALL_WAIT_TIME);
						} else {
							TestLog
							.info("event not matching");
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
			.info("recording is not started in execute()");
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
        		.deRegisterXTVListener(XTVManager.XTV_NOTIFY_BOOKED_MASK, this);
        	ReminderOperartion
        		.deRegisterReminderListener(this);
        	XTVManager.getInstance()
        		.deRegisterRecordListener(this);
        	ReminderOperartion
        		.deleteAllReminders();
        	recordHelper
        		.deleteAllRecords();
        	if(streamManager != null) {
        		streamManager
        		.deRegisterListener(StreamListener.STREAM_STATE_LISTENER, this);
        	}
		} catch (Exception e) {
			RecordAndRemindSuite.printException(e);
		} 
		tcp = null;
		recordHelper = null;
		recRemindHelper = null;
		serviceListHelper = null;
		dvbServiceForRemindAndRecordBooking = null;
		streamManager = null;
		dvbEventList = null;
		eventForRemindAndRecordBooking = null;
		xtvEvent = null;
		System.gc();
		TestLog
		.debug(testCaseName + "  unInit() : end ");
	}

	public void xtvEventNotification(EventLocator eventLocator, int type,
			int eventPropertyType) {
		TestLog
       	.debug("inside xtvEventNotification()");
		int bookingType = BookingTypes.BOOKING_TYPE_UNKNOWN_MASK;
		if(type == XTVEventNotificationType.BOOKED ) {
			if(!bookedForRemind) {
				try {
					/*
					 * getting booking type BOOKING_TYPE_REMIND
					 * */
					bookingType = RecordAndRemindHelper
								.getBookingType(eventForRemindAndRecordBooking, BookingTypes.BOOKING_TYPE_REMIND);
					if(bookingType == BookingTypes.BOOKING_TYPE_REMIND) {
						TestLog
						.debug("xtvEventNotification: Event booked for reminder");
						bookedForRemind = true;
						
						XTVManager.getInstance()
							.registerRecordListener(this);
						TestLog
						.info("registering record listener"); 
						recordHelper
							.deleteAllRecords();
						
						/*
						 * booking for SCHEDULER_RECORD
						 * */
						recRemindHelper
							.bookForUpdateRecording(eventForRemindAndRecordBooking,
									BookingType.SCHEDULER_RECORD, true);
						recRemindHelper
							.commitRecord();  
						TestLog
						.info("dvbEvent is booked for SCHEDULER_RECORD");  
						stall(RecordAndRemindSuite.STALL_WAIT_TIME);
					} else {
						TestLog
						.info("event not booked for remind");
						stall(RecordAndRemindSuite.ZERO_WAIT_TIME);
					}
				} catch (Exception e) {
					RecordAndRemindSuite.printException(e);
					stall(RecordAndRemindSuite.ZERO_WAIT_TIME);
				} 
			}
			
			if(!bookedForRecord) {
				if(bookedForRemind) {
					/*
					 * getting booking type BOOKING_TYPE_SCHEDULER_RECORD
					 * */
					bookingType = RecordAndRemindHelper
							.getBookingType(eventForRemindAndRecordBooking, BookingTypes.BOOKING_TYPE_SCHEDULER_RECORD);
					if(bookingType == BookingTypes.BOOKING_TYPE_SCHEDULER_RECORD) {
						TestLog
						.debug("xtvEventNotification: Event booked for record");
						bookedForRecord = true;
						
						/*
						 *waiting till event start time for recording to get started, adding 10 sec extra to start recording properly
						 * */ 
						stall(recRemindHelper
								.getWaitTime(eventForRemindAndRecordBooking) + (10 * 1000));
					} else {
						TestLog
						.info("event not booked for record");
						stall(RecordAndRemindSuite.ZERO_WAIT_TIME);
					}
				} else {
					/*FAIL THE TEST CASE */
					TestLog
					.info("event is not booked for remind");
					stall(RecordAndRemindSuite.ZERO_WAIT_TIME);
				}
			}
		} 
		TestLog
       	.debug("leaving xtvEventNotification()");
	}

	public void reminderNotification(EventLocator eventLocator,
			int notificationType) {
		TestLog
		.debug("inside reminderNotification and notificationType : "+notificationType);
		if((notificationType == ReminderNotificationType.REMINDER) 
				&& bookedForRemind) {
			if(!gotReminderNotification) {
				gotReminderNotification = true;
				TestLog
				.info("event booked for remind");
				TestLog
				.info("current time :::: "+EPGTime.getLocalCurrentTime());
				TestLog
				.info("event start time :::: "
						+EPGTime.convertUTCTimeToLocalTime(eventForRemindAndRecordBooking.getEventStartTime()));
			}
		}
		TestLog
		.debug("Leaving reminderNotification ");
	}

	public void recordNotification(EventLocator eventLocator, int type,
			int reason) {
		TestLog
		.debug("inside recordNotification and notificationType : "+type);
		if(type == RecordNotificationType.RECORD_STARTED) {
			if(!isRecordingStarted) {
				if(bookedForRecord) {
					TestLog
					.info("recording  strated");
					isRecordingStarted = true;
					
					/*
					 *waiting for 1 min of recording, then taking control to execute block
					 * */
					stall(RecordAndRemindSuite.STALL_WAIT_TIME);
				} else {
					TestLog
					.info("recording is not started in recordNotification()");
					stall(RecordAndRemindSuite.ZERO_WAIT_TIME);
				}
			}
		}
	}

	public void streamStateChanged(int streamType, int newState) {
		TestLog
		.debug(testCaseName + "  streamStateChanged() : start ");		
		if((streamType == StreamType.PLAYBACK) 
					&& (newState == StreamStateListener.STREAM_STARTED )) {
			TestLog
			.debug(testCaseName + "  streamStateChanged() : STREAM_STARTED ");
			try {
				Stream stream = streamManager.getStream();
				TestLog
				.debug("inside streamStateChanged : got current decoding stream");
				XTVEvent xtvEventForPlayBack = (XTVEvent) stream.getCurrentDecoderEvent();
				if(xtvEventForPlayBack.getName().equals(xtvEvent.getName())) {
					TestLog
					.info("xtvEventForPlayBack matched with xtvEvent");
					result = true;
					
					/*
					 *stop the current decoding stream 
					 */
					stream.stop();
					stall(RecordAndRemindSuite.STALL_WAIT_TIME);
				}
			} catch (Exception e) {
				RecordAndRemindSuite.printException(e);
				stall(RecordAndRemindSuite.ZERO_WAIT_TIME);
			}
		} else if((streamType == StreamType.PLAYBACK)
				&& (newState == StreamStateListener.STREAM_STOPPED )) {
			TestLog
			.debug(testCaseName + "  streamStateChanged() : STREAM_STOPPED ");
			stall(RecordAndRemindSuite.ZERO_WAIT_TIME);
		}
		TestLog
		.debug(testCaseName + "  streamStateChanged() : end ");
	}
}
