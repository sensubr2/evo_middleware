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
 *  Project Name            :  EPG Engine DROID
 *  Task/Module Name   		:  RecordAndRemind
 *  File Name               :  RecordAndRemind_005_BookSeriesRecordingFutureEventStartPlayBack.java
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
import com.nds.epg.xtvsi.CancelOption;
import com.nds.epg.xtvsi.RecordListener;
import com.nds.epg.xtvsi.RecordNotificationType;
import com.nds.epg.xtvsi.XTVEvent;
import com.nds.epg.xtvsi.XTVEventList;
import com.nds.epg.xtvsi.XTVEventListener;
import com.nds.epg.xtvsi.XTVEventNotificationType;
import com.nds.epg.xtvsi.XTVFilterType;
import com.nds.epg.xtvsi.XTVManager;

/*
 *Book an future event of series for recording , after getting record started notification, start playback 
 * 
 *Steps
 *::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::
 *book future event of series for recording
 *receive booked notification and wait till event start time
 *receive record started notification
 *after 1 min of recording stop recording
 *start playback and receive playback started notification
 *pass the testcase if playback started
 *::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::: 
 */

public class RecordAndRemind_005_BookSeriesRecordingFutureEventStartPlayBack extends TestCase
	implements XTVEventListener, RecordListener, StreamStateListener {
	
	private String testCaseName = "RecordAndRemind_005_BookSeriesRecordingFutureEventStartPlayBack";
	private TestCaseParam tcp = null;
	private RecordHelper recordHelper = null;
	private RecordAndRemindHelper recordAndRemindHelper = null;
	private ServiceListHelper serviceListHelper = null;
	private EPGServiceList dvbEpgServiceList = null;
	private DVBService dvbServiceForRecordBooking = null;
	private StreamManager streamManager = null;
	private DVBEventList dvbEventList = null;
	private DVBEvent eventForRecordBooking = null;
	private XTVEvent xtvEvent = null;
    private boolean bookedForRecord = false;
    private boolean isRecordingStarted = false;
    private boolean result = false;
    
    public boolean init(String sequenceId, TestCaseParam param) {
		TestLog
		.debug(testCaseName + "  init() : Start ");
		tcp = param;
		boolean status = true;
		int index = 0;
		try {
			recordHelper = new RecordHelper();
			recordAndRemindHelper = new RecordAndRemindHelper();
			serviceListHelper = new ServiceListHelper();
			dvbEpgServiceList = serviceListHelper
								.getServiceListWithAllServices();
			if ((dvbEpgServiceList != null)
					&& (dvbEpgServiceList.size() > RecordAndRemindSuite.ZERO_VALUE_MASK)) {
				TestLog
				.debug("dvbEpgServiceList size is : "+dvbEpgServiceList.size());
				index = dvbEpgServiceList
						.findService(ParameterExtractor.getIntParamValue(tcp, "serviceChannel"));
				TestLog
				.info("index value is : "+index);
				dvbServiceForRecordBooking = (DVBService) dvbEpgServiceList
											.get(index);
				TestLog
				.info("dvbServiceForRemindBooking channel no  : "+dvbServiceForRecordBooking.getServiceChannelNumber());
				dvbEventList = recordAndRemindHelper
								.getEventList(dvbServiceForRecordBooking);
				if ((dvbEventList != null) 
						&& (dvbEventList.size() > RecordAndRemindSuite.ONE_VALUE_MASK)) {
					TestLog
					.debug("Event list size is  : "+ dvbEventList.size());
					eventForRecordBooking = (DVBEvent) ReminderOperartion
											.getFutureEventForBooking(dvbEventList);
					TestLog
					.info("eventForRemindBooking name is : "+eventForRecordBooking.getEventName());
					if(eventForRecordBooking.isSeriesEvent()) {
						recordHelper
							.registerRecordListener(this, this);
						recordHelper
							.deleteAllRecords();
						
						/*
						 * booking for record and waiting for receiving for booked notification
						 */
						recordAndRemindHelper
							.bookForUpdateRecording(eventForRecordBooking, BookingType.SCHEDULER_RECORD, false);
						recordAndRemindHelper
							.commitRecord();
						TestLog
						.info("dvbEvent is booked for SERIES_RECORD");
						stall(RecordAndRemindSuite.STALL_WAIT_TIME);
					} else {
						/*FAIL THE TEST CASE */
						status = false;
						TestLog
						.info("eventForRecordBooking is not a series event");
					}
				} else {
					/*FAIL THE TEST CASE */
					status = false;
					TestLog
					.info("dvbEventList is null or size less than one");
				}
			}
		} catch (Exception e) {
			status = false;
			RecordAndRemindSuite.printException(e);
		} 
		return status;
	}
    
	public void execute() {
		TestLog
		.debug(testCaseName + "  execute() : start ");
		if(isRecordingStarted) {
			try { 
				/*
				 * going to stop recording
				 * */
				 XTVManager.getInstance()
				 	.cancelXTVEvent(xtvEvent.getEventLocator(), CancelOption.USER_RECORD_SUSPEND);
				 TestLog
				 .info("recording is going to be stoped");
	            stall(RecordAndRemindSuite.STALL_WAIT_TIME);
			 } catch (Exception e) {
				 RecordAndRemindSuite.printException(e);
			 } 
		} else {
			TestLog.info("recording is not started");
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
        	streamManager
    			.deRegisterListener(StreamListener.STREAM_STATE_LISTENER, this);
        	recordHelper
        		.deRegisterRecordListener(this, this);
        	recordHelper
        		.deleteAllRecords();
		} catch(Exception e) {
			RecordAndRemindSuite.printException(e);
		}
		tcp = null;
		recordAndRemindHelper = null;
		recordHelper = null;
		serviceListHelper = null;
		dvbServiceForRecordBooking = null;
		dvbEventList = null;
		eventForRecordBooking = null;
		xtvEvent = null;
		streamManager = null;
		TestLog
		.debug(testCaseName + "  unInit() : end ");
	}

	public void xtvEventNotification(EventLocator eventLocator, int type,
			int eventPropertyType) {
		TestLog
		.debug("inside xtvEventNotification ");
		int bookingType = BookingTypes.BOOKING_TYPE_UNKNOWN_MASK;
		if(!bookedForRecord) {
		if(type == XTVEventNotificationType.BOOKED ) {
			TestLog
			.debug("xtvEventNotification: Event booked for record. ");
			try {
				bookingType = RecordAndRemindHelper
							.getBookingType(eventForRecordBooking.getEventLocator(), 
									eventForRecordBooking.getEventStartTime(), BookingTypes.BOOKING_TYPE_SCHEDULER_RECORD);
				if(bookingType == BookingTypes.BOOKING_TYPE_SCHEDULER_RECORD) {
					XTVEventList xtvEventList = recordAndRemindHelper
												.getXTVEventListForType(XTVFilterType.RECORD);
					if((xtvEventList != null)
							&& (xtvEventList.size() == RecordAndRemindSuite.ONE_VALUE_MASK)) {
						xtvEvent = (XTVEvent) xtvEventList
								.elementAt(RecordAndRemindSuite.ZERO_INDEX_MASK);
						if(xtvEvent.getName().equals(eventForRecordBooking.getEventName())) {
							bookedForRecord = true;
							TestLog
							.info("xtvEvent matched with booked eventForRecordBooking");
							
							/*
							 * waiting to receive record started notification
							 * */
							stall(recordAndRemindHelper.getWaitTime(eventForRecordBooking));
						} else {
							TestLog
							.info("event not matching");
							stall(RecordAndRemindSuite.ZERO_WAIT_TIME);
						}
					} else {
						TestLog
						.info("xtvEventList is null or greater than one");
						stall(RecordAndRemindSuite.ZERO_WAIT_TIME);
					}
				} else {
					TestLog
					.info("bookingType is not SCHEDULER_RECORD");
					stall(RecordAndRemindSuite.ZERO_WAIT_TIME);
				}
			} catch (Exception e) {
				RecordAndRemindSuite.printException(e);
			} 
		}
		}
		TestLog
		.debug("Leaving  xtvEventNotification ");	
	}

	public void recordNotification(EventLocator eventLocator, int type,
			int reason) {
		TestLog
		.debug("inside recordNotification and notificationType : "+type);
		switch (type) {
		case RecordNotificationType.RECORD_STARTED: {
			if(!isRecordingStarted) {
				if(bookedForRecord) {
					TestLog
					.info("recording  started");
					isRecordingStarted = true;	
					/*
					 * waiting for 1 min recording
					 * */
					stall(RecordAndRemindSuite.STALL_WAIT_TIME);
				} 
			}
			break;
		}
		case RecordNotificationType.RECORD_STOPED: {
			TestLog.info("recording  stoped");
			try {
				streamManager = StreamManager.getInstance();
				streamManager
					.registerListener(StreamListener.STREAM_STATE_LISTENER, this);
				TestLog
				.debug("registering the streamStateListener");
				
				/*
				 * starting xtvEvent playback
				 * */
				streamManager
					.playback(xtvEvent.getEventLocator(), RecordAndRemindSuite.ZERO_VALUE_MASK);
				stall(RecordAndRemindSuite.STALL_WAIT_TIME);
			} catch (Exception e) {
				RecordAndRemindSuite.printException(e);
				stall(RecordAndRemindSuite.ZERO_WAIT_TIME);
			} 
			break;
		}
		}
		TestLog
		.debug("leaving recordNotification ");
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
