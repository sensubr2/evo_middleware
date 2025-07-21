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
 *  File Name               :  TestCase20f.java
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
 * Validate the set fill color API of text sprite
 */
public class TestCase20f extends TestCase {

	private String input = null;

	private Color color;

	private int type = 0;

	private TextSprite textSprite;

	public boolean init(String sequenceId, TestCaseParam param) {
		input = "input for textsprite constructor 2";
		textSprite = new TextSprite(input);
		textSprite.setText(input);
		color = new Color(type);
		textSprite.setFillColor(color);
		return true;
	}

	public void execute() {

		try {
			Color currentcolor = textSprite.getFillColor();
			TestLog.debug("[TestCase20f] [execute] " + currentcolor.toString());
			if (color.toString().equals(currentcolor.toString())) {
				setResult(PASS);
			} else {
				TestLog
						.debug(" [TestCase20f] [execute] Mismatch in the color set and color retrieved");
				setResult(FAIL);
			}
		} catch (GamesEngineException e) {
			TestLog
					.debug("[TestCase20f] [execute] Exception caught while performing set color");
			setResult(FAIL);
		}
	}

	public void unInit() {
		input = null;
		color = null;
		type = 0;
		System.gc();
	}
}
