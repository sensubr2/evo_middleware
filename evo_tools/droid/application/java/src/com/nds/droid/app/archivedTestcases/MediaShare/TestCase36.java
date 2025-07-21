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
 *  File Name               :   TestCase36.java
 *  Author                  :   SINDHU RAJ G
 *
 *****************************************************************************
 */

import com.nds.core.dlna.BrowseRequestParams;
import com.nds.core.dlna.HNDObjectLocator;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/* TestCase to setHNDObjectLoc with null object locator in BrowseRequestParams */

public class TestCase36 extends TestCase {

	private BrowseRequestParams browseRequestParams = null;

	private HNDObjectLocator hndObjectLocator = null;

	public boolean init(String sequenceId, TestCaseParam param) {

		TestLog.debug("Inside init");

		browseRequestParams = new BrowseRequestParams();

		return true;
	}

	public void execute() {

		TestLog.debug("inside Execute");
		try {
			TestLog.debug("trying to set null object locator:");
			browseRequestParams.setHNDObjectLoc(hndObjectLocator);

			TestLog.debug("did not throw Exception So TestCase Failed:");
			setResult(FAIL);

		} catch (IllegalArgumentException e) {
			TestLog.debug("got IllegalArgumentException So TestCase Passed:");
			setResult(PASS);
		}
	}

	public void unInit() {

		TestLog.debug("inside unInit");

		browseRequestParams = null;

		hndObjectLocator = null;

	}

}
