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
 *  File Name               :  TestCase13a.java
 *  Author                  :  Prathik R
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.gamesengine;

import com.nds.core.gamesengine.GamesEngineException;
import com.nds.core.gamesengine.sprite.RectangleSprite;
import com.nds.core.gamesengine.sprite.Sprite;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/**
 * creation of RectangleSprite using constructor RectangleSprite() should not
 * thrown any exception
 */

public class TestCase13f extends TestCase {

	public boolean init(String sequenceId, TestCaseParam param) {
		return true;
	}

	public void execute() {
		try {
			RectangleSprite rectangleSprite = new RectangleSprite();
			if (rectangleSprite.getType() == Sprite.TYPE_RECTANGLE) {
				setResult(PASS);
			} else {
				setResult(FAIL);
				TestLog
						.debug("[TestCase13f] [execute] Invalid sprite type foound");
			}
		} catch (GamesEngineException e) {
			TestLog.debug("[TestCase13f] [execute] " + e.getMessage());
			setResult(FAIL);
		}
	}

	public void unInit() {
		System.gc();
	}

}
