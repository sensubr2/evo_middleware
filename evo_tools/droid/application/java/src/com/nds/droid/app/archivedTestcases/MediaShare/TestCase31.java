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
 *  File Name               :   TestCase31.java
 *  Author                  :   SINDHU RAJ G
 *
 *****************************************************************************
 */

import com.nds.core.dlna.DLNABrowseHandler;
import com.nds.core.dlna.DLNAException;
import com.nds.core.dlna.DLNAManager;
import com.nds.core.dlna.DeviceBrowserSettings;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/* TestCase to get DLNADeviceBrowser with null browserSettings */

public class TestCase31 extends TestCase {

	private DLNAManager dlnaManager = null;

	private DLNABrowseHandler dlnaBrowseHandler = null;

	private DeviceBrowserSettings BrowserSettings = null;

	public boolean init(String sequenceId, TestCaseParam param) {

		TestLog.debug("Inside init");

		dlnaManager = DLNAManager.getInstance();

		return true;
	}

	public void execute() {

		TestLog.debug("inside Execute");

		try {
			dlnaBrowseHandler = dlnaManager.getDLNABrowseHandler();
			TestLog
					.debug("trying to get dlnaBrowseHandler with null browserSetting:");
			dlnaBrowseHandler.getDeviceBrowser(BrowserSettings);
			TestLog.debug("did not throw any Exception So TestCase Failed:");
			setResult(FAIL);

		} catch (IllegalArgumentException e) {
			TestLog.debug("got IllegalArgumentException So TestCase Passed:");
			setResult(PASS);
		} catch (DLNAException e) {
			TestLog.debug("got DLNAException:");
			setResult(FAIL);
		}
	}

	public void unInit() {

		TestLog.debug("inside unInit");

		dlnaBrowseHandler = null;

		BrowserSettings = null;

	}

}
