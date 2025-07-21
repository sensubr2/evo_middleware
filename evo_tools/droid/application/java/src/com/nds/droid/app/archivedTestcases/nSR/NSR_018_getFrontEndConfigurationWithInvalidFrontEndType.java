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
 *  File Name               :   NSR_018_getFrontEndConfigurationWithInvalidFrontEndType.java
 *  Author                  :   Ranjeet kumar
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.nSR;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.system.SystemManager;
import com.nds.epg.system.persistentstore.PersistentStoreException;

/* TestCase Description -
 * [Step]-
 * 1. check validation of getFrontEndConfiguration()  API with Invalid frontEndType
 */
public class NSR_018_getFrontEndConfigurationWithInvalidFrontEndType extends
		TestCase {
	private SystemManager systemManager = null;
	private TestCaseParam tcp = null;
	private int frontEndType = 0;
	private boolean resultStatus;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog
				.info("NSR_018_getFrontEndConfigurationWithInvalidFrontEndType : init() start");

		tcp = param;

		// get SystemManager object using getInstance() API
		systemManager = SystemManager.getInstance();

		return true;
	}

	public void execute() {
		TestLog
				.info("NSR_018_getFrontEndConfigurationWithInvalidFrontEndType : execute() start");

		// value of frontEndType is -1,-2,4,5 from xml file
		frontEndType = ParameterExtractor.getIntParamValue(tcp,
				"FRONT_END_TYPE");

		try {
			/*
			 * getting frontEndConfiguration by passing invalid frontEndType in
			 * systemManager instance using getFrontEndConfiguration() API
			 */
			systemManager.getFrontEndConfiguration(frontEndType);
			resultStatus = false;
		} catch (PersistentStoreException e) {
			TestLog
					.info("PersistentStoreException in setFrontEndConfiguration() : "
							+ e.getExceptionID());
			resultStatus = false;
		} catch (IllegalArgumentException e) {
			TestLog
					.info("IllegalArgumentException in getFrontEndConfiguration() : "
							+ e.getMessage());
			resultStatus = true;
		}

	}

	public void unInit() {
		TestLog
				.info("NSR_018_getFrontEndConfigurationWithInvalidFrontEndType : unInit() start");

		if (resultStatus) {
			TestLog
					.info("NSR_018_getFrontEndConfigurationWithInvalidFrontEndType : unInit() it satisfies all requirement");

			setResult(PASS);
		} else {
			TestLog
					.info("NSR_018_getFrontEndConfigurationWithInvalidFrontEndType : unInit() it does not satisfie all requirement");

			setResult(FAIL);
		}

		systemManager = null;
		tcp = null;

	}

}
