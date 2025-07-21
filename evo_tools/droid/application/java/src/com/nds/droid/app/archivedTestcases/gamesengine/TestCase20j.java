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
 *  File Name               :  TestCase20j.java
 *  Author                  :  Prathik R
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.gamesengine;

import com.nds.core.gamesengine.GamesEngineException;
import com.nds.core.gamesengine.sprite.Sprite;
import com.nds.core.gamesengine.sprite.TextSprite;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/**
 * Validate the type of the text sprite
 * 
 */
public class TestCase20j extends TestCase {

	private TextSprite textsprite;

	public boolean init(String sequenceId, TestCaseParam param) {
		String input = "input for textsprite constructor 2";
		 textsprite = new TextSprite(input);
		return true;
	}

	public void execute() {
		try {
			if (Sprite.TYPE_TEXT != textsprite.getType()) {
				TestLog.debug("Mismatch in the type of text sprite ");
				setResult(FAIL);
			} else {
				setResult(PASS);
			}
		} catch (GamesEngineException e) {
			TestLog.debug("[TestCase20j] [execute] Exception caught "
					+ "while getting the type of the sprite");
			setResult(FAIL);
		}
	}

	public void unInit() {
		System.gc();
	}

}
