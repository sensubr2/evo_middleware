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
 *  File Name               :  TestCase17j
 *  Author                  :  Prathik R
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.gamesengine;

import com.nds.core.gamesengine.GamesEngineException;
import com.nds.core.gamesengine.LayerManager;
import com.nds.core.gamesengine.sprite.ArcSprite;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/**
 * Invoke the invalidate API on layer manager should not throw any exception
 * 
 */
public class TestCase17j extends TestCase  {

	private TestCaseParam tc = null;

	private int xValue1, yValue1;

	private final boolean fill1 = false;

	private ArcSprite arcSprite1;

	private int startangle1 = 0;

	private final int endangle1 = 0;

	private boolean testcasepassed = false;

	private int x_invalidate = 0;

	private int y_invalidate = 0;

	private int width_invalidate = 0;

	private int height_invalidate = 0;

	private int width1;

	private int height1;

	public boolean init(String sequenceId, TestCaseParam param) {
		tc = param;
		xValue1 = 30;
		yValue1 = 30;
		width1 = 150;
		height1 = 150;
		startangle1 = 90;
		x_invalidate = ParameterExtractor.getIntParamValue(tc, "x_invalidate");
		y_invalidate = ParameterExtractor.getIntParamValue(tc, "y_invalidate");
		width_invalidate = ParameterExtractor.getIntParamValue(tc,
				"width_invalidate");
		height_invalidate = ParameterExtractor.getIntParamValue(tc,
				"height_invalidate");

		return true;
	}

	public void unInit() {
		System.gc();
	}

	public void execute() {

		try {
			arcSprite1 = new ArcSprite(xValue1, yValue1, width1, height1,
					startangle1, endangle1, fill1);
			LayerManager.getInstance().add(arcSprite1);
			LayerManager.getInstance().invalidate(x_invalidate, y_invalidate,
					width_invalidate, height_invalidate);
			testcasepassed = true;
		} catch (GamesEngineException e) {
			TestLog
					.debug("[TestCase17j] [execute] Exception caught while invalidation");
			testcasepassed = false;
		}

		if (testcasepassed) {
			setResult(PASS);
		} else {
			setResult(FAIL);
		}

	}

}
