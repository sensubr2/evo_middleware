package com.nds.droid.app.testcases.MediaShare;

/* ***************************************************************************
 *  Copyright (c) 2010  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 *  Project Name            :   NDS Core EPG Engine
 *  Task/Module Name        :   MediaShare
 *  File Name               :   TestCase41.java
 *  Author                  :   SINDHU RAJ G
 *
 *****************************************************************************
 */

import com.nds.core.dlna.BrowseRequestParams;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/* Testcase to set valid startindex and verify by using get method in BrowseRequestParams */

public class TestCase41 extends TestCase {

	private BrowseRequestParams browseRequestParams = null;

	private int startIndex = -1;

	private TestCaseParam tcp = null;

	public boolean init(String sequenceId, TestCaseParam param) {

		TestLog.debug("Inside init");

		browseRequestParams = new BrowseRequestParams();
		tcp = param;

		return true;
	}

	public void execute() {

		TestLog.debug("inside Execute");
		try {

			startIndex = ParameterExtractor.getIntParamValue(tcp, "startIndex");
			TestLog
					.debug("try to set invalid StartIndex to browseRequestParams:");
			browseRequestParams.setStartIndex(startIndex);
			if (browseRequestParams.getStartIndex() == startIndex) {
				TestLog.debug("TestCase Passed:");
				setResult(PASS);
			} else {
				TestLog.debug("TestCase Failed:");
				setResult(FAIL);
			}

		} catch (IllegalArgumentException e) {
			TestLog.debug("Got IllegalArgumentException:");
			setResult(FAIL);
		}

	}

	public void unInit() {

		TestLog.debug("inside unInit");

		browseRequestParams = null;

		tcp = null;

	}

}
