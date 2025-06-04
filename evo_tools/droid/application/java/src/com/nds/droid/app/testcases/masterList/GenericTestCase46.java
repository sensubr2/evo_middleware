/* ***************************************************************************
 *  Copyright (c) 2009  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 *  Project Name            :   NDS Core EPG Engine
 *  Task/Module Name        :   com.nds.droid.app.testcases.masterList
 *  File Name               :   GenericTestCase44.java
 *  Author                  :   Prathik R
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.masterList;

import com.nds.core.ObjectNotCreatedException;
import com.nds.droid.app.helper.RecordHelper;
import com.nds.droid.app.helper.ServiceListHelper;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.app.helper.TimerListener;
import com.nds.droid.app.helper.TimerManager;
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
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.BookingType;
import com.nds.epg.xtvsi.RecordListener;
import com.nds.epg.xtvsi.RecordNotificationType;
import com.nds.epg.xtvsi.rcm.ConflictException;

/**
 * Get the service list using master list and verify the if the events from
 * retrieved service can be recorded
 * 
 * @author prathikr
 * 
 */
public class GenericTestCase46 extends TestCase implements RecordListener,
		TimerListener {

	ServiceListHelper serviceListHelper = new ServiceListHelper();
	private EPGServiceList availableDigitalServices;
	private RecordHelper recordHelper = new RecordHelper();
	private boolean recordNotificationRecieved;
	private ServiceSelector serviceSelector = new ServiceSelector();
	private int firstChannel = 101;
	private int secondChannel = 102;

	public boolean init(String sequenceId, TestCaseParam param) {
		boolean errorConditionReached = true;
		try {
			availableDigitalServices = serviceListHelper
					.getDigitalTvServiceList();
			errorConditionReached = availableDigitalServices.size() <= 0 ? true
					: false;
			serviceSelector.tuneToChannel(firstChannel);
			stall(30 * 1000);
		} catch (InvalidParameterException e) {
			TestLog.info("Err: InvalidParameterException" + e.getMessage()
					+ e.getMessageId());
			setResult(FAIL);

		} catch (ObjectNotCreatedException e) {
			TestLog.info("Err: ObjectNotCreatedException" + e.getMessage());
			setResult(FAIL);

		} catch (IllegalArgumentException e) {
			TestLog.info("Err: IllegalArgumentException" + e.getMessage());
			setResult(FAIL);

		} catch (ServiceNotFoundException e) {
			TestLog.info("Err: ServiceNotFoundException" + e.getMessage()
					+ e.getMessageId());
			setResult(FAIL);

		} catch (InvalidLocatorException e) {
			TestLog.info("Err: InvalidLocatorException" + e.getMessage()
					+ e.getMessageId());
			setResult(FAIL);

		} catch (StreamException e) {
			TestLog.info("Err: StreamException" + e.getMessage()
					+ e.getMessageId());
			setResult(FAIL);

		}
		return !errorConditionReached;
	}

	public void execute() {
		try {
			DVBEventList eventList = getEventList();
			if (eventList != null && eventList.size() > 0) {
				Event eventToBeRecorded = (Event) eventList.elementAt(0);
				recordHelper.registerRecordListener(this, null);
				recordHelper.addXTVBooking(eventToBeRecorded,
						BookingType.SCHEDULER_RECORD);
				stall(20 * 1000);
			}
		} catch (InvalidServiceException e) {
			TestLog.info("Err: InvalidServiceException" + e.getMessage()
					+ e.getMessageId());
			setResult(FAIL);

		} catch (InvalidParameterException e) {
			TestLog.info("Err: InvalidParameterException" + e.getMessage()
					+ e.getMessageId());
			setResult(FAIL);

		} catch (InvalidEventFilterException e) {
			TestLog.info("Err: InvalidEventFilterException" + e.getMessage()
					+ e.getMessageId());
			setResult(FAIL);

		} catch (BookingException e) {
			TestLog.info("Err: BookingException" + e.getMessage()
					+ e.getMessageId());
			setResult(FAIL);

		} catch (ConflictException e) {
			TestLog.info("Err: ConflictException" + e.getMessage()
					+ e.getMessageId());
			setResult(FAIL);

		}

	}

	public void unInit() {
		availableDigitalServices.destroy();
		if (recordNotificationRecieved) {
			setResult(PASS);

		} else {
			TestLog
					.debug("[GenericTestCase46] [unInit] failed to recieve record notification");
			setResult(FAIL);
		}
		try {
			recordHelper.deRegisterRecordListener(this, null);
		} catch (InvalidParameterException e) {
			TestLog.info("Err: InvalidParameterException" + e.getMessage()
					+ e.getMessageId());
			setResult(FAIL);

		}
	}

	public DVBEventList getEventList() throws InvalidServiceException,
			InvalidParameterException, InvalidEventFilterException {
		DVBEventList eventList = null;

		TestLog.debug("availableDigitalServices size is "
				+ availableDigitalServices.size());

		if (availableDigitalServices != null
				&& availableDigitalServices.size() > 0) {
			DVBService serviceToBeRecorded = (DVBService) availableDigitalServices
					.get(0);

			DVBEventFilter eventFilter = (DVBEventFilter) DVBEventFilter
					.getDVBEventFilter();
			TestLog.debug("Service name is : "
					+ serviceToBeRecorded.getServiceName());
			eventFilter.setEventFilterStartTime(EPGTime.getUTCCurrentTime());
			TestLog.debug("Set event filter start time");
			eventFilter.setEventFilterDuration(6 * 60 * 60);
			TestLog.debug("Set event filter Duration");
			eventList = (DVBEventList) serviceToBeRecorded
					.getServiceEventList(eventFilter);
			TestLog.debug("Size of Event List is = " + eventList.size());
		} else {
			throw new InvalidServiceException(11, "Service list size is 0");
		}
		return eventList;
	}

	public void recordNotification(EventLocator eventLocator, int type,
			int reason) {
		TestLog
				.debug("[GenericTestCase46] [recordNotification] Record Notification recieved"
						+ type);
		if (type == RecordNotificationType.RECORD_STARTED) {
			recordNotificationRecieved = true;
		}

		TimerManager timerManager = TimerManager.getInstace();
		try {
			serviceSelector.tuneToChannel(secondChannel);
			timerManager.registerTimerListener(this);

			// Make sure there are no timing issues wait for 10 seconds before
			// going to next test case
			timerManager.setWaitTime(10 * 1000);
		} catch (InvalidParameterException e) {
			TestLog.info("Err: InvalidParameterException" + e.getMessage()
					+ e.getMessageId());
			setResult(FAIL);

		} catch (IllegalArgumentException e) {
			TestLog.info("Err: IllegalArgumentException" + e.getMessage());
			setResult(FAIL);

		} catch (ServiceNotFoundException e) {
			TestLog.info("Err: ServiceNotFoundException" + e.getMessage()
					+ e.getMessageId());
			setResult(FAIL);

		} catch (InvalidLocatorException e) {
			TestLog.info("Err: InvalidLocatorException" + e.getMessage()
					+ e.getMessageId());
			setResult(FAIL);

		} catch (StreamException e) {
			TestLog.info("Err: StreamException" + e.getMessage()
					+ e.getMessageId());
			setResult(FAIL);

		}
	}

	public void waitTimeComplete() {
		stall(0);
	}
}
