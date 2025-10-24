/* ***************************************************************************
 *  Copyright (c) Synamedia Limited 2025.
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * Synamedia Limited and may not be used except in accordance with the terms
 * of the licence that you have entered into with Synamedia Limited.
 * Use of this material without an express license from Synamedia Limited
 * shall be an infringement of copyright and any other intellectual
 * property rights that may be incorporated with this material.
 */

 /**
  *
  *  Project Name            :   droid
  *  Task/Module Name        :   ChannelZapping
  *  File Name               :   ZapFromOneChannelToAnotherChannelInHomeTS.java
  *  Author                  :   Devendhiran S
  *
  *****************************************************************************
 */
package com.nds.droid.app.testcases.ChannelZapping;

import com.nds.core.FeatureNotSupportedException;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.si.SIManager;
import com.nds.epg.si.service.DVBServiceFilter;
import com.nds.epg.si.service.DVBServiceLocator;
import com.nds.epg.si.service.InvalidServiceFilterException;
import com.nds.epg.si.service.Service;
import com.nds.epg.si.service.ServiceList;
import com.nds.epg.si.service.ServiceLocator;
import com.nds.epg.stream.Stream;
import com.nds.epg.stream.StreamException;
import com.nds.epg.stream.StreamListener;
import com.nds.epg.stream.StreamManager;
import com.nds.epg.stream.StreamStateListener;
import com.nds.epg.stream.StreamType;
import com.nds.epg.droid.DroidConfig;

/** Zap from one channel to another channel of home_TS */

public class ZapFromOneChannelToAnotherChannelInHomeTS extends TestCase {

	private int tsId = -1;

	private int tsTunedId = -1;

	private TestCaseParam tcp = null;

	boolean status = false;

	boolean streamStarted = false;

	DVBServiceLocator dvbserviceLocator = null;

	DVBServiceLocator dvbseviceLocatorLive = null;

	SIManager siManager = null;

	StreamManager streamManager = null;

	Stream stream = null;

	ServiceList serviceList = null;

	Service service = null;

	ServiceLocator serviceLocator = null;

	private ServiceSelector serviceSelector = null;

	Listener listener = null;

	private int homeTransportStreamId = 0;

	public boolean init(String sequenceId, TestCaseParam param) {

		TestLog.debug("Inside init");
		tcp = param;

		siManager = SIManager.getInstance();

		streamManager = StreamManager.getInstance();

		serviceSelector = new ServiceSelector();

		listener = new Listener();

		// Read homeTransportStreamId from droid.cfg
		try {
			DroidConfig drcfg = new DroidConfig();
			drcfg.openDroidCfgFile();
			homeTransportStreamId = drcfg.getInteger("TRANSPORT_STREAM_ID", "HOME_TS_ID");
			drcfg.closeFile();
			TestLog.debug("Successfully read HOME_TS_ID from droid.cfg: " + homeTransportStreamId);
		} catch (Exception e) {
			TestLog.debug("Failed to read HOME_TS_ID from droid.cfg, will use current service's TS: " + e.getMessage());
			e.printStackTrace();
			homeTransportStreamId = 0; // Mark as invalid, will use current logic
		}

		return true;
	}

	public void execute() {

		int serviceFilter = DVBServiceFilter.SVC_TYPE_ALL_MASK;
		try {

			TestLog.debug("Inside execute");

			serviceList = serviceSelector.createServiceList(serviceFilter);

			service = (Service) serviceList.getCurrentElement();

			serviceLocator = service.getServiceLocator();

			streamManager = StreamManager.getInstance();

		// First tune: check if we should use homeTransportStreamId from config
		if (homeTransportStreamId != 0) {
			// Successfully read from config, search for service with that TS
			TestLog.debug("Searching for first service with HOME_TS from config: " + homeTransportStreamId);
			boolean foundService = false;

			// Check current service first
			dvbserviceLocator = (DVBServiceLocator) serviceLocator;
			if (dvbserviceLocator.getTransportStreamId() == homeTransportStreamId) {
				TestLog.debug("Current service matches HOME_TS: " + homeTransportStreamId);
				foundService = true;
			} else {
				// Search through service list
				while (serviceList.hasNext()) {
					service = (Service) serviceList.next();
					dvbserviceLocator = (DVBServiceLocator) service.getServiceLocator();
					if (dvbserviceLocator.getTransportStreamId() == homeTransportStreamId) {
						serviceLocator = service.getServiceLocator();
						TestLog.debug("Found service with HOME_TS: " + homeTransportStreamId + ", serviceId: " + dvbserviceLocator.getServiceId());
						foundService = true;
						break;
					}
				}
				// Reset service list for second tune search
				serviceList = serviceSelector.createServiceList(serviceFilter);
			}

			if (!foundService) {
				TestLog.debug("No service found with HOME_TS: " + homeTransportStreamId + ", using current service");
			}
		}

		streamManager.tune(serviceLocator, true);
		stall(15000);

			stream = streamManager.getStream();

			dvbseviceLocatorLive = (DVBServiceLocator) stream
					.getServiceLocator();

			tsTunedId = dvbseviceLocatorLive.getTransportStreamId();
			TestLog.debug("First tune completed, transportStreamId: " + tsTunedId);

			while (serviceList.hasNext()) {

				service = (Service) serviceList.next();

				dvbserviceLocator = (DVBServiceLocator) service
						.getServiceLocator();

				tsId = dvbserviceLocator.getTransportStreamId();

				TestLog.debug("GOT TS_ID of next sevice:" + tsId);

				if (tsId == tsTunedId) {

					serviceLocator = service.getServiceLocator();

					streamManager.tune(serviceLocator, true);

					streamManager.registerListener(
							StreamListener.STREAM_STATE_LISTENER, listener);

					stall(15000);

					status = true;

					break;
				}
			}

		} catch (InvalidParameterException e) {

			TestLog.debug("InvalidParameterException");
			e.printStackTrace();

		} catch (FeatureNotSupportedException e) {

			TestLog.debug("FeatureNotSupportedException");
			e.printStackTrace();

		} catch (InvalidServiceFilterException e) {

			TestLog.debug("InvalidServiceFilterException");
			e.printStackTrace();

		} catch (InvalidLocatorException e) {

			TestLog.debug("InvalidLocatorException");
			e.printStackTrace();

		} catch (StreamException e) {

			TestLog.debug("StreamException:" + e.getMessageId());
			e.printStackTrace();
		}

		if (!status) {
			TestLog.debug("No service found in the same TS");
			setResult(FAIL);
		} else if (!streamStarted) {
			TestLog.debug("Service found and tuned but STREAM_STARTED not received within timeout");
			setResult(FAIL);
		}

	}

	public class Listener implements StreamStateListener {

		public void streamStateChanged(int streamType, int newState) {
			TestLog.debug("Inside TestCase1 Listener");

			if ((newState == STREAM_STARTED) && (streamType == StreamType.LIVE)) {
				TestLog.debug("STREAM_STARTED received - setting test result to PASS");
				streamStarted = true;
				setResult(PASS);
			}
		}
	}

	public void unInit() {

		TestLog.debug("Inside unInit");

		try {

			streamManager.deRegisterListener(
					StreamListener.STREAM_STATE_LISTENER, listener);

		} catch (Exception e) {
			TestLog.debug("got General Exception:");
		}

		serviceSelector = null;

		tcp = null;

		streamManager = null;

		siManager = null;

		serviceList = null;

		dvbseviceLocatorLive = null;

		dvbserviceLocator = null;

		service = null;
	}

}
