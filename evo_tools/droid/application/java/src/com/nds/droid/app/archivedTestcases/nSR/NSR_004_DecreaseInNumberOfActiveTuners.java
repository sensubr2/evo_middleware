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
 *  File Name               :   NSR_004_DecreaseInNumberOfActiveTuners.java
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

/* TestCase Description - 
 * [Step]-
 * 1. Dynamically decrease in number of active tuners 
 * 2. checking number of active tuner after setting
 */
public class NSR_004_DecreaseInNumberOfActiveTuners extends TestCase implements
		StreamStateListener {
	private StreamManager streamManager = null;
	private SystemManager systemManager = null;
	private FrontEndConfiguration frontEndConfigurationForSatellite = null;
	private FrontEndConfiguration frontEndConfigurationForTerrestrial = null;
	private boolean isReturn;
	private boolean streamStatus = true;
	private int nOfActiveTunerAfterDecrease = 1;
	private int nOfMaxSRAfterDecrease = 1;
	private boolean recordStatus;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info("NSR_004_DecreaseInNumberOfActiveTuners : init() start");

		streamManager = StreamManager.getInstance();
		systemManager = SystemManager.getInstance();

		try {
			// registering stream state changed using registerListener() API
			streamManager.registerListener(
					StreamListener.STREAM_STATE_LISTENER, this);
			isReturn = true;
		} catch (InvalidParameterException e) {

			TestLog
					.info("InvalidParameterException in registerRecordListener() : "
							+ e.getMessageId());
			isReturn = false;
		}

		return isReturn;
	}

	public void execute() {
		TestLog
				.info("NSR_004_DecreaseInNumberOfActiveTuners : execute() start");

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
				.info("NSR_004_DecreaseInNumberOfActiveTuners : streamStateChanged() streamType is "
						+ streamType + " and newState is " + newState);

		if ((streamType == StreamType.ALL)
				&& (newState == StreamStateListener.STREAM_STOPPED)) {
			TestLog
					.info("NSR_004_DecreaseInNumberOfActiveTuners : streamStateChanged() inside STREAM_STOPPED");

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
			} catch (IllegalArgumentException e) {
				TestLog
						.info("IllegalArgumentException in getFrontEndConfiguration() : "
								+ e.getMessage());
			}

			TestLog
					.info("NSR_004_DecreaseInNumberOfActiveTuners : streamStateChanged() Before set MaxSR for Satellite is "
							+ frontEndConfigurationForSatellite.getMaxSR());
			TestLog
					.info("NSR_004_DecreaseInNumberOfActiveTuners : streamStateChanged() Before set MaxSR for Terrestrial is "
							+ frontEndConfigurationForTerrestrial.getMaxSR());

			TestLog
					.info("NSR_004_DecreaseInNumberOfActiveTuners : streamStateChanged() numOfActiveTunnersForSatellite before setting is "
							+ frontEndConfigurationForSatellite
									.getNumberOfActiveTuners());
			TestLog
					.info("NSR_004_DecreaseInNumberOfActiveTuners : streamStateChanged() numOfActiveTunnersForTerrestrial before setting is "
							+ frontEndConfigurationForTerrestrial
									.getNumberOfActiveTuners());
			try {
				/*
				 * setting max SR and number of active tuners in
				 * frontEndConfiguration object
				 */
				frontEndConfigurationForSatellite
						.setMaxSR(nOfMaxSRAfterDecrease);

				frontEndConfigurationForSatellite
						.setNumberOfActiveTuners(nOfActiveTunerAfterDecrease);

				try {
					/*
					 * setting frontEndConfiguration object in nvram using
					 * setFrontEndConfiguration() API
					 */
					systemManager
							.setFrontEndConfiguration(frontEndConfigurationForSatellite);
				} catch (PersistentStoreException e) {
					TestLog
							.info("PersistentStoreException in setFrontEndConfiguration() : "
									+ e.getExceptionID());
					recordStatus = false;
					stall(nSRSuite.WAIT_CLEAR_TIME);
				} catch (NullPointerException e) {
					TestLog
							.info("NullPointerException in setFrontEndConfiguration() : "
									+ e.getMessage());
					recordStatus = false;
					stall(nSRSuite.WAIT_CLEAR_TIME);
				}

				TestLog
						.info("NSR_004_DecreaseInNumberOfActiveTuners : streamStateChanged() after set MaxSR for Satellite is "
								+ frontEndConfigurationForSatellite.getMaxSR());
				TestLog
						.info("NSR_004_DecreaseInNumberOfActiveTuners : streamStateChanged() after set MaxSR for Terrestrial is "
								+ frontEndConfigurationForTerrestrial
										.getMaxSR());

				TestLog
						.info("NSR_004_DecreaseInNumberOfActiveTuners : streamStateChanged() numOfActiveTunnersForSatellite after setting is "
								+ frontEndConfigurationForSatellite
										.getNumberOfActiveTuners());
				TestLog
						.info("NSR_004_DecreaseInNumberOfActiveTuners : streamStateChanged() numOfActiveTunnersForTerrestrial after setting is "
								+ frontEndConfigurationForTerrestrial
										.getNumberOfActiveTuners());

				try {
					/*
					 * enable pvr functionality using enableStream() API by
					 * making true
					 */
					streamManager.enableStream(true, IRecordReasonCode.OK,
							StreamManager.ENABLED_TYPE_ALL);
					stall(nSRSuite.PVR_ENABLE_DISABLE_TIME);

				} catch (IllegalArgumentException e) {
					TestLog
							.info("IllegalArgumentException in enableStream() : "
									+ e.getMessage());
					recordStatus = false;
					stall(nSRSuite.WAIT_CLEAR_TIME);
				} catch (StreamException e) {
					TestLog.info("StreamException in enableStream() : "
							+ e.getMessageId());
					recordStatus = false;
					stall(nSRSuite.WAIT_CLEAR_TIME);
				}
			} catch (IllegalArgumentException e) {
				TestLog
						.info("IllegalArgumentException in setNumberOfActiveTuners() : "
								+ e.getMessage());
				recordStatus = false;
				stall(nSRSuite.WAIT_CLEAR_TIME);
			}
		} else if ((streamType == StreamType.ALL)
				&& (newState == StreamStateListener.STREAM_STARTED)) {
			TestLog
					.info("NSR_004_DecreaseInNumberOfActiveTuners : streamStateChanged() inside STREAM_STARTED");

			streamStatus = true;
			if ((frontEndConfigurationForSatellite.getNumberOfActiveTuners() == nOfActiveTunerAfterDecrease)
					&& (frontEndConfigurationForTerrestrial
							.getNumberOfActiveTuners() == nSRSuite.NO_TUNER_FOR_TERRESTRIAL)
					&& (frontEndConfigurationForSatellite.getMaxSR() == nOfMaxSRAfterDecrease)
					&& (frontEndConfigurationForTerrestrial.getMaxSR() == nSRSuite.MAX_SR_FOR_TERRESTRIAL)) {
				TestLog
						.info("NSR_004_DecreaseInNumberOfActiveTuners : streamStateChanged() it satisfies all condition");

				recordStatus = true;
				stall(nSRSuite.WAIT_CLEAR_TIME);
			} else {
				TestLog
						.info("NSR_004_DecreaseInNumberOfActiveTuners : streamStateChanged() it does not satisfie all condition");

				recordStatus = false;
				stall(nSRSuite.WAIT_CLEAR_TIME);
			}

		} else if (newState == StreamStateListener.STREAM_START_FAILED) {
			TestLog
					.info("NSR_004_DecreaseInNumberOfActiveTuners : streamStateChanged() STREAM START HAS FAILED");

			recordStatus = false;
			stall(nSRSuite.WAIT_CLEAR_TIME);
		} else if ((streamType == StreamType.LIVE)
				&& (newState == StreamStateListener.STREAM_STOPPED)) {
			stall(nSRSuite.WAIT_TIME_FOR_ALL_PVR_STOP);
		}
	}

	public void unInit() {
		TestLog.info("NSR_004_DecreaseInNumberOfActiveTuners : unInit() start");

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
			} catch (StreamException e) {
				TestLog.info("StreamException in enableStream() : "
						+ e.getMessageId());
			}
		}

		try {
			// deregister stream state changed using deRegisterListener() API
			streamManager.deRegisterListener(
					StreamListener.STREAM_STATE_LISTENER, this);
		} catch (InvalidParameterException e) {
			TestLog.info("InvalidParameterException in deRegisterListener() : "
					+ e.getMessageId());
		}

		if (recordStatus) {
			TestLog
					.info("NSR_004_DecreaseInNumberOfActiveTuners : unInit() it satisfies all requirement");

			setResult(PASS);
		} else {
			TestLog
					.info("NSR_004_DecreaseInNumberOfActiveTuners : unInit() it does not satisfie all requirement");

			setResult(FAIL);
		}

		streamManager = null;
		systemManager = null;
		frontEndConfigurationForSatellite = null;
		frontEndConfigurationForTerrestrial = null;

	}

}
