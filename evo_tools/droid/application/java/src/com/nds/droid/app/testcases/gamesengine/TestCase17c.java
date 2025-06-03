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
 *  File Name               :  TestCase17c.java
 *  Author                  :  Prathik R
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.gamesengine;

import com.nds.core.gamesengine.LayerManager;
import com.nds.core.gamesengine.sprite.ArcSprite;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;

/**
 * Perform the remove operation on layer manager and validate the results using
 * contains
 */
public class TestCase17c extends TestCase {

	private int xValue1, yValue1, width1, height1;

	private final boolean fill1 = false;

	private ArcSprite arcSprite1;

	private int startangle1 = 0;

	private final int endangle1 = 0;

	public boolean init(String sequenceId, TestCaseParam param) {
		xValue1 = 30;
		yValue1 = 30;
		width1 = 150;
		height1 = 150;
		startangle1 = 90;
		return true;
	}

	public void execute() {
		arcSprite1 = new ArcSprite(xValue1, yValue1, width1, height1,
				startangle1, endangle1, fill1);
		LayerManager.getInstance().add(arcSprite1);
		LayerManager.getInstance().remove(arcSprite1);

		if (LayerManager.getInstance().contains(arcSprite1)) {
			setResult(FAIL);
		} else {
			setResult(PASS);
		}

	}

	public void unInit() {
		System.gc();
	}

}
