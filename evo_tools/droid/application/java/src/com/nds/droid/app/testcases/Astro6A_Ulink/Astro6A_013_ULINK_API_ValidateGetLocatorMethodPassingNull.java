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
 *  File Name           	:  Astro6A_013_ULINK_API_ValidateGetLocatorMethodPassingNull.java
 *  Author              	:  Sunilh
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.Astro6A_Ulink;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.ContentUtil;
import com.nds.epg.appbase.ContentUtilException;

/**
 * <h2><strong>Validate GetLocator MethodPassing Null </strong></h2>
 * 
** <p>
 * <h5>steps:</h5>
 * <ol>
 * 
 * <li>Get an content util instance using API ContentUtil.getContentUtil()</li>
 * <li>try to get an Locator object by setting locatorCreationParam object as
 * null to the contentUtil instance using API
 * contentUtil.getLocator(locatorCreationParam)</li>
 * <li>should get ContentUtilException</li>
 * </ol>
 * </p>
 * 
 * */
public class Astro6A_013_ULINK_API_ValidateGetLocatorMethodPassingNull extends
		TestCase {

	private String testcaseName = "Astro6A_013_ULINK_API_ValidateGetLocatorMethodPassingNull ";

	private boolean testcasePass;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info(testcaseName + " init start ");
		ContentUtil contentUtil = ContentUtil.getContentUtil();

		try {
			contentUtil.getLocator(null);
			TestLog.info(testcaseName
					+ " init : no excpetion test cases fails ");
		} catch (IllegalArgumentException e) {
			TestLog.info(testcaseName + " init: IllegalArgumentException test case pass ");
			testcasePass = true;
		} catch (ContentUtilException e) {
			TestLog.info(testcaseName + " init: ContentUtilException test case fail ");

		}

		return true;
	}

	public void execute() {
		TestLog.info(testcaseName + " excute start ");

		if (testcasePass) {
			setResult(PASS);
		} else {
			setResult(FAIL);
		}
		TestLog.info(testcaseName + " excute end  ");

	}

	public void unInit() {
		TestLog.info(testcaseName + " unInit start ");
		TestLog.info(testcaseName + " unInit start ");

	}

}
