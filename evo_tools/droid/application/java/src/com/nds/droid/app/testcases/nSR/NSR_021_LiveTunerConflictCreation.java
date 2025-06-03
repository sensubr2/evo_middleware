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
 *  File Name               :   NSR_021_LiveTunerConflictCreation.java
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
import com.nds.epg.xtvsi.rcm.ConflictInfo;
import com.nds.epg.xtvsi.rcm.ConflictListenerEx;
import com.nds.epg.xtvsi.rcm.ConflictReason;
import com.nds.epg.xtvsi.rcm.ConflictType;
import com.nds.epg.xtvsi.rcm.ResourceConflictManager;

/* TestCase Description -
 * [Steps]-
 * 1. One Tuner uses Live Watch
 * 2. Three Tuners use Record
 * 3. Try for other activity like tune then Live Tuner Conflict creation
 * 4. Live Tuner Conflict creation
 Book the current event of tuned service, 
 book another three service current event, 
 and try tuning to another non recording service
 */
public class NSR_021_LiveTunerConflictCreation extends TestCase implements
		RecordListener, XTVEventListener, ConflictListenerEx,
		StreamStateListener, MonitorSITableStatusListener {

	private TestCaseParam tcp = null;
	private DVBService service1, service2, service3 = null;
	private int indexOfService = 0;
	private RecordHelper recordHelper = null;
	private ServiceSelector serviceSelector = null;
	public boolean ignoreSupriousNotifications = false;
	private Event event1 = null, event2 = null, event3 = null;
	private StreamManager streamManager = null;
	private ResourceConflictManager resourceConflictManager = null;
	private int countRecord = 0;
	private DVBEventList eventList = null;
	private EPGServiceList epgServiceList = null;
	private boolean resultStatus;

	public boolean init(String id, TestCaseParam param) {
		TestLog.info("NSR_021_LiveTunerConflictCreation : init() start ");

		tcp = param;
		recordHelper = new RecordHelper();
		resourceConflictManager = ResourceConflictManager.getInstance();
		serviceSelector = new ServiceSelector();
		streamManager = StreamManager.getInstance();

		try {
			/*
			 * To register record notifications using registerRecordListener()
			 * API
			 */
			recordHelper.registerRecordListener(this, this);

			/*
			 * To register conflict Tuner Management using
			 * registerConflictEventListenerEx() API
			 */
			resourceConflictManager.registerConflictEventListenerEx(
					ResourceConflictManager.MASK_ALL, this);

			// registering stream state changed using registerListener() API
			streamManager.registerListener(
					StreamListener.STREAM_STATE_LISTENER, this);

			// getting ServiceList from nSRSuite
			epgServiceList = nSRSuite.getEpgServiceList();

			indexOfService = epgServiceList.findService(ParameterExtractor
					.getIntParamValue(tcp, "Service1"));
			service1 = (DVBService) epgServiceList.get(indexOfService);
			TestLog
					.info("NSR_021_LiveTunerConflictCreation : init() Service name 1 = "
							+ service1.getServiceName());

			indexOfService = epgServiceList.findService(ParameterExtractor
					.getIntParamValue(tcp, "Service2"));
			service2 = (DVBService) epgServiceList.get(indexOfService);
			TestLog
					.info("NSR_021_LiveTunerConflictCreation : init() Service name 2 = "
							+ service2.getServiceName());

			indexOfService = epgServiceList.findService(ParameterExtractor
					.getIntParamValue(tcp, "Service3"));
			service3 = (DVBService) epgServiceList.get(indexOfService);
			TestLog
					.info("NSR_021_LiveTunerConflictCreation : init() Service name 3 = "
							+ service3.getServiceName());

		} catch (InvalidServiceException e) {
			TestLog.info("IllegalArgumentException in getServiceName() "
					+ e.getMessageId());
		} catch (IllegalArgumentException e) {
			TestLog.info("IllegalArgumentException in getServiceName() ");
		} catch (InvalidParameterException e) {
			TestLog
					.info(" [NSR_021_LiveTunerConflictCreation][init()] Exception Caught:InvalidParameterException ");
		}

		return true;
	}

	public void execute() {
		TestLog.info("NSR_021_LiveTunerConflictCreation : execute() start ");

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
				.info("NSR_021_LiveTunerConflictCreation : streamStateChanged() streamType is "
						+ streamType + " and newState is " + newState);

		if (streamType == StreamType.LIVE
				&& newState == StreamStateListener.STREAM_STARTED) {
			TestLog
					.info("NSR_021_LiveTunerConflictCreation : streamStateChanged() inside STREAM_STARTED and LIVE");

		}

	}

	// get SITable notification
	public void siTableAquired(int tableId, Vector obj) {
		TestLog
				.info("NSR_021_LiveTunerConflictCreation : siTableAquired() tableId : "
						+ tableId);
		if (tableId == MonitorSITableStatusListener.EIT_PF_TABLE_ID) {
			TestLog
					.info("NSR_021_LiveTunerConflictCreation : siTableAquired() GOT EIT_PF");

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

				eventList = (DVBEventList) service1
						.getServiceEventList(eventFilter);
				TestLog
						.info("NSR_021_LiveTunerConflictCreation : siTableAquired() Size of Event List of service1 is = "
								+ eventList.size());
				if ((eventList != null) && (eventList.size() > 0)) {
					/*
					 * getting current event1 from eventList using
					 * getCurrentEvent() API
					 */
					event1 = recordHelper.getCurrentEvent(eventList);
				}

				eventList = (DVBEventList) service2
						.getServiceEventList(eventFilter);
				TestLog
						.info("NSR_021_LiveTunerConflictCreation : siTableAquired() Size of Event List of service2 is = "
								+ eventList.size());
				if ((eventList != null) && (eventList.size() > 0)) {
					/*
					 * getting current event2 from eventList using
					 * getCurrentEvent() API
					 */
					event2 = recordHelper.getCurrentEvent(eventList);
				}

				eventList = (DVBEventList) service3
						.getServiceEventList(eventFilter);
				TestLog
						.info("NSR_021_LiveTunerConflictCreation : siTableAquired() Size of Event List of service3 is = "
								+ eventList.size());
				if ((eventList != null) && (eventList.size() > 0)) {
					/*
					 * getting current event3 from eventList using
					 * getCurrentEvent() API
					 */
					event3 = recordHelper.getCurrentEvent(eventList);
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
						.addXTVBooking(event3, BookingType.SCHEDULER_RECORD);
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
				.info("NSR_021_LiveTunerConflictCreation : recordNotification Received notification EventLocator : "
						+ eventLocator
						+ " type : "
						+ type
						+ " reason : "
						+ reason);

		if (type == RecordNotificationType.RECORD_STARTED) {
			TestLog
					.info("NSR_021_LiveTunerConflictCreation : recordNotification() recording has Started ");
			TestLog
					.info("NSR_021_LiveTunerConflictCreation : recordNotification() count for Record : "
							+ (countRecord + 1));

			if (countRecord == 0) {
				countRecord++;

				try {
					// To do record event2 using addXTVBooking() API
					recordHelper.addXTVBooking(event1,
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

				try {
					// To do record event3 using addXTVBooking() API
					recordHelper.addXTVBooking(event2,
							BookingType.SCHEDULER_RECORD);
					stall(nSRSuite.WAIT_TIME_FOR_RECORD + 10000);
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
				resultStatus = true;
			} else if (countRecord == 2) {
				countRecord++;

				try {
					// tune first service no = 108 using tuneToChannel() API
					serviceSelector.tuneToChannel(ParameterExtractor
							.getIntParamValue(tcp, "Service4"));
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
					TestLog.info("Exception in tuneToChannel(108) : "
							+ e.getMessage());
					stall(nSRSuite.WAIT_TIME_FOR_CONFLICT);
				}
			}
		} else {
			TestLog
					.info("NSR_021_LiveTunerConflictCreation : recordNotification Record Start has failed.....");
		}
	}

	// get conflict Notification
	public void conflictNotificationEx(ConflictInfo conflictInfo) {
		TestLog
				.info("NSR_021_LiveTunerConflictCreation : conflictNotification() conflictInfo : "
						+ conflictInfo);

		if (conflictInfo.getConflictType() == ConflictType.TUNER_IMMEDIATE) {
			TestLog
					.info("NSR_021_LiveTunerConflictCreation : conflictNotification() ConflictType.TUNER_IMMEDIATE notification Recieved");
			if (conflictInfo.getConflictReason() == ConflictReason.LIVE_CHANNEL_CHANGE) {
				TestLog
						.info("NSR_021_LiveTunerConflictCreation : conflictNotification() ConflictReason.LIVE_CHANNEL_CHANGE notification Recieved, PASS");
				resultStatus = true;
			} else {
				if (conflictInfo.getConflictReason() == ConflictReason.RECORD_STARTING
						&& recordHelper.isBoundaryCondition()) {
					TestLog
							.info("NSR_021_LiveTunerConflictCreation : conflictNotification() "
									+ " Test case is executed in boundry condition Hence change in conflict reason");
					resultStatus = true;
					stall(nSRSuite.WAIT_CLEAR_TIME);
				} else {
					TestLog
							.info("NSR_021_LiveTunerConflictCreation : conflictNotification() not ConflictReason.LIVE_CHANNEL_CHANGE notification Recieved, reason "
									+ conflictInfo.getConflictReason());
					resultStatus = false;
				}
			}
		} else {
			TestLog
					.info("NSR_021_LiveTunerConflictCreation : conflictNotification() Not ConflictType.TUNER_IMMEDIATE notification Recieved,  type received is "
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
		TestLog.info("NSR_021_LiveTunerConflictCreation : unInit() start ");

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
					.info(" [NSR_021_LiveTunerConflictCreation][unInit()] Exception Caught:InvalidParameterException ");
		} catch (BookingException e) {
			TestLog
					.info(" [NSR_021_LiveTunerConflictCreation][unInit()] Exception Caught:BookingException ");
		}

		if (resultStatus) {
			TestLog
					.info("NSR_021_LiveTunerConflictCreation : unInit() it satisfies all requirement");

			setResult(PASS);
		} else {
			TestLog
					.info("NSR_021_LiveTunerConflictCreation : unInit() it does not satisfie all requirement");

			setResult(FAIL);
		}

		recordHelper = null;
		service1 = null;
		service2 = null;
		event1 = null;
		event2 = null;
		serviceSelector = null;
		tcp = null;
		streamManager = null;
	}

}
