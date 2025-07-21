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
 *  File Name               :   WifiControlPoint_037_setDevicePasswordTypeWithInvalidPasswrdType.java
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

/* This Test Case provide to validation of setDevicePasswordType() by passing Invalid device password type */
public class WifiControlPoint_037_setDevicePasswordTypeWithInvalidPasswrdType
		extends TestCase {

	private WifiManager wifiMgr;
	private WifiWpsRegisterInfo wifiWpsRegisterInfo = null;
	private TestCaseParam tcp;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog
				.info("WifiControlPoint_037_setDevicePasswordTypeWithInvalidPasswrdType : init() start");

		tcp = param;

		/* getting WifiManager instance from WifiControlPointSuite */
		wifiMgr = WifiControlPointSuite.wifiManager;

		return true;
	}

	public void execute() {
		TestLog
				.info("WifiControlPoint_037_setDevicePasswordTypeWithInvalidPasswrdType : execute() start");

		/*
		 * getting wifiWpsRegisterInfo instance using
		 * getWifiWPSRegisterInfo()API
		 */
		wifiWpsRegisterInfo = wifiMgr.getWifiWPSRegisterInfo();

		/* getting devicePwdType value is -1 from xml file */
		int devicePwdType = ParameterExtractor.getIntParamValue(tcp,
				"DEVICE_PWD_TYPE");
		try {
			/*
			 * calling setDevicePasswordType()API by passing Invalid
			 * devicePwdType,it will throw IllegalArgumentException
			 */
			wifiWpsRegisterInfo.setDevicePasswordType(devicePwdType);
			setResult(FAIL);
		} catch (IllegalArgumentException e) {
			TestLog
					.info("IllegalArgumentException in setDevicePasswordType()-->"
							+ e.getMessage());
			setResult(PASS);
		}

	}

	public void unInit() {
		TestLog
				.info("WifiControlPoint_037_setDevicePasswordTypeWithInvalidPasswrdType : unInit() start");

		wifiWpsRegisterInfo = null;
		wifiMgr = null;
		tcp = null;

	}

}
