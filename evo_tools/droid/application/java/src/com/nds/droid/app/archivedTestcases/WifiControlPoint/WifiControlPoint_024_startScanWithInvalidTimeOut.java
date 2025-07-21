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
 *  File Name               :   WifiControlPoint_024_startScanWithInvalidTimeOut.java
 *  Author                  :   Ranjeet kumar
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.WifiControlPoint;

import com.nds.core.wifi.WifiException;
import com.nds.core.wifi.WifiManager;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/* This Test Case provide to validation of startScane() by passing Invalid parameter */
public class WifiControlPoint_024_startScanWithInvalidTimeOut extends TestCase {

	private WifiManager wifiMgr;
	private TestCaseParam tcp;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog
				.info("WifiControlPoint_024_startScanWithInvalidTimeOut : init() start");

		tcp = param;

		/* getting WifiManager instance from WifiControlPointSuite */
		wifiMgr = WifiControlPointSuite.wifiManager;

		return true;
	}

	public void execute() {
		TestLog
				.info("WifiControlPoint_024_startScanWithInvalidTimeOut : execute() start");

		/* getting scan_TimeOut value is -1 and -4 from xml file */
		int scan_TimeOut = ParameterExtractor.getIntParamValue(tcp,
				"SCAN_TIME_OUT");
		try {
			/* doing scan by passing invalid value,it will throw Exception */
			wifiMgr.startScan(scan_TimeOut);
		} catch (IllegalArgumentException e) {
			TestLog.info("IllegalArgumentException in startScan()-->"
					+ e.getMessage());
			setResult(PASS);
		} catch (WifiException e) {
			TestLog
					.info("WifiException in startScan()-->"
							+ e.getExceptionID());
			setResult(FAIL);
		}

	}

	public void unInit() {
		TestLog
				.info("WifiControlPoint_024_startScanWithInvalidTimeOut : unInit() start");

		wifiMgr = null;
		tcp = null;

	}

}
