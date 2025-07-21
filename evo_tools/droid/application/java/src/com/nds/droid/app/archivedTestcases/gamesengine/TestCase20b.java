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
 *  File Name               :  TestCase20b.java
 *  Author                  :  Prathik R
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.gamesengine;

import com.nds.core.daVinci.Font;
import com.nds.core.gamesengine.GamesEngineException;
import com.nds.core.gamesengine.sprite.TextSprite;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/**
 * 
 * Validate the getText API of the TextSprite
 * 
 */
public class TestCase20b extends TestCase {

	private Font font;
	private String demo;

	public boolean init(String sequenceId, TestCaseParam param) {
		font = null;
		font = new Font("STAR", 32);
		demo = "Text sprite demo for constructor 2";
		return true;
	}

	public void execute() {

		try {
			TextSprite textSprite = new TextSprite(font, demo);
			String currentString = textSprite.getText();
			if (demo.equals(currentString)) {
				setResult(PASS);
			} else {
				TestLog
						.debug("[TestCase20b] [execute] Mismatch in the retrieved text");
				setResult(FAIL);
			}
		} catch (GamesEngineException e) {
			setResult(FAIL);
		}

	}

	public void unInit() {
		System.gc();
	}

}
