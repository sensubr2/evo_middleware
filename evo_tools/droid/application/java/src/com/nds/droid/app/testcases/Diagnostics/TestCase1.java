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
 *  File Name           :  TestCase1.java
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

/*TestCase to get AMS version and pass the Testcase if its not throwing Exception */

public class TestCase1 extends TestCase {

	DiagnosticsManager diagnosticsManager = null;

	String amsversion = null;

	public boolean init(String sequenceId, TestCaseParam param) {

		TestLog.debug("Inside init");

		return true;
	}

	public void execute() {

		TestLog.debug("Inside Execute");
		diagnosticsManager = DiagnosticsManager.getInstance();

		TestLog.debug("trying to get the AMS version");
		try {

			amsversion = diagnosticsManager.getAMSVersion();
			if (amsversion != null) {

				TestLog.debug("the AMS version is:" + amsversion);
				TestLog.debug("did not throw Exception  so TestCase Passed");
				setResult(PASS);
			} else {
				TestLog.debug("returns null parameter so testcase failed");
				setResult(FAIL);
			}
		} catch (DiagnosticsException e) {
			TestLog.info("got DiagnosticsException so Testcase Failed");
			e.printStackTrace();
			setResult(FAIL);

		} catch (FeatureNotSupportedException e) {
			TestLog
					.info("got FeatureNotSupportedException so Testcase passed because AMS version is feature dependent");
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

	}

}
