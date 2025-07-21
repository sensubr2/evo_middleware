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
 *  File Name               :   NSR_002_getNotificationOneForLiveAndTwoForRecord.java
 *  Author                  :   Ranjeet kumar
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.nSR;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.app.helper.RecordHelper;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.EPGTime;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.servicequery.EPGServiceList;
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
 * [Steps]-
 * 1. Use Two Tuners for Satellite
 * 2. get one Live Watch notification 
 * 3. get one for Record notification 
 */
public class NSR_002_getNotificationOneForLiveAndOneForRecord extends TestCase
		implements RecordListener, XTVEventListener, StreamStateListener {

	private RecordHelper recordHelper = null;
	private EPGServiceList serList = null;
	private int indexOfService = 0;
	private DVBService service = null;
	private StreamManager streamManager = null;
	private ServiceSelector serviceSelector = null;
	private Event event = null;
	private DVBEventList eventList = null;
	private DVBEventFilter eventFilter = null;
	private TestCaseParam tcp;
	private boolean recordStatus;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog
				.info("NSR_002_getNotificationOneForLiveAndOneForRecord : init() start");

		tcp = param;
		recordHelper = new RecordHelper();
		streamManager = StreamManager.getInstance();
		serviceSelector = new ServiceSelector();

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

		try {
			// getting ServiceList from nSRSuite
			serList = nSRSuite.getEpgServiceList();
			indexOfService = serList.findService(ParameterExtractor
					.getIntParamValue(tcp, "Service1"));
			service = (DVBService) serList.get(indexOfService);

			TestLog
					.info(" NSR_002_getNotificationOneForLiveAndOneForRecord init() Service name = "
							+ service.getServiceName());
		} catch (IllegalArgumentException e) {
			TestLog.info("IllegalArgumentException");
		} catch (InvalidServiceException e) {
			TestLog.info("InvalidServiceException in getServiceName() "
					+ e.getMessageId());
		}

		return true;
	}

	public void execute() {
		TestLog
				.info("NSR_002_getNotificationOneForLiveAndOneForRecord : execute() start");

		try {
			// getting DVBEventFilter object using getDVBEventFilter() API
			eventFilter = (DVBEventFilter) DVBEventFilter.getDVBEventFilter();

			/*
			 * setting start time in DVBEventFilter object using
			 * setEventFilterStartTime() API
			 */
			eventFilter.setEventFilterStartTime(EPGTime.getUTCCurrentTime());

			// getting eventList using getServiceEventList() API from service
			eventList = (DVBEventList) service.getServiceEventList(eventFilter);

			TestLog
					.info(" NSR_002_getNotificationOneForLiveAndOneForRecord : execute() Size of Event List is = "
							+ eventList.size());
			if ((eventList != null) && (eventList.size() > 0)) {
				/*
				 * getting current event from eventList using getCurrentEvent()
				 * API
				 */
				event = recordHelper.getCurrentEvent(eventList);
			}

			TestLog
					.info("NSR_002_getNotificationOneForLiveAndOneForRecord : execute() Event name = "
							+ event.getEventName());
		} catch (InvalidParameterException e) {
			TestLog.info("InvalidParameterException in getServiceName() "
					+ e.getMessageId());
		} catch (InvalidServiceException e) {
			TestLog.info("InvalidServiceException in getServiceName() "
					+ e.getMessageId());
		} catch (InvalidEventFilterException e) {
			TestLog.info("InvalidEventFilterException in getServiceName() "
					+ e.getMessageId());
		}

		// tune first service no = 101 using tuneToChannel() API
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
				.info("NSR_002_getNotificationOneForLiveAndOneForRecord : streamStateChanged() streamType is "
						+ streamType + " and newState is " + newState);

		if ((streamType == StreamType.LIVE)
				&& (newState == StreamStateListener.STREAM_STARTED)) {
			TestLog
					.info("NSR_002_getNotificationOneForLiveAndOneForRecord : streamStateChanged() inside STREAM_STARTED and LIVE");

			try {
				// To do record first Service event using addXTVBooking() API
				recordHelper.addXTVBooking(event, BookingType.SCHEDULER_RECORD);
				stall(nSRSuite.WAIT_TIME_FOR_RECORD);
			} catch (InvalidParameterException e) {
				TestLog.info("InvalidParameterException in addXTVBooking() : "
						+ e.getMessageId());
			} catch (BookingException e) {
				TestLog.info("BookingException in addXTVBooking() : "
						+ e.getMessageId());
			} catch (ConflictException e) {
				TestLog.info("ConflictException in addXTVBooking() : "
						+ e.getMessageId());
			}
		} else if (streamType == StreamType.LIVE
				&& newState == StreamStateListener.STREAM_START_FAILED) {
			recordStatus = false;
			stall(nSRSuite.WAIT_CLEAR_TIME);
		} else {
			recordStatus = false;
			stall(nSRSuite.WAIT_CLEAR_TIME);
		}
	}

	// get recording Notification
	public void recordNotification(EventLocator eventLocator, int type,
			int reason) {
		TestLog
				.info("NSR_002_getNotificationOneForLiveAndOneForRecord : recordNotification EventLocator is "
						+ eventLocator);
		TestLog
				.info("NSR_002_getNotificationOneForLiveAndOneForRecord : recordNotification type is "
						+ type);
		TestLog
				.info("NSR_002_getNotificationOneForLiveAndOneForRecord : recordNotification reason is "
						+ reason);
		if (type == RecordNotificationType.RECORD_STARTED) {
			TestLog
					.info("NSR_002_getNotificationOneForLiveAndOneForRecord : recordNotification Record has Started ");
			recordStatus = true;
			stall(nSRSuite.WAIT_CLEAR_TIME);
		} else {
			TestLog
					.info("NSR_002_getNotificationOneForLiveAndOneForRecord : recordNotification Record has not Started ");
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
				.info("NSR_002_getNotificationOneForLiveAndOneForRecord : unInit() start");

		try {
			// deregistering stream state changed using deRegisterListener() API
			streamManager.deRegisterListener(
					StreamListener.STREAM_STATE_LISTENER, this);
		} catch (InvalidParameterException e) {
			TestLog.info("InvalidParameterException in deRegisterListener() : "
					+ e.getMessageId());
		}

		try {
			// deregister recording using deRegisterRecordListener() API
			recordHelper.deRegisterRecordListener(this, this);
		} catch (InvalidParameterException e) {
			TestLog
					.info("InvalidParameterException in deRegisterRecordListener() : "
							+ e.getMessageId());
		}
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

		if (recordStatus) {
			TestLog
					.info("NSR_002_getNotificationOneForLiveAndOneForRecord : unInit() it satisfies all requirement");
			setResult(PASS);
		} else {
			TestLog
					.info("NSR_002_getNotificationOneForLiveAndOneForRecord : unInit() it does not satisfie all requirement");
			setResult(FAIL);
		}

		streamManager = null;
		recordHelper = null;
		serList = null;
		service = null;
		serviceSelector = null;
		event = null;
		eventList = null;
		eventFilter = null;

	}

}
