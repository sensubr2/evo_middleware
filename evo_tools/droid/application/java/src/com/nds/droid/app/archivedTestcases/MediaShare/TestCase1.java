package com.nds.droid.app.testcases.MediaShare;

/* ***************************************************************************
 *  Copyright (c) 2010  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 *  Project Name            :   NDS Core EPG Engine
 *  Task/Module Name        :   MediaShare
 *  File Name               :   TestCase1.java
 *  Author                  :   SINDHU RAJ G
 *
 *****************************************************************************
 */

import com.nds.core.dlna.DLNADeviceHandler;
import com.nds.core.dlna.DLNAManager;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/* Testcase to get DLNADeviceHandler with all Possible discoverDeviceType */

public class TestCase1 extends TestCase {

	private DLNAManager dlnaManager = null;

	private DLNADeviceHandler dlnaDeviceHandler = null;

	private TestCaseParam tcp = null;

	private int discoverDeviceType = -1;

	public boolean init(String arg0, TestCaseParam param) {

		TestLog.debug("Inside init");

		tcp = param;
		dlnaManager = DLNAManager.getInstance();

		return true;
	}

	public void execute() {

		TestLog.debug("inside Execute");

		discoverDeviceType = ParameterExtractor.getIntParamValue(tcp,
				"discoverDeviceType");
		try {
			dlnaDeviceHandler = dlnaManager
					.getDLNADeviceHandler(discoverDeviceType);
			dlnaDeviceHandler.setDeviceDiscoveryFilter(MediaShareSuite.deviceFilter);
			TestLog.debug("did not throw any Exception So TestCase Passed");
			setResult(PASS);

		} catch (IllegalArgumentException e) {
			TestLog.debug("Got IllegalArgumentException So TestCase Failed");
			setResult(FAIL);
		}
	}

	public void unInit() {

		TestLog.debug("inside unInit");

		dlnaDeviceHandler = null;

		tcp = null;

		dlnaManager = null;

	}

}
