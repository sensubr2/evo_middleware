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
 *  File Name               :   NSR_007_CheckRecordStartNotificationForThreeTunersInSR.java
 *  Author                  :   Ranjeet kumar
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.nSR;

import java.util.Vector;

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
 * [Steps]-
 * 1. get Live Watch notification
 * 2. get First Satellite Service current event notification
 * 3. get Second Satellite Service current event notification
 * 4. get Third Terrestrial Service current event notification
 */
public class NSR_007_CheckRecordStartNotificationForThreeTunersInSR extends
		TestCase implements RecordListener, XTVEventListener,
		StreamStateListener, MonitorSITableStatusListener {

	private RecordHelper recordHelper = null;
	private EPGServiceList serList = null;
	private DVBService service1 = null, service2 = null, service3 = null;
	private Event event1 = null, event2 = null, event3 = null;
	private DVBEventList eventList1 = null, eventList2 = null,
			eventList3 = null;
	private int indexOfService = 0;
	private TestCaseParam tcp = null;
	private ServiceSelector serviceSelector = null;
	private DVBEventFilter eventFilter = null;
	private int countRecord = 0;
	private StreamManager streamManager = null;
	private int terrestrialChannelNo = 131;
	private boolean recordStatus;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog
				.info("NSR_007_CheckRecordStartNotificationForThreeTunersInSR : init() start");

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

		// getting ServiceList from nSRSuite
		serList = nSRSuite.getEpgServiceList();

		/*
		 * it is used for printing all services and check service no 131 in
		 * list.
		 */
		for (int i = 0; i < serList.size(); i++) {
			service3 = (DVBService) serList.get(i);
			TestLog.info(" service channel No. = "
					+ service3.getActualChannelNumber());
			if (service3.getActualChannelNumber() == terrestrialChannelNo) {
				// To get service object of channel no = 131
				service3 = (DVBService) serList.get(i);
				break;
			}
		}
		return true;
	}

	public void execute() {
		TestLog
				.info("NSR_007_CheckRecordStartNotificationForThreeTunersInSR : execute() start");

		try {
			// get DVBEventFilter object using getDVBEventFilter() API
			eventFilter = (DVBEventFilter) DVBEventFilter.getDVBEventFilter();
			eventFilter.setEventFilterStartTime(EPGTime.getUTCCurrentTime());

			try {
				indexOfService = serList.findService(ParameterExtractor
						.getIntParamValue(tcp, "Service1"));
			} catch (IllegalArgumentException e) {
				TestLog
						.info("IllegalArgumentException in getIntParamValue() : "
								+ e.getMessage());
			}
			service1 = (DVBService) serList.get(indexOfService);
			TestLog
					.info("NSR_007_CheckRecordStartNotificationForThreeTunersInSR : execute() Service1 name = "
							+ service1.getServiceName());

			try {
				indexOfService = serList.findService(ParameterExtractor
						.getIntParamValue(tcp, "Service2"));
			} catch (IllegalArgumentException e) {
				TestLog
						.info("IllegalArgumentException in getIntParamValue() : "
								+ e.getMessage());
			}
			service2 = (DVBService) serList.get(indexOfService);
			TestLog
					.info("NSR_007_CheckRecordStartNotificationForThreeTunersInSR : execute() Service2 name = "
							+ service2.getServiceName());

			TestLog
					.info("NSR_007_CheckRecordStartNotificationForThreeTunersInSR : execute() Service3 name = "
							+ service3.getServiceName());

			eventList1 = (DVBEventList) service1
					.getServiceEventList(eventFilter);
			TestLog
					.info("NSR_007_CheckRecordStartNotificationForThreeTunersInSR : execute() Size of Event List1 is = "
							+ eventList1.size());

			if ((eventList1 != null) && (eventList1.size() > 0)) {
				/*
				 * getting current event1 from eventList using getCurrentEvent()
				 * API
				 */
				event1 = recordHelper.getCurrentEvent(eventList1);
			} else {
				TestLog.info("There is no event in eventList1 ..");
			}

			eventList2 = (DVBEventList) service2
					.getServiceEventList(eventFilter);
			TestLog
					.info("NSR_007_CheckRecordStartNotificationForThreeTunersInSR : execute() Size of Event List2 is = "
							+ eventList2.size());

			if ((eventList2 != null) && (eventList2.size() > 0)) {
				/*
				 * getting current event2 from eventList using getCurrentEvent()
				 * API
				 */
				event2 = recordHelper.getCurrentEvent(eventList2);
			} else {
				TestLog.info("There is no event in eventList2 ..");
			}
		} catch (InvalidParameterException e) {
			TestLog.info("InvalidParameterException in getCurrentEvent() : "
					+ e.getMessageId());
		} catch (InvalidServiceException e) {
			TestLog.info("InvalidServiceException in getCurrentEvent() : "
					+ e.getMessageId());
		} catch (InvalidEventFilterException e) {
			TestLog.info("InvalidEventFilterException in getCurrentEvent() : "
					+ e.getMessageId());
		}

		// To get PF for Services calling monitorSITableStatus() API
		SIManager.getInstance().monitorSITableStatus(
				SIManager.EIT_PF_TABLE_ID_MASK, this);

		// tune first service no = 131 using tuneToChannel() API
		try {
			serviceSelector.tuneToChannel(service3.getActualChannelNumber());
			stall(nSRSuite.WAIT_TIME_FOR_TUNE);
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
				.info("NSR_007_CheckRecordStartNotificationForThreeTunersInSR : streamStateChanged() streamType is "
						+ streamType + " and newState is " + newState);

		if (streamType == StreamType.LIVE
				&& newState == StreamStateListener.STREAM_STARTED) {
			TestLog
					.info("NSR_007_CheckRecordStartNotificationForThreeTunersInSR : streamStateChanged() inside STREAM_STARTED and LIVE");

		} else if (streamType == StreamType.LIVE
				&& newState == StreamStateListener.STREAM_START_FAILED) {
			TestLog
					.info("NSR_007_CheckRecordStartNotificationForThreeTunersInSR : streamStateChanged() inside STREAM_START_FAILED and ALL");

			recordStatus = false;
		} else if ((streamType == StreamType.ALL)
				&& (newState == StreamStateListener.STREAM_STARTED)) {
			TestLog
					.info("NSR_007_CheckRecordStartNotificationForThreeTunersInSR : streamStateChanged() inside STREAM_STARTED and ALL");
		} else {

		}
	}

	// get SITable notification
	public void siTableAquired(int tableId, Vector obj) {
		TestLog
				.info("NSR_007_CheckRecordStartNotificationForThreeTunersInSR : siTableAquired() tableId : "
						+ tableId);

		if (tableId == MonitorSITableStatusListener.EIT_PF_TABLE_ID) {
			TestLog
					.info("NSR_007_CheckRecordStartNotificationForThreeTunersInSR : siTableAquired() GOT EIT_PF");

			// clear SITable Status Monitor
			SIManager.getInstance().clearSITableStatusMonitor(EIT_PF_TABLE_ID,
					this);

			try {
				eventList3 = (DVBEventList) service3
						.getServiceEventList(eventFilter);

				TestLog
						.info("NSR_007_CheckRecordStartNotificationForThreeTunersInSR : siTableAquired() Size of Event List3 is = "
								+ eventList3.size());

				if ((eventList3 != null) && (eventList3.size() > 0)) {
					/*
					 * getting current event from eventList using
					 * getCurrentEvent() API
					 */
					event3 = recordHelper.getCurrentEvent(eventList3);

				} else {
					TestLog.info("There is no event in eventList1 ..");
				}

				TestLog
						.info("NSR_007_CheckRecordStartNotificationForThreeTunersInSR Event name = "
								+ event3.getEventName());

				// To do record event3 using addXTVBooking() API
				recordHelper
						.addXTVBooking(event3, BookingType.SCHEDULER_RECORD);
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
			recordStatus = false;
		}

	}

	// get recording Notification
	public void recordNotification(EventLocator eventLocator, int type,
			int reason) {
		TestLog
				.info("NSR_007_CheckRecordStartNotificationForThreeTunersInSR : recordNotification() EventLocator is "
						+ eventLocator
						+ ",type is "
						+ type
						+ ",reason is "
						+ reason);

		if (type == RecordNotificationType.RECORD_STARTED) {
			TestLog
					.info("NSR_007_CheckRecordStartNotificationForThreeTunersInSR : recordNotification() recording has Started ");
			TestLog
					.info("NSR_007_CheckRecordStartNotificationForThreeTunersInSR : recordNotification() count for Record : "
							+ (countRecord + 1));
			if (countRecord == 0) {
				countRecord++;
				try {
					// To do record event1 using addXTVBooking() API
					recordHelper.addXTVBooking(event1,
							BookingType.SCHEDULER_RECORD);
					stall(nSRSuite.WAIT_TIME_FOR_RECORD);
				} catch (InvalidParameterException e) {
					TestLog
							.info("InvalidParameterException in addXTVBooking() : "
									+ e.getMessageId());
					recordStatus = false;
				} catch (BookingException e) {
					TestLog.info("BookingException in addXTVBooking() : "
							+ e.getMessageId());
					recordStatus = false;
				} catch (ConflictException e) {
					TestLog.info("ConflictException in addXTVBooking() : "
							+ e.getMessageId());
					recordStatus = false;
				}

			} else if (countRecord == 1) {
				countRecord++;

				try {
					// To do record event2 using addXTVBooking() API
					recordHelper.addXTVBooking(event2,
							BookingType.SCHEDULER_RECORD);
					stall(nSRSuite.WAIT_TIME_FOR_RECORD);
				} catch (InvalidParameterException e) {
					TestLog
							.info("InvalidParameterException in addXTVBooking() : "
									+ e.getMessageId());
					recordStatus = false;
				} catch (BookingException e) {
					TestLog.info("BookingException in addXTVBooking() : "
							+ e.getMessageId());
					recordStatus = false;
				} catch (ConflictException e) {
					TestLog.info("ConflictException in addXTVBooking() : "
							+ e.getMessageId());
					recordStatus = false;
				}
			} else if (countRecord == 2) {
				TestLog
						.info("NSR_007_CheckRecordStartNotificationForThreeTunersInSR : recordNotification() get notification of ALL Event Record with start");

				recordStatus = true;
				stall(nSRSuite.WAIT_CLEAR_TIME);
			}
		} else {
			TestLog
					.info("NSR_007_CheckRecordStartNotificationForThreeTunersInSR : recordNotification() recording has failed ");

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
				.info("NSR_007_CheckRecordStartNotificationForThreeTunersInSR : unInit() start");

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
			// deregister recording using deRegisterRecordListener() API
			recordHelper.deRegisterRecordListener(this, this);
		} catch (InvalidParameterException e) {
			TestLog
					.info("InvalidParameterException in deRegisterRecordListener() : "
							+ e.getMessageId());
		}

		try {
			// deregistering stream state changed using deRegisterListener() API
			StreamManager.getInstance().deRegisterListener(
					StreamListener.STREAM_STATE_LISTENER, this);
		} catch (InvalidParameterException e) {
			TestLog.info("InvalidParameterException in deRegisterListener() : "
					+ e.getMessageId());
		}

		if (recordStatus) {
			TestLog
					.info("NSR_007_CheckRecordStartNotificationForThreeTunersInSR : unInit() it satisfies all requirement");

			setResult(PASS);
		} else {
			TestLog
					.info("NSR_007_CheckRecordStartNotificationForThreeTunersInSR : unInit() it does not satisfie all requirement");

			setResult(FAIL);
		}

		recordHelper = null;
		serList = null;
		service1 = null;
		service2 = null;
		service3 = null;
		event1 = null;
		event2 = null;
		event3 = null;
		eventList1 = null;
		eventList2 = null;
		eventList3 = null;
	}

}
