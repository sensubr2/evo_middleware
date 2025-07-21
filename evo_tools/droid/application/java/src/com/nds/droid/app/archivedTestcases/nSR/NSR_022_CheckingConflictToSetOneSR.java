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
 *  File Name               :   NSR_022_CheckingConflictToSetOneSR.java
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
import com.nds.epg.si.MonitorSITableStatusListener;
import com.nds.epg.si.SIManager;
import com.nds.epg.si.event.DVBEventFilter;
import com.nds.epg.si.event.DVBEventList;
import com.nds.epg.si.event.Event;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.si.event.InvalidEventFilterException;
import com.nds.epg.si.service.DVBService;
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.si.service.ServiceList;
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
import com.nds.epg.xtvsi.rcm.ConflictInfo;
import com.nds.epg.xtvsi.rcm.ConflictListenerEx;
import com.nds.epg.xtvsi.rcm.ConflictReason;
import com.nds.epg.xtvsi.rcm.ConflictType;
import com.nds.epg.xtvsi.rcm.ResourceConflictManager;

/* TestCase Description - 
 * [Steps]-
 * 1. set MAX-SR equial to one 
 * 2. try conflicting using Two tuner for record 
 * 3. catch Conflict
 */
public class NSR_022_CheckingConflictToSetOneSR extends TestCase implements
		RecordListener, XTVEventListener, StreamStateListener,
		ConflictListenerEx, MonitorSITableStatusListener {
	private SystemManager systemManager = null;
	private StreamManager streamManager = null;
	private FrontEndConfiguration frontEndConfiguration = null;
	private RecordHelper recordHelper = null;
	private ServiceList serList = null;
	private DVBService service1 = null;
	private DVBService service2 = null;
	private Event event1 = null, event2 = null;
	private DVBEventList eventList1, eventList2 = null;
	private TestCaseParam tcp = null;
	private int indexOfService = 0;
	private boolean streamStatus = true;
	private ServiceSelector serviceSelector = null;
	private ResourceConflictManager resourceConflictManager = null;
	private int nOfMaxSR = 1;
	private int nOfActiveTuner = 1;
	private int countRecord = 0;
	private boolean resultStatus;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info("NSR_022_CheckingConflictToSetOneSR : init() start");

		tcp = param;

		streamManager = StreamManager.getInstance();
		systemManager = SystemManager.getInstance();
		recordHelper = new RecordHelper();
		resourceConflictManager = ResourceConflictManager.getInstance();

		try {
			// registering stream state changed using registerListener() API
			streamManager.registerListener(
					StreamListener.STREAM_STATE_LISTENER, this);

			/*
			 * To register conflict Tuner Management using
			 * registerConflictEventListenerEx() API
			 */
			resourceConflictManager.registerConflictEventListenerEx(
					ResourceConflictManager.MASK_ALL, this);

		} catch (InvalidParameterException e) {
			TestLog.info("InvalidParameterException in registerListener() : "
					+ e.getMessageId());
		} catch (IllegalArgumentException e) {
			TestLog
					.info("IllegalArgumentException in registerConflictEventListenerEx() : "
							+ e.getMessage());
		}

		return true;
	}

	public void execute() {
		TestLog.info("NSR_022_CheckingConflictToSetOneSR : execute() start");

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
			} catch (StreamException e) {
				TestLog.info("StreamException in enableStream() : "
						+ e.getMessageId());
			}
			streamStatus = false;
		}
	}

	// get stream notification
	public void streamStateChanged(int streamType, int newState) {
		TestLog
				.info("NSR_022_CheckingConflictToSetOneSR : streamStateChanged() streamType is "
						+ streamType + " and newState is " + newState);

		if ((streamType == StreamType.ALL)
				&& (newState == StreamStateListener.STREAM_STOPPED)) {
			TestLog
					.info("NSR_022_CheckingConflictToSetOneSR : streamStateChanged() inside STREAM_STOPPED");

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

			TestLog
					.info("NSR_022_CheckingConflictToSetOneSR : streamStateChanged() FrontEndType before setting is "
							+ frontEndConfiguration.getFrontEndType());

			TestLog
					.info("NSR_022_CheckingConflictToSetOneSR : streamStateChanged() MaxSR before setting is "
							+ frontEndConfiguration.getMaxSR());

			TestLog
					.info("NSR_022_CheckingConflictToSetOneSR : streamStateChanged() NumberOfActiveTuners before setting is "
							+ frontEndConfiguration.getNumberOfActiveTuners());

			/*
			 * setting max SR and number of active tuners in
			 * frontEndConfiguration object
			 */
			frontEndConfiguration.setMaxSR(nOfMaxSR);

			frontEndConfiguration.setNumberOfActiveTuners(nOfActiveTuner);

			TestLog
					.info("NSR_022_CheckingConflictToSetOneSR : streamStateChanged() MaxSR after setting is "
							+ frontEndConfiguration.getMaxSR());

			TestLog
					.info("NSR_022_CheckingConflictToSetOneSR : streamStateChanged() NumberOfActiveTuners after setting is "
							+ frontEndConfiguration.getNumberOfActiveTuners());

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
				resultStatus = false;
				stall(nSRSuite.WAIT_CLEAR_TIME);
			} catch (NullPointerException e) {
				TestLog
						.info("NullPointerException in setFrontEndConfiguration() : "
								+ e.getMessage());
				resultStatus = false;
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
					.info("NSR_022_CheckingConflictToSetOneSR : streamStateChanged() inside STREAM_STARTED");

			streamStatus = true;

			try {
				recordHelper.registerRecordListener(this, this);
				serviceSelector = new ServiceSelector();
				serList = serviceSelector.getServiceList();

				try {
					indexOfService = serList.findService(ParameterExtractor
							.getIntParamValue(tcp, "Service1"));

					service1 = (DVBService) serList.elementAt(indexOfService);

					TestLog
							.info("NSR_022_CheckingConflictToSetOneSR : streamStateChanged() Service1 name = "
									+ service1.getServiceName());

					indexOfService = serList.findService(ParameterExtractor
							.getIntParamValue(tcp, "Service2"));

					service2 = (DVBService) serList.elementAt(indexOfService);

					TestLog
							.info("NSR_022_CheckingConflictToSetOneSR : streamStateChanged() Service2 name = "
									+ service2.getServiceName());

				} catch (IllegalArgumentException e) {
					TestLog
							.info("IllegalArgumentException in getIntParamValue() : "
									+ e.getMessage());
				} catch (ServiceNotFoundException e) {
					TestLog.info("ServiceNotFoundException in findService() : "
							+ e.getMessageId());
				}

				// To get PF for Services calling monitorSITableStatus() API
				SIManager.getInstance().monitorSITableStatus(
						SIManager.EIT_PF_TABLE_ID_MASK, this);

				// tune first service no = 101 using tuneToChannel() API
				try {
					serviceSelector.tuneToChannel(service1
							.getActualChannelNumber());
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
			} catch (InvalidParameterException e) {
				TestLog
						.info("InvalidParameterException in getCurrentEvent() : "
								+ e.getMessageId());
			} catch (InvalidServiceException e) {
				TestLog.info("InvalidServiceException in getCurrentEvent() : "
						+ e.getMessageId());
			}
		} else if (streamType == StreamType.LIVE
				&& newState == StreamStateListener.STREAM_STARTED) {
			TestLog
					.info("NSR_022_CheckingConflictToSetOneSR : streamStateChanged() inside STREAM_STARTED and LIVE");

		} else if (StreamStateListener.STREAM_START_FAILED == newState) {
			TestLog
					.info("NSR_022_CheckingConflictToSetOneSR : streamStateChanged() inside STREAM_START_FAILED");

			resultStatus = false;
		}
	}

	// get SITable notification
	public void siTableAquired(int tableId, Vector obj) {
		TestLog
				.info("NSR_022_CheckingConflictToSetOneSR : siTableAquired() tableId : "
						+ tableId);

		if (tableId == MonitorSITableStatusListener.EIT_PF_TABLE_ID) {
			TestLog
					.info("NSR_022_CheckingConflictToSetOneSR : siTableAquired() GOT EIT_PF");

			// clear SITable Status Monitor
			SIManager.getInstance().clearSITableStatusMonitor(EIT_PF_TABLE_ID,
					this);

			try {
				// getting DVBEventFilter object using getDVBEventFilter() API
				DVBEventFilter eventFilter = (DVBEventFilter) DVBEventFilter
						.getDVBEventFilter();

				/*
				 * setting start time as current time in DVBEventFilter object
				 * using setEventFilterStartTime() API
				 */
				eventFilter
						.setEventFilterStartTime(EPGTime.getUTCCurrentTime());

				eventList1 = (DVBEventList) service1
						.getServiceEventList(eventFilter);
				TestLog
						.info("NSR_022_CheckingConflictToSetOneSR : siTableAquired() Size of Event List1 is = "
								+ eventList1.size());

				if ((eventList1 != null) && (eventList1.size() > 0)) {
					/*
					 * getting current event1 from eventList using
					 * getCurrentEvent() API
					 */
					event1 = recordHelper.getCurrentEvent(eventList1);
				} else {
					TestLog.info("There is no event in eventList1 ..");
				}

				eventList2 = (DVBEventList) service2
						.getServiceEventList(eventFilter);
				TestLog
						.info("NSR_022_CheckingConflictToSetOneSR : siTableAquired() Size of Event List2 is = "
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

			} catch (InvalidParameterException e) {
				TestLog.info("InvalidParameterException in getCurrentEvent() "
						+ e.getMessageId());
				resultStatus = false;
			} catch (InvalidServiceException e) {
				TestLog.info("InvalidParameterException in getCurrentEvent() "
						+ e.getMessageId());
				resultStatus = false;
			} catch (InvalidEventFilterException e) {
				TestLog.info("InvalidParameterException in getCurrentEvent() "
						+ e.getMessageId());
				resultStatus = false;
			}

			try {
				// To do record event1 using addXTVBooking() API
				recordHelper
						.addXTVBooking(event1, BookingType.SCHEDULER_RECORD);
				stall(nSRSuite.WAIT_TIME_FOR_RECORD);
			} catch (InvalidParameterException e) {
				TestLog.info("InvalidParameterException" + e.getMessage()
						+ e.getMessageId());
				resultStatus = false;
			} catch (BookingException e) {
				TestLog.info("BookingException" + e.getMessage()
						+ e.getMessageId());
				resultStatus = false;

			} catch (ConflictException e) {
				TestLog.info("ConflictException" + e.getMessage()
						+ e.getMessageId());
				resultStatus = false;

			}

		} else {
			TestLog.info("Failed to get EITPF");
		}

	}

	// get record notification
	public void recordNotification(EventLocator eventLocator, int type,
			int reason) {
		TestLog
				.info("NSR_022_CheckingConflictToSetOneSR : recordNotification Received notification EventLocator : "
						+ eventLocator
						+ " type : "
						+ type
						+ " reason : "
						+ reason);

		if (type == RecordNotificationType.RECORD_STARTED) {
			TestLog
					.info("NSR_022_CheckingConflictToSetOneSR : recordNotification() recording has Started : ");
			TestLog
					.info("NSR_021_LiveTunerConflictCreation : recordNotification() count for Record : "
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
				} catch (BookingException e) {
					TestLog.info("BookingException in addXTVBooking() : "
							+ e.getMessageId());
				} catch (ConflictException e) {
					TestLog.info("ConflictException in addXTVBooking() : "
							+ e.getMessageId());
					stall(nSRSuite.WAIT_TIME_FOR_CONFLICT);
				}
			} else if (countRecord == 1) {
				countRecord++;

				// tune first service no = 108 using tuneToChannel() API
				try {
					serviceSelector.tuneToChannel(ParameterExtractor
							.getIntParamValue(tcp, "Service3"));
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
					stall(nSRSuite.WAIT_TIME_FOR_CONFLICT);
				} catch (Exception e) {
					TestLog
							.info(" [NSR_022_CheckingConflictToSetOneSR][execute()] Exception Caught:"
									+ e.getMessage());
					stall(nSRSuite.WAIT_TIME_FOR_CONFLICT);
					if (e.getMessage() == "Tuner is not available") {
						/* Max wait time for notification 10 seconds */
						stall(nSRSuite.WAIT_TIME_FOR_CONFLICT);
					}
				}
			}
		} else {
			TestLog
					.info("NSR_022_CheckingConflictToSetOneSR : recordNotification() Event has failed recording");
		}
	}

	// get conflict Notification
	public void conflictNotificationEx(ConflictInfo conflictInfo) {
		TestLog
				.info("NSR_022_CheckingConflictToSetOneSR : conflictNotification() conflictInfo : "
						+ conflictInfo);

		if (conflictInfo.getConflictType() == ConflictType.TUNER_IMMEDIATE) {
			TestLog
					.info("NSR_022_CheckingConflictToSetOneSR : conflictNotification() ConflictType.TUNER_IMMEDIATE notification Recieved");
			if (conflictInfo.getConflictReason() == ConflictReason.LIVE_CHANNEL_CHANGE) {
				TestLog
						.info("NSR_022_CheckingConflictToSetOneSR : conflictNotification() ConflictReason.LIVE_CHANNEL_CHANGE notification Recieved, PASS");
				resultStatus = true;
			} else {
				if (conflictInfo.getConflictReason() == ConflictReason.RECORD_STARTING
						&& recordHelper.isBoundaryCondition()) {
					TestLog
							.info("NSR_022_CheckingConflictToSetOneSR : conflictNotification() "
									+ " Test case is executed in boundry condition Hence change in conflict reason");
					resultStatus = true;
					stall(nSRSuite.WAIT_CLEAR_TIME);
				} else {
					TestLog
							.info("NSR_022_CheckingConflictToSetOneSR : conflictNotification() not ConflictReason.LIVE_CHANNEL_CHANGE notification Recieved, reason "
									+ conflictInfo.getConflictReason());
					resultStatus = false;
				}
			}
		} else {
			TestLog
					.info("NSR_022_CheckingConflictToSetOneSR : conflictNotification() Not ConflictType.TUNER_IMMEDIATE notification Recieved,  type received is "
							+ conflictInfo.getConflictType());
			resultStatus = false;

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
		TestLog.info("NSR_022_CheckingConflictToSetOneSR : unInit() start");

		if (streamStatus == false) {
			try {
				/*
				 * Enable pvr functionality using enableStream() API by making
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
		}

		try {
			/*
			 * deRegister Conflict Event Listener using
			 * deRegisterConflictEventListenerEx() API
			 */
			ResourceConflictManager
					.getInstance()
					.deRegisterConflictEventListenerEx(
							ResourceConflictManager.TUNER_IMMEDIATE_MASK
									| ResourceConflictManager.DISK_IMMEDIATE_MASK,
							this);

			// deregister recording using deRegisterRecordListener() API
			recordHelper.deRegisterRecordListener(this, this);

			// stop all start recording using deleteAllRecords() API
			recordHelper.deleteAllRecords();
			stall(nSRSuite.WAIT_TIME_FOR_DELETE_ALL_EXITING_RECORD);

			// deregistering stream state changed using deRegisterListener() API
			streamManager.deRegisterListener(STREAM_STATE_LISTENER, this);
		} catch (InvalidParameterException e) {
			TestLog
					.info(" [NSR_022_CheckingConflictToSetOneSR][unInit()] Exception Caught:InvalidParameterException ");
		} catch (BookingException e) {
			TestLog
					.info(" [NSR_022_CheckingConflictToSetOneSR][unInit()] Exception Caught:BookingException ");
		}

		if (resultStatus) {
			TestLog
					.info("NSR_022_CheckingConflictToSetOneSR : unInit() it satisfies all requirement");

			setResult(PASS);
		} else {
			TestLog
					.info("NSR_022_CheckingConflictToSetOneSR : unInit() it does not satisfie all requirement");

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
		tcp = null;
		serviceSelector = null;

	}

}
