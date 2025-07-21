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
 *  File Name               :   NSR_017_setFrontEndConfigurationWithInvalid.java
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

/* TestCase Description -
 * check setFrontEndConfiguration() API with Invalid FrontEndConfiguration object as null */
public class NSR_017_setFrontEndConfigurationWithInvalid extends TestCase {
	private SystemManager systemManager = null;
	private FrontEndConfiguration frontEndConfiguration = null;
	private boolean resultStatus;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog
				.info("NSR_017_setFrontEndConfigurationWithInvalid : init() start");

		// get SystemManager object using getInstance() API
		systemManager = SystemManager.getInstance();

		return true;
	}

	public void execute() {
		TestLog
				.info("NSR_017_setFrontEndConfigurationWithInvalid : execute() start");

		try {
			/*
			 * setting frontEndConfiguration as null in systemManager instance
			 * using setFrontEndConfiguration()API
			 */
			systemManager.setFrontEndConfiguration(frontEndConfiguration);
			resultStatus = false;
		} catch (PersistentStoreException e) {
			TestLog
					.info("PersistentStoreException in setFrontEndConfiguration() : "
							+ e.getExceptionID());
			resultStatus = false;
		} catch (NullPointerException e) {
			TestLog
					.info("NullPointerException in setFrontEndConfiguration() : "
							+ e.getMessage());
			resultStatus = true;
		}

	}

	public void unInit() {
		TestLog
				.info("NSR_017_setFrontEndConfigurationWithInvalid : unInit() start");

		if (resultStatus) {
			TestLog
					.info("NSR_017_setFrontEndConfigurationWithInvalid : unInit() it satisfies all requirement");

			setResult(PASS);
		} else {
			TestLog
					.info("NSR_017_setFrontEndConfigurationWithInvalid : unInit() it does not satisfie all requirement");

			setResult(FAIL);
		}

		systemManager = null;

	}

}
