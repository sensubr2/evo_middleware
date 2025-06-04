package com.nds.droid.app.testcases.StandBy;

/*  Copyright (c) 2009  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 *  Project Name            :   NDS Core EPG Engine
 *  Task/Module Name        :   StnadBy
 *  File Name               :   TestCase3.java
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

/* TestCase to check for the last viewed channel when the STB is tuned to a pure_interactive service, then goes to StandBy mode and comes back from Stand-by*/

public class TestCase3 extends TestCase implements StreamStateListener {

	ServiceSelector pureIntractiveserviceSelector = null;

	ServiceSelector tvServiceSelector = null;

	SystemManager systemManager = null;

	StreamManager streamManager = null;

	ServiceList pureintractiveServiceList = null;

	ServiceList tvServiceList = null;

	DVBService dvbService = null;

	Stream stream = null;

	Listener listener = null;

	int channelNumber = -1;

	int intractiveChannelNumber = -1;

	boolean status = true;

	boolean notification = false;

	boolean tuneStatus = false;

	TestCaseParam tcp = null;

	int tvServiceFilter = DVBServiceFilter.SVC_TYPE_DIGITAL_TV_MASK;

	int pureIntractiveServiceFilter = DVBServiceFilter.SVC_TYPE_PURE_INTERACTIVE_MASK;

	public boolean init(String sequenceId, TestCaseParam param) {

		TestLog.debug("Inside init");
		pureIntractiveserviceSelector = new ServiceSelector();
		tvServiceSelector = new ServiceSelector();
		systemManager = SystemManager.getInstance();
		streamManager = StreamManager.getInstance();
		tcp = param;

		try {

			TestLog.debug("Tuning to digital TV service:");
			tvServiceList = tvServiceSelector
					.createServiceList(tvServiceFilter);
			if (tvServiceList.size() > 0) {
				tvServiceSelector.tuneToChannelByIndex(0);
				channelNumber = tvServiceSelector.getCurrentChannelNumber();
				TestLog.debug("current TV channel number:" + channelNumber);

				TestLog.debug("Registering listener :");
				streamManager.registerListener(
						StreamListener.STREAM_STATE_LISTENER,
						listener = new Listener());
				stall(10000);

			} else {
				TestLog.debug("TV service list is empty:");
				status = false;
			}

		} catch (FeatureNotSupportedException e) {

			TestLog.debug("FeatureNotSupportedException");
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
		} catch (Exception e) {
			TestLog.debug("General Exception");
			status = false;
		}

		return status;
	}

	public void execute() {

		TestLog.debug("Inside execute");
		if (tuneStatus == true) {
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

							tvServiceSelector.tuneToChannel(channelNumber);
							stall(30000);

						} else {
							TestLog
									.debug("Failed to set the STB mode to normal");
							setResult(FAIL);
						}
					} else {
						TestLog
								.debug("STB is not in Standby mode failing The TestCase");
						setResult(FAIL);
					}
				} else {
					TestLog
							.debug("STB is not in normal mode failing The TestCase");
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

			} catch (Exception e) {
				TestLog.debug("General Exception");
				e.printStackTrace();
				setResult(FAIL);

			}
		} else {
			TestLog.debug("Tuning failed So TestCase Failed");
			setResult(FAIL);
		}
	}

	public class Listener implements StreamStateListener {

		public void streamStateChanged(int streamType, int newState) {

			if (notification == false) {
				TestLog
						.debug("got notification for first Listener when it tuned to TV service:");

				if ((newState == STREAM_STARTED)
						&& (streamType == StreamType.LIVE)) {

					notification = true;
					TestLog.debug("tunning to pure intractive channel");
					try {
						pureintractiveServiceList = pureIntractiveserviceSelector
								.createServiceList(pureIntractiveServiceFilter);
						TestLog.debug("servicelist size():"
								+ pureintractiveServiceList.size());
						if (pureintractiveServiceList.size() > 0) {
							pureIntractiveserviceSelector
									.tuneToChannelByIndex(0);
							intractiveChannelNumber = pureIntractiveserviceSelector
									.getCurrentChannelNumber();
							TestLog
									.debug("current channel number of pure intractive service :"
											+ intractiveChannelNumber);
							stall(5000);
							tuneStatus = true;
							TestLog.debug("deregistering the first listener:");
							streamManager.deRegisterListener(
									StreamListener.STREAM_STATE_LISTENER,
									listener);

						} else {
							TestLog.debug("Service List is Empty :");
							tuneStatus = false;
						}
					} catch (Exception e) {
						TestLog.debug("General Exception :");
						tuneStatus = false;
					}

				} else {
					TestLog.debug("newState and streamType :" + newState + ","
							+ streamType);
				}
			} else {
				TestLog.debug("unexpected callback in the first listner :");
			}
		}

	}

	public void streamStateChanged(int streamType, int newState) {

		if ((newState == STREAM_STARTED) && (streamType == StreamType.LIVE)) {

			TestLog
					.debug("got streamStarted notification for TV channel after come back from standby:");
			try {
				stream = (Stream) streamManager.getStream();
				dvbService = (DVBService) stream.getService();
				if (channelNumber == dvbService.getServiceChannelNumber()) {
					TestLog.debug("got expected channel So testcase Passed:");
					setResult(PASS);
					stall(0);
				} else {
					TestLog
							.debug("did not expected channel So testcase Failed and channel number:"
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

		TestLog.debug("Inside uninit");

		try {

			if (tuneStatus != true) {
				TestLog.debug("deregistering first Listner:");
				streamManager.deRegisterListener(
						StreamListener.STREAM_STATE_LISTENER, listener);
			}
			TestLog.debug("deregistering second Listner:");
			streamManager.deRegisterListener(
					StreamListener.STREAM_STATE_LISTENER, this);

		} catch (Exception e) {
			TestLog.debug("got General Exception:");
		}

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

		pureIntractiveserviceSelector = null;

		systemManager = null;

		streamManager = null;

		pureintractiveServiceList = null;

		tvServiceList = null;

		tvServiceSelector = null;

		dvbService = null;

		stream = null;

	}
}
