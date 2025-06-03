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
 *  File Name           	:  Astro6A_006_ULINK_API_ValidateSetOriginTypeMethod.java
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

/***
 * <h1><strong> Validate setOrginType and getOrginType </strong></h1>
 * 
 */

public class Astro6A_006_ULINK_API_ValidateSetOriginTypeMethod extends TestCase {

	private int orginType;

	private String testCaseName = "Astro6A_006_ULINK_API_ValidateSetOriginTypeMethod ";

	private int testcasePass = -1;

	private LocatorCreationParam creationParam;

	private String sequenceId;

	private boolean status;

	public boolean init(String sequenceId, TestCaseParam param) {

		this.sequenceId = sequenceId;
		TestLog.info(testCaseName + " init started");

		creationParam = LocatorCreationParam.getLocatorCreationParam();
		orginType = ParameterExtractor.getIntParamValue(param, "orginType");

		try {
			creationParam.setOriginType(orginType);
			status = true;
		} catch (IllegalArgumentException e) {
			if (sequenceId == "INVALID") {
				testcasePass = 1;
			}
			TestLog.info(testCaseName + "IllegalArgumentException raised ");

		}
		return status || testcasePass == 1;
	}

	public void execute() {
		TestLog.info(testCaseName + "excute start ");
		int originType = creationParam.getOriginType();
		TestLog.info(testCaseName + "excute : originType "
				+ creationParam.getOriginType());
		if (originType == this.orginType && sequenceId.equals("VALID")) {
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
