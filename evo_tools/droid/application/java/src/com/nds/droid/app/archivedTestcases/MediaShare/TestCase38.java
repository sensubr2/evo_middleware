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
 *  File Name               :   TestCase38.java
 *  Author                  :   SINDHU RAJ G
 *
 *****************************************************************************
 */

import com.nds.core.dlna.BrowseRequestParams;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/* Testcase to set invalid count in BrowseRequestParams */

public class TestCase38 extends TestCase {

	private BrowseRequestParams browseRequestParams = null;

	private int count = -1;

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

			count = ParameterExtractor.getIntParamValue(tcp, "count");
			TestLog.debug("try to set invalid count to browseRequestParams:");
			browseRequestParams.setCount(count);
			TestLog.debug("did not throw any Excetion So TestCase Failed:");
			setResult(FAIL);

		} catch (IllegalArgumentException e) {
			TestLog.debug("Got IllegalArgumentException So testcase Passed:");
			setResult(PASS);
		}

	}

	public void unInit() {

		TestLog.debug("inside unInit");

		browseRequestParams = null;

		tcp = null;

	}

}
