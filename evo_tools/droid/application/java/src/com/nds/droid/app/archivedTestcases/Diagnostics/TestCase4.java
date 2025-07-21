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
 *  File Name           :  TestCase4.java
 *  Author              :  Sindhu Raj .G
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.Diagnostics;

import com.nds.core.FeatureNotSupportedException;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.diagnostics.DiagnosticsException;
import com.nds.epg.diagnostics.DiagnosticsManager;
import com.nds.epg.diagnostics.EDIDDiagnostics;

/* TestCase to get the EDID Diagnostics and pass the testcase if its not throwing Exception */

public class TestCase4 extends TestCase {

	DiagnosticsManager diagnosticsManager = null;

	EDIDDiagnostics ediDDiagnostics = null;

	public boolean init(String sequenceId, TestCaseParam param) {

		TestLog.debug("Inside init");

		return true;
	}

	public void execute() {

		TestLog.debug("Inside Execute");
		diagnosticsManager = DiagnosticsManager.getInstance();

		try {

			TestLog.debug("Trying to get EDID  Diagnostics");
			ediDDiagnostics = diagnosticsManager.getEDIDDiagnostics();

			if (ediDDiagnostics != null) {

				TestLog.debug("did not throw Exception so Testcase Passed ");
				setResult(PASS);
			} else {
				TestLog.debug("returns null object so testcase Failed");
				setResult(FAIL);
			}
		} catch (DiagnosticsException e) {
			TestLog.info("got DiagnosticsException so Testcase Passed"
					+ e.getMessage());
			setResult(PASS);

		} catch (FeatureNotSupportedException e) {
			TestLog
					.info("got FeatureNotSupportedException so Testcase passed because it is feature dependent");
			setResult(PASS);

		} catch (Exception e) {
			TestLog.debug("General Exception");
			e.printStackTrace();
			setResult(FAIL);

		}

	}

	public void unInit() {

		TestLog.debug("Inside Uninit");

		diagnosticsManager = null;

		ediDDiagnostics = null;

	}

}
