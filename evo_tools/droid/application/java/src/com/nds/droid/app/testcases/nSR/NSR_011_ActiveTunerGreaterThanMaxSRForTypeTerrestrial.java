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
 *  File Name               :   NSR_011_ActiveTunerGreaterThanMaxSRForTypeTerrestrial.java
 *  Author                  :   Ranjeet kumar
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.nSR;

import com.nds.core.iXTV.xtvsi.IRecordReasonCode;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.stream.StreamException;
import com.nds.epg.stream.StreamManager;
import com.nds.epg.stream.StreamStateListener;
import com.nds.epg.stream.StreamType;
import com.nds.epg.system.FrontEndConfiguration;
import com.nds.epg.system.SystemManager;
import com.nds.epg.system.persistentstore.PersistentStoreException;
import com.nds.epg.system.transportstream.FrontEndType;

/* TestCase Description -
 * [Steps]-
 * 1. Set active tuner more than max simultaneous recording of fronted type "Terrestrial" 
 * 2. it should throw Exception 
 */
public class NSR_011_ActiveTunerGreaterThanMaxSRForTypeTerrestrial extends
		TestCase implements StreamStateListener {
	private StreamManager streamManager = null;
	private SystemManager systemManager = null;
	private FrontEndConfiguration frontEndConfigurationForTerrestrial = null;
	private boolean isReturn;
	private boolean resultStatus;
	private boolean streamStatus = true;
	private int nOfMaxSR = 1;
	private int nOfActiveTuner = 2;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog
				.info("NSR_011_ActiveTunerGreaterThanMaxSRForTypeTerrestrial : init() start");

		streamManager = StreamManager.getInstance();
		systemManager = SystemManager.getInstance();

		try {
			// registering stream state changed using registerListener() API
			streamManager.registerListener(STREAM_STATE_LISTENER, this);
			isReturn = true;
		} catch (InvalidParameterException e) {
			TestLog.info("InvalidParameterException in registerListener() : "
					+ e.getMessageId());
			resultStatus = false;
			stall(nSRSuite.WAIT_CLEAR_TIME);
			isReturn = false;
		}
		return isReturn;
	}

	public void execute() {
		TestLog
				.info("NSR_011_ActiveTunerGreaterThanMaxSRForTypeTerrestrial : execute() start");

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
				resultStatus = false;
				stall(nSRSuite.WAIT_CLEAR_TIME);
			} catch (StreamException e) {
				TestLog.info("StreamException in enableStream() : "
						+ e.getMessageId());
				resultStatus = false;
				stall(nSRSuite.WAIT_CLEAR_TIME);
			}
			streamStatus = false;
		}
	}

	// get stream notification
	public void streamStateChanged(int streamType, int newState) {
		TestLog
				.info("NSR_011_ActiveTunerGreaterThanMaxSRForTypeTerrestrial : streamStateChanged() streamType is "
						+ streamType + " and newState is " + newState);

		if ((streamType == StreamType.ALL)
				&& (newState == StreamStateListener.STREAM_STOPPED)) {
			TestLog
					.info("NSR_011_ActiveTunerGreaterThanMaxSRForTypeTerrestrial : streamStateChanged() inside STREAM_STOPPED");

			try {
				/*
				 * getting frontEndConfiguration For Terrestrial using
				 * getFrontEndConfiguration()API
				 */
				frontEndConfigurationForTerrestrial = systemManager
						.getFrontEndConfiguration(FrontEndType.TERRESTRIAL);

			} catch (PersistentStoreException e) {
				TestLog
						.info("PersistentStoreException in getFrontEndConfiguration() : "
								+ e.getExceptionID());
				resultStatus = false;
				stall(nSRSuite.WAIT_CLEAR_TIME);
			}

			TestLog
					.info("NSR_011_ActiveTunerGreaterThanMaxSRForTypeTerrestrial : streamStateChanged() Before setting, MaxSR for Terrestrial is "
							+ frontEndConfigurationForTerrestrial.getMaxSR());

			/*
			 * setting max SR and number of active tuners in
			 * frontEndConfiguration object
			 */
			frontEndConfigurationForTerrestrial.setMaxSR(nOfMaxSR);

			frontEndConfigurationForTerrestrial
					.setNumberOfActiveTuners(nOfActiveTuner);

			try {
				/*
				 * setting frontEndConfiguration object in nvram using
				 * setFrontEndConfiguration() API
				 */
				systemManager
						.setFrontEndConfiguration(frontEndConfigurationForTerrestrial);
				resultStatus = false;
			} catch (PersistentStoreException e1) {
				TestLog
						.info("PersistentStoreException in setFrontEndConfiguration() : "
								+ e1.getExceptionID());
				resultStatus = true;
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
				streamManager.enableStream(true, IRecordReasonCode.OK,
						StreamManager.ENABLED_TYPE_ALL);
				stall(nSRSuite.PVR_ENABLE_DISABLE_TIME);
			} catch (IllegalArgumentException e) {
				TestLog.info("IllegalArgumentException in enableStream() : "
						+ e.getMessage());
				resultStatus = false;
				stall(nSRSuite.WAIT_CLEAR_TIME);
			} catch (StreamException e) {
				TestLog.info("StreamException in enableStream() : "
						+ e.getMessageId());
				resultStatus = false;
				stall(nSRSuite.WAIT_CLEAR_TIME);
			}

		} else if ((streamType == StreamType.ALL)
				&& (newState == StreamStateListener.STREAM_STARTED)) {
			TestLog
					.info("NSR_011_ActiveTunerGreaterThanMaxSRForTypeTerrestrial : streamStateChanged() inside STREAM_STARTED");

			streamStatus = true;
			stall(nSRSuite.WAIT_CLEAR_TIME);
		} else if (newState == StreamStateListener.STREAM_START_FAILED) {
			TestLog
					.info("NSR_011_ActiveTunerGreaterThanMaxSRForTypeTerrestrial : streamStateChanged() inside STREAM_START_FAILED");

			resultStatus = false;
			stall(nSRSuite.WAIT_CLEAR_TIME);
		} else {

		}
	}

	public void unInit() {
		TestLog
				.info("NSR_011_ActiveTunerGreaterThanMaxSRForTypeTerrestrial : unInit() start");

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
				resultStatus = false;
				stall(nSRSuite.WAIT_CLEAR_TIME);
			} catch (StreamException e) {
				TestLog.info("StreamException in enableStream() : "
						+ e.getMessageId());
				resultStatus = false;
				stall(nSRSuite.WAIT_CLEAR_TIME);
			}
		}

		try {
			// deregister stream state changed using deRegisterListener() API
			streamManager.deRegisterListener(STREAM_STATE_LISTENER, this);
		} catch (InvalidParameterException e) {
			TestLog.info("InvalidParameterException in deRegisterListener() : "
					+ e.getMessageId());
			resultStatus = false;
			stall(nSRSuite.WAIT_CLEAR_TIME);
		}

		if (resultStatus) {
			TestLog
					.info("NSR_011_ActiveTunerGreaterThanMaxSRForTypeTerrestrial : unInit() it satisfies all requirement");

			setResult(PASS);
		} else {
			TestLog
					.info("NSR_011_ActiveTunerGreaterThanMaxSRForTypeTerrestrial : unInit() it does not satisfie all requirement");

			setResult(FAIL);
		}

		systemManager = null;
		streamManager = null;
		frontEndConfigurationForTerrestrial = null;
	}

}
