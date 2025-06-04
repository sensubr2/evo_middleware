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
 *  File Name               :  TestCase17h.java
 *  Author                  :  Prathik R
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.gamesengine;

import com.nds.core.gamesengine.LayerManager;
import com.nds.core.gamesengine.sprite.ArcSprite;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/**
 * Add the sprite to the layers,perform remove all on layer manager and validate
 * the results
 */
public class TestCase17h extends TestCase {

	private int xValue1, yValue1, width1, height1 = 0;

	private int xValue2, yValue2, width2, height2 = 0;

	private final boolean fill1 = false;

	private final boolean fill2 = false;

	private ArcSprite arcSprite2, arcSprite1;

	private int startangle1 = 0;

	private int startangle2 = 0;

	private int endangle1 = 0;

	private int endangle2 = 0;

	public boolean init(String sequenceId, TestCaseParam param) {
		xValue1 = 30;
		yValue1 = 30;
		width1 = 150;
		height1 = 150;
		xValue2 =  60;
		yValue2 =  60;
		width2 =  150;
		height2 = 150;
		startangle1 = 90;
		startangle2 = 90;
		endangle1 = 90;
		endangle2 = 90;
		return true;
	}

	public void execute() {
		arcSprite1 = new ArcSprite(xValue1, yValue1, width1, height1,
				startangle1, endangle1, fill1);
		arcSprite2 = new ArcSprite(xValue2, yValue2, width2, height2,
				startangle2, endangle2, fill2);
		LayerManager currentInstance = LayerManager.getInstance();
		currentInstance.add(arcSprite1);
		currentInstance.add(arcSprite2);
		currentInstance.removeAll();
		if (currentInstance.contains(arcSprite1)
				|| currentInstance.contains(arcSprite2)) {
			TestLog.debug("[TestCase17h] [execute] The remove operation failed");
			setResult(FAIL);
		} else {
			TestLog
					.debug("[TestCase17h] [execute] all the sprites successfully removed: Test cases passed");
			setResult(PASS);
		}
	}
	
	public void unInit() {
		System.gc();
	}
}
