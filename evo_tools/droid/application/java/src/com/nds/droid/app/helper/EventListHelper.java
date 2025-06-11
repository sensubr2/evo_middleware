/*  Copyright (c) 2011  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 *  Project Name            :   NDS Core EPG Engine
 *  Task/Module Name        :   com.nds.droid.app.helper
 *  File Name               :   EventListHelper.java
 *  Author                  :   Prathik R
 *
 *****************************************************************************
 */
package com.nds.droid.app.helper;

import java.util.Vector;

import com.nds.core.ObjectNotCreatedException;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.EPGTime;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.servicequery.CompositeServiceFilter;
import com.nds.epg.servicequery.EPGServiceList;
import com.nds.epg.servicequery.EPGServiceListFilter;
import com.nds.epg.servicequery.ServiceListFactory;
import com.nds.epg.si.MonitorSITableStatusListener;
import com.nds.epg.si.SIManager;
import com.nds.epg.si.event.DVBEventFilter;
import com.nds.epg.si.event.DVBEventList;
import com.nds.epg.si.event.Event;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.si.event.InvalidEventFilterException;
import com.nds.epg.si.service.DVBService;
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.si.service.Service;
import com.nds.epg.si.service.ServiceList;
import com.nds.epg.si.service.ServiceNotFoundException;
import com.nds.epg.stream.StreamException;
import com.nds.epg.stream.StreamListener;
import com.nds.epg.stream.StreamManager;
import com.nds.epg.stream.StreamStateListener;
import com.nds.epg.stream.StreamType;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.BookingType;
import com.nds.epg.xtvsi.RecordListener;
import com.nds.epg.xtvsi.XTVEvent;
import com.nds.epg.xtvsi.XTVManager;
import com.nds.epg.xtvsi.rcm.ConflictException;

public class EventListHelper implements MonitorSITableStatusListener,
		RecordListener, StreamStateListener {

	public static int WAIT_FOR_TUNE = 30000;

	private int channel_number = 101;

	public static int WAIT_FOR_RECORDINGS = 40000;

	public static int SELECTED_EVENT_INDEX = 0;

	public static int WAIT_FOR_STREAM_CHANGE = 15000;

	public static int WAIT_FOR_CHANGE = 15000;
	
	public static int WAIT_FOR_TIMER = 15000;
	
	public static int WAIT_FOR_NOTIFICATION = 30000;
	
	public static int WAIT_FOR_CA_NOTIFICATION = 15000;
	
	public static int WAIT_FOR_TASKS_TO_COMPLETE = 25000;
	
	public static int WAIT_FOR_NOTIFICATION_60_SECONDS = 60000;
	
	public static int WAIT_FOR_NOTIFICATION_120_SECONDS = 120000;
	
	public static int WAIT_FOR_PARENTAL_LOCK_TIMEOUT_LIMIT = 130000;
	
	public static int EVENT_FILTER_MAX_EVENT_SIZE = 5;
	
	public static int FUTURE_EVENT_LIST_SIZE = 3;
	
	public static int FUTURE_EVENT_POSITION = 2;
	
	public static int WAIT_FOR_TIMER_5_SECONDS = 5000;
	
	public static int FILTER_DURATION_24_HOURS = (24 * 60 * 60);
	
	public static int WAIT_TIME_50_SECONDS = 50000;

	public static int WAIT_FOR_PLAYBACK = 40000;

	private boolean gotEITPF;

	private boolean isError;

	private String errorMessage = "";

	private long errorID;

	private boolean doRecording;

	private boolean isRecordStarted;

	private static ServiceSelector serviceSelector = new ServiceSelector();

	private static Service service;

	private static SIManager siManager = SIManager.getInstance();

	private static StreamManager streamManager = StreamManager.getInstance();

	private RecordHelper recordHelper = new RecordHelper();

	private DVBEventList currentEventList;

	private XTVEvent currentRecordedEvent;

	private boolean isSuccessfullTune;

	private int channelNumber;

	private Event evenToBeRecorded;

	private EPGServiceList blockedServiceList;

	private static int default_service_index = 0;

	public EPGServiceList getBlockedServiceList() {
		return blockedServiceList;
	}

	public int getDefault_service_index() {
		return default_service_index;
	}

	public void setDefault_service_index(int defaultServiceIndex) {
		default_service_index = defaultServiceIndex;
	}

	public boolean isTuneSucess() {
		return isSuccessfullTune;
	}

	public EventListHelper() {
	}

	public DVBEventList getCurrentEventList() {
		return this.currentEventList;
	}

	public static Service getCurrentService() {
		return service;
	}

	public boolean isError() {
		return this.isError;
	}

	public boolean isRecordStarted() {
		return isRecordStarted;
	}

	public XTVEvent getCurrentRecordedEvent() {
		return currentRecordedEvent;
	}

	public boolean isETPFRecieved() {
		return gotEITPF;
	}

	public Event getEvenToBeRecorded() {
		return evenToBeRecorded;
	}

	public int getChannelNumber() {
		return channelNumber;
	}

	public int getChannel_number() {
		return channel_number;
	}

	public void setChannel_number(int channelNumber) {
		channel_number = channelNumber;
	}

	public static DVBEventList generateEventList()
			throws InvalidServiceException, InvalidParameterException,
			InvalidEventFilterException {
		DVBEventList eventList = null;
		ServiceList serviceList = serviceSelector.getServiceList();
		TestLog.debug("ServiceList size is " + serviceList.size());

		if (serviceList != null && serviceList.size() > 0) {
			service = (DVBService) serviceList.elementAt(default_service_index);

			DVBEventFilter eventFilter = (DVBEventFilter) DVBEventFilter
					.getDVBEventFilter();
			TestLog.debug("Service name is : " + service.getServiceName());
			eventFilter.setEventFilterStartTime(EPGTime.getUTCCurrentTime());
			TestLog.debug("Set event filter start time");
			eventFilter.setEventFilterDuration(6 * 60 * 60);
			TestLog.debug("Set event filter Duration");
			eventList = (DVBEventList) service.getServiceEventList(eventFilter);
			TestLog.debug("Size of Event List is = " + eventList.size());
		} else {
			throw new InvalidServiceException(11, "Service list size is 0");
		}
		return eventList;
	}

	public void generateNonEmptyEventList() throws IllegalArgumentException,
			ServiceNotFoundException, InvalidLocatorException, StreamException,
			InvalidServiceException, InvalidParameterException,
			InvalidEventFilterException {

		DVBEventList nonEmptyEventList = generateEventList();
		if (nonEmptyEventList.size() == 0) {
			tuneToChannelWithRecording(false);
		} else {
			currentEventList = nonEmptyEventList;
		}
	}

	public int addEventForRecordings(Event eventToBeRecorded)
			throws InvalidParameterException, BookingException,
			ConflictException, InvalidLocatorException {
		recordHelper.registerRecordListener(this, null);
		TestLog.debug("Event name = " + eventToBeRecorded.getEventName());
		TestLog.debug("Registering record listener");
		RecordHelper recordHelper = new RecordHelper();
		TestLog.debug("Registered record listener");

		recordHelper.addXTVBooking(eventToBeRecorded,
				BookingType.SCHEDULER_RECORD);
		TestLog.debug("Booked current event for recording");

		currentRecordedEvent = (XTVEvent) XTVManager.getInstance().getXTVEvent(
				recordHelper.currLoc);
		TestLog.debug("Wait for event to be recorded");
		return WAIT_FOR_RECORDINGS;
	}

	public int tuneToChannelWithRecording(boolean doRecording)
			throws IllegalArgumentException, ServiceNotFoundException,
			InvalidLocatorException, StreamException {
		this.doRecording = doRecording;
		int waitRequired;
		siManager.monitorSITableStatus(SIManager.EIT_PF_TABLE_ID_MASK, this);
		serviceSelector = new ServiceSelector();
		serviceSelector.tuneToChannel(channel_number);
		if (doRecording) {
			waitRequired = WAIT_FOR_TUNE + WAIT_FOR_RECORDINGS;
		} else {
			waitRequired = WAIT_FOR_TUNE;
		}

		return waitRequired;
	}

	public void siTableAquired(int tableId, Vector obj) {
		if (tableId == MonitorSITableStatusListener.EIT_PF_TABLE_ID) {
			gotEITPF = true;
			TestLog.debug("GOT EIT_PF");
		}

		if (gotEITPF) {

			siManager.clearSITableStatusMonitor(EIT_PF_TABLE_ID, this);
			TestLog.debug("Current Channel Number : "
					+ serviceSelector.getCurrentChannelNumber());
			channelNumber = serviceSelector.getCurrentChannelNumber();
			try {

				currentEventList = generateEventList();
				TestLog.debug("Registered record listener");
				if (doRecording && currentEventList != null
						&& currentEventList.size() > 0) {
					evenToBeRecorded = (Event) currentEventList
							.elementAt(EventListHelper.SELECTED_EVENT_INDEX);
					recordHelper.registerRecordListener(this, null);
					addEventForRecordings(evenToBeRecorded);
					TestLog
							.debug("[EventListHelper] [siTableAquired] The size of the event list is "
									+ currentEventList.size());
					if (null != currentRecordedEvent) {
						TestLog.debug("XTV Event for booked program ");
					} else {
						TestLog.debug("Failed to book event");
					}
				}
			} catch (InvalidServiceException e) {
				TestLog.debug("Err: InvalidServiceException" + e.getMessage()
						+ e.getMessageId());
				isError = true;
				errorMessage = e.getMessage();
				errorID = e.getMessageId();
			} catch (InvalidParameterException e) {
				TestLog.debug("Err: InvalidParameterException" + e.getMessage()
						+ e.getMessageId());
				isError = true;
				errorMessage = e.getMessage();
				errorID = e.getMessageId();
			} catch (InvalidEventFilterException e) {
				TestLog.debug("Err: InvalidEventFilterException"
						+ e.getMessage() + e.getMessageId());
				isError = true;
				errorMessage = e.getMessage();
				errorID = e.getMessageId();
			} catch (BookingException e) {
				TestLog.debug("Err: BookingException" + e.getMessage()
						+ e.getMessageId());
				isError = true;
				errorMessage = e.getMessage();
				errorID = e.getMessageId();
				;
			} catch (ConflictException e) {
				TestLog.debug("Err: ConflictException" + e.getMessage()
						+ e.getMessageId());
				isError = true;
				errorMessage = e.getMessage();
				errorID = e.getMessageId();
			} catch (InvalidLocatorException e) {
				TestLog.debug("Err: InvalidLocatorException" + e.getMessage()
						+ e.getMessageId());
				isError = true;
				errorMessage = e.getMessage();
				errorID = e.getMessageId();
			}
		} else {
			TestLog.debug("Failed to get EITPF");
		}
	}

	public void recordNotification(EventLocator eventLocator, int type,
			int reason) {
		TestLog.debug("Got Record notification");
		isRecordStarted = true;
		try {
			recordHelper.deRegisterRecordListener(this, null);
		} catch (InvalidParameterException e) {
			TestLog.info("Err: InvalidParameterException" + e.getMessage()
					+ e.getMessageId());
		}
	}

	public MessageDetails getErrorDetails() {
		return (new MessageDetails(errorMessage, errorID));
	}

	public int performSuceesfulTune() {
		ServiceSelector tuner = new ServiceSelector();
		try {
			streamManager.registerListener(
					StreamListener.STREAM_STATE_LISTENER, this);
			tuner.tuneToChannel(channel_number);
		} catch (InvalidParameterException e) {
			TestLog.debug("Err: InvalidParameterException" + e.getMessage()
					+ e.getMessageId());
		} catch (IllegalArgumentException e) {
			TestLog.debug("Err: IllegalArgumentException" + e.getMessage());
		} catch (ServiceNotFoundException e) {
			TestLog.debug("Err: ServiceNotFoundException" + e.getMessage()
					+ e.getMessageId());
		} catch (InvalidLocatorException e) {
			TestLog.debug("Err: InvalidLocatorException" + e.getMessage()
					+ e.getMessageId());
		} catch (StreamException e) {
			TestLog.debug("Err: StreamException" + e.getMessage()
					+ e.getMessageId());
		}
		return 5000;
	}

	public void clearRecordings() throws InvalidParameterException {
		gotEITPF = false;
		isError = false;
		siManager.clearSITableStatusMonitor(EIT_PF_TABLE_ID, this);

		if (!isSuccessfullTune) {
			serviceSelector = new ServiceSelector();
			try {
				serviceSelector.tuneToChannel(channel_number);
			} catch (IllegalArgumentException e) {
				TestLog.info("Err: IllegalArgumentException" + e.getMessage());
			} catch (ServiceNotFoundException e) {
				TestLog.info("Err: ServiceNotFoundException" + e.getMessage()
						+ e.getMessageId());
			} catch (InvalidLocatorException e) {
				TestLog.info("Err: InvalidLocatorException" + e.getMessage()
						+ e.getMessageId());
			} catch (StreamException e) {
				TestLog.info("Err: StreamException" + e.getMessage()
						+ e.getMessageId());
			}

			if (!isRecordStarted) {
				recordHelper.deRegisterRecordListener(this, null);
			}

		}
	}

	public void streamStateChanged(int streamType, int newState) {
		TestLog.debug("Got streamchange notification Stream type" + streamType);
		TestLog.debug("Actual value" + streamType + "Expected value"
				+ StreamType.LIVE + "new state" + newState);

		if (StreamType.LIVE == streamType) {
			TestLog.debug("Set the boolean flag to true");
			isSuccessfullTune = true;
			try {
				streamManager.deRegisterListener(STREAM_STATE_LISTENER, this);
			} catch (InvalidParameterException e) {
				TestLog.info("Err: InvalidParameterException" + e.getMessage()
						+ e.getMessageId());
			}
		}

	}

	public boolean generateBlockedEventList() throws InvalidParameterException,
			ObjectNotCreatedException {
		


		ServiceListFactory serviceListFactory = null;

		EPGServiceListFilter epgServiceListFilter = null;

		CompositeServiceFilter compositeServiceFilter = null;

		TestLog.debug("Creating epgservicelistfilter");
		epgServiceListFilter = (EPGServiceListFilter) EPGServiceListFilter
				.getEPGServiceListFilter();

		TestLog.debug("Setting networktype broadcaster network");
		epgServiceListFilter
				.setNetworkType(EPGServiceListFilter.NETWORK_TYPE_BROADCASTER_NETWORK);

		TestLog.debug("Setting List type AUTO");
		epgServiceListFilter.setListType(EPGServiceListFilter.LIST_TYPE_AUTO);

		TestLog.debug("Set block");
		epgServiceListFilter.setBlock(EPGServiceListFilter.BLOCK);

		TestLog.debug("Create composite filter");
		compositeServiceFilter = CompositeServiceFilter
				.getCompositeServiceFilter();

		TestLog.debug("Add epgserviceservicefilter to composite filter");
		boolean isAdded = compositeServiceFilter.add(epgServiceListFilter);

		if (!isAdded) {
			TestLog
					.debug("epgservicefilter not added to compositeservicefilter");
			return false;
		}

		TestLog.debug("Create servicelistfactory");
		serviceListFactory = ServiceListFactory.getInstance();

		TestLog.debug("Get epgservicelist");
		blockedServiceList = serviceListFactory
				.getEPGServiceList(compositeServiceFilter);

		return true;
	}

}


