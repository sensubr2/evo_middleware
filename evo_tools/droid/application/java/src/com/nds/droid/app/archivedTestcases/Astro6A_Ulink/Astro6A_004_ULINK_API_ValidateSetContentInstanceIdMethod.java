/* ***************************************************************************
 *  Copyright (c) 2009  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 *  Project Name        	:  NDS Core EPG Engine
 *  Task/Module Name  		:  ASTRO 6A ULINK
 *  File Name           	:  Astro6A_004_ULINK_API_ValidateSetContentInstanceIdMethod.java
 *  Author              	:  Sunilh
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.Astro6A_Ulink;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.LocatorCreationParam;

/**
 * <h1><strong> Validate setContentInstance and getContentInstance methods
 * </strong></h1>
 * 
 * */

public class Astro6A_004_ULINK_API_ValidateSetContentInstanceIdMethod extends
		TestCase {

	private String contentInstanceId;

	private String testCaseName = "Astro6A_004_ULINK_API_ValidateSetContentInstanceIdMethod ";

	private int testcasePass = -1;

	private LocatorCreationParam creationParam;

	private String sequenceId;

	private boolean status;

	public boolean init(String sequenceId, TestCaseParam param) {

		this.sequenceId = sequenceId;
		TestLog.info(testCaseName + " init started");

		creationParam = LocatorCreationParam.getLocatorCreationParam();
		contentInstanceId = ParameterExtractor.getStringParamValue(param,
				"contentInstanceId");

		try {
			creationParam.setContentInstanceId(contentInstanceId);
			status = true;
		} catch (IllegalArgumentException e) {
			if (sequenceId == "INVALID") {
				testcasePass = 1;
			}
			TestLog.info(testCaseName + "IllegalArgumentException raised ");

		}
		return (status || testcasePass == 1);
	}

	public void execute() {
		TestLog.info(testCaseName + "excute start ");
		String contentInstanceId = creationParam.getContentInstanceId();
		TestLog.info(testCaseName + "excute : content InstanceId"
				+ creationParam.getContentInstanceId());
		if (contentInstanceId.equals(this.contentInstanceId)
				&& sequenceId.equals("VALID")) {
			TestLog.info(testCaseName + "test case pass ");
			testcasePass = 0;
		}
		TestLog.info(testCaseName + "excute end ");
	}

	public void unInit() {
		TestLog.info(testCaseName + "unInit start  ");

		creationParam = null;

		if (this.sequenceId.equals("VALID")) {
			if (testcasePass == 0) {
				TestLog.info(testCaseName + "unInit Test case pass ");
				setResult(PASS);
			} else {
				TestLog.info(testCaseName + "unInit Test case fail");
				setResult(FAIL);
			}
		} else if (this.sequenceId.equals("INVALID")) {

			if (testcasePass == 1) {

				TestLog.info(testCaseName + "unInit Test case pass ");
				setResult(PASS);
			} else {
				TestLog.info(testCaseName + "unInit Test case fail");
				setResult(FAIL);
			}
		}
		TestLog.info(testCaseName + "unInit end ");
	}
}
