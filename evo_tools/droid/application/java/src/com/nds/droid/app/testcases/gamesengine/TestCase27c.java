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
 *  File Name               :  TestCase27c.java
 *  Author                  :  Prathik R
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.gamesengine;
import java.awt.Rectangle;

import com.nds.core.gamesengine.GamesEngineException;
import com.nds.core.gamesengine.sprite.Sprite;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;


/**
 * Invoke the clearClipBounds API of class should not thrown any exceptions
 */

public class TestCase27c extends TestCase {

	private Sprite spriteToBeTested;
	private Rectangle clipBounds;

	public boolean init(String sequenceId, TestCaseParam param) {
		spriteToBeTested = gamesengineSuite.getSpriteToBeTested(ParameterExtractor
				.getIntParamValue(param, "spriteType"));
		clipBounds = new Rectangle();
		spriteToBeTested.setClipBounds(clipBounds);
		return true;
	}

	public void execute() {
		try {
		spriteToBeTested.clearClipBounds();
		setResult(PASS);
		}catch(GamesEngineException e) {
			TestLog
					.debug("[TestCase27a] [execute] GamesEngineException while clearing clip bounds"
					+ e.getErrorMessage());
			setResult(FAIL);
		}
	}

	public void unInit() {
		System.gc();
	}

}
