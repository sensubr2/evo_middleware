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
 *  File Name               :   NSR_020_setNumberOfActiveTunersWithInvalidNumOfTuners.java
 *  Author                  :   Ranjeet kumar
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.nSR;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.system.FrontEndConfiguration;
import com.nds.epg.system.SystemManager;
import com.nds.epg.system.persistentstore.PersistentStoreException;
import com.nds.epg.system.transportstream.FrontEndType;

/* TestCase Description -
 * [Step]-
 * 1. check validation of setNumberOfActiveTuners() API with Invalid numOfTuners 
 */
public class NSR_020_setNumberOfActiveTunersWithInvalidNumOfTuners extends
		TestCase {
	private SystemManager systemManager = null;
	private FrontEndConfiguration frontEndConfiguration = null;
	private boolean isReturn;
	private TestCaseParam tcp = null;
	private int numOfTuners = 0;
	private boolean resultStatus;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog
				.info("NSR_020_setNumberOfActiveTunersWithInvalidNumOfTuners : init() start");

		tcp = param;

		// get SystemManager object using getInstance() API
		systemManager = SystemManager.getInstance();

		try {
			/*
			 * getting frontEndConfiguration For Satellite using
			 * getFrontEndConfiguration()API
			 */
			frontEndConfiguration = systemManager
					.getFrontEndConfiguration(FrontEndType.SATELLITE);
			isReturn = true;
		} catch (PersistentStoreException e) {
			TestLog
					.info("PersistentStoreException in getFrontEndConfiguration() : "
							+ e.getExceptionID());
			resultStatus = false;
			isReturn = false;
		}

		return isReturn;
	}

	public void execute() {
		TestLog
				.info("NSR_020_setNumberOfActiveTunersWithInvalidNumOfTuners : execute() start");

		// value of numOfTuners is -2 from xml file
		numOfTuners = ParameterExtractor.getIntParamValue(tcp,
				"NUMBER_OF_TUNER");

		try {
			/*
			 * setting number of active tuners in frontEndConfiguration object
			 * using setNumberOfActiveTuners() API
			 */
			frontEndConfiguration.setNumberOfActiveTuners(numOfTuners);
			resultStatus = false;
		} catch (IllegalArgumentException e) {
			TestLog
					.info("IllegalArgumentException in setNumberOfActiveTuners() : "
							+ e.getMessage());
			resultStatus = true;
		}

	}

	public void unInit() {
		TestLog
				.info("NSR_020_setNumberOfActiveTunersWithInvalidNumOfTuners : unInit() start");

		if (resultStatus) {
			TestLog
					.info("NSR_020_setNumberOfActiveTunersWithInvalidNumOfTuners : unInit() it satisfies all requirement");

			setResult(PASS);
		} else {
			TestLog
					.info("NSR_020_setNumberOfActiveTunersWithInvalidNumOfTuners : unInit() it does not satisfie all requirement");

			setResult(FAIL);
		}

		systemManager = null;
		frontEndConfiguration = null;
		tcp = null;

	}

}
