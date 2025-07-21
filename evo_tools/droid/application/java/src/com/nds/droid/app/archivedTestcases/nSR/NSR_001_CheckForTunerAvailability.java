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
 *  File Name               :   NSR_001_CheckForTunerAvailability.java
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
import com.nds.epg.stream.StreamListener;
import com.nds.epg.stream.StreamManager;
import com.nds.epg.stream.StreamStateListener;
import com.nds.epg.stream.StreamType;
import com.nds.epg.system.FrontEndConfiguration;
import com.nds.epg.system.SystemManager;
import com.nds.epg.system.persistentstore.PersistentStoreException;
import com.nds.epg.system.transportstream.FrontEndType;
import com.nds.epg.xtvsi.RecordReasonCode;

/* TestCase NSR_001_CheckForTunerAvailability Description - 
 * [Steps]-
 * Dynamically set number of Tuners 
 * Check number of Tuner availability */
public class NSR_001_CheckForTunerAvailability extends TestCase implements
		StreamStateListener {
	private StreamManager streamManager = null;
	private SystemManager systemManager = null;
	private FrontEndConfiguration frontEndConfigurationForSatellite = null;
	private FrontEndConfiguration frontEndConfigurationForTerrestrial = null;
	private boolean isReturn;
	private boolean streamStatus = true;
	private boolean resultStatus;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info("NSR_001_CheckForTunerAvailability : init() start");

		streamManager = StreamManager.getInstance();
		systemManager = SystemManager.getInstance();

		try {
			// registering stream state changed using registerListener() API
			streamManager.registerListener(
					StreamListener.STREAM_STATE_LISTENER, this);
			isReturn = true;
		} catch (InvalidParameterException e) {
			TestLog
					.info("NSR_001_CheckForTunerAvailability init() InvalidParameterException in registerListener() : "
							+ e.getMessageId());
			resultStatus = false;
			isReturn = false;
		}
		return isReturn;
	}

	public void execute() {
		TestLog.info("NSR_001_CheckForTunerAvailability : execute() start");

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
				TestLog
						.info("NSR_001_CheckForTunerAvailability : execute() IllegalArgumentException in enableStream() : "
								+ e.getMessage());
				resultStatus = false;
			} catch (StreamException e) {
				TestLog
						.info("NSR_001_CheckForTunerAvailability : execute() StreamException in enableStream() : "
								+ e.getMessageId());
				resultStatus = false;
			}
			streamStatus = false;
		}
	}

	// get stream notification
	public void streamStateChanged(int streamType, int newState) {
		TestLog
				.info("NSR_001_CheckForTunerAvailability : streamStateChanged() streamType is "
						+ streamType + " and newState is " + newState);

		if ((streamType == StreamType.ALL)
				&& (newState == StreamStateListener.STREAM_STOPPED)) {
			TestLog
					.info("NSR_001_CheckForTunerAvailability : streamStateChanged() inside STREAM_STOPPED");
			try {
				/*
				 * getting frontEndConfiguration For Satellite using
				 * getFrontEndConfiguration()API
				 */
				frontEndConfigurationForSatellite = systemManager
						.getFrontEndConfiguration(FrontEndType.SATELLITE);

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
			/*
			 * setting max SR value = 2 and number of active tuners value = 2 in
			 * frontEndConfiguration object
			 */
			frontEndConfigurationForSatellite
					.setMaxSR(nSRSuite.MAX_SR_FOR_SATELLITE);

			frontEndConfigurationForSatellite
					.setNumberOfActiveTuners(nSRSuite.NO_TUNER_FOR_SATELLITE);

			try {
				/*
				 * setting frontEndConfiguration object in nvram using
				 * setFrontEndConfiguration() API
				 */
				systemManager
						.setFrontEndConfiguration(frontEndConfigurationForSatellite);
			} catch (PersistentStoreException e1) {
				TestLog
						.info("PersistentStoreException in setFrontEndConfiguration() : "
								+ e1.getExceptionID());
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
				resultStatus = false;
			} catch (StreamException e) {
				TestLog.info("StreamException in enableStream() : "
						+ e.getMessageId());
				resultStatus = false;
			}
		} else if ((streamType == StreamType.ALL)
				&& (newState == StreamStateListener.STREAM_STARTED)) {
			TestLog
					.info("NSR_001_CheckForTunerAvailability : streamStateChanged() inside STREAM_STARTED");

			streamStatus = true;

			if ((frontEndConfigurationForSatellite.getMaxSR() == nSRSuite.MAX_SR_FOR_SATELLITE)
					&& (frontEndConfigurationForTerrestrial.getMaxSR() == nSRSuite.MAX_SR_FOR_TERRESTRIAL)) {
				TestLog
						.info("NSR_001_CheckForTunerAvailability : streamStateChanged() it satisfies all condition");
				resultStatus = true;

			} else {
				TestLog
						.info("NSR_001_CheckForTunerAvailability : streamStateChanged() it does not satisfie all condition");
				resultStatus = false;
			}

		} else if (newState == StreamStateListener.STREAM_START_FAILED) {
			resultStatus = false;
		} else {
			resultStatus = false;
		}

	}

	public void unInit() {
		TestLog.info("NSR_001_CheckForTunerAvailability : unInit() start");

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
				resultStatus = false;
			} catch (StreamException e) {
				TestLog.info("StreamException in enableStream() : "
						+ e.getMessageId());
				resultStatus = false;
			}
		}

		try {
			// deregister stream state changed using deRegisterListener() API
			streamManager.deRegisterListener(
					StreamListener.STREAM_STATE_LISTENER, this);
		} catch (InvalidParameterException e) {
			TestLog.info("InvalidParameterException in deRegisterListener() : "
					+ e.getMessageId());
			resultStatus = false;

		}

		if (resultStatus) {
			TestLog
					.info("NSR_001_CheckForTunerAvailability : unInit() it satisfies all requirement");
			setResult(PASS);
		} else {
			TestLog
					.info("NSR_001_CheckForTunerAvailability : unInit() it does not satisfie all requirement");
			setResult(FAIL);
		}

		systemManager = null;
		streamManager = null;
		frontEndConfigurationForSatellite = null;
		frontEndConfigurationForTerrestrial = null;
	}

}
