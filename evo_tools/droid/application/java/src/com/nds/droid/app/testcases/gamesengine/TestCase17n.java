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
 *  File Name               :  TestCase17a.java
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
 * validate the removeAllspites from the layer manager and validate the result using using contains
 * 
 */
public class TestCase17n extends TestCase {

	private int xValue1, yValue1,xValue2,yValue2;

	private int  width1, height1 = 0;

	private final boolean fill1 = false;

	private ArcSprite arcSprite,arcSprite1;

	private int startangle1 = 0;

	private int endangle1 = 0;

	private boolean testcasepassed = false;

	public boolean init(String sequenceId, TestCaseParam param) {
		xValue1 = 50;
		yValue1 = 50;
		xValue2 = 100;
		yValue2 = 100;
		width1 = 150;
		height1 = 100;
		startangle1 = 90;
		endangle1 = 90;
		return true;
	}

	public void execute() {

		try {
			arcSprite = new ArcSprite(xValue1, yValue1, width1, height1,
					startangle1, endangle1, fill1);
			arcSprite1 = new ArcSprite(xValue2, yValue2, width1, height1,
					startangle1, endangle1, fill1);
			try {
				LayerManager.getInstance().add(arcSprite);
				LayerManager.getInstance().add(arcSprite1);
				LayerManager.getInstance().removeAllSprites();
				if (LayerManager.getInstance().contains(arcSprite) || LayerManager.getInstance().contains(arcSprite1)) {
					testcasepassed = false;
				} else {
					testcasepassed = true;
				}

			} catch (GamesEngineException e) {
				TestLog
						.debug("Exception caught while creating"
								+ e.getErrorMessage());
				testcasepassed = false;
			}
		
		} catch (GamesEngineException e) {
			TestLog.debug("Exception caught while creating ARC sprite");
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
