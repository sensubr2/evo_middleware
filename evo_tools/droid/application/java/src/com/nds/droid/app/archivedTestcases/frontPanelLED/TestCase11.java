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
 *  File Name           :  TestCase11.java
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
import com.nds.epg.system.FrontPanelTransitionStateListener;
import com.nds.epg.system.SystemManager;

/* Testcase to Set an valid TransitionState and timeout time then  check for TransitionStateListener(scenario-2)  */

public class TestCase11 extends TestCase {

	SystemManager systemManager = null;

	FrontPanelDisplayControl frontPanelDisplayControl = null;

	TestCaseParam tcp = null;

	int timeOutTime = -1;

	String alphanumericNum = null;

	Listener TransitionStateListener = null;

	public boolean init(String sequenceId, TestCaseParam param) {

		TestLog.debug("Inside init");
		TransitionStateListener = new Listener();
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

			TestLog.debug("Registering a TransitionStateListener");
			frontPanelDisplayControl
					.registerFrontPanelTransitionStateListener(TransitionStateListener);

			alphanumericNum = ParameterExtractor.getStringParamValue(tcp,
					"alphanumericNum");

			TestLog.debug("displaying current time:");
			frontPanelDisplayControl
					.displayCurrentTime(frontPanelDisplayControl.HOUR_12);

			timeOutTime = ParameterExtractor.getIntParamValue(tcp,
					"timeOutTime");
			TestLog.debug("timeOutTime to be set is:" + timeOutTime);

			TestLog.debug("displaying currentTime ");
			frontPanelDisplayControl.setTransitionState(
					FrontPanelDisplayControl.DISPLAY_BLANK, timeOutTime);
			stall(15000);

		} catch (InvalidParameterException e) {
			TestLog.debug(" got InvalidParameterException so TestCase Failed");
			e.printStackTrace();
			setResult(FAIL);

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

	public class Listener implements FrontPanelTransitionStateListener {

		public void transitionStateChangeNodification(byte fromState,
				byte toState) {

			if ((fromState == frontPanelDisplayControl.DISPLAY_CURRENT_TIME)
					&& (toState == frontPanelDisplayControl.DISPLAY_BLANK)) {
				TestLog.debug("TestCase Passed");
				setResult(PASS);
				stall(0);
			} else {
				TestLog.debug("TestCase failed");
				setResult(FAIL);
			}
		}
	}

	public void unInit() {

		TestLog.debug("Inside Uninit");

		try {
			frontPanelDisplayControl
					.deRegisterFrontPanelTransitionStateListener(TransitionStateListener);

		} catch (Exception e) {
			TestLog.debug("General Exception");
			e.printStackTrace();
		}

		systemManager = null;

		frontPanelDisplayControl = null;

		tcp = null;
	}
}
