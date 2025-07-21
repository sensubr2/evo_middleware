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
 *  File Name               :   NSR_003_CheckDynamicallyTunersAvailability.java
 *  Author                  :   Ranjeet kumar
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.nSR;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.system.FrontEndConfiguration;
import com.nds.epg.system.SystemManager;
import com.nds.epg.system.persistentstore.PersistentStoreException;
import com.nds.epg.system.transportstream.FrontEndType;

/* TestCase Description - 
 * [Steps]-
 * 1. get frontEndConfiguration object
 * 2. Check number of tuner availability for Satellite
 * 3. Check number of tuner availability for Terrestrial
 */
public class NSR_003_CheckDynamicallyTunersAvailability extends TestCase {
	private SystemManager systemManager = null;
	private FrontEndConfiguration frontEndConfigurationForSatellite = null;
	private FrontEndConfiguration frontEndConfigurationForTerrestrial = null;
	private boolean isReturn;
	private boolean recordStatus;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog
				.info("NSR_003_CheckDynamicallyTunersAvailability : init() start");

		// getting SystemManager object using getInstance() API
		systemManager = SystemManager.getInstance();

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
			isReturn = true;
		} catch (PersistentStoreException e) {
			TestLog
					.info("PersistentStoreException in getFrontEndConfiguration() : "
							+ e.getExceptionID());
			isReturn = false;
		} catch (NullPointerException e) {
			TestLog
					.info("NullPointerException in setFrontEndConfiguration() : "
							+ e.getMessage());
			isReturn = false;
		}

		return isReturn;
	}

	public void execute() {
		TestLog
				.info("NSR_003_CheckDynamicallyTunersAvailability : execute() start");

		int numOfActiveTunnersForSatellite = 0;
		int numOfActiveTunnersForTerrestrial = 0;

		if (frontEndConfigurationForSatellite != null) {
			/*
			 * getting NumberOfActiveTuners for satellite using
			 * getNumberOfActiveTuners() API
			 */
			numOfActiveTunnersForSatellite = frontEndConfigurationForSatellite
					.getNumberOfActiveTuners();
		}

		if (frontEndConfigurationForTerrestrial != null) {
			/*
			 * getting NumberOfActiveTuners for Terrestrial using
			 * getNumberOfActiveTuners() API
			 */
			numOfActiveTunnersForTerrestrial = frontEndConfigurationForTerrestrial
					.getNumberOfActiveTuners();
		}

		if ((numOfActiveTunnersForSatellite == nSRSuite.NO_TUNER_FOR_SATELLITE)
				&& (numOfActiveTunnersForTerrestrial == nSRSuite.NO_TUNER_FOR_TERRESTRIAL)) {
			TestLog
					.info("NSR_003_CheckDynamicallyTunersAvailability : execute() it satisfies all condition");

			recordStatus = true;
		} else {
			TestLog
					.info("NSR_003_CheckDynamicallyTunersAvailability : execute() it does not satisfie all condition");

			recordStatus = false;
		}
	}

	public void unInit() {
		TestLog
				.info("NSR_003_CheckDynamicallyTunersAvailability : unInit() start");

		if (recordStatus) {
			TestLog
					.info("NSR_003_CheckDynamicallyTunersAvailability : unInit() it satisfies all requirement");
			setResult(PASS);
		} else {
			TestLog
					.info("NSR_003_CheckDynamicallyTunersAvailability : unInit() it does not satisfie all requirement");
			setResult(FAIL);
		}

		systemManager = null;
		frontEndConfigurationForSatellite = null;
		frontEndConfigurationForTerrestrial = null;

	}

}
