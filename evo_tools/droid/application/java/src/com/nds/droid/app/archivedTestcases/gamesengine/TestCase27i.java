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
 *  File Name               :  TestCase27i.java.java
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
 * Validate the depth values of a sprite 
 */

public class TestCase27i extends TestCase {

	private Sprite currentSprite;

	private int depth;

	public boolean init(String sequenceId, TestCaseParam param) {
		currentSprite = gamesengineSuite.getSpriteToBeTested(ParameterExtractor
				.getIntParamValue(param, "spriteType"));
		depth = ParameterExtractor.getIntParamValue(param, "depth");
		return true;
	}

	public void execute() {
		try {
			currentSprite.setDepth(depth);
			if (depth == currentSprite.getDepth()) {
				setResult(PASS);
			} else {
				TestLog
						.debug("[TestCase27i] [execute] Mismatch in the depth value set and retieved"
								+ currentSprite.getDepth()
								+ "Expected depth"
								+ depth);
				setResult(FAIL);
			}
		} catch (GamesEngineException e) {
			TestLog
					.debug("[TestCase27i] [execute] GamesEngineException while performing setDepth operation on sprite");
		}

	}

	public void unInit() {
		System.gc();
	}

}
