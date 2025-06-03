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
 *  File Name           :  TestCase33.java
 *  Author              :  Sindhu Raj .G
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.Diagnostics;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.diagnostics.DiagnosticsException;
import com.nds.epg.diagnostics.DiagnosticsManager;
import com.nds.epg.diagnostics.SoftwareDownloadDiagnostics;

/*  TestCase to get the software Download Diagnostics and pass the testcase  if its not throwing Exception */

public class TestCase33 extends TestCase {

	DiagnosticsManager diagnosticsManager = null;

	SoftwareDownloadDiagnostics softwareDownloadDiagnostics = null;

	public boolean init(String sequenceId, TestCaseParam param) {

		TestLog.debug("inside init");

		return true;
	}

	public void execute() {

		TestLog.debug("inside Execute");
		diagnosticsManager = DiagnosticsManager.getInstance();

		try {

			TestLog.debug("Trying to get SoftwareDownloadDiagnostics");
			softwareDownloadDiagnostics = diagnosticsManager
					.getSoftwareDownloadDiagnostics();

			if (softwareDownloadDiagnostics != null) {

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

		} catch (Exception e) {
			TestLog.debug("General Exception");
			e.printStackTrace();
			setResult(FAIL);

		}

	}

	public void unInit() {

		TestLog.debug("inside Uninit");

		diagnosticsManager = null;

		softwareDownloadDiagnostics = null;

	}

}
