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
 *  File Name               :   NSR_012_CheckNotificationOneForLiveAndTwoForRecording.java
 *  Author                  :   Ranjeet kumar
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.nSR;

import java.util.Vector;

import com.nds.core.iXTV.xtvsi.IRecordReasonCode;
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
 * [Steps]-
 * 1. Use three tuners
 * 2. one tuner for LIVE 
 * 3. two tuners for Record 
 * 4. get notification for all tuners 
 */
public class NSR_012_CheckNotificationOneForLiveAndTwoForRecording extends
		TestCase implements RecordListener, XTVEventListener,
		StreamStateListener, MonitorSITableStatusListener {

	private SystemManager systemManager = null;
	private StreamManager streamManager = null;
	private FrontEndConfiguration frontEndConfigurationSatellite = null;
	private FrontEndConfiguration frontEndConfigurationTerristerial = null;
	private RecordHelper recordHelper = null;
	private DVBService service1 = null, service2 = null, service3 = null;
	private Event event1 = null, event2 = null;
	private DVBEventList eventList1 = null, eventList2 = null;
	private boolean isReturn;
	private TestCaseParam tcp;
	private boolean notificationRecievedForTune = false;
	private boolean notificationRecievedForRecOfBothEvent = false;
	private boolean streamStatus = true;
	private EPGServiceList epgSerList = null;
	private ServiceSelector serviceSelector = null;
	private int countRecord = 0;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog
				.info("NSR_012_CheckNotificationOneForLiveAndTwoForRecording : init() start");

		tcp = param;
		streamManager = StreamManager.getInstance();
		systemManager = SystemManager.getInstance();
		recordHelper = new RecordHelper();

		try {
			// registering stream state changed using registerListener() API
			streamManager.registerListener(
					StreamListener.STREAM_STATE_LISTENER, this);

			/*
			 * To register record notifications using registerRecordListener()
			 * API
			 */
			recordHelper.registerRecordListener(this, this);

			isReturn = true;
		} catch (InvalidParameterException e) {
			TestLog.info("InvalidParameterException in registerListener() : "
					+ e.getMessageId());

			stall(nSRSuite.WAIT_CLEAR_TIME);
			isReturn = false;
		}

		return isReturn;
	}

	public void execute() {
		TestLog
				.info("NSR_012_CheckNotificationOneForLiveAndTwoForRecording : execute() start");

		if (streamStatus == true) {
			try {
				/*
				 * Disable pvr functionality using enableStream() API by making
				 * false
				 */
				streamManager.enableStream(false, RecordReasonCode.OK,
						StreamManager.ENABLED_TYPE_ALL);
				stall(nSRSuite.PVR_ENABLE_DISABLE_TIME);
			} catch (IllegalArgumentException e) {
				TestLog.info("IllegalArgumentException in enableStream() : "
						+ e.getMessage());

				stall(nSRSuite.WAIT_CLEAR_TIME);
			} catch (StreamException e) {
				TestLog.info("StreamException in enableStream() : "
						+ e.getMessageId());

				stall(nSRSuite.WAIT_CLEAR_TIME);
			}
			streamStatus = false;
		}
	}

	// get stream notification
	public void streamStateChanged(int streamType, int newState) {
		TestLog
				.info("NSR_012_CheckNotificationOneForLiveAndTwoForRecording : streamStateChanged() streamType is "
						+ streamType + " and newState is " + newState);

		if ((streamType == StreamType.ALL)
				&& (newState == StreamStateListener.STREAM_STOPPED)) {
			TestLog
					.info("NSR_012_CheckNotificationOneForLiveAndTwoForRecording : streamStateChanged() inside STREAM_STOPPED");

			try {
				/*
				 * getting frontEndConfiguration For Satellite using
				 * getFrontEndConfiguration()API
				 */
				frontEndConfigurationSatellite = systemManager
						.getFrontEndConfiguration(FrontEndType.SATELLITE);

				/*
				 * getting frontEndConfiguration For Terrestrial using
				 * getFrontEndConfiguration()API
				 */
				frontEndConfigurationTerristerial = systemManager
						.getFrontEndConfiguration(FrontEndType.TERRESTRIAL);

			} catch (PersistentStoreException e) {
				TestLog
						.info("PersistentStoreException in getFrontEndConfiguration() : "
								+ e.getExceptionID());

				stall(nSRSuite.WAIT_CLEAR_TIME);
			}

			TestLog
					.info("NSR_012_CheckNotificationOneForLiveAndTwoForRecording : streamStateChanged() before setting in Satellite, FrontEndType is "
							+ frontEndConfigurationSatellite.getFrontEndType());
			TestLog
					.info("NSR_012_CheckNotificationOneForLiveAndTwoForRecording : streamStateChanged() before setting in Satellite, MaxSR is "
							+ frontEndConfigurationSatellite.getMaxSR());

			TestLog
					.info("NSR_012_CheckNotificationOneForLiveAndTwoForRecording : streamStateChanged() before setting in Terrestrial, FrontEndType is "
							+ frontEndConfigurationTerristerial
									.getFrontEndType());
			TestLog
					.info("NSR_012_CheckNotificationOneForLiveAndTwoForRecording : streamStateChanged() before setting in Terrestrial, MaxSR is "
							+ frontEndConfigurationTerristerial.getMaxSR());

			/*
			 * setting max SR and number of active tuners in
			 * frontEndConfiguration object for Satellite
			 */
			frontEndConfigurationSatellite
					.setMaxSR(nSRSuite.MAX_SR_FOR_SATELLITE);

			frontEndConfigurationSatellite
					.setNumberOfActiveTuners(nSRSuite.NO_TUNER_FOR_SATELLITE);

			/*
			 * setting max SR and number of active tuners in
			 * frontEndConfiguration object for Terrestrial
			 */
			frontEndConfigurationTerristerial
					.setMaxSR(nSRSuite.MAX_SR_FOR_TERRESTRIAL);

			frontEndConfigurationTerristerial
					.setNumberOfActiveTuners(nSRSuite.NO_TUNER_FOR_TERRESTRIAL);

			try {
				/*
				 * setting frontEndConfiguration object of Satellite in nvram
				 * using setFrontEndConfiguration() API
				 */
				systemManager
						.setFrontEndConfiguration(frontEndConfigurationSatellite);

				/*
				 * setting frontEndConfiguration object of Terrestrial in nvram
				 * using setFrontEndConfiguration() API
				 */
				systemManager
						.setFrontEndConfiguration(frontEndConfigurationTerristerial);

			} catch (PersistentStoreException e) {
				TestLog
						.info("PersistentStoreException in setFrontEndConfiguration() : "
								+ e.getExceptionID());

				stall(nSRSuite.WAIT_CLEAR_TIME);
			} catch (NullPointerException e) {
				TestLog
						.info("NullPointerException in setFrontEndConfiguration() : "
								+ e.getMessage());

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

				stall(nSRSuite.WAIT_CLEAR_TIME);
			} catch (StreamException e) {
				TestLog.info("StreamException in enableStream() : "
						+ e.getMessageId());

				stall(nSRSuite.WAIT_CLEAR_TIME);
			}

		} else if ((streamType == StreamType.ALL)
				&& (newState == StreamStateListener.STREAM_STARTED)) {
			TestLog
					.info("NSR_012_CheckNotificationOneForLiveAndTwoForRecording : streamStateChanged() inside STREAM_STARTED");
			streamStatus = true;

			int indexOfService1 = -1;
			int indexOfService2 = -1;
			int indexOfService3 = -1;

			try {
				serviceSelector = new ServiceSelector();

				// getting ServiceList from nSRSuite
				epgSerList = nSRSuite.getEpgServiceList();

				try {
					indexOfService1 = epgSerList.findService(ParameterExtractor
							.getIntParamValue(tcp, "Service1"));
				} catch (IllegalArgumentException e) {
					TestLog
							.info("IllegalArgumentException in getIntParamValue() : "
									+ e.getMessage());

					stall(nSRSuite.WAIT_CLEAR_TIME);
				}
				service1 = (DVBService) epgSerList.get(indexOfService1);
				TestLog.info("  Service1 name = " + service1.getServiceName());

				try {
					indexOfService2 = epgSerList.findService(ParameterExtractor
							.getIntParamValue(tcp, "Service2"));
				} catch (IllegalArgumentException e) {
					TestLog
							.info("IllegalArgumentException in getIntParamValue() : "
									+ e.getMessage());

					stall(nSRSuite.WAIT_CLEAR_TIME);
				}
				service2 = (DVBService) epgSerList.get(indexOfService2);
				TestLog.info("  Service2 name = " + service2.getServiceName());

				try {
					indexOfService3 = epgSerList.findService(131);
				} catch (IllegalArgumentException e) {
					TestLog
							.info("IllegalArgumentException in getIntParamValue() : "
									+ e.getMessage());

					stall(nSRSuite.WAIT_CLEAR_TIME);
				}
				service3 = (DVBService) epgSerList.get(indexOfService3);
				TestLog.info("  Service3 name = " + service3.getServiceName());

			} catch (InvalidServiceException e) {
				TestLog.info("InvalidServiceException in getServiceName() : "
						+ e.getMessageId());

				stall(nSRSuite.WAIT_CLEAR_TIME);
			}

			// To get PF for Services calling monitorSITableStatus() API
			SIManager.getInstance().monitorSITableStatus(
					SIManager.EIT_PF_TABLE_ID_MASK, this);

			// tune first service no = 131 using tuneToChannel() API
			try {
				serviceSelector
						.tuneToChannel(service3.getActualChannelNumber());
				stall(nSRSuite.WAIT_TIME_FOR_TUNE);
			} catch (IllegalArgumentException e) {
				TestLog.info("IllegalArgumentException in tuneToChannel() "
						+ e.getMessage());

				stall(nSRSuite.WAIT_CLEAR_TIME);
			} catch (ServiceNotFoundException e) {
				TestLog.info("ServiceNotFoundException in tuneToChannel() "
						+ e.getMessageId());

				stall(nSRSuite.WAIT_CLEAR_TIME);
			} catch (InvalidLocatorException e) {
				TestLog.info("InvalidLocatorException in tuneToChannel() "
						+ e.getMessageId());

				stall(nSRSuite.WAIT_CLEAR_TIME);
			} catch (StreamException e) {
				TestLog.info("StreamException in tuneToChannel() "
						+ e.getMessageId());

				stall(nSRSuite.WAIT_CLEAR_TIME);
			}

		} else if ((streamType == StreamType.LIVE)
				&& (newState == StreamStateListener.STREAM_STARTED)) {
			TestLog
					.info("NSR_012_CheckNotificationOneForLiveAndTwoForRecording : streamStateChanged() inside STREAM_STARTED and LIVE");

			notificationRecievedForTune = true;
		} else {
			TestLog
					.info("NSR_012_CheckNotificationOneForLiveAndTwoForRecording : streamStateChanged() inside LIVE Stream Started Has Failed");

			notificationRecievedForTune = false;
			stall(nSRSuite.WAIT_CLEAR_TIME);
		}
	}

	// get SITable notification
	public void siTableAquired(int tableId, Vector obj) {
		TestLog
				.info("NSR_012_CheckNotificationOneForLiveAndTwoForRecording : siTableAquired() tableId : "
						+ tableId);

		if (tableId == MonitorSITableStatusListener.EIT_PF_TABLE_ID) {
			TestLog
					.info("NSR_012_CheckNotificationOneForLiveAndTwoForRecording : siTableAquired() GOT EIT_PF");

			// clear SITable Status Monitor
			SIManager.getInstance().clearSITableStatusMonitor(EIT_PF_TABLE_ID,
					this);

			try {
				// getting DVBEventFilter object using getDVBEventFilter() API
				DVBEventFilter eventFilter = (DVBEventFilter) DVBEventFilter
						.getDVBEventFilter();

				/*
				 * setting startTime as current time in DVBEventFilter object
				 * using setEventFilterStartTime() API
				 */
				eventFilter
						.setEventFilterStartTime(EPGTime.getUTCCurrentTime());

				eventList1 = (DVBEventList) service1
						.getServiceEventList(eventFilter);
				TestLog
						.info("NSR_012_CheckNotificationOneForLiveAndTwoForRecording : siTableAquired() Size of Event List1 is = "
								+ eventList1.size());

				if ((eventList1 != null) && (eventList1.size() > 0)) {
					/*
					 * getting current event1 from eventList using
					 * getCurrentEvent() API
					 */
					event1 = recordHelper.getCurrentEvent(eventList1);
				} else {
					TestLog.info("There is no event in eventList2 ..");
				}

				try {
					eventList2 = (DVBEventList) service2
							.getServiceEventList(eventFilter);
				} catch (InvalidEventFilterException e) {
					TestLog.info("InvalidEventFilterException" + e.getMessage()
							+ e.getMessageId());

					stall(nSRSuite.WAIT_CLEAR_TIME);
				}
				TestLog
						.info("NSR_012_CheckNotificationOneForLiveAndTwoForRecording : siTableAquired() Size of Event List2 is = "
								+ eventList2.size());

				if ((eventList2 != null) && (eventList2.size() > 0)) {
					/*
					 * getting current event2 from eventList using
					 * getCurrentEvent() API
					 */
					event2 = recordHelper.getCurrentEvent(eventList2);
				} else {
					TestLog.info("There is no event in eventList2 ..");
				}

				TestLog
						.info("NSR_012_CheckNotificationOneForLiveAndTwoForRecording : siTableAquired() Event1 name = "
								+ event1.getEventName());

				try {
					// To do record event1 using addXTVBooking() API
					recordHelper.addXTVBooking(event1,
							BookingType.SCHEDULER_RECORD);
					stall(nSRSuite.WAIT_TIME_FOR_RECORD);
				} catch (InvalidParameterException e) {
					TestLog
							.info("InvalidParameterException in addXTVBooking() "
									+ e.getMessage() + e.getMessageId());

					stall(nSRSuite.WAIT_CLEAR_TIME);

				} catch (BookingException e) {
					TestLog.info("BookingException in addXTVBooking() "
							+ e.getMessage() + e.getMessageId());

					stall(nSRSuite.WAIT_CLEAR_TIME);

				} catch (ConflictException e) {
					TestLog.info("ConflictException in addXTVBooking() "
							+ e.getMessage() + e.getMessageId());

					stall(nSRSuite.WAIT_CLEAR_TIME);

				}

			} catch (InvalidServiceException e) {
				TestLog.info("InvalidServiceException in getCurrentEvent() "
						+ e.getMessage() + e.getMessageId());

				stall(nSRSuite.WAIT_CLEAR_TIME);

			} catch (InvalidParameterException e) {
				TestLog.info("InvalidParameterException in getCurrentEvent() "
						+ e.getMessage() + e.getMessageId());

				stall(nSRSuite.WAIT_CLEAR_TIME);
			} catch (InvalidEventFilterException e) {
				TestLog
						.info("InvalidEventFilterException in getCurrentEvent() "
								+ e.getMessage() + e.getMessageId());

				stall(nSRSuite.WAIT_CLEAR_TIME);
			}
		} else {
			TestLog.info("Failed to get EITPF");
		}

	}

	// get recording Notification
	public void recordNotification(EventLocator eventLocator, int type,
			int reason) {
		TestLog
				.info("NSR_012_CheckNotificationOneForLiveAndTwoForRecording : recordNotification() EventLocator is "
						+ eventLocator
						+ ",type is "
						+ type
						+ ",reason is "
						+ reason);

		if (type == RecordNotificationType.RECORD_STARTED) {
			TestLog
					.info("NSR_012_CheckNotificationOneForLiveAndTwoForRecording : recordNotification() recording has Started ");
			TestLog
					.info("NSR_012_CheckNotificationOneForLiveAndTwoForRecording : recordNotification() count for Record : "
							+ (countRecord + 1));
			if (countRecord == 0) {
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
						.info("NSR_012_CheckNotificationOneForLiveAndTwoForRecording : recordNotification get record notification for All Events");

				notificationRecievedForRecOfBothEvent = true;
				stall(nSRSuite.WAIT_CLEAR_TIME);
			}
		} else {
			TestLog
					.info("NSR_012_CheckNotificationOneForLiveAndTwoForRecording : recordNotification Record Start has failed.....");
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
				.info("NSR_012_CheckNotificationOneForLiveAndTwoForRecording : unInit() start");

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

				stall(nSRSuite.WAIT_CLEAR_TIME);
			} catch (StreamException e) {
				TestLog.info("StreamException in enableStream() : "
						+ e.getMessageId());

				stall(nSRSuite.WAIT_CLEAR_TIME);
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

			stall(nSRSuite.WAIT_CLEAR_TIME);
		} catch (BookingException e) {
			TestLog.info("BookingException in deleteAllRecords() : "
					+ e.getMessageId());

			stall(nSRSuite.WAIT_CLEAR_TIME);
		}

		try {
			// deregistering stream state changed using deRegisterListener() API
			streamManager.deRegisterListener(STREAM_STATE_LISTENER, this);
		} catch (InvalidParameterException e) {
			TestLog.info("InvalidParameterException in deRegisterListener() : "
					+ e.getMessageId());

			stall(nSRSuite.WAIT_CLEAR_TIME);
		}

		try {
			// deregister recording using deRegisterRecordListener() API
			recordHelper.deRegisterRecordListener(this, this);
		} catch (InvalidParameterException e) {
			TestLog
					.info("InvalidParameterException in deRegisterRecordListener() : "
							+ e.getMessageId());

			stall(nSRSuite.WAIT_CLEAR_TIME);
		}

		if (notificationRecievedForRecOfBothEvent
				&& notificationRecievedForTune) {
			TestLog
					.info("NSR_012_CheckNotificationOneForLiveAndTwoForRecording : unInit() it satisfies all requirement");

			setResult(PASS);
		} else {
			TestLog
					.info("NSR_012_CheckNotificationOneForLiveAndTwoForRecording : unInit() it does not satisfie all requirement");

			setResult(FAIL);
		}

		streamManager = null;
		systemManager = null;
		frontEndConfigurationSatellite = null;
		frontEndConfigurationTerristerial = null;
		recordHelper = null;
		service1 = null;
		service2 = null;
		service3 = null;
		event1 = null;
		event2 = null;
		eventList2 = null;
		tcp = null;

	}

}
