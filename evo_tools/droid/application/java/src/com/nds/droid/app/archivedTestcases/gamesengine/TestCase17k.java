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
 *  File Name               :  TestCase17k.java
 *  Author                  :  Prathik R
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.gamesengine;

import com.nds.core.gamesengine.GamesEngineException;
import com.nds.core.gamesengine.LayerManager;
import com.nds.core.gamesengine.sprite.ArcSprite;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/**
 * invoke the update API on the layer manager API should not thrown any
 * exception
 */
public class TestCase17k extends TestCase  {
	TestCaseParam tc = null;

	private int xValue1, yValue1;

	private final boolean fill1 = false;

	private ArcSprite arcSprite1;

	private int startangle1 = 0;

	private int endangle1 = 0;

	boolean testcasepassed = false;

	private int width1;

	private int height1;

	public boolean init(String sequenceId, TestCaseParam param) {
		tc = param;
		xValue1 = 30;
		yValue1 = 30;
		width1 = 150;
		height1 = 150;
		startangle1 = 90;
		endangle1 = 90;
		return true;
	}

	public void execute() {
		try {

			arcSprite1 = new ArcSprite(xValue1, yValue1, width1, height1,
					startangle1, endangle1, fill1);
			LayerManager.getInstance().add(arcSprite1);
		} catch (GamesEngineException e) {
			TestLog
					.debug("[TestCase17k] [execute] Exception caught test case failed");
		}
		
		LayerManager.getInstance().removeAllSprites();
		try {
			LayerManager.getInstance().update();
			testcasepassed = true;
		} catch (GamesEngineException e) {
			TestLog
					.debug("[TestCase17k] Exception caught while performing layer manager update"
							+ e);
			testcasepassed = false;
		}

		if (testcasepassed) {
			setResult(PASS);
		} else {
			setResult(FAIL);
		}
	}
	

	public void unInit() {
		System.gc();
	}


}
