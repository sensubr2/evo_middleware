/* ***************************************************************************
 *  Copyright (c) 2009  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  Frontpanel LED Display
 *  File Name           :  TestCase6.java
 *  Author              :  Sindhu Raj .G
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.frontPanelLED;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.system.FrontPanelControlType;
import com.nds.epg.system.FrontPanelDisplayControl;
import com.nds.epg.system.FrontPanelDisplayException;
import com.nds.epg.system.SystemManager;

/* Testcase to Set an invalid timeout time with valid TransitionState and Pass the Testcase when it throws an Exception */

public class TestCase6 extends TestCase {

	SystemManager systemManager = null;

	FrontPanelDisplayControl frontPanelDisplayControl = null;

	int timeOutTime = -1;

	TestCaseParam tcp = null;

	public boolean init(String sequenceId, TestCaseParam param) {

		TestLog.debug("Inside init");
		tcp = param;

		return true;
	}

	public void execute() {

		TestLog.debug("Inside Execute");
		systemManager = SystemManager.getInstance();
		try {

			TestLog.debug("getting the frontPanelDisplayControl object:");
			frontPanelDisplayControl = systemManager
					.getFrontPanelDisplayControl(FrontPanelControlType.VFD_DISPLAY_CONTROL);

			timeOutTime = ParameterExtractor.getIntParamValue(tcp,
					"timeOutTime");
			TestLog.debug("timeOutTime to be set is:" + timeOutTime);

			frontPanelDisplayControl.setTransitionState(
					FrontPanelDisplayControl.DISPLAY_CURRENT_TIME, timeOutTime);

			TestLog
					.debug("did not throw Exception at previous step so TestCase failed");
			setResult(FAIL);

		} catch (InvalidParameterException e) {
			TestLog.debug(" got InvalidParameterException so TestCase Passed");
			e.printStackTrace();
			setResult(PASS);

		} catch (FrontPanelDisplayException e) {
			TestLog.debug("got FrontPanelDisplayException so Testcase failed");
			e.printStackTrace();
			setResult(FAIL);

		} catch (Exception e) {
			TestLog.debug("got General Exception so Testcase failed");
			e.printStackTrace();
			setResult(FAIL);
		}
	}

	public void unInit() {

		TestLog.debug("Inside Uninit");

		systemManager = null;

		frontPanelDisplayControl = null;

		tcp = null;
	}
}
