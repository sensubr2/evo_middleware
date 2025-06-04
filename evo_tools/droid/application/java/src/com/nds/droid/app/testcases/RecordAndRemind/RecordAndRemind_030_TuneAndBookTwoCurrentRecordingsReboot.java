/********************************************************************************************
 *  Copyright (c) 2009  :  Cisco Video Technologies 
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ********************************************************************************************
 *
 *  Project Name            :  Engine DROID
 *  Task/Module Name   		:  RecordAndRemind
 *  File Name               :  RecordAndRemind_030_TuneAndBookTwoCurrentRecordingsReboot.java
 *  Author                  :  Asif Kamal
 *
 ********************************************************************************************/

package com.nds.droid.app.testcases.RecordAndRemind;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.app.helper.RecordHelper;
import com.nds.droid.app.helper.ServiceListHelper;
import com.nds.droid.app.helper.TimerListener;
import com.nds.droid.app.helper.TimerManager;
import com.nds.droid.framework.testapp.TestCaseEx;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.servicequery.EPGServiceList;
import com.nds.epg.si.event.DVBEvent;
import com.nds.epg.si.event.DVBEventList;
import com.nds.epg.si.service.DVBService;
import com.nds.epg.stream.StreamListener;
import com.nds.epg.stream.StreamManager;
import com.nds.epg.stream.StreamStateListener;
import com.nds.epg.stream.StreamType;
import com.nds.epg.xtvsi.BookingType;
import com.nds.epg.xtvsi.BookingTypes;
import com.nds.epg.xtvsi.XTVEventList;
import com.nds.epg.xtvsi.XTVFilterType;

/*
 *Tune to service A and book current event of same service for recording,
 *book current event of service B for recording and after that reboot STB, then check the booked list after reboot 
 * 
 *Steps
 *::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::
 *tune to any service
 *receive stream started notification
 *book current event of the tuned service for recording
 *book current event of any other service for recording
 *verify the booked list for record type
 *reboot the STB 
 *pass the testcase if booked list for record type is equal to before reboot
 *::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::: 
 */

public class RecordAndRemind_030_TuneAndBookTwoCurrentRecordingsReboot extends
		TestCaseEx implements StreamStateListener, TimerListener {

	private String testCaseName = "RecordAndRemind_030_TuneAndBookTwoCurrentRecordingsReboot";
	private TestCaseParam tcp = null;
	private RecordHelper recordHelper = null;
	private RecordAndRemindHelper recRemindHelper = null;
	private ServiceListHelper serviceListHelper = null;
	private EPGServiceList dvbEpgServiceList = null;
	private DVBService dvbServiceForTuningAndRecordBooking = null;
	private DVBService dvbServiceForOnlyRecordBooking = null;
	private StreamManager streamManager = null;
	private DVBEventList dvbEventListForTunedService = null;
	private DVBEventList dvbEventListForOnlyRecordServie = null;
	private DVBEvent recordEventForTunedService = null;
	private DVBEvent recordEventForNonTunedService = null;
	private boolean result = false;
	private boolean streamStarted = false;
	private boolean bookedForRecordForTunedServiceEvent = false;
	private int bookingType = BookingTypes.BOOKING_TYPE_UNKNOWN_MASK;
	private int index = 0;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.debug(testCaseName + "  init() : Start ");
		tcp = param;
		boolean status = true;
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
				index = dvbEpgServiceList.findService(ParameterExtractor
						.getIntParamValue(tcp,
								"dvbServiceForTuningAndRecordBooking"));
				TestLog.info("index value is : " + index);
				dvbServiceForTuningAndRecordBooking = (DVBService) dvbEpgServiceList
						.get(index);
				TestLog.info("dvbServiceForRemindBooking channel no  : "
						+ dvbServiceForTuningAndRecordBooking
								.getServiceChannelNumber());
				streamManager = StreamManager.getInstance();
				streamManager.registerListener(
						StreamListener.STREAM_STATE_LISTENER, this);
				TestLog.debug("registering the streamStateListener");

				/*
				 * tune to live dvbServiceForTuningAndRecordBooking
				 */
				streamManager.tune(dvbServiceForTuningAndRecordBooking
						.getServiceLocator(), true);
				stall(RecordAndRemindSuite.STALL_WAIT_TIME);
			} else {
				/* FAIL THE TEST CASE */
				status = false;
				TestLog.debug("dvbService lit is empty. Testcase failed");
			}
		} catch (Exception e) {
			status = false;
			RecordAndRemindSuite.printException(e);
		} 
		TestLog.debug(testCaseName + "  init() : end ");
		return status;
	}

	public void execute() {
		TestLog.debug(testCaseName + "  execute() : start ");
		if (streamStarted) {
			try {
				dvbEventListForTunedService = recRemindHelper
						.getEventList(dvbServiceForTuningAndRecordBooking);
				if ((dvbEventListForTunedService != null)
						&& (dvbEventListForTunedService.size() > RecordAndRemindSuite.ONE_VALUE_MASK)) {
					TestLog.debug("Event list size is  : "
							+ dvbEventListForTunedService.size());
					recordEventForTunedService = (DVBEvent) recordHelper
							.getCurrentEvent(dvbEventListForTunedService);
					TestLog.info("eventForRemindBooking name is : "
							+ recordEventForTunedService.getEventName());
					recordHelper
						.deleteAllRecords();
					
					/*
					 * booking for record
					 * */
					recRemindHelper.bookForUpdateRecording(
							recordEventForTunedService,
							BookingType.SCHEDULER_RECORD, false);
					recRemindHelper
						.commitRecord();
					TestLog
					.info("eventForRecordBooking is going to be booked for SCHEDULER_RECORD");

					/*
					 * getting booking type for BOOKING_TYPE_SCHEDULER_RECORD
					 * */
					bookingType = RecordAndRemindHelper.getBookingType(
							recordEventForTunedService,
							BookingTypes.BOOKING_TYPE_SCHEDULER_RECORD);
					if (bookingType == BookingTypes.BOOKING_TYPE_SCHEDULER_RECORD) {
						TestLog.debug("Event booked for record. ");
						bookedForRecordForTunedServiceEvent = true;
						bookingType = BookingTypes.BOOKING_TYPE_UNKNOWN_MASK;
					} else {
						TestLog.info("event not booked for record");
					}

					if (bookedForRecordForTunedServiceEvent) {
						/*
						 * getting index of second service for record
						 * */
						index = dvbEpgServiceList
								.findService(ParameterExtractor
										.getIntParamValue(tcp,
												"dvbServiceForOnlyRecordBooking"));
						TestLog.info("index value is : " + index);
						dvbServiceForOnlyRecordBooking = (DVBService) dvbEpgServiceList
								.get(index);
						TestLog
						.info("dvbServiceForRemindBooking channel no  : "
										+ dvbServiceForOnlyRecordBooking
												.getServiceChannelNumber());
						
						/*
						 * getting event list for second service
						 * */
						dvbEventListForOnlyRecordServie = recRemindHelper
								.getEventList(dvbServiceForOnlyRecordBooking);
						if ((dvbEventListForOnlyRecordServie != null)
								&& (dvbEventListForOnlyRecordServie.size() > RecordAndRemindSuite.ONE_VALUE_MASK)) {
							TestLog.debug("Event list size is  : "
									+ dvbEventListForOnlyRecordServie.size());
							
							/*
							 * getting second event for booking
							 * */
							recordEventForNonTunedService = (DVBEvent) recordHelper
									.getCurrentEvent(dvbEventListForOnlyRecordServie);
							TestLog.info("eventForRemindBooking name is : "
									+ recordEventForNonTunedService
											.getEventName());
							/*
							 * booking second event for record 
							 * */
							recRemindHelper.bookForUpdateRecording(
									recordEventForNonTunedService,
									BookingType.SCHEDULER_RECORD,
									false);
							recRemindHelper
								.commitRecord();

							/*
							 * getting booking type for second event for BOOKING_TYPE_SCHEDULER_RECORD
							 * */
							bookingType = BookingTypes.BOOKING_TYPE_UNKNOWN_MASK;
							bookingType = RecordAndRemindHelper.getBookingType(
									recordEventForNonTunedService,
									BookingTypes.BOOKING_TYPE_SCHEDULER_RECORD);
							if (bookingType == BookingTypes.BOOKING_TYPE_SCHEDULER_RECORD) {
								TestLog
								.debug("Event booked for record");
								
								/*
								 *getting xtvEventList for record
								 * */
								XTVEventList xtvEventList = recRemindHelper
														.getXTVEventListForType(XTVFilterType.RECORD);
								TestLog
								.info("xtvEventList size is before reboot : "+xtvEventList.size());
								if (xtvEventList.size() == RecordAndRemindSuite.TWO_VALUE_MASK) {
									TestLog
									.debug("xtvEventList is two before reboot, as booked two events");
									
									/*
									 * waiting for 6 sec for proper booking, before starting reboot process
									 * */
									TimerManager timerManager = TimerManager.getInstace();
									timerManager
										.registerTimerListener(this);
									stall(10 * 1000);
									timerManager
										.setWaitTime(6 * 1000);
								} else {
									TestLog
									.debug("xtvEventList is not two, as booked two events in executeeeeeeee");
								}
							} else {
								/* FAIL THE TEST CASE */
								TestLog
								.info("event not booked for record for second service");
							}
						} else {
							/* FAIL THE TEST CASE */
							TestLog
							.info("dvbEventListForOnlyRecordServie is null less than one");
						}
					} else {
						/* FAIL THE TEST CASE */
						TestLog
						.info("bookedForRecordForTunedServiceEvent is not booked");
					}
				} else {
					/* FAIL THE TEST CASE */
					TestLog
					.info("dvbEventList is null or size less than one");
				}
			} catch (Exception e) {
				RecordAndRemindSuite.printException(e);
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
		tcp = null;
		recordHelper = null;
		recRemindHelper = null;
		serviceListHelper = null;
		dvbServiceForTuningAndRecordBooking = null;
		dvbServiceForOnlyRecordBooking = null;
		dvbEventListForTunedService = null;
		dvbEventListForOnlyRecordServie = null;
		recordEventForTunedService = null;
		recordEventForNonTunedService = null;
		TestLog.debug(testCaseName + "  unInit() : end ");
	}

	public void resume(String sequenceId, TestCaseParam param) {
		TestLog.info(testCaseName + "  resume() : end ");
		tcp = param;
		try {
			recRemindHelper = new RecordAndRemindHelper();
			recordHelper = new RecordHelper();
				
			/*
			 * get xtvEventList to check booked list, as booked two
			 * events for record
			 */
			XTVEventList xtvEventList = recRemindHelper
									.getXTVEventListForType(XTVFilterType.RECORD);
			if (xtvEventList.size() == RecordAndRemindSuite.TWO_VALUE_MASK) {
				TestLog
				.info("xtvEventList size is after reboot : "+xtvEventList.size());
				result = true;
				TestLog
				.debug("xtvEventList is two, as booked two events");
			} else {
				TestLog
				.debug("xtvEventList is not two, as booked two events");
			}
			
		} catch (Exception e) {
			RecordAndRemindSuite.printException(e);
		} 
		TestLog.debug(testCaseName + "  resume() : end ");
	}

	public void streamStateChanged(int streamType, int newState) {
		TestLog.debug(testCaseName + "  streamStateChanged() : start ");
		if ((streamType == StreamType.LIVE)
				&& (newState == StreamStateListener.STREAM_STARTED)) {
			streamStarted = true;
			TestLog.debug(testCaseName
					+ "  streamStateChanged() : STREAM_STARTED ");
			stall(RecordAndRemindSuite.ZERO_WAIT_TIME);
		}
		TestLog.debug(testCaseName + "  streamStateChanged() : end ");
	}

	public void waitTimeComplete() {
		TestLog.info("inside waitTimeComplete()");
		
		/*
		 * setting STB to reboot
		 * */
		setReboot();
		TestLog.info("leaving waitTimeComplete()");
	}
}
