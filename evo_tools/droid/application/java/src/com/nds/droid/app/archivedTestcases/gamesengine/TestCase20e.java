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
 *  File Name               :  TestCase20e.java
 *  Author                  :  Prathik R
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.gamesengine;

import com.nds.core.gamesengine.sprite.TextSprite;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/**
 * 
 * Validate the Alignment API of text sprite using getter and setter methods
 * 
 */
public class TestCase20e extends TestCase {

	private String input = null;
	private int allignmentToBeSet;

	public boolean init(String sequenceId, TestCaseParam param) {
		 allignmentToBeSet = ParameterExtractor.getIntParamValue(param, "allignmentToBeSet");
		return true;
	}

	public void execute() {

		input = "input for textsprite constructor 2";
		TextSprite textSprite = new TextSprite(input);
		textSprite.setTextAlignment(allignmentToBeSet);
		int currentAllignment = textSprite.getTextAlignment();
		if (currentAllignment != allignmentToBeSet) {
			TestLog.debug("[TestCase20e] [execute] The allignment "
					+ "set and retrieved does not match");
			setResult(FAIL);
		} else {
			setResult(PASS);
		}
	}

	public void unInit() {
		input = null;
	}
}
