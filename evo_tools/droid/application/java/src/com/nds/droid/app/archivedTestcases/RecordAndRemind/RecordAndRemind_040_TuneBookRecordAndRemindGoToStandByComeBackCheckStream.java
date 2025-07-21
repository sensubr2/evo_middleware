/***********************************************************************************************************
 *  Copyright (c) 2009  :  Cisco Video Technologies 
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ************************************************************************************************************
 *
 *  Project Name            :  EPG Engine DROID
 *  Task/Module Name   		:  RecordAndRemind
 *  File Name               :  RecordAndRemind_040_TuneBookRecordAndRemindGoToStandByComeBackCheckStream.java
 *  Author                  :  Asif Kamal
 *
 ************************************************************************************************************/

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
import com.nds.epg.stream.Stream;
import com.nds.epg.stream.StreamListener;
import com.nds.epg.stream.StreamManager;
import com.nds.epg.stream.StreamStateListener;
import com.nds.epg.stream.StreamType;
import com.nds.epg.system.SystemManager;
import com.nds.epg.xtvsi.BookingType;
import com.nds.epg.xtvsi.BookingTypes;
import com.nds.epg.xtvsi.XTVEvent;
import com.nds.epg.xtvsi.XTVEventList;
import com.nds.epg.xtvsi.XTVFilterType;

/*
 *Tune any service and book an future event for both strategies, then go to standby and check bookings,
 *then come back from standby and check current stream
 * 
 *Steps
 *::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::
 *tune to any service
 *receive stream started notification
 *book any other service event for record and remind
 *set STB in standby mode
 *in standby mode check both bookings
 *set STB in normal mode 
 *in normal mode check current stream
 *pass the testcase if current stream is same which was tuned last
 *::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::: 
 */

public class RecordAndRemind_040_TuneBookRecordAndRemindGoToStandByComeBackCheckStream
		extends TestCase implements StreamStateListener {

	private String testCaseName = "RecordAndRemind_040_TuneBookRecordAndRemindGoToStandByComeBackCheckStream";
	private TestCaseParam tcp = null;
	private RecordHelper recordHelper = null;
	private RecordAndRemindHelper recRemindHelper = null;
	private ServiceListHelper serviceListHelper = null;
	private EPGServiceList dvbEpgServiceList = null;
	private DVBService dvbServiceForTuning = null;
	private DVBService dvbServiceForRecordAndRemindBooking = null;
	private StreamManager streamManager = null;
	private DVBEventList dvbEventList = null;
	private DVBEvent eventForRecordAndRemindBooking = null;
	private boolean result;
	private boolean streamStarted = false;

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
				
				dvbServiceForTuning = (DVBService) dvbEpgServiceList
						.get(RecordAndRemindSuite.ZERO_INDEX_MASK);
				TestLog.debug("dvbServiceForTuning channel number : "
						+ dvbServiceForTuning.getServiceChannelNumber());
				
				streamManager = StreamManager.getInstance();
				streamManager.registerListener(
						StreamListener.STREAM_STATE_LISTENER, this);
				TestLog.debug("registering the streamStateListener");

				/*
				 * tune to live dvbServiceForTuning
				 */
				streamManager.tune(dvbServiceForTuning.getServiceLocator(),
						true);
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
		TestLog.debug(testCaseName + "  execute() : end ");
		int index = 0;
		int bookingType = BookingTypes.BOOKING_TYPE_UNKNOWN_MASK;
		boolean bookedForRecord = false;
		boolean bookedForRemind = false;
		boolean bookedStatus = false;
		XTVEventList xtvEventList = null;
		XTVEventList xtvEventListForRemind = null;
		XTVEventList xtvEventListForRecord = null;
		XTVEvent xtvEvent = null;
		if (streamStarted) {
			try {
				index = dvbEpgServiceList.findService(ParameterExtractor
						.getIntParamValue(tcp,
								"serviceChannelForRecordAndRemindBooking"));
				TestLog.info("index value is : " + index);
				
				dvbServiceForRecordAndRemindBooking = (DVBService) dvbEpgServiceList
						.get(index);
				TestLog
				.info("dvbServiceForRecordAndRemindBooking channel no  : "
						+ dvbServiceForRecordAndRemindBooking
						.getServiceChannelNumber());
				
				dvbEventList = recRemindHelper
						.getEventList(dvbServiceForRecordAndRemindBooking);
				if ((dvbEventList != null)
						&& (dvbEventList.size() > RecordAndRemindSuite.ONE_VALUE_MASK)) {
					TestLog.debug("Event list size is  : "
							+ dvbEventList.size());
					
					eventForRecordAndRemindBooking = (DVBEvent) ReminderOperartion
							.getFutureEventForBooking(dvbEventList);
					TestLog.info("eventForRemindBooking name is : "
							+ eventForRecordAndRemindBooking.getEventName());
					
					recordHelper
						.deleteAllRecords();
					
					/*
					 * booking for SCHEDULER_RECORD
					 * */
					recRemindHelper.bookForUpdateRecording(
							eventForRecordAndRemindBooking,
							BookingType.SCHEDULER_RECORD, false);
					recRemindHelper
						.commitRecord();
					
					/*
					 * getting booking type BOOKING_TYPE_SCHEDULER_RECORD
					 * */
					bookingType = RecordAndRemindHelper.getBookingType(
							eventForRecordAndRemindBooking,
							BookingTypes.BOOKING_TYPE_SCHEDULER_RECORD);
					if (bookingType == BookingTypes.BOOKING_TYPE_SCHEDULER_RECORD) {
						TestLog.info("dvbEvent is booked for SCHEDULER_RECORD");
						bookedForRecord = true;
					} else {
						TestLog
								.info("dvbEvent is not booked for SCHEDULER_RECORD");
					}
				} else {
					/* FAIL THE TEST CASE */
					TestLog.info("dvbEventList is null or size less than one");
				}
				if (bookedForRecord) {
					ReminderOperartion
						.deleteAllReminders();
					
					/*
					 * booking for REMIND
					 * */
					recRemindHelper.bookForUpdateRemind(
							eventForRecordAndRemindBooking,
							BookingType.REMIND, true);
					recRemindHelper
						.commitRemind();
					
					/*
					 * getting booking type BOOKING_TYPE_REMIND
					 * */
					bookingType = RecordAndRemindHelper.getBookingType(
							eventForRecordAndRemindBooking,
							BookingTypes.BOOKING_TYPE_REMIND);
					if (bookingType == BookingTypes.BOOKING_TYPE_REMIND) {
						TestLog.info("dvbEvent is booked for REMIND");
						bookedForRemind = true;
					} else {
						TestLog.info("dvbEvent is not booked for REMIND");
					}
				}

				if (bookedForRecord && bookedForRemind) {
					/*
					 * setting STB to the standby mode
					 */
					SystemManager.getInstance().setSTBOperatingMode(
							SystemManager.OPERATING_MODE_STANDBY);
					if (SystemManager.getInstance().getSTBOperatingMode() == SystemManager.OPERATING_MODE_STANDBY) {
						TestLog.debug("now STB in OPERATING_MODE_STANDBY mode");
						
						/*
						 * getting xtvEventList for RECORD
						 * */
						xtvEventListForRecord = recRemindHelper
								.getXTVEventListForType(XTVFilterType.RECORD);
						TestLog
						.info("xtvEventListForRecord size is after booking both strategy"
										+ xtvEventListForRecord.size());
						
						/*
						 * getting xtvEventList for REMIND
						 * */
						xtvEventListForRemind = recRemindHelper
								.getXTVEventListForType(XTVFilterType.REMIND);
						TestLog
						.info("xtvEventListForRemind size is after booking both strategy"
								+ xtvEventListForRemind.size());
						
						/*
						 * getting xtvEventList for BOOKED
						 * */
						xtvEventList = recRemindHelper
								.getXTVEventListForType(XTVFilterType.BOOKED);
						if ((xtvEventList != null)
								&& (xtvEventList.size() == RecordAndRemindSuite.ONE_VALUE_MASK)
								&& (xtvEventListForRecord.size() == RecordAndRemindSuite.ONE_VALUE_MASK)
								&& (xtvEventListForRemind.size() == RecordAndRemindSuite.ONE_VALUE_MASK)) {
							
							xtvEvent = (XTVEvent) xtvEventList
									.elementAt(RecordAndRemindSuite.ZERO_INDEX_MASK);
							if (xtvEvent.getName().equals(
									eventForRecordAndRemindBooking
											.getEventName())) {
								bookedStatus = true;
								TestLog
								.info("xtvEvent matched with eventForRecordAndRemindBooking");
							} else {
								TestLog
								.info("event not matching");
							}
						} else {
							TestLog
							.info("xtvEventList is null or greater than one");
						}
					} else {
						TestLog
						.info("STB not set in OPERATING_MODE_STANDBY mode");
					}
				}

				if (bookedStatus) {
					SystemManager.getInstance().setSTBOperatingMode(
							SystemManager.OPERATING_MODE_NORMAL);
					if (SystemManager.getInstance().getSTBOperatingMode() == SystemManager.OPERATING_MODE_NORMAL) {
						TestLog.debug("now STB in OPERATING_MODE_NORMAL mode");
						
						/*
						 *getting the current decoding stream 
						 * */
						Stream stream = streamManager.getStream();
						DVBService tunedService = (DVBService) stream
								.getService();
						TestLog.debug(" current stream service channel no. : "
								+ tunedService.getServiceChannelNumber());

						if (tunedService.getServiceChannelNumber() == dvbServiceForTuning
								.getServiceChannelNumber()) {
							TestLog
							.debug("inside execute in normal mode, tuned service is same which was tuned last");
							
							/*
							 * stopping the current stream
							 */
							stream.stop();
							result = true;
						} else {
							/* FAIL THE TEST CASE */
							TestLog
							.info("tunedService not matched with normal service, so testcsae failed");
						}
					} else {
						/* FAIL THE TEST CASE */
						TestLog
						.info("stb not in OPERATING_MODE_NORMAL");
					}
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
		if (dvbEpgServiceList != null) {
			dvbEpgServiceList.destroy();
			dvbEpgServiceList = null;
		}
		try {
			streamManager.deRegisterListener(
					StreamListener.STREAM_STATE_LISTENER, this);
			ReminderOperartion
				.deleteAllReminders();
			recordHelper
				.deleteAllRecords();
		} catch (Exception e) {
			RecordAndRemindSuite.printException(e);
		} 
		TestLog.debug(testCaseName + "  unInit() : end ");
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
}
