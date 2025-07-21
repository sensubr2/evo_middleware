/*****************************************************************************************
 * 	Copyright (c) 2009  : CISCO Video Technologies Pvt. Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************************
 *
 *  Project Name            :  Engine DROID
 *  Task/Module Name   		:  RecordAndRemind
 *  File Name               :  RecordAndRemind_001_TuneBookOtherServiceEventForRemind.java
 *  Author                  :  Asif Kamal
 *
 *****************************************************************************************/


package com.nds.droid.app.testcases.RecordAndRemind;

import com.nds.droid.app.helper.ParameterExtractor;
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
import com.nds.epg.xtvsi.ReminderListener;
import com.nds.epg.xtvsi.ReminderNotificationType;
import com.nds.epg.xtvsi.XTVEvent;
import com.nds.epg.xtvsi.XTVEventList;
import com.nds.epg.xtvsi.XTVEventListener;
import com.nds.epg.xtvsi.XTVEventNotificationType;
import com.nds.epg.xtvsi.XTVFilterType;
import com.nds.epg.xtvsi.XTVManager;

/*
 *Tune to service A, Book for remind a future event of service B, wait for remind notification and check current stream
 * 
 *Steps
 *::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::
 *tune to any service
 *receive stream started notification
 *book any other service event for remind
 *receive xtv event booked notification, and wait for remind notification
 *pass the testcase if current stream is which was tuned last
 *::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::: 
 */

public class RecordAndRemind_001_TuneBookOtherServiceEventForRemind extends TestCase 
	implements StreamStateListener, XTVEventListener, ReminderListener {

	private String testCaseName = "RecordAndRemind_001_TuneBookOtherServiceEventForRemind";
	private TestCaseParam tcp = null;
	private RecordAndRemindHelper recRemindHelper = null;
	private ServiceListHelper serviceListHelper = null;
	private EPGServiceList dvbEpgServiceList = null;
	private DVBService dvbServiceForTuning = null;
	private DVBService dvbServiceForRemindBooking = null;
	private StreamManager streamManager = null;
	private DVBEventList dvbEventList = null;
	private DVBEvent eventForRemindBooking = null;
    private boolean streamStarted = false;
    private boolean bookedForRemind = false;
    private boolean result;
    
	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog
		.debug(testCaseName + "  init() : Start ");
		tcp = param;
		boolean status = true;
		int index = 0;
		try {
			recRemindHelper = new RecordAndRemindHelper();
			serviceListHelper = new ServiceListHelper();
			dvbEpgServiceList = serviceListHelper
								.getServiceListWithAllServices();
			if ((dvbEpgServiceList != null)
					&& (dvbEpgServiceList.size() > RecordAndRemindSuite.ZERO_VALUE_MASK)) {	
				TestLog
				.debug("dvbEpgServiceList size is : "+dvbEpgServiceList.size());
				index = dvbEpgServiceList
						.findService(ParameterExtractor.getIntParamValue(tcp, "serviceForTuning"));
				TestLog
				.info("index value is : " + index);
				dvbServiceForTuning = (DVBService) dvbEpgServiceList
									.get(index);
				TestLog
				.debug("dvbServiceForTuning channel number : "
						+dvbServiceForTuning.getServiceChannelNumber());
				streamManager = StreamManager.getInstance();
				streamManager
    				.registerListener(StreamListener.STREAM_STATE_LISTENER, this);
				TestLog
				.debug("registering the streamStateListener");
				
				/*
				 *tune to live dvbServiceForTuning 
				 */
				streamManager
					.tune(dvbServiceForTuning.getServiceLocator(), true);
				stall(RecordAndRemindSuite.STALL_WAIT_TIME);
			} else {
				/*FAIL THE TEST CASE */
				status = false;
				TestLog
				.debug("dvbService lit is empty. Testcase failed");
			}
		} catch (Exception e) {
			status = false;
			RecordAndRemindSuite.printException(e);
		} 
		TestLog
		.debug(testCaseName + "  init() : end ");
		return status;
	}
	
	public void execute() {
		TestLog
		.debug(testCaseName + "  execute() : start ");
		int index = 0;
		if(streamStarted) {
			try {
				index = dvbEpgServiceList
						.findService(ParameterExtractor.getIntParamValue(tcp, "serviceForRemindBooking"));
				TestLog
				.info("index value is : "+index);
				dvbServiceForRemindBooking = (DVBService) dvbEpgServiceList
											.get(index);
				TestLog
				.info("dvbServiceForRemindBooking channel no  : "+dvbServiceForRemindBooking.getServiceChannelNumber());
				dvbEventList = recRemindHelper
								.getEventList(dvbServiceForRemindBooking);
				if ((dvbEventList != null) 
						&& (dvbEventList.size() > RecordAndRemindSuite.ONE_VALUE_MASK)) {
					TestLog
					.debug("Event list size is  : "+ dvbEventList.size());
					eventForRemindBooking = (DVBEvent) ReminderOperartion
											.getFutureEventForBooking(dvbEventList);
					TestLog
					.info("eventForRemindBooking name is : "+eventForRemindBooking.getEventName());
					XTVManager.getInstance()
						.registerXTVListener(XTVManager.XTV_NOTIFY_BOOKED_MASK, this);
					ReminderOperartion
						.registerReminderListener(this);
					ReminderOperartion
						.deleteAllReminders();
					
					/*
					 * booking for remind
					 */
					recRemindHelper
						.bookForUpdateRemind(eventForRemindBooking,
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
				}
			} catch (Exception e) {
				RecordAndRemindSuite.printException(e);
			} 
		} else {
			/*FAIL THE TEST CASE */
			TestLog
			.info("stream not started so testcase failed");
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
        	XTVManager.getInstance()
				.deRegisterXTVListener(XTVManager.XTV_NOTIFY_BOOKED_MASK, this);
        	ReminderOperartion
				.deleteAllReminders();
        	ReminderOperartion
				.deRegisterReminderListener(this);
		} catch (Exception e) {
			RecordAndRemindSuite.printException(e);
		} 
		tcp = null;
		recRemindHelper = null;
		serviceListHelper = null;
		dvbEpgServiceList = null;
		dvbServiceForTuning = null;
		dvbServiceForRemindBooking = null;
		streamManager = null;
		dvbEventList = null;
		eventForRemindBooking = null;
		TestLog
		.debug(testCaseName + "  unInit() : end ");
	}

	public void streamStateChanged(int streamType, int newState) {
		TestLog
		.debug(testCaseName + "  streamStateChanged() : start ");		
		if((streamType == StreamType.LIVE) 
					&& (newState == StreamStateListener.STREAM_STARTED )) {
			streamStarted = true;
			TestLog
			.debug(testCaseName + "  streamStateChanged() : STREAM_STARTED ");
			stall(RecordAndRemindSuite.ZERO_WAIT_TIME);
		} else if((streamType == StreamType.LIVE)
				&& (newState == StreamStateListener.STREAM_STOPPED )) {
			TestLog
			.debug(testCaseName + "  streamStateChanged() : STREAM_STOPPED ");
			stall(RecordAndRemindSuite.ZERO_WAIT_TIME);
		}
		TestLog
		.debug(testCaseName + "  streamStateChanged() : end ");		
	}

	public void xtvEventNotification(EventLocator eventLocator, int type, 
			int eventPropertyType) {
		TestLog
		.debug("inside xtvEventNotification ");
		int bookingType = BookingTypes.BOOKING_TYPE_UNKNOWN_MASK;
		if(!bookedForRemind) {
			if(type == XTVEventNotificationType.BOOKED ) {
				TestLog
				.debug("xtvEventNotification: Event booked for reminder. ");
				try {
					bookingType = RecordAndRemindHelper
									.getBookingType(eventForRemindBooking.getEventLocator(), 
											eventForRemindBooking.getEventStartTime(), BookingTypes.BOOKING_TYPE_REMIND);
					if(bookingType == BookingTypes.BOOKING_TYPE_REMIND) {
						XTVEventList xtvEventList = recRemindHelper
												.getXTVEventListForType(XTVFilterType.REMIND);
						if((xtvEventList != null)
								&& (xtvEventList.size() == RecordAndRemindSuite.ONE_VALUE_MASK)) {
							XTVEvent xtvEvent = (XTVEvent) xtvEventList
											.elementAt(RecordAndRemindSuite.ZERO_INDEX_MASK);
							if(xtvEvent.getName().equals(eventForRemindBooking.getEventName())) {
								bookedForRemind = true;
								TestLog
								.info("xtvEvent matched with booked eventForRemindBooking");
								
								/*
								 * waiting for receiving remind notification
								 */
								stall(recRemindHelper.getWaitTime(eventForRemindBooking));
							} else {
								TestLog
								.info("event not matching");
								stall(RecordAndRemindSuite.ZERO_WAIT_TIME);
							}
						} else {
							TestLog
							.info("xtvEventList is null or greater than one ");
							stall(RecordAndRemindSuite.ZERO_WAIT_TIME);
						}
					} else {
						TestLog
						.info("bookingType is not REMIND");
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

	public void reminderNotification(EventLocator eventLocator,
			int notificationType) {
		TestLog
		.info("inside reminderNotification notificationType : "+notificationType);
		if((notificationType == ReminderNotificationType.REMINDER) 
				&& bookedForRemind) {
			try {
				Stream stream = StreamManager
									.getInstance().getStream();
				TestLog
				.debug("inside reminderNotification : got current decoding stream");
				DVBService service = (DVBService) stream.getService();
				if(service.getServiceChannelNumber() == dvbServiceForTuning.getServiceChannelNumber()) {
					result = true;
					TestLog
			      	.debug("inside reminderNotification test case is passed");
					
					/*
					 *stopping the current decoding stream
					 */
					stream.stop();
					stall(RecordAndRemindSuite.STALL_WAIT_TIME);
				}
			} catch (Exception e) {
				RecordAndRemindSuite.printException(e);
			}
		}
		TestLog
		.debug("Leaving reminderNotification ");
	}
}
