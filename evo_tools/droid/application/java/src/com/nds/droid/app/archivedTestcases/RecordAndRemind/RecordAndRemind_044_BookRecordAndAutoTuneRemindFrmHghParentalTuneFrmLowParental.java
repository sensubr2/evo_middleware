/******************************************************************************************************************
 *  Copyright (c) 2009  :  Cisco Video Technologies 
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************************************************
 *
 *  Project Name            :  EPG Engine DROID
 *  Task/Module Name   		:  RecordAndRemind
 *  File Name               :  RecordAndRemind_044_BookRecordAndAutoTuneRemindFrmHghParentalTuneFrmLowParental.java
 *  Author                  :  Asif Kamal
 *
 ******************************************************************************************************************/

package com.nds.droid.app.testcases.RecordAndRemind;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.app.helper.RecordHelper;
import com.nds.droid.app.helper.ReminderOperartion;
import com.nds.droid.app.helper.ServiceListHelper;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.Locator;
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
import com.nds.epg.system.SystemManager;
import com.nds.epg.system.VideoGuardControl;
import com.nds.epg.videoguard.CAMessage;
import com.nds.epg.videoguard.CANotificationType;
import com.nds.epg.videoguard.CAStatus;
import com.nds.epg.videoguard.CAStatusListener;
import com.nds.epg.videoguard.UserRestrictions;
import com.nds.epg.videoguard.VideoGuardManager;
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
 *Book future event for record and auto-tune-remind from high parental rating, then set low parental rating,
 *and tune the service event which is booked for auto-tune on event start time
 * 
 *Steps
 *::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::
 *book an future event for Auto-Tune-Remind
 *receive booked notification for remind booking
 *book same event for record
 *receive booked notification for record booking
 *wait to receive auto tune notification
 *receive tune notification and wait till event start time
 *tune the booked event on event start time
 *receive caStatusChange notification as Parental Rating Exceeded
 *verify the password, wait to receive stream started notification
 *pass the testcase if password is verified and tune operation is success
 *::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::: 
 */

public class RecordAndRemind_044_BookRecordAndAutoTuneRemindFrmHghParentalTuneFrmLowParental
		extends TestCase implements XTVEventListener, ReminderListener,
		StreamStateListener, CAStatusListener {

	private String testCaseName = "RecordAndRemind_044_BookRecordAndAutoTuneRemindFrmHghParentalTuneFrmLowParental";
	private TestCaseParam tcp = null;
	private RecordHelper recordHelper = null;
	private RecordAndRemindHelper recRemindHelper = null;
	private ServiceListHelper serviceListHelper = null;
	private EPGServiceList dvbEpgServiceList = null;
	private DVBService dvbServiceForRemindAndRecordBooking = null;
	private StreamManager streamManager = null;
	private DVBEventList dvbEventList = null;
	private DVBEvent eventForRemindAndRecordBooking = null;
	private VideoGuardControl videoGuardControl = null;
	private boolean bookedForRemind = false;
	private boolean bookedForRecord = false;
	private boolean autoTuneStatus = false;
	private boolean result = false;
	private int LOW_PARENTAL_MASK = 0;
	private boolean parentalExceedStatus = false;
	private byte defaultPassword[] = new byte[4];
	private boolean passwordVerify = false;
	private boolean overrideRestriction = false;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.debug(testCaseName + "  init() : Start ");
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
				TestLog.debug("dvbEpgServiceList size is : "
						+ dvbEpgServiceList.size());
				
				index = dvbEpgServiceList.findService(ParameterExtractor
						.getIntParamValue(tcp, "serviceChanneForHighParental"));
				TestLog.info("index value is : " + index);
				
				dvbServiceForRemindAndRecordBooking = (DVBService) dvbEpgServiceList
						.get(index);
				TestLog
				.info("dvbServiceForRemindBooking channel no and rating  : "
						+ dvbServiceForRemindAndRecordBooking
						.getServiceChannelNumber()
						+ "  "
						+ dvbServiceForRemindAndRecordBooking
						.getServiceRating());
				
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
					
					XTVManager.getInstance().registerXTVListener(
							XTVManager.XTV_NOTIFY_BOOKED_MASK, this);
					ReminderOperartion
						.registerReminderListener(this);
					ReminderOperartion
						.deleteAllReminders();
					
					/*
					 * booking for AUTO_TUNE_REMIND
					 * */
					recRemindHelper.bookForUpdateRemind(
							eventForRemindAndRecordBooking,
							BookingType.AUTO_TUNE_REMIND, false);
					recRemindHelper.commitRemind();
					TestLog
					.info("dvbEvent is booked for BOOKING_TYPE_AUTO_TUNE_REMIND");
					stall(RecordAndRemindSuite.STALL_WAIT_TIME);
				} else {
					/* FAIL THE TEST CASE */
					TestLog.info("dvbEventList is null or size less than one");
					status = false;
				}
			} else {
				/* FAIL THE TEST CASE */
				TestLog.info("dvbEpgServiceList is null or size less than one");
				status = false;
			}
		} catch (Exception e) {
			RecordAndRemindSuite.printException(e);
			status = false;
		} 
		TestLog.debug(testCaseName + "  init() : end ");
		return status;
	}

	public void execute() {
		TestLog.debug(testCaseName + "  execute() : start ");
		if (autoTuneStatus) {
			try {
				VideoGuardManager
					.getInstance().registerCAStatusListener(this);
				streamManager = StreamManager.getInstance();
				streamManager.registerListener(
						StreamListener.STREAM_STATE_LISTENER, this);
				TestLog.debug("registering the streamStateListener");
				
				videoGuardControl = SystemManager.getInstance()
						.getVideoGuardControl();
				TestLog.debug("videoGuardControl.getParentalRating = "
						+ videoGuardControl.getParentalRating());
				
				/*
				 * setting parental rating as LOW
				 * */
				if(videoGuardControl.getParentalRating() != LOW_PARENTAL_MASK) {
					videoGuardControl
						.setParentalRating(LOW_PARENTAL_MASK);
					SystemManager.getInstance().setVideoGuardControl(
							videoGuardControl);
				}

				/*
				 * tune to live dvbServiceForTuning
				 */
				if (videoGuardControl.getParentalRating() == LOW_PARENTAL_MASK) {
					TestLog.info("Parenatal rating set as LOW_PARENTAL_MASK");
					streamManager.tune(eventForRemindAndRecordBooking
							.getEventLocator());
					stall(RecordAndRemindSuite.STALL_WAIT_TIME);
				} else {
					TestLog
					.info("Parenatal rating not set as LOW_PARENTAL_MASK");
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
			XTVManager.getInstance().deRegisterXTVListener(
					XTVManager.XTV_NOTIFY_BOOKED_MASK, this);
			ReminderOperartion.deRegisterReminderListener(this);
			VideoGuardManager.getInstance().deRegisterCAStatusListener(this);
			ReminderOperartion.deleteAllReminders();
			recordHelper.deleteAllRecords();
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
		TestLog.debug(testCaseName + "  unInit() : end ");
	}

	public void xtvEventNotification(EventLocator eventLocator, int type,
			int eventPropertyType) {
		TestLog.debug("xtvEventNotification() starts");
		int bookingType = BookingTypes.BOOKING_TYPE_UNKNOWN_MASK;
		if (type == XTVEventNotificationType.BOOKED) {
			if (!bookedForRemind) {
				try {
					/*
					 * getting booking type BOOKING_TYPE_AUTO_TUNE_REMIND
					 * */
					bookingType = RecordAndRemindHelper.getBookingType(
							eventForRemindAndRecordBooking,
							BookingTypes.BOOKING_TYPE_AUTO_TUNE_REMIND);
					if (bookingType == BookingTypes.BOOKING_TYPE_AUTO_TUNE_REMIND) {
						TestLog
						.debug("Event booked for AUTO_TUNE_REMIND. ");
						bookedForRemind = true;
						
						/*
						 * booking for SCHEDULER_RECORD
						 * */
						recordHelper
							.deleteAllRecords();
						recRemindHelper.bookForUpdateRecording(
								eventForRemindAndRecordBooking,
								BookingType.SCHEDULER_RECORD,
								true);
						recRemindHelper.commitRecord();
						stall(RecordAndRemindSuite.STALL_WAIT_TIME);
					} else {
						TestLog.info("event not booked for AUTO_TUNE_REMIND");
						stall(RecordAndRemindSuite.ZERO_WAIT_TIME);
					}
				} catch (Exception e) {
					RecordAndRemindSuite.printException(e);
					stall(RecordAndRemindSuite.ZERO_WAIT_TIME);
				} 
			}

			if (!bookedForRecord) {
				if (bookedForRemind) {
					/*
					 * getting booking type BOOKING_TYPE_SCHEDULER_RECORD
					 * */
					bookingType = RecordAndRemindHelper.getBookingType(
							eventForRemindAndRecordBooking,
							BookingTypes.BOOKING_TYPE_SCHEDULER_RECORD);
					if (bookingType == BookingTypes.BOOKING_TYPE_SCHEDULER_RECORD) {
						TestLog
						.debug("Event booked for record. ");
						bookedForRecord = true;
						
						/*
						 *waiting for auto-tune-remind notification 
						 * */
						stall(recRemindHelper
								.getWaitTime(eventForRemindAndRecordBooking));
					} else {
						TestLog.info("event not booked for remind");
						stall(RecordAndRemindSuite.ZERO_WAIT_TIME);
					}
				} else {
					/* FAIL THE TEST CASE */
					TestLog.info("event is not booked for remind");
					stall(RecordAndRemindSuite.ZERO_WAIT_TIME);
				}
			}
		}
		TestLog.debug("xtvEventNotification() ends");
	}

	public void reminderNotification(EventLocator eventLocator,
			int notificationType) {
		TestLog
		.debug("inside reminderNotification and notificationType : "+notificationType);
		if(!autoTuneStatus){
		if ((notificationType == ReminderNotificationType.TUNE)
				&& bookedForRemind && bookedForRecord) {
			try {
				/*
				 * getting the xtvEventList for BOOKED
				 * */
				XTVEventList xtvEventList = recRemindHelper
						.getXTVEventListForType(XTVFilterType.BOOKED);
				if ((xtvEventList != null)
						&& (xtvEventList.size() == RecordAndRemindSuite.ONE_VALUE_MASK)) {
					XTVEvent xtvEvent = (XTVEvent) xtvEventList
							.elementAt(RecordAndRemindSuite.ZERO_INDEX_MASK);
					
					if (xtvEvent.getName().equals(
							eventForRemindAndRecordBooking.getEventName())) {
						autoTuneStatus = true;
						TestLog
						.info("xtvEvent matched with booked eventForRemindAndRecordBooking");
						
						/*
						 *waiting till event start time, then taking control to execute part 
						 * */
						stall(recRemindHelper
								.getWaitTime(eventForRemindAndRecordBooking));
					} else {
						TestLog.info("event not matching");
						stall(RecordAndRemindSuite.ZERO_WAIT_TIME);
					}
				} else {
					TestLog.info("xtvEventList is null or greater than one");
					stall(RecordAndRemindSuite.ZERO_WAIT_TIME);
				}
			} catch (Exception e) {
				RecordAndRemindSuite.printException(e);
				stall(RecordAndRemindSuite.ZERO_WAIT_TIME);
			} 
		}
	}
		TestLog.debug("Leaving reminderNotification ");
	}

	public void streamStateChanged(int streamType, int newState) {
		TestLog.debug(testCaseName + "  streamStateChanged() : start ");
		if ((streamType == StreamType.LIVE)
				&& (newState == StreamStateListener.STREAM_STARTED)) {
			TestLog.debug("streamStateChanged() : STREAM_STARTED ");
			try {
				Stream stream = streamManager.getStream();
				TestLog
				.debug("inside streamStateChanged : got current decoding stream");
				DVBEvent currentDecodingDvbEvent = (DVBEvent) stream
						.getCurrentDecoderEvent();
				
				/*
				 * verifying current decoding event with booked event
				 * */
				if (currentDecodingDvbEvent.getEventName().equals(
						eventForRemindAndRecordBooking.getEventName())) {
					TestLog
					.info("currentDecodingDvbEvent is matched with eventForRemindAndRecordBooking");
					result = true;
					stall(RecordAndRemindSuite.ZERO_WAIT_TIME);
				}
			} catch (Exception e) {
				RecordAndRemindSuite.printException(e);
				stall(RecordAndRemindSuite.ZERO_WAIT_TIME);
			}
		}
		TestLog.debug(testCaseName + "  streamStateChanged() : end ");
	}

	public void caStatusChange(CAStatus caStatus, int purchaseStatus,
			Locator locator, int notificationType) {
		TestLog.debug("[caStatusChange()]Got caStatusChange Callback"
				+ notificationType);
		if (!parentalExceedStatus) {
			if (notificationType == CANotificationType.CURRENT_EVENT) {
				TestLog.info("notificationType as current event");
				
				CAMessage caMsg = caStatus.getCAMessage();
				TestLog.debug("[caStatusChange()]caMsg.getNumber()"
						+ caMsg.getNumber());
				
				if (caMsg.getNumber() == CAMessage.PARENTAL_RATING_EXCEEDED) {
					TestLog
					.debug("[caStatusChange()]Got CA Status as PARENTAL_RATING_EXCEEDED");
					/* Get the default pin number from suite param */
					defaultPassword[0] = (byte) (48 + ParameterExtractor
							.getIntParamValue(tcp, "DEFAULT_PASSWORD"));
					defaultPassword[1] = (byte) (48 + ParameterExtractor
							.getIntParamValue(tcp, "DEFAULT_PASSWORD"));
					defaultPassword[2] = (byte) (48 + ParameterExtractor
							.getIntParamValue(tcp, "DEFAULT_PASSWORD"));
					defaultPassword[3] = (byte) (48 + ParameterExtractor
							.getIntParamValue(tcp, "DEFAULT_PASSWORD"));
					
					/*
					 * verifying password
					 * */
					passwordVerify = VideoGuardManager.getInstance()
							.verifyPassword(defaultPassword);
					TestLog.debug("password is verified" + passwordVerify);
					
					if (passwordVerify) {
						parentalExceedStatus = true;
						overrideRestriction = VideoGuardManager
								.getInstance()
								.overrideUserRestrictions(
										UserRestrictions.PARENTAL_SPENDING_LIMIT_MASK);
						if (overrideRestriction) {
							TestLog.debug("overrideRestriction is done");
							
							/*
							 * waiting for getting stream started notification
							 * */ 
							stall(RecordAndRemindSuite.STALL_WAIT_TIME);
						} else {
							TestLog.debug("overrideRestriction is failed");
							stall(RecordAndRemindSuite.ZERO_WAIT_TIME);
						}
					} else {
						TestLog.debug("password is not verified");
						stall(RecordAndRemindSuite.ZERO_WAIT_TIME);
					}
				} else {
					TestLog
					.debug("[caStatusChange()]No CA Status as PARENTAL_RATING_EXCEEDED");
					stall(RecordAndRemindSuite.ZERO_WAIT_TIME);
				}
			} else if (notificationType == CANotificationType.FUTURE_EVENT) {
				TestLog
				.debug("[caStatusChange()]Got CA Status Change Notification For Future Event");
			} 
		} 
	}
}
