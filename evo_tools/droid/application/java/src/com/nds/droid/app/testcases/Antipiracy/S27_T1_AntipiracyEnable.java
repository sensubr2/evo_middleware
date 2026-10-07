
/* ***************************************************************************
 *  Copyright (c) 2026  : Synamedia Pvt Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in Synamedia Pvt Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 *  Project Name        :  Evo Platform L3
 *  Task/Module Name    :  Antipiracy
 *  File Name           :  S27_T1_AntipiracyEnable.java
 *  Author              :  Synamedia
 *
 *****************************************************************************
 */

 package com.nds.droid.app.testcases.Antipiracy;

import com.nds.core.FeatureNotSupportedException;
import com.nds.droid.app.helper.CFGDataHelper;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.diagnostics.*;
import com.nds.epg.si.service.ServiceNotFoundException;
import com.nds.epg.stream.StreamException;

/*************************************************************************
* S27_T1_AntipiracyEnable validated below -
*
* Validate Antipiracy is enabled/disabled in stream
* If Antipiracy is enabled, validate timeout values set in stream
* If Antipiracy is enabled with proper timeout values make the test pass
*
*************************************************************************/

public class S27_T1_AntipiracyEnable extends TestCase {

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.debug("Inside S27_T1_AntipiracyEnable : init()");

		ServiceSelector serviceSelector = new ServiceSelector();
		CFGDataHelper cfg = new CFGDataHelper();

		// Tune to clear service to avoid antipiracy notification on timeout
		int clearService = cfg.getActTS_SD_CLR_Service();

		try {
			TestLog.debug("Tune To Channel : " + clearService);
			if (!serviceSelector.tuneToChannel(clearService)) {
				return false;
			}

		} catch (IllegalArgumentException e) {
			TestLog.info("Antipiracy, Illegal Argument Exception ");
			e.printStackTrace();
			return false;
		} catch (ServiceNotFoundException e) {
			TestLog.info("Antipiracy, Service Not Found Exception ");
			e.printStackTrace();
			return false;
		} catch (InvalidLocatorException e) {
			TestLog.info("Antipiracy, Invalid Locator Exception ");
			e.printStackTrace();
			return false;
		} catch (StreamException e) {
			TestLog.info("Antipiracy, Stream Exception ");
			e.printStackTrace();
			return false;
		}

		stall(5000);
		return true;
	}

	public void execute() {

		try {
			DiagnosticsManager diagnosticsManager = DiagnosticsManager.getInstance();
			FPMonitoringDiagnosticsInfo fpMonitoringDiagnostics = diagnosticsManager.getFPMonitoringDiagnosticsInfo();

			if (fpMonitoringDiagnostics != null) {
				boolean fpMonitorEnabled = fpMonitoringDiagnostics.getFpMonitorControl();
				int fpReceptionTimeout = fpMonitoringDiagnostics.getMinOvertFPReceptionTime();
				int fpThresholdTimeout = fpMonitoringDiagnostics.getThresholdTime();
				int fpAutoTuneTimeout = fpMonitoringDiagnostics.getAutoTuneTime();

				TestLog.debug("Antipiracy : enabled : " + fpMonitorEnabled);
				TestLog.debug("Antipiracy : FP Reception Timeout : " + fpReceptionTimeout);
				TestLog.debug("Antipiracy : FP Threshold Timeout : " + fpThresholdTimeout);
				TestLog.debug("Antipiracy : FP Auto Tune Timeout : " + fpAutoTuneTimeout);

				if (!fpMonitorEnabled){

					TestLog.info("Antipiracy is not enabled from Headend, passing the test");
					setResult(PASS);
				} else if ((fpReceptionTimeout <= 0) || (fpAutoTuneTimeout <= 0)){

					TestLog.info("Antipiracy timeout is not configured properly from Headend, failing the test");
					setResult(FAIL);
				}else{

					TestLog.info("Antipiracy is enabled properly, passing the test");
					setResult(PASS);
				}
			}

		} catch (FeatureNotSupportedException e) {

			TestLog.info("Antipiracy feature not supported, failing the test");
			e.printStackTrace();
			setResult(FAIL);
		} catch (Exception e) {

			TestLog.debug("General Exception, failing the test");
			e.printStackTrace();
			setResult(FAIL);
		}
	}

	public void unInit() {
		TestLog.debug("Inside S27_T1_AntipiracyEnable : unInit()");
	}
}
