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
 *  File Name               :  TestCase27h.java.java
 *  Author                  :  Prathik R
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.gamesengine;

import com.nds.core.gamesengine.GamesEngineException;
import com.nds.core.gamesengine.sprite.Sprite;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/**
 *
 * Validate the blit mode and values set using setBlitMode for a sprite
 * 
 */
public class TestCase27h extends TestCase {

	private Sprite currentSprite;
	private int blitParam,blitMode;
	
	public boolean init(String sequenceId, TestCaseParam param) {
		currentSprite = gamesengineSuite.getSpriteToBeTested(ParameterExtractor
				.getIntParamValue(param, "spriteType"));
		blitParam = ParameterExtractor.getIntParamValue(param,"blitParam");
		blitMode = ParameterExtractor.getIntParamValue(param,"blitMode");
		return true;
	}
	
	public void execute() {
		try {
			currentSprite.setBlitMode(blitParam, blitMode);
			if (currentSprite.getBlitMode()[0] == blitParam
					&& currentSprite.getBlitMode()[1] == blitParam)
			setResult(PASS);
		}catch (GamesEngineException e) {
			TestLog
					.debug("[TestCase27h] [execute] Exception caught setting blit mode on a sprite");
			setResult(FAIL);
		}
	}


	public void unInit() {
		System.gc();
	}

}
