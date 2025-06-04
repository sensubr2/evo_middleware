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
 *  File Name           	:  Astro6A_003_ULINK_API_ValidateSetContentIdMethod.java
 *  Author              	:  Sunilh
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.Astro6A_Ulink;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.ContentUtil;
import com.nds.epg.appbase.ContentUtilException;
import com.nds.epg.appbase.Locator;
import com.nds.epg.appbase.LocatorCreationParam;

/**
 * <h1><strong> Validate setContent and getContent methods </strong></h1>
 * 
 * */

public class Astro6A_003_ULINK_API_ValidateSetContentIdMethod extends TestCase {

	private String contentId;

	private String testCaseName = "Astro6A_003_ULINK_API_ValidateSetContentIdMethod ";

	private boolean testcasePass;

	private LocatorCreationParam creationParam;

	private String sequenceId;

	private boolean status;

	private boolean exceptionRaised;

	public boolean init(String sequenceId, TestCaseParam param) {

		this.sequenceId = sequenceId;
		TestLog.info(testCaseName + " init started");

		creationParam = LocatorCreationParam.getLocatorCreationParam();
		contentId = ParameterExtractor.getStringParamValue(param, "contentId");

		try {
			creationParam.setContentId(contentId);
			status = true;
		} catch (IllegalArgumentException e) {
			if (sequenceId == "INVALID") {
				exceptionRaised= true;
			}
			TestLog.info(testCaseName + "IllegalArgumentException raised ");

		}

		if (this.sequenceId.equals("INVALID") && exceptionRaised ==false) {
			LocatorCreationParam locatorCreationParam = LocatorCreationParam
					.getLocatorCreationParam();
			/* set required parameter */
			locatorCreationParam.setContentId(contentId);
			locatorCreationParam.setContentInstanceId("programid://240962");
			locatorCreationParam.setLocType(8);
			locatorCreationParam.setOriginType(2);

			try {
				/* Get contentUtil */
				ContentUtil contentUtil = ContentUtil.getContentUtil();
				Locator locator = contentUtil.getLocator(locatorCreationParam);
				status = true;
				TestLog.info(testCaseName + " init started "+locator);
			} catch (ContentUtilException e) {
				TestLog.info(testCaseName
						+ ":inti: ContentUtilException : while getLocator "
						+ e.getMessageId());
				status = false;
			}

		}

		return status || exceptionRaised;
	}

	public void execute() {
		TestLog.info(testCaseName + "excute start ");
		String contentId = creationParam.getContentId();
		TestLog.info(testCaseName + "excute : content Id "
				+ creationParam.getContentId());
		if (contentId.equals(this.contentId) && sequenceId.equals("VALID")) {
			TestLog.info(testCaseName + "test case pass ");
			testcasePass = true;
		}
		TestLog.info(testCaseName + "excute end ");
	}

	public void unInit() {
		TestLog.info(testCaseName + "unInit start  ");

		creationParam = null;

		if (sequenceId.equals("INVALID")) {
			if (exceptionRaised) {

				TestLog.info(testCaseName + "unInit Test case pass ");
				setResult(PASS);
			} else {
				TestLog.info(testCaseName + "unInit Test case fail");
				setResult(FAIL);
			}
		} else if (sequenceId.equals("VALID")) {
			if (testcasePass) {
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
