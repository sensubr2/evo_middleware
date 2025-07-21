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
 *  File Name           :  TestCase5.java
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

/* Testcase to Set an invalid TransitionState  with valid timeout time and Pass the Testcase when it throws an Exception */

public class TestCase5 extends TestCase {

	SystemManager systemManager = null;

	FrontPanelDisplayControl frontPanelDisplayControl = null;

	TestCaseParam tcp = null;

	int transitionState = -1;

	int timeOutTime = -1;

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

			transitionState = ParameterExtractor.getIntParamValue(tcp,
					"transitionState");
			TestLog.debug("transitionState to be set is:" + transitionState);

			timeOutTime = ParameterExtractor.getIntParamValue(tcp,
					"timeOutTime");
			TestLog.debug("timeOutTime to be set is:" + timeOutTime);

			frontPanelDisplayControl.setTransitionState(transitionState,
					timeOutTime);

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
