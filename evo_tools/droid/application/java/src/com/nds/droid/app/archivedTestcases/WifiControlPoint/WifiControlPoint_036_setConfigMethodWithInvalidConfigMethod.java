/* ***************************************************************************
 *  Copyright (c) 2011  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 *  Project Name            :   MHC Droid
 *  Task/Module Name        :   com.nds.droid.app.testcases.WifiControlPoint
 *  File Name               :   WifiControlPoint_036_setConfigMethodWithInvalidConfigMethod.java
 *  Author                  :   Ranjeet kumar
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.WifiControlPoint;

import com.nds.core.wifi.WifiManager;
import com.nds.core.wifi.WifiWpsRegisterInfo;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/* This Test Case provide to validation of setConfigMethod() by passing Invalid configMethod */
public class WifiControlPoint_036_setConfigMethodWithInvalidConfigMethod extends
		TestCase {

	private WifiManager wifiMgr;
	private WifiWpsRegisterInfo wifiWpsRegisterInfo = null;
	private TestCaseParam tcp;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog
				.info("WifiControlPoint_036_setConfigMethodWithInvalidConfigMethod : init() start");

		tcp = param;

		/* getting WifiManager instance from WifiControlPointSuite */
		wifiMgr = WifiControlPointSuite.wifiManager;

		return true;
	}

	public void execute() {
		TestLog
				.info("WifiControlPoint_036_setConfigMethodWithInvalidConfigMethod : execute() start");

		/*
		 * getting wifiWpsRegisterInfo instance using
		 * getWifiWPSRegisterInfo()API
		 */
		wifiWpsRegisterInfo = wifiMgr.getWifiWPSRegisterInfo();

		/* getting ConfigMethod value is -1 from xml file */
		int ConfigMethod = ParameterExtractor.getIntParamValue(tcp,
				"CONFIG_METHOD");
		try {
			/*
			 * calling setConfigMethod()API by passing Invalid configMethod,it
			 * will throw IllegalArgumentException
			 */
			wifiWpsRegisterInfo.setConfigMethod(ConfigMethod);
			setResult(FAIL);
		} catch (IllegalArgumentException e) {
			TestLog.info("IllegalArgumentException in setConfigMethod()-->"
					+ e.getMessage());
			setResult(PASS);
		}
	}

	public void unInit() {
		TestLog
				.info("WifiControlPoint_036_setConfigMethodWithInvalidConfigMethod : unInit() start");

		wifiWpsRegisterInfo = null;
		wifiMgr = null;
		tcp = null;

	}

}
