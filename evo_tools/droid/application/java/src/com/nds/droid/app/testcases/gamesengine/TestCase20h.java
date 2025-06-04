/****************************************************************************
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
 *  File Name               :  TestCase20h.java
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
 * Validate the text mode using getter and setter methods
 */
public class TestCase20h extends TestCase {

	private int textmode = 0;

	private final String inputString = "Demo string to be used for text sprite creation";

	private TextSprite textsprite;

	public boolean init(String sequenceId, TestCaseParam param) {
		textsprite = new TextSprite(inputString);
		textsprite.setTextMode(textmode);
		return true;
	}

	public void execute() {
		try {
			int retrievedTextMode = textsprite.getTextMode();
			if (retrievedTextMode == textmode) {
				setResult(PASS);
			} else {
				TestLog
						.debug("[TestCase20h] [execute] The text mode set and the text mode retrieved does not match");
				setResult(FAIL);
			}
		} catch (Exception e) {

			setResult(FAIL);
		}
	}

	public void unInit() {
		textmode = 0;
		System.gc();
	}

}
