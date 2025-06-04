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
 *  Project Name            :  NDS Core EPG Engine
 *  Task/Module Name        :  Games Engine
 *  File Name               :  TestCase20d.java
 *  Author                  :  Prathik R
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.gamesengine;

import com.nds.core.gamesengine.sprite.TextSprite;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/**
 * 
 * Validate the text set by the API setText of the textSprite
 * 
 */
public class TestCase20d extends TestCase {
	TestCaseParam testCaseParam = null;
	boolean testcasePassed = false;
	String input = "input for textsprite constructor 2";
	private TextSprite textSprite;
	private String newText;

	public boolean init(String sequenceId, TestCaseParam param) {
		testCaseParam = param;
		textSprite = new TextSprite(input);
		newText = "Text string after change";
		textSprite.setText(newText);
		return true;
	}

	public void execute() {

		try {
			if (textSprite.getText().equals(newText)) {
				testcasePassed = true;
			} else {
				TestLog
						.debug("[TestCase20d] [execute] Mismatch in the text retrieved  and text set");
				testcasePassed = false;
			}
		} catch (Exception e) {
			testcasePassed = false;
		}

		if (testcasePassed) {
			setResult(PASS);
			TestLog.debug("In execute complete pass");
		} else {
			setResult(FAIL);
			TestLog.debug("In execute complete Fail");
		}

	}

	public void unInit() {
		testCaseParam = null;
		input = null;
	}

}
