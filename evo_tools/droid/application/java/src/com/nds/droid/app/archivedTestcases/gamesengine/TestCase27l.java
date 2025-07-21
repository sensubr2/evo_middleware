package com.nds.droid.app.testcases.gamesengine;
import com.nds.core.gamesengine.GamesEngineException;
import com.nds.core.gamesengine.sprite.Sprite;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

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
 *  Task/Module Name        :  GamesEngine
 *  File Name               :  TestCase27l.java
 *  Author                  :  Prathik R
 *
 *****************************************************************************
 */

/**
 * Invoke the getID API of a sprite class should not thrown any exception
 */
public class TestCase27l extends TestCase {


	private Sprite currentSprite;

	private static int id[];
	
	private static int count;
	
	
	public boolean init(String sequenceId, TestCaseParam param) {
		currentSprite = gamesengineSuite.getSpriteToBeTested(ParameterExtractor
				.getIntParamValue(param, "spriteType"));
		return true;
	}

	
	public void execute() {
		
		try {
			currentSprite.getID();
			setResult(PASS);
//			TestLog.debug("[TestCase27l] [execute] "+ currentSprite.getID());
//			
//			for(int i=0;i<id.length;i++) {
//				
//				if(i != count && id[i] == currentSprite.getID()) {
//					TestLog.debug("[TestCase27l] [execute] i" + i + "Count" + count);
//					testCasePassed = false;
//					TestLog.debug("[TestCase27l] [execute] The ID's assigned to sprite is not unique");
//					break;
//				}
//			}
//			
//			if(testCasePassed) {
//				setResult(PASS);
//			} else {
//				setResult(FAIL);
//			}
				
		}catch (GamesEngineException e) {
			TestLog
					.debug("[TestCase27l] [execute] GamesEngine exception while performing getID operation");
			setResult(FAIL);
		}
		
	}

	
	public void unInit() {
		System.gc();
	}

}
