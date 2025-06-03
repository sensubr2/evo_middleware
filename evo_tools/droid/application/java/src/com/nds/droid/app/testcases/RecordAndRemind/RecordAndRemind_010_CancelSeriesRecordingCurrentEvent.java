/*****************************************************************************************
 *  Copyright (c) 2009  :  Cisco Video Technologies 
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
 *  File Name               :  RecordAndRemind_010_CancelSeriesRecordingCurrentEvent.java
 *  Author                  :  Asif Kamal
 *
 *****************************************************************************************/


package com.nds.droid.app.testcases.RecordAndRemind;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.app.helper.RecordHelper;
import com.nds.droid.app.helper.ServiceListHelper;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.servicequery.EPGServiceList;
import com.nds.epg.si.event.DVBEvent;
import com.nds.epg.si.event.DVBEventList;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.si.service.DVBService;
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
 *cancel series current event recording 
 * 
 *Steps
 *::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::
 *book current event of series for recording
 *receive record started notification
 *cancel booking
 *receive canceled notification
 *pass the testcase if event is canceled successfully
 *::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::: 
 */

public class RecordAndRemind_010_CancelSeriesRecordingCurrentEvent extends TestCase 
	implements RecordListener, XTVEventListener {

	private String testCaseName = "RecordAndRemind_010_CancelSeriesRecordingCurrentEvent";
	private TestCaseParam tcp = null;
	private RecordHelper recordHelper = null;
	private RecordAndRemindHelper recordAndRemindHelper = null;
	private ServiceListHelper serviceListHelper = null;
	private EPGServiceList dvbEpgServiceList = null;
	private DVBService dvbServiceForRecordBooking = null;
	private DVBEventList dvbEventList = null;
	private DVBEvent eventForRecordBooking = null;
	private XTVEvent xtvEvent = null;
	private boolean isCancelled = false;
	private boolean result = false;
    private boolean isRecordingStarted = false;
    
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
						.findService(ParameterExtractor.getIntParamValue(tcp, "serviceChannelForSeriesRecord"));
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
					eventForRecordBooking = (DVBEvent) recordHelper.getCurrentEvent(dvbEventList);
					TestLog
					.info("eventForRemindBooking name is : "+eventForRecordBooking.getEventName());
					if(eventForRecordBooking.isSeriesEvent()) {
						recordHelper
							.registerRecordListener(this, this);
						
						/*
						 * booking for record and waiting for receiving record started notification
						 */
						recordAndRemindHelper
							.bookForUpdateRecording(eventForRecordBooking, BookingTypes.BOOKING_TYPE_SCHEDULER_RECORD, false);
						recordAndRemindHelper
							.commitRecord();
						TestLog
						.info("dvbEvent is booked for SERIES_RECORD");
						stall(RecordAndRemindSuite.STALL_WAIT_TIME);
					} else {
						/*FAIL THE TEST CASE */
						status = false;
						TestLog
						.info("eventForRecordBooking is not series event");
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
				 * cancel xtvEvent
				 * */
				 XTVManager.getInstance()
				 	.cancelXTVEvent(xtvEvent.getEventLocator(), CancelOption.DELETE);
				 isCancelled = true;
				 TestLog
				 .info("recording event is going to be deleted");
	            stall(RecordAndRemindSuite.STALL_WAIT_TIME);
			 } catch (Exception e) {
				 RecordAndRemindSuite.printException(e);
			 }
		} else {
			TestLog
			.info("recording is not started");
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
        	recordHelper
        		.deRegisterRecordListener(this, this);
        	recordHelper
        		.deleteAllRecords();
		} catch (Exception e) {
			RecordAndRemindSuite.printException(e);
		} 
		tcp = null;
		recordHelper = null;
		recordAndRemindHelper = null;
		serviceListHelper = null;
		dvbServiceForRecordBooking = null;
		dvbEventList = null;
		eventForRecordBooking = null;
		xtvEvent = null;
		TestLog
		.debug(testCaseName + "  unInit() : end ");
	}

	public void recordNotification(EventLocator eventLocator, int type,
			int reason) {
		TestLog
		.debug("inside recordNotification and notificationType : "+type);
		int bookingType = BookingTypes.BOOKING_TYPE_UNKNOWN_MASK;
		if(type == RecordNotificationType.RECORD_STARTED) {
			if(!isRecordingStarted) {
				TestLog.info("recording  strated");
				try {
					bookingType = RecordAndRemindHelper
								.getBookingType(eventForRecordBooking, BookingTypes.BOOKING_TYPE_SCHEDULER_RECORD);
					if(bookingType == BookingTypes.BOOKING_TYPE_SCHEDULER_RECORD) {
						XTVEventList xtvEventList = recordAndRemindHelper
													.getXTVEventListForType(XTVFilterType.RECORD);
						if((xtvEventList != null)
								&& (xtvEventList.size() == RecordAndRemindSuite.ONE_VALUE_MASK)) {
							xtvEvent = (XTVEvent) xtvEventList
									.elementAt(RecordAndRemindSuite.ZERO_INDEX_MASK);
							if(xtvEvent.getName().equals(eventForRecordBooking.getEventName())) {
								isRecordingStarted = true;	
								TestLog
								.info("xtvEvent matched with booked eventForRecordBooking");
								stall(RecordAndRemindSuite.ZERO_WAIT_TIME);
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
					stall(RecordAndRemindSuite.ZERO_WAIT_TIME);
				} 	
			}
		}	
	}

	public void xtvEventNotification(EventLocator eventLocator, int type,
			int eventPropertyType) {
		TestLog
		.debug("inside xtvEventNotification() and notificationType : "+type);
		if(isCancelled) {
			if(type == XTVEventNotificationType.CANCELED) {
				TestLog
				.info("event is deleted successfully");
				try {
					XTVEventList xtvEventList = recordAndRemindHelper
												.getXTVEventListForType(XTVFilterType.RECORD);
					if((xtvEventList != null)
							&& (xtvEventList.size() == RecordAndRemindSuite.ZERO_VALUE_MASK)) {
						result = true;
						TestLog
						.info("xtvEventList size is zero, after deletion, so testcase passeds");
						stall(RecordAndRemindSuite.ZERO_WAIT_TIME);
					} else {
						TestLog
						.info("xtvEventList is greater than zero");
						stall(RecordAndRemindSuite.ZERO_WAIT_TIME);
					}
				} catch (Exception e) {
					RecordAndRemindSuite.printException(e);
					stall(RecordAndRemindSuite.ZERO_WAIT_TIME);
				} 
			}
		}
		TestLog
		.debug("leaving xtvEventNotification() ");
	}
}
