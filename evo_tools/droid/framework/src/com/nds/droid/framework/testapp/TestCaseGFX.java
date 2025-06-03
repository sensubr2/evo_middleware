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
 *  Task/Module Name    :  com.nds.droid.framework.testapp.TestCase
 *  File Name           :  TestCaseGFX.java
 *  Author              :  Uvaraja Pandian
 *
 ******************************************************************************/
 
package com.nds.droid.framework.testapp;

import com.nds.core.daVinci.logger.Dv3ImageLogger;
import com.nds.droid.framework.parser.GFXPropertyInfo;
import com.nds.droid.framework.parser.SuiteInfo;
import com.nds.droid.framework.parser.TestCaseInfo;
import com.nds.droid.framework.util.TestLog;

/**
 * This class is used for the Screen Comparison of the Graphics Testcases.
 * @author uvarajap
 *
 */
public abstract class TestCaseGFX extends TestCaseEx {

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.droid.framework.testapp.TestCase#execute()
	 */
	public void execute() {
		TestCaseInfo testCaseInfo = null;
		String basePath = null;
		boolean testStatus = false;
		boolean suiteScreenCaptureFlag = false;
		String fileName = null;
		String sequenceName = null;
		TestCaseParam testCaseParam = null;

		try {

			testCaseInfo = TestCaseController.getInstance().getTestCaseInfo();
			sequenceName = testCaseInfo.getCurrentSequenceName();
			testCaseParam = testCaseInfo.getCurrentTestCaseParam();

			if (sequenceName == null) {
				sequenceName = "dummySequence";
			}

			this.setResult(TestCase.FAIL);

			Suite suiteObj = testCaseInfo.getSuite();

			if (suiteObj != null) {
				SuiteInfo suiteInfo = suiteObj.getSuiteInfo();

				if (suiteInfo != null) {
					GFXPropertyInfo propInfo = suiteInfo.getPropertyInfo();

					if (propInfo != null) {
						basePath = propInfo.getBasePath();

						suiteScreenCaptureFlag = propInfo.isScreenCaptureEnabled();

						fileName = basePath + "/";
					}
				}

				/*
				 * Only when the screen capture has been enabled in the
				 * sequence, execute the comparison and image creation
				 */
				if (testCaseParam.getImageProperties() != null) {
					fileName += suiteObj.getName() + "/"
							+ testCaseInfo.getName() + "/" + sequenceName
							+ ".bmp";

					if (suiteScreenCaptureFlag == true
							&& testCaseInfo.getImageCaptureFlag() == true) {
						Dv3ImageLogger.captureOSD(fileName);
					}

					testStatus = Dv3ImageLogger.compare(fileName, testCaseParam
							.getImageProperties().getTolerance());
				}

				if (testStatus == true)
					this.setResult(TestCase.PASS);
				else
					this.setResult(TestCase.FAIL);
			}
		} catch (Throwable th) {
			th.printStackTrace();
			TestLog.debug("Un Handled Exception in execute()");
		}
	}
}
