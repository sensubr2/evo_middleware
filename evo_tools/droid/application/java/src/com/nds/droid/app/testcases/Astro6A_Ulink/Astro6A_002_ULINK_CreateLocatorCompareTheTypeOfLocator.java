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
 *  File Name           	:  Astro6A_002_ULINK_CreateLocatorCompareTheTypeOfLocator.java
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
 * <h2><strong>Create A IP Locator with valid Arguments and Compare The Type Of
 * Locator </strong></h2>
 * 
   <p>
 * <h5>steps:</h5>
 * <ol>
 * <li>Get the contentId, contentInstanceId, locType, and orginType from the XML
 * </li>
 * <li>Get locatorCreationParam using API
 * locatorCreationParam.getLocatorCreationParam()</li>
 * <li>set content id , instance id , loc type and orgin type to the
 * locatorCreationParam instance</li>
 * <li>Get an content util instance using API ContentUtil.getContentUtil()</li>
 * <li>get an Locator object by setting locatorCreationParam object to the
 * contentUtil instance using API contentUtil.getLocator(locatorCreationParam)</li>
 * <li>if locator is not null pass the test case</li>
 * </ol>
 * </p>
 * 
 * */

public class Astro6A_002_ULINK_CreateLocatorCompareTheTypeOfLocator extends
		TestCase {

	private String testcasename = "Astro6A_002_ULINK_CreateLocatorCompareTheTypeOfLocator ";
	private Locator locator;
	private boolean isTestCase;
	private int locType = -1;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info(testcasename + ":init start");
		boolean status = false;
		String contentId = null;
		String contentInstanceId = null;
		int orginType = -1;

		/*
		 * read the contain id , contain instance id and locator type from the
		 * XML
		 */
		contentId = ParameterExtractor.getStringParamValue(param, "contentId");
		contentInstanceId = ParameterExtractor.getStringParamValue(param,
				"contentInstanceId");
		locType = ParameterExtractor.getIntParamValue(param, "locType");
		orginType = ParameterExtractor.getIntParamValue(param, "orginType");

		/* get an LocatorCreationparam */
		LocatorCreationParam locatorCreationParam = LocatorCreationParam
				.getLocatorCreationParam();
		/* set required parameter */
		locatorCreationParam.setContentId(contentId);
		locatorCreationParam.setContentInstanceId(contentInstanceId);
		locatorCreationParam.setLocType(locType);
		locatorCreationParam.setOriginType(orginType);

		try {
			/* Get contentUtil */
			ContentUtil contentUtil = ContentUtil.getContentUtil();
			locator = contentUtil.getLocator(locatorCreationParam);
			status = true;
		} catch (ContentUtilException e) {
			TestLog.info(testcasename
					+ ":inti: ContentUtilException : while getLocator "
					+ e.getMessageId());
			status = false;
		}

		TestLog.info(testcasename + ":inti end. status is ? " + status);
		return status;
	}

	public void execute() {
		TestLog.info(testcasename + ":excute start");

		if (locator != null) {
			TestLog.info(testcasename + ":excute locator.getType()  "
					+ locator.getType());
			if (locType == locator.getType()) {
				isTestCase = true;
			}

		}

		TestLog.info(testcasename + ":excute end isTestcase pass ? "
				+ isTestCase);
	}

	public void unInit() {
		TestLog.info(testcasename + ":unUnit start");
		if (isTestCase) {
			TestLog.info(testcasename + ":unUnit : Test case pass");
			setResult(PASS);
		} else {
			TestLog.info(testcasename + ":unUnit : Test case fail");
			setResult(FAIL);
		}

		locator = null;

		TestLog.info(testcasename + ":unInit end");

	}

}
