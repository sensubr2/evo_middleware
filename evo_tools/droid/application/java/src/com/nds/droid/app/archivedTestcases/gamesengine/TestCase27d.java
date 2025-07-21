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
 *  Task/Module Name        :  VOD
 *  File Name               :  TestCase27d.java
 *  Author                  :  Prathik R
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.gamesengine;

import com.nds.core.gamesengine.GamesEngineException;
import com.nds.core.gamesengine.sprite.ArcSprite;
import com.nds.core.gamesengine.sprite.Sprite;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/**
 * 
 * Perform a draw to canvas on ARC sprite should not thrown any exception
 *
 */
public class TestCase27d extends TestCase {

	private Sprite spriteToBeTested;
	
	public boolean init(String sequenceId, TestCaseParam param) {
		spriteToBeTested = gamesengineSuite.getSpriteToBeTested(ParameterExtractor
				.getIntParamValue(param, "spriteType"));
		spriteToBeTested = new ArcSprite(50,50,90,90,true);
		return true;
	}

	public void execute() {
		try {
		spriteToBeTested.draw2Canvas();
		setResult(PASS);
		}catch(GamesEngineException e) {
			TestLog.debug("[TestCase27d] [execute] GamesEngineException while drwing arc sprite to canavas"
					+ e.getErrorMessage());
			setResult(FAIL);
		}
	}


	public void unInit() {
		System.gc();
	}

}
