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
 *  File Name           :  TestCase5.java
 *  Author              :  Sindhu Raj .G
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.Diagnostics;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.diagnostics.DiagnosticsException;
import com.nds.epg.diagnostics.DiagnosticsManager;
import com.nds.epg.diagnostics.HardwareDiagnostics;

/* TestCase to get the STB property with valid property from Hardware Diagnostics and pass the Testcase if its not throwing Exception */

public class TestCase5 extends TestCase {

	DiagnosticsManager diagnosticsManager = null;

	HardwareDiagnostics hardwareDiagnostics = null;

	String stbProperty = null;

	TestCaseParam tcp = null;

	byte property = -1;

	public boolean init(String sequenceId, TestCaseParam param) {

		TestLog.debug("Inside init");
		tcp = param;

		return true;
	}

	public void execute() {

		TestLog.debug("Inside Execute");
		diagnosticsManager = DiagnosticsManager.getInstance();

		try {

			TestLog.debug("Trying to get Hardware  Diagnostics");
			hardwareDiagnostics = diagnosticsManager.getHardwareDiagnostics();

			if (hardwareDiagnostics != null) {

				TestLog.debug("getting the input value from Xml file:");
				property = (byte) ParameterExtractor.getIntParamValue(tcp,
						"property");
				stbProperty = hardwareDiagnostics.getSTBProperty(property);
				TestLog.debug("STB property of model name" + stbProperty);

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

		} catch (InvalidParameterException e) {
			TestLog.debug("got InvalidParameterException so Testcase Failed");
			e.printStackTrace();
			setResult(FAIL);

		} catch (Exception e) {
			TestLog.debug("General Exception");
			e.printStackTrace();
			setResult(FAIL);

		}
	}

	public void unInit() {

		TestLog.debug("Inside Uninit");

		diagnosticsManager = null;

		hardwareDiagnostics = null;

	}

}
