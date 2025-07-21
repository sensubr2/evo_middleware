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
import com.nds.droid.app.helper.CFGDataHelper;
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
import com.nds.epg.si.service.ServiceNotFoundException;
import com.nds.epg.si.service.Service;
import com.nds.epg.si.service.ServiceList;
import com.nds.epg.si.service.ServiceLocator;
import com.nds.epg.stream.Stream;
import com.nds.epg.stream.StreamException;
import com.nds.epg.stream.StreamListener;
import com.nds.epg.stream.StreamManager;
import com.nds.epg.stream.StreamStateListener;
import com.nds.epg.stream.StreamType;

/** Zap from one channel to another channel of home_TS */

public class ZapFromOneChannelToAnotherChannelInHomeTS extends TestCase {

	private int tsId = -1;

	private int tsTunedId = -1;

	private TestCaseParam tcp = null;

	boolean status = false;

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

	private int actTsSdClrSevice = 0;

	public boolean init(String sequenceId, TestCaseParam param) {

		TestLog.debug("Inside init");
		tcp = param;

		siManager = SIManager.getInstance();

		streamManager = StreamManager.getInstance();

		serviceSelector = new ServiceSelector();

		listener = new Listener();

		CFGDataHelper cfgHelper = new CFGDataHelper();
		actTsSdClrSevice = cfgHelper.getActTS_SD_CLR_Service();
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

			TestLog.debug("ZapFromOneChannelToAnotherChannelInHomeTS, init"
				+ ", tuning to channel no: " + actTsSdClrSevice);
			serviceSelector.tuneToChannel(actTsSdClrSevice);

			stream = streamManager.getStream();

			dvbseviceLocatorLive = (DVBServiceLocator) stream
					.getServiceLocator();

			tsTunedId = dvbseviceLocatorLive.getTransportStreamId();
			TestLog.debug("GOT TS_ID of currently tuned sevice:" + tsTunedId);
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

					stall(5000);

					status = true;

					break;
				}
			}

		} catch (InvalidParameterException e) {

			TestLog.debug("InvalidParameterException");
			e.printStackTrace();

		} catch (ServiceNotFoundException e) {
			TestLog.debug("ServiceNotFoundException is occured !!!!!"
				+ e.getMessageId());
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

		if (!status)

			setResult(FAIL);

	}

	public class Listener implements StreamStateListener {

		public void streamStateChanged(int streamType, int newState) {
			TestLog.debug("Inside TestCase1 Listener");

			if ((newState == STREAM_STARTED) && (streamType == StreamType.LIVE)) {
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
