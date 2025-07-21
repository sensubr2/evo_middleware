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
 *  File Name               :   NSR_005_setTunerForSROfTunerTypeSatelliteAndGetNotificationWithRecordStarted.java
 *  Author                  :   Ranjeet kumar
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.nSR;

import java.util.Vector;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.core.iXTV.xtvsi.IRecordReasonCode;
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
import com.nds.epg.system.FrontEndConfiguration;
import com.nds.epg.system.SystemManager;
import com.nds.epg.system.persistentstore.PersistentStoreException;
import com.nds.epg.system.transportstream.FrontEndType;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.BookingType;
import com.nds.epg.xtvsi.RecordListener;
import com.nds.epg.xtvsi.RecordNotificationType;
import com.nds.epg.xtvsi.RecordReasonCode;
import com.nds.epg.xtvsi.XTVEventListener;
import com.nds.epg.xtvsi.rcm.ConflictException;

/* TestCase Description - 
 * [Step]-
 * 1. Set no of MaxSR For Satellite is 2
 * 2. set no of active tuner for Satellite is 2
 * 3. get Live Watch notification
 * 4. get Two simultaneous Record notification 
 */
public class NSR_005_setTunerForSROfTunerTypeSatelliteAndGetNotificationWithRecordStarted
		extends TestCase implements RecordListener, XTVEventListener,
		StreamStateListener, MonitorSITableStatusListener {

	private SystemManager systemManager = null;
	private StreamManager streamManager = null;
	private FrontEndConfiguration frontEndConfiguration = null;
	private RecordHelper recordHelper = null;
	private EPGServiceList serList = null;
	private DVBService service1 = null, service2 = null, service = null;
	private boolean isReturn;
	private Event event1 = null, event2 = null;
	private DVBEventList eventList1, eventList2 = null;
	private TestCaseParam tcp = null;
	private int indexOfService = 0;
	private boolean streamStatus = true;
	private ServiceSelector serviceSelector = null;
	private int countRecord = 0;
	private int chanelno2 = 105;
	private boolean recordStatus;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog
				.info("NSR_005_setTunerForSROfTunerTypeSatelliteAndGetNotificationWithRecordStarted : init() start");

		tcp = param;

		streamManager = StreamManager.getInstance();
		systemManager = SystemManager.getInstance();
		recordHelper = new RecordHelper();
		serviceSelector = new ServiceSelector();

		try {
			// registering stream state changed using registerListener() API
			streamManager.registerListener(
					StreamListener.STREAM_STATE_LISTENER, this);
			isReturn = true;
		} catch (InvalidParameterException e) {
			TestLog.info("InvalidParameterException in registerListener() : "
					+ e.getMessageId());
			isReturn = false;
		}

		// getting ServiceList from nSRSuite
		serList = nSRSuite.getEpgServiceList();

		/*
		 * it is used for printing all services and check service no 105 in
		 * list.
		 */
		for (int i = 0; i < serList.size(); i++) {
			service = (DVBService) serList.get(i);
			TestLog.info(" service channel No. = "
					+ service.getActualChannelNumber());
			if (service.getActualChannelNumber() == chanelno2) {
				// To get service object of channel no = 105
				service = (DVBService) serList.get(i);
				break;
			}
		}
		return isReturn;
	}

	public void execute() {
		TestLog
				.info("NSR_005_setTunerForSROfTunerTypeSatelliteAndGetNotificationWithRecordStarted : execute() start");

		if (streamStatus == true) {
			try {
				/*
				 * Disable pvr functionality using enableStream() API by making
				 * false
				 */
				streamManager.enableStream(false, IRecordReasonCode.OK,
						StreamManager.ENABLED_TYPE_ALL);
				stall(nSRSuite.PVR_ENABLE_DISABLE_TIME);
			} catch (IllegalArgumentException e) {
				TestLog.info("IllegalArgumentException in enableStream() : "
						+ e.getMessage());
			} catch (StreamException e) {
				TestLog.info("StreamException in enableStream() : "
						+ e.getMessageId());
			}
			streamStatus = false;
		}
	}

	/* get stream notification */
	public void streamStateChanged(int streamType, int newState) {
		TestLog
				.info("NSR_005_setTunerForSROfTunerTypeSatelliteAndGetNotificationWithRecordStarted : streamStateChanged() streamType is "
						+ streamType + " and newState is " + newState);

		if ((streamType == StreamType.ALL)
				&& (newState == StreamStateListener.STREAM_STOPPED)) {
			TestLog
					.info("NSR_005_setTunerForSROfTunerTypeSatelliteAndGetNotificationWithRecordStarted : streamStateChanged() inside STREAM_STOPPED");

			try {
				/*
				 * getting frontEndConfiguration For Satellite using
				 * getFrontEndConfiguration()API
				 */
				frontEndConfiguration = systemManager
						.getFrontEndConfiguration(FrontEndType.SATELLITE);
			} catch (PersistentStoreException e) {
				TestLog
						.info("PersistentStoreException in getFrontEndConfiguration() : "
								+ e.getExceptionID());
			}

			/*
			 * setting max SR and number of active tuners in
			 * frontEndConfiguration object
			 */
			frontEndConfiguration.setMaxSR(nSRSuite.MAX_SR_FOR_SATELLITE);

			frontEndConfiguration
					.setNumberOfActiveTuners(nSRSuite.NO_TUNER_FOR_SATELLITE);

			try {
				/*
				 * setting frontEndConfiguration object in nvram using
				 * setFrontEndConfiguration() API
				 */
				systemManager.setFrontEndConfiguration(frontEndConfiguration);
			} catch (PersistentStoreException e) {
				TestLog
						.info("PersistentStoreException in setFrontEndConfiguration() : "
								+ e.getExceptionID());
				recordStatus = false;
				stall(nSRSuite.WAIT_CLEAR_TIME);
			} catch (NullPointerException e) {
				TestLog
						.info("NullPointerException in setFrontEndConfiguration() : "
								+ e.getMessage());
				recordStatus = false;
				stall(nSRSuite.WAIT_CLEAR_TIME);
			}

			try {
				/*
				 * enable pvr functionality using enableStream() API by making
				 * true
				 */
				streamManager.enableStream(true, RecordReasonCode.OK,
						StreamManager.ENABLED_TYPE_ALL);
				stall(nSRSuite.PVR_ENABLE_DISABLE_TIME);
			} catch (IllegalArgumentException e) {
				TestLog.info("IllegalArgumentException in enableStream() : "
						+ e.getMessage());
			} catch (StreamException e) {
				TestLog.info("StreamException in enableStream() : "
						+ e.getMessageId());
			}

		} else if ((streamType == StreamType.ALL)
				&& (newState == StreamStateListener.STREAM_STARTED)) {
			TestLog
					.info("NSR_005_setTunerForSROfTunerTypeSatelliteAndGetNotificationWithRecordStarted : streamStateChanged() inside STREAM_STARTED");

			streamStatus = true;

			try {
				/*
				 * To register record notifications using
				 * registerRecordListener() API
				 */
				recordHelper.registerRecordListener(this, this);

				// getting ServiceList from nSRSuite
				serList = nSRSuite.getEpgServiceList();

				try {
					indexOfService = serList.findService(ParameterExtractor
							.getIntParamValue(tcp, "Service1"));
				} catch (IllegalArgumentException e) {
					TestLog
							.info("IllegalArgumentException in getIntParamValue() : "
									+ e.getMessage());
				}
				service1 = (DVBService) serList.get(indexOfService);
				TestLog.info("  Service1 name = " + service1.getServiceName());

				try {
					indexOfService = serList.findService(ParameterExtractor
							.getIntParamValue(tcp, "Service2"));
				} catch (IllegalArgumentException e) {
					TestLog
							.info("IllegalArgumentException in getIntParamValue() : "
									+ e.getMessage());
				}

				service2 = (DVBService) serList.get(indexOfService);
				TestLog.info("  Service2 name = " + service2.getServiceName());
			} catch (InvalidParameterException e) {
				TestLog
						.info("InvalidParameterException in getCurrentEvent() : "
								+ e.getMessageId());
			} catch (InvalidServiceException e) {
				TestLog.info("InvalidServiceException in getCurrentEvent() : "
						+ e.getMessageId());
			}

			// To get PF for Services calling monitorSITableStatus() API
			SIManager.getInstance().monitorSITableStatus(
					SIManager.EIT_PF_TABLE_ID_MASK, this);

			// tune first service no = 101 using tuneToChannel() API
			try {
				serviceSelector
						.tuneToChannel(service1.getActualChannelNumber());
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
		} else if (StreamStateListener.STREAM_START_FAILED == newState) {
			recordStatus = false;
		} else if ((streamType == StreamType.LIVE)
				&& (newState == StreamStateListener.STREAM_STARTED)) {
			TestLog
					.info("NSR_005_setTunerForSROfTunerTypeSatelliteAndGetNotificationWithRecordStarted : StreamStateChanged() Service has started LIVE");

		}
	}

	// get SITable notification
	public void siTableAquired(int tableId, Vector obj) {
		TestLog
				.info("NSR_005_setTunerForSROfTunerTypeSatelliteAndGetNotificationWithRecordStarted : siTableAquired() tableId : "
						+ tableId);

		if (tableId == MonitorSITableStatusListener.EIT_PF_TABLE_ID) {
			TestLog
					.info("NSR_005_setTunerForSROfTunerTypeSatelliteAndGetNotificationWithRecordStarted : GOT EIT_PF");

			// clear SITable Status Monitor
			SIManager.getInstance().clearSITableStatusMonitor(EIT_PF_TABLE_ID,
					this);

			try {
				DVBEventFilter eventFilter = (DVBEventFilter) DVBEventFilter
						.getDVBEventFilter();

				eventFilter
						.setEventFilterStartTime(EPGTime.getUTCCurrentTime());

				eventList1 = (DVBEventList) service1
						.getServiceEventList(eventFilter);

				TestLog
						.info("NSR_005_setTunerForSROfTunerTypeSatelliteAndGetNotificationWithRecordStarted : siTableAquired() Size of Event List1 is = "
								+ eventList1.size());

				if ((eventList1 != null) && (eventList1.size() > 0)) {
					/*
					 * getting current event from eventList using
					 * getCurrentEvent() API
					 */
					event1 = recordHelper.getCurrentEvent(eventList1);
				} else {
					TestLog.info("There is no event in eventList1 ..");
				}

				eventList2 = (DVBEventList) service2
						.getServiceEventList(eventFilter);
				TestLog
						.info("NSR_005_setTunerForSROfTunerTypeSatelliteAndGetNotificationWithRecordStarted : siTableAquired() Size of Event List2 is = "
								+ eventList2.size());

				if ((eventList2 != null) && (eventList2.size() > 0)) {
					/*
					 * getting current event from eventList using
					 * getCurrentEvent() API
					 */
					event2 = recordHelper.getCurrentEvent(eventList2);
				} else {
					TestLog.info("There is no event in eventList2 ..");
				}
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

			try {
				// To do record event1 using addXTVBooking() API
				recordHelper
						.addXTVBooking(event1, BookingType.SCHEDULER_RECORD);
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
		} else {
			TestLog.info("Failed to get EITPF");
		}

	}

	// get recording Notification
	public void recordNotification(EventLocator eventLocator, int type,
			int reason) {
		TestLog
				.info("NSR_005_setTunerForSROfTunerTypeSatelliteAndGetNotificationWithRecordStarted : recordNotification() EventLocator is "
						+ eventLocator
						+ ",type is "
						+ type
						+ ",reason is "
						+ reason);

		if (type == RecordNotificationType.RECORD_STARTED) {
			if (countRecord == 0) {
				TestLog
						.info("NSR_005_setTunerForSROfTunerTypeSatelliteAndGetNotificationWithRecordStarted : recordNotification() Event has started : "
								+ (countRecord + 1));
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
					stall(nSRSuite.WAIT_CLEAR_TIME);
				} catch (BookingException e) {
					TestLog.info("BookingException in addXTVBooking() : "
							+ e.getMessageId());
					stall(nSRSuite.WAIT_CLEAR_TIME);
				} catch (ConflictException e) {
					TestLog.info("ConflictException in addXTVBooking() : "
							+ e.getMessageId());
					stall(nSRSuite.WAIT_CLEAR_TIME);
				}
			} else if (countRecord == 1) {
				TestLog
						.info("NSR_005_setTunerForSROfTunerTypeSatelliteAndGetNotificationWithRecordStarted : recordNotification() Both record has started successfully");

				recordStatus = true;
				stall(nSRSuite.WAIT_CLEAR_TIME);
			}
		} else {
			TestLog
					.info("NSR_005_setTunerForSROfTunerTypeSatelliteAndGetNotificationWithRecordStarted : recordNotification() Event has failed recording");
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
				.info("NSR_005_setTunerForSROfTunerTypeSatelliteAndGetNotificationWithRecordStarted : unInit() start");

		if (streamStatus == false) {
			try {
				/*
				 * Enable pvr functionality using enableStream() API by making
				 * true
				 */
				streamManager.enableStream(true, IRecordReasonCode.OK,
						StreamManager.ENABLED_TYPE_ALL);
				stall(nSRSuite.PVR_ENABLE_DISABLE_TIME);
			} catch (IllegalArgumentException e) {
				TestLog.info("IllegalArgumentException in enableStream() : "
						+ e.getMessage());
			} catch (StreamException e) {
				TestLog.info("StreamException in enableStream() : "
						+ e.getMessageId());
			}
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
		try {
			// deregister recording using deRegisterRecordListener() API
			recordHelper.deRegisterRecordListener(this, this);

			// deregistering stream state changed using deRegisterListener() API
			streamManager.deRegisterListener(
					StreamListener.STREAM_STATE_LISTENER, this);
		} catch (InvalidParameterException e) {
			TestLog
					.info("InvalidParameterException in deRegisterRecordListener() : "
							+ e.getMessageId());
		}

		if (recordStatus) {
			TestLog
					.info("NSR_005_setTunerForSROfTunerTypeSatelliteAndGetNotificationWithRecordStarted : unInit() it satisfies all requirement");

			setResult(PASS);
		} else {
			TestLog
					.info("NSR_005_setTunerForSROfTunerTypeSatelliteAndGetNotificationWithRecordStarted : unInit() it does not satisfie all requirement");

			setResult(FAIL);
		}

		streamManager = null;
		systemManager = null;
		frontEndConfiguration = null;
		recordHelper = null;
		serList = null;
		service1 = null;
		service2 = null;
		event1 = null;
		event2 = null;
		eventList1 = null;
		eventList2 = null;
	}

}
