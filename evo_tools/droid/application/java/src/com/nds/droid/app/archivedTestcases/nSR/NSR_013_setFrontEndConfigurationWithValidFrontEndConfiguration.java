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
 *  File Name               :   NSR_013_setFrontEndConfigurationWithValidFrontEndConfiguration.java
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
 * 1. check validation of setFrontEndConfiguration() API with valid FrontEndConfiguration object
 */
public class NSR_013_setFrontEndConfigurationWithValidFrontEndConfiguration
		extends TestCase {
	private SystemManager systemManager = null;
	private FrontEndConfiguration frontEndConfiguration = null;
	private boolean checkStatus = false;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog
				.info("NSR_013_setFrontEndConfigurationWithValidFrontEndConfiguration : init() start");

		// get SystemManager object using getInstance() API
		systemManager = SystemManager.getInstance();

		return true;
	}

	public void execute() {
		TestLog
				.info("NSR_013_setFrontEndConfigurationWithValidFrontEndConfiguration : execute() start");

		try {
			/*
			 * getting frontEndConfiguration For Satellite using
			 * getFrontEndConfiguration()API
			 */
			frontEndConfiguration = systemManager
					.getFrontEndConfiguration(FrontEndType.SATELLITE);
		} catch (PersistentStoreException e) {
			TestLog
					.info("PersistentStoreException in getFrontEndConfiguration() : "
							+ e.getExceptionID());
			checkStatus = false;

		}

		try {
			/*
			 * setting frontEndConfiguration object in nvram using
			 * setFrontEndConfiguration() API
			 */
			systemManager.setFrontEndConfiguration(frontEndConfiguration);
			checkStatus = true;
		} catch (PersistentStoreException e) {
			TestLog
					.info("PersistentStoreException in setFrontEndConfiguration() : "
							+ e.getExceptionID());
			checkStatus = false;
		} catch (NullPointerException e) {
			TestLog
					.info("NullPointerException in setFrontEndConfiguration() : "
							+ e.getMessage());
			checkStatus = false;
			stall(nSRSuite.WAIT_CLEAR_TIME);
		}
	}

	public void unInit() {
		TestLog
				.info("NSR_013_setFrontEndConfigurationWithValidFrontEndConfiguration : unInit() start");

		if (checkStatus) {
			TestLog
					.info("NSR_013_setFrontEndConfigurationWithValidFrontEndConfiguration : unInit() it satisfies all requirement");

			setResult(PASS);
		} else {
			TestLog
					.info("NSR_013_setFrontEndConfigurationWithValidFrontEndConfiguration : unInit() it does not satisfie all requirement");

			setResult(FAIL);
		}

		systemManager = null;
		frontEndConfiguration = null;

	}

}
