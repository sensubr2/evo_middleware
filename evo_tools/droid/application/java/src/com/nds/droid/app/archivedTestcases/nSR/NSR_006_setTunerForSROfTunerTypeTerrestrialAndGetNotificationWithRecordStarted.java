/* ***************************************************************************
 *  Copyright (c) 2012  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 *  Project Name            :   MHC Droid
 *  Task/Module Name        :   com.nds.droid.app.testcases.nSR
 *  File Name               :   NSR_006_setTunerForSROfTunerTypeTerrestrialAndGetNotificationWithRecordStarted.java
 *  Author                  :   Ranjeet kumar
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.nSR;

import java.util.Vector;
import com.nds.droid.app.helper.RecordHelper;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.EPGTime;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.servicequery.EPGServiceList;
import com.nds.epg.si.MonitorSITableStatusListener;
import com.nds.epg.si.SIManager;
import com.nds.epg.si.event.DVBEventFilter;
import com.nds.epg.si.event.DVBEventList;
import com.nds.epg.si.event.Event;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.si.event.InvalidEventFilterException;
import com.nds.epg.si.service.DVBService;
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.si.service.ServiceNotFoundException;
import com.nds.epg.stream.StreamException;
import com.nds.epg.stream.StreamListener;
import com.nds.epg.stream.StreamManager;
import com.nds.epg.stream.StreamStateListener;
import com.nds.epg.stream.StreamType;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.BookingType;
import com.nds.epg.xtvsi.RecordListener;
import com.nds.epg.xtvsi.RecordNotificationType;
import com.nds.epg.xtvsi.XTVEventListener;
import com.nds.epg.xtvsi.rcm.ConflictException;

/* TestCase Description - 
 * [Step]-
 * 1. get Live Watch Terrestrial service notification
 * 2. get Record Started notification 
 */
public class NSR_006_setTunerForSROfTunerTypeTerrestrialAndGetNotificationWithRecordStarted
		extends TestCase implements RecordListener, XTVEventListener,
		StreamStateListener, MonitorSITableStatusListener {

	private RecordHelper recordHelper = null;
	private DVBService service = null;
	private Event event = null;
	private ServiceSelector serviceSelector = null;
	private StreamManager streamManager = null;
	private EPGServiceList epgServiceList = null;
	private int terrestrialChannelNo = 131;
	private boolean recordStatus;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog
				.info("NSR_006_setTunerForSROfTunerTypeTerrestrialAndGetNotificationWithRecordStarted : init() start");

		recordHelper = new RecordHelper();
		serviceSelector = new ServiceSelector();
		streamManager = StreamManager.getInstance();

		try {
			// registering stream state changed using registerListener() API
			streamManager.registerListener(
					StreamListener.STREAM_STATE_LISTENER, this);

			/*
			 * To register record notifications using registerRecordListener()
			 * API
			 */
			recordHelper.registerRecordListener(this, this);
		} catch (InvalidParameterException e) {
			TestLog.info("InvalidParameterException in registerListener() : "
					+ e.getMessageId());
		}

		// getting ServiceList from nSRSuite
		epgServiceList = nSRSuite.getEpgServiceList();

		/*
		 * it is used for printing all services and check service no 131 in
		 * list.
		 */
		for (int i = 0; i < epgServiceList.size(); i++) {
			service = (DVBService) epgServiceList.get(i);
			TestLog.info(" service channel No. = "
					+ service.getActualChannelNumber());
			if (service.getActualChannelNumber() == terrestrialChannelNo) {
				// To get service object of channel no = 131
				service = (DVBService) epgServiceList.get(i);
				break;
			}
		}

		return true;
	}

	public void execute() {

		TestLog
				.info("NSR_006_setTunerForSROfTunerTypeTerrestrialAndGetNotificationWithRecordStarted : execute() start");

		// To get PF for Services calling monitorSITableStatus() API
		SIManager.getInstance().monitorSITableStatus(
				SIManager.EIT_PF_TABLE_ID_MASK, this);

		// tune first service no = 131 using tuneToChannel() API
		try {
			if (service != null) {
				serviceSelector.tuneToChannel(service.getActualChannelNumber());
				stall(nSRSuite.WAIT_TIME_FOR_TUNE);
			}
		} catch (IllegalArgumentException e) {
			TestLog.info("IllegalArgumentException in tuneToChannel() "
					+ e.getMessage());
		} catch (ServiceNotFoundException e) {
			TestLog.info("ServiceNotFoundException in tuneToChannel() "
					+ e.getMessageId());
		} catch (InvalidLocatorException e) {
			TestLog.info("InvalidLocatorException in tuneToChannel() "
					+ e.getMessageId());
		} catch (StreamException e) {
			TestLog.info("StreamException in tuneToChannel() "
					+ e.getMessageId());
		}
	}

	// get stream notification
	public void streamStateChanged(int streamType, int newState) {
		TestLog
				.info("NSR_006_setTunerForSROfTunerTypeTerrestrialAndGetNotificationWithRecordStarted : streamStateChanged() streamType : "
						+ streamType + "newState : " + newState);
		if ((streamType == StreamType.LIVE)
				&& (newState == StreamStateListener.STREAM_STARTED)) {
			TestLog
					.info("NSR_006_setTunerForSROfTunerTypeTerrestrialAndGetNotificationWithRecordStarted : streamStateChanged() LIVE and STARTED ");

		}

	}

	// get SITable notification
	public void siTableAquired(int tableId, Vector obj) {
		TestLog
				.info("NSR_006_setTunerForSROfTunerTypeTerrestrialAndGetNotificationWithRecordStarted : siTableAquired() tableId : "
						+ tableId);

		if (tableId == MonitorSITableStatusListener.EIT_PF_TABLE_ID) {
			TestLog
					.info("NSR_006_setTunerForSROfTunerTypeTerrestrialAndGetNotificationWithRecordStarted : GOT EIT_PF");

			// clear SITable Status Monitor
			SIManager.getInstance().clearSITableStatusMonitor(EIT_PF_TABLE_ID,
					this);

			try {
				DVBEventFilter eventFilter = (DVBEventFilter) DVBEventFilter
						.getDVBEventFilter();
				eventFilter
						.setEventFilterStartTime(EPGTime.getUTCCurrentTime());
				eventFilter.setEventFilterDuration(6 * 60 * 60);
				DVBEventList eventList = (DVBEventList) service
						.getServiceEventList(eventFilter);
				TestLog
						.info("NSR_006_setTunerForSROfTunerTypeTerrestrialAndGetNotificationWithRecordStarted Size of Event List is = "
								+ eventList.size());

				if ((eventList != null) && (eventList.size() > 0)) {
					/*
					 * getting current event from eventList using
					 * getCurrentEvent() API
					 */
					event = recordHelper.getCurrentEvent(eventList);
				} else {
					TestLog.info("There is no event in eventList1 ..");
				}

				TestLog
						.info("NSR_006_setTunerForSROfTunerTypeTerrestrialAndGetNotificationWithRecordStarted Event name = "
								+ event.getEventName());

				// To do record event using addXTVBooking() API
				recordHelper.addXTVBooking(event, BookingType.SCHEDULER_RECORD);
				stall(nSRSuite.WAIT_TIME_FOR_RECORD);
			} catch (InvalidParameterException e) {
				TestLog.info("InvalidParameterException" + e.getMessage()
						+ e.getMessageId());
				recordStatus = false;

			} catch (InvalidServiceException e) {
				TestLog.info("InvalidServiceException" + e.getMessage()
						+ e.getMessageId());
				recordStatus = false;

			} catch (InvalidEventFilterException e) {
				TestLog.info("InvalidEventFilterException" + e.getMessage()
						+ e.getMessageId());
				recordStatus = false;

			} catch (BookingException e) {
				TestLog.info("BookingException" + e.getMessage()
						+ e.getMessageId());
				recordStatus = false;

			} catch (ConflictException e) {
				TestLog.info("ConflictException" + e.getMessage()
						+ e.getMessageId());
				recordStatus = false;

			}
		} else {
			TestLog.info("Failed to get EITPF");
		}

	}

	// get recording Notification
	public void recordNotification(EventLocator eventLocator, int type,
			int reason) {
		TestLog
				.info("NSR_006_setTunerForSROfTunerTypeTerrestrialAndGetNotificationWithRecordStarted : recordNotification() EventLocator is "
						+ eventLocator
						+ ",type is "
						+ type
						+ ",reason is "
						+ reason);

		if (type == RecordNotificationType.RECORD_STARTED) {
			TestLog
					.info("NSR_006_setTunerForSROfTunerTypeTerrestrialAndGetNotificationWithRecordStarted : recordNotification() RECORD HAS STARTED");

			recordStatus = true;
			stall(nSRSuite.WAIT_CLEAR_TIME);
		} else {
			TestLog
					.info("NSR_006_setTunerForSROfTunerTypeTerrestrialAndGetNotificationWithRecordStarted : recordNotification() RECORD_STARTED has Failed");

			recordStatus = false;
		}
	}

	public void xtvEventNotification(EventLocator eventLocator, int type,
			int eventPropertyType) {

		/*
		 * When i call registerRecordListener() to registeration record then it
		 * takes XTVEventListener instance as a parameter and this
		 * XTVEventListener interface has unimplemented xtvEventNotification()
		 * api. But i am not using this api in this scenario. So i am overriding
		 * this api only.
		 */

	}

	public void unInit() {
		TestLog
				.info("NSR_006_setTunerForSROfTunerTypeTerrestrialAndGetNotificationWithRecordStarted : unInit() start");

		try {
			// stop all start recording using deleteAllRecords() API
			recordHelper.deleteAllRecords();
			stall(nSRSuite.WAIT_TIME_FOR_DELETE_ALL_EXITING_RECORD);
		} catch (InvalidParameterException e) {
			TestLog
					.info("InvalidParameterException in registerRecordListener() : "
							+ e.getMessageId());
		} catch (BookingException e) {
			TestLog.info("BookingException in deleteAllRecords() : "
					+ e.getMessageId());
		}

		try {
			// deregister stream state changed using deRegisterListener() API
			streamManager.deRegisterListener(
					StreamListener.STREAM_STATE_LISTENER, this);
		} catch (InvalidParameterException e) {
			TestLog.info("InvalidParameterException in registerListener() : "
					+ e.getMessageId());
		}

		try {
			// deregister recording using deRegisterRecordListener() API
			recordHelper.deRegisterRecordListener(this, this);
		} catch (InvalidParameterException e) {
			TestLog.info("InvalidParameterException in registerListener() : "
					+ e.getMessageId());
		}

		if (recordStatus) {
			TestLog
					.info("NSR_006_setTunerForSROfTunerTypeTerrestrialAndGetNotificationWithRecordStarted : unInit() it satisfies all requirement");

			setResult(PASS);
		} else {
			TestLog
					.info("NSR_006_setTunerForSROfTunerTypeTerrestrialAndGetNotificationWithRecordStarted : unInit() it does not satisfie all requirement");

			setResult(FAIL);
		}

		recordHelper = null;
		service = null;
		event = null;
		streamManager = null;
	}

}
