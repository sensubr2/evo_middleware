package com.nds.droid.app.testcases.StandBy;

/* ***************************************************************************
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
 *  Task/Module Name        :   StandBy
 *  File Name               :   TestCase2.java
 *  Author                  :   SINDHU RAJ G
 *
 *****************************************************************************
 */

import com.nds.core.FeatureNotSupportedException;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.si.service.DVBService;
import com.nds.epg.si.service.DVBServiceFilter;
import com.nds.epg.si.service.InvalidServiceFilterException;
import com.nds.epg.si.service.Service;
import com.nds.epg.si.service.ServiceList;
import com.nds.epg.si.service.ServiceNotFoundException;
import com.nds.epg.stream.Stream;
import com.nds.epg.stream.StreamException;
import com.nds.epg.stream.StreamListener;
import com.nds.epg.stream.StreamManager;
import com.nds.epg.stream.StreamStateListener;
import com.nds.epg.stream.StreamType;
import com.nds.epg.system.SystemManager;
import com.nds.epg.system.persistentstore.PersistentStoreException;

/* TestCase to check for the last viewed channel when the STB is tuned to a Digital Radio service, then goes to StandBy mode and comes back from Stand-by*/

public class TestCase2 extends TestCase implements StreamStateListener {

	private ServiceSelector serviceSelector = null;

	ServiceList serviceList = null;

	Stream stream = null;

	StreamManager streamManager = null;

	Service service = null;

	SystemManager systemManager = null;

	DVBService dvbService = null;

	int serviceFilter = DVBServiceFilter.SVC_TYPE_DIGITAL_RADIO_MASK;

	private int channelNumber = -1;

	boolean status = true;

	public boolean init(String sequenceId, TestCaseParam param) {

		TestLog.debug("Inside init");
		serviceSelector = new ServiceSelector();
		systemManager = SystemManager.getInstance();
		streamManager = StreamManager.getInstance();

		try {

			serviceList = serviceSelector.createServiceList(serviceFilter);

			if (serviceList.size() > 0) {

				serviceSelector.tuneToChannelByIndex(0);
				stall(5000);
				channelNumber = serviceSelector.getCurrentChannelNumber();
				TestLog.debug("channel no:" + channelNumber);

			} else {
				TestLog.debug("servicelist is empty");
				status = false;
			}

		} catch (FeatureNotSupportedException e) {

			TestLog.debug("FeatureNotSupportedException");
			e.printStackTrace();
			status = false;

		} catch (InvalidParameterException e) {

			TestLog.debug("InvalidParameterException");
			e.printStackTrace();
			status = false;

		} catch (InvalidServiceFilterException e) {

			TestLog.debug("InvalidServiceFilterException");
			e.printStackTrace();
			status = false;

		} catch (InvalidLocatorException e) {

			TestLog.debug("InvalidLocatorException");
			e.printStackTrace();
			status = false;

		} catch (StreamException e) {

			TestLog.debug("StreamException");
			e.printStackTrace();
			status = false;

		} catch (IllegalArgumentException e) {

			TestLog.debug("IllegalArgumentException");
			e.printStackTrace();
			status = false;

		} catch (ServiceNotFoundException e) {

			TestLog.debug("ServiceNotFoundException");
			e.printStackTrace();
			status = false;

		}

		return status;
	}

	public void execute() {

		TestLog.debug("Inside execute");

		try {

			if (systemManager.getSTBOperatingMode() == SystemManager.OPERATING_MODE_NORMAL) {
				TestLog.debug("Now STB in Normal Mode");
				Stream currentStream = streamManager.getStream();
				currentStream.stop();
				systemManager
						.setSTBOperatingMode(SystemManager.OPERATING_MODE_STANDBY);
				if (systemManager.getSTBOperatingMode() == SystemManager.OPERATING_MODE_STANDBY) {
					TestLog.debug("Now STB in StandBy Mode");
					systemManager
							.setSTBOperatingMode(SystemManager.OPERATING_MODE_NORMAL);

					if (systemManager.getSTBOperatingMode() == SystemManager.OPERATING_MODE_NORMAL) {
						TestLog
								.debug("Now STB come back from StandBy mode to Normal Mode");

						TestLog.debug("registering stream state listner:");
						streamManager.registerListener(
								StreamListener.STREAM_STATE_LISTENER, this);

						serviceSelector.tuneToChannel(channelNumber);
						stall(30000);

					} else {
						TestLog.debug("Failed to set the STB mode to normal");
						setResult(FAIL);
					}
				} else {
					TestLog.debug("STB is not in Standby mode");
					setResult(FAIL);
				}
			} else {
				TestLog.debug("STB is not in normal mode");
				setResult(FAIL);
			}

		} catch (PersistentStoreException e) {

			TestLog.debug("PersistentStoreException");
			e.printStackTrace();
			setResult(FAIL);

		} catch (InvalidParameterException e) {

			TestLog.debug("InvalidParameterException");
			e.printStackTrace();
			setResult(FAIL);

		} catch (StreamException e) {

			TestLog.debug("StreamException");
			e.printStackTrace();
			setResult(FAIL);
		} catch (IllegalArgumentException e) {
			TestLog.debug("Err: IllegalArgumentException" + e.getMessage());
			setResult(FAIL);

		} catch (ServiceNotFoundException e) {
			TestLog.debug("Err: ServiceNotFoundException" + e.getMessage()
					+ e.getMessageId());
			setResult(FAIL);

		} catch (InvalidLocatorException e) {
			TestLog.debug("Err: InvalidLocatorException" + e.getMessage()
					+ e.getMessageId());
			setResult(FAIL);

		}

	}

	public void streamStateChanged(int streamType, int newState) {

		if ((newState == STREAM_STARTED) && (streamType == StreamType.LIVE)) {

			TestLog.debug("got streamStarted notification:");
			try {
				stream = (Stream) streamManager.getStream();
				dvbService = (DVBService) stream.getService();
				if (channelNumber == dvbService.getServiceChannelNumber()) {
					TestLog.debug("got expected channel So testcase Passed:");
					setResult(PASS);
					stall(0);
				} else {
					TestLog
							.debug("did not get expected channel So testcase Failed and channel number:"
									+ dvbService.getServiceChannelNumber());
					setResult(FAIL);
				}
			} catch (StreamException e) {
				TestLog.debug("StreamException");
				setResult(FAIL);
			}
		} else {
			TestLog.debug("did not get streamStarted notification:");
		}
	}

	public void unInit() {

		try {
			if (systemManager.getSTBOperatingMode() == SystemManager.OPERATING_MODE_STANDBY) {
				systemManager
						.setSTBOperatingMode(SystemManager.OPERATING_MODE_NORMAL);
			}
		} catch (PersistentStoreException e) {
			TestLog.debug("Err: PersistentStoreException" + e.getMessage());
		} catch (InvalidParameterException e) {
			TestLog.debug("Err: InvalidParameterException" + e.getMessage()
					+ e.getMessageId());
		}

		try {
			streamManager.deRegisterListener(
					StreamListener.STREAM_STATE_LISTENER, this);

		} catch (Exception e) {
			TestLog.debug("got General Exception:");
		}

		TestLog.debug("Inside uninit");

		serviceList = null;

		serviceSelector = null;

		service = null;

		systemManager = null;

		streamManager = null;

		dvbService = null;
	}
}
