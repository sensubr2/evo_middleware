/* ***************************************************************************
 *  Copyright (c) 2009  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  Diagnostics
 *  File Name           :  TestCase38.java
 *  Author              :  Sindhu Raj .G
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.Diagnostics;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.diagnostics.DiagnosticsException;
import com.nds.epg.diagnostics.DiagnosticsManager;
import com.nds.epg.diagnostics.StatusDiagnostics;
import com.nds.epg.system.transportstream.TransportStreamManager;

/*  TestCase to get the tunning status with valid frontEndtype from status Diagnostics and pass the testcase if its not throwing Exception */

public class TestCase38 extends TestCase {

	DiagnosticsManager diagnosticsManager = null;

	StatusDiagnostics statusDiagnostics = null;

	TestCaseParam tcp = null;

	int tuningStatus = -1;

	byte frontEndType = -1;

	public boolean init(String sequenceId, TestCaseParam param) {

		TestLog.debug("inside init");
		tcp = param;

		return true;
	}

	public void execute() {

		TestLog.debug("inside Execute");
		diagnosticsManager = DiagnosticsManager.getInstance();

		try {

			TestLog.debug("Trying to get statusDiagnostics");
			statusDiagnostics = diagnosticsManager.getStatusDiagnostics();

			if (statusDiagnostics != null) {

				TestLog.debug("getting the input value from Xml file:");
				frontEndType = (byte) ParameterExtractor.getIntParamValue(tcp,
						"frontEndType");
				tuningStatus = statusDiagnostics.getTuningStatus(frontEndType,
						TransportStreamManager.TUNER_1);
				TestLog.debug("TuningStatus:" + tuningStatus);

				TestLog.debug("did not throw Exception so Testcase Passed ");
				setResult(PASS);
			} else {
				TestLog.debug("returns null object so testcase Failed");
				setResult(FAIL);
			}

		} catch (DiagnosticsException e) {
			TestLog.info("got DiagnosticsException so Testcase Passed");
			e.printStackTrace();
			setResult(PASS);

		} catch (IllegalArgumentException e) {
			TestLog.debug("got IllegalArgumentException so Testcase Failed");
			e.printStackTrace();
			setResult(FAIL);

		} catch (Exception e) {
			TestLog.debug("General Exception");
			e.printStackTrace();
			setResult(FAIL);

		}

	}

	public void unInit() {

		TestLog.debug("inside Uninit");

		diagnosticsManager = null;

		statusDiagnostics = null;

	}

}