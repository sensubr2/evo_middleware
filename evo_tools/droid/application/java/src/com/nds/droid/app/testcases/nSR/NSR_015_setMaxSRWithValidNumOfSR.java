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
 *  File Name               :   NSR_015_setMaxSRWithValidNumOfSR.java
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
 * 1. check validation of setMaxSR() API with valid numOfSR 
 */
public class NSR_015_setMaxSRWithValidNumOfSR extends TestCase {
	private SystemManager systemManager = null;
	private FrontEndConfiguration frontEndConfiguration = null;
	private boolean isReturn;
	private TestCaseParam tcp = null;
	private int maxSR = 0;
	private boolean resultStatus;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info("NSR_015_setMaxSRWithValidNumOfSR : init() start");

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
		TestLog.info("NSR_015_setMaxSRWithValidNumOfSR : execute() start");

		// value of maxSR is 2 from xml file
		maxSR = ParameterExtractor.getIntParamValue(tcp, "MAX_SR");

		// setting max SR in frontEndConfiguration object

		frontEndConfiguration.setMaxSR(maxSR);

		if (maxSR == frontEndConfiguration.getMaxSR()) {
			TestLog
					.info("NSR_015_setMaxSRWithValidNumOfSR : execute() it is returning same maxSR");

			resultStatus = true;
		} else {
			TestLog
					.info("NSR_015_setMaxSRWithValidNumOfSR : execute() it is not returning same maxSR");

			resultStatus = false;
		}

	}

	public void unInit() {
		TestLog.info("NSR_015_setMaxSRWithValidNumOfSR : unInit() start");

		if (resultStatus) {
			TestLog
					.info("NSR_015_setMaxSRWithValidNumOfSR : unInit() it satisfies all requirement");

			setResult(PASS);
		} else {
			TestLog
					.info("NSR_015_setMaxSRWithValidNumOfSR : unInit() it does not satisfie all requirement");

			setResult(FAIL);
		}

		systemManager = null;
		frontEndConfiguration = null;
		tcp = null;

	}

}
