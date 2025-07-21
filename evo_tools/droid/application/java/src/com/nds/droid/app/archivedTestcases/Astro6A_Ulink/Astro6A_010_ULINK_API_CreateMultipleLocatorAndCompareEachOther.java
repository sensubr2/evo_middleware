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
 *  File Name           	:  Astro6A_010_ULINK_API_CreateMultipleLocatorAndCompareEachOther.java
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
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.Locator;
import com.nds.epg.appbase.LocatorCreationParam;

/**
 * <h2><strong>Create A IP Locator with valid Arguments </strong></h2>
 * 
 * <p>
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

public class Astro6A_010_ULINK_API_CreateMultipleLocatorAndCompareEachOther
		extends TestCase {

	private String testcasename = "Astro6A_010_ULINK_API_CreateMultipleLocatorAndCompareEachOther ";
	private Locator locatorOne;
	private boolean isTestCase;
	private Locator locatorTwo;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info(testcasename + ":init start");
		boolean status = false;
		String contentId = null;
		String contentInstanceId = null;
		int locType = -1;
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
		LocatorCreationParam locatorCreationParamOne = LocatorCreationParam
				.getLocatorCreationParam();

		LocatorCreationParam locatorCreationParamTwo = LocatorCreationParam
				.getLocatorCreationParam();
		/* set required parameter */
		locatorCreationParamOne.setContentId(contentId);
		locatorCreationParamOne.setContentInstanceId(contentInstanceId);
		locatorCreationParamOne.setLocType(locType);
		locatorCreationParamOne.setOriginType(orginType);

		locatorCreationParamTwo.setContentId(contentId);
		locatorCreationParamTwo.setContentInstanceId(contentInstanceId);
		locatorCreationParamTwo.setLocType(locType);
		locatorCreationParamTwo.setOriginType(orginType);

		try {
			/* Get contentUtil */
			ContentUtil contentUtil = ContentUtil.getContentUtil();
			locatorOne = contentUtil.getLocator(locatorCreationParamOne);
			locatorTwo = contentUtil.getLocator(locatorCreationParamTwo);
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

		if (locatorOne != null && locatorTwo != null) {

			try {

				if (locatorTwo.equal(locatorTwo)) {
					TestLog
							.info(testcasename
									+ ":excute both locator are same");
					isTestCase = true;
				}

			} catch (InvalidLocatorException e) {

				TestLog.info(testcasename + ":excute InvalidLocatorException ");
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

		locatorOne = null;

		TestLog.info(testcasename + ":unInit end");

	}

}
