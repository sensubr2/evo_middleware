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
 *  File Name               :  TestCase20i.java
 *  Author                  :  Prathik R
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.gamesengine;

import java.awt.Color;

import com.nds.core.gamesengine.GamesEngineException;
import com.nds.core.gamesengine.sprite.TextSprite;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/**
 * 
 * Validate the shadow color use setter and getter methods
 * 
 */
public class TestCase20i extends TestCase {

	private TextSprite textsprite;
	private Color color;

	public boolean init(String sequenceId, TestCaseParam param) {
		int type = 0;
		String input = "input for textsprite constructor 2";
		textsprite = new TextSprite(input);
		textsprite.setText(input);
		color = new Color(type);
		textsprite.setTextShadowColor(color);
		return true;
	}

	public void execute() {
		try {
			Color retrievedColor = textsprite.getTextShadowColor();
			if (color.toString().equals(retrievedColor.toString())) {
				setResult(PASS);
			} else {
				TestLog.debug("[TestCase20i] [execute] Mismatch in the set"
						+ " shadow color and retrieved shadow color");
				setResult(FAIL);
			}
		} catch (GamesEngineException e) {
			TestLog.debug("[TestCase20i] [execute] ");
			setResult(FAIL);
		}

	}

	public void unInit() {
		System.gc();
	}

}
