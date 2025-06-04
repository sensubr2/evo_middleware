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
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/**
 * 
 * Addition of ARC sprite to the layers using layer manager
 * 
 */
public class TestCase17a extends TestCase {

	private TestCaseParam tc = null;

	private int xValue1, yValue1;

	private int  width1, height1 = 0;

	private final boolean fill1 = false;

	private ArcSprite arcSprite;

	private int startangle1 = 0;

	private int endangle1 = 0;

	private boolean testcasepassed = false;

	public boolean init(String sequenceId, TestCaseParam param) {
		tc = param;
		xValue1 = ParameterExtractor.getIntParamValue(tc, "x1");
		yValue1 = ParameterExtractor.getIntParamValue(tc, "y1");
		width1 = ParameterExtractor.getIntParamValue(tc, "width1");
		height1 = ParameterExtractor.getIntParamValue(tc, "height1");
		startangle1 = ParameterExtractor.getIntParamValue(tc, "startangle1");
		endangle1 = ParameterExtractor.getIntParamValue(tc, "endangle1");
		return true;
	}

	public void execute() {

		try {
			arcSprite = new ArcSprite(xValue1, yValue1, width1, height1,
					startangle1, endangle1, fill1);
			try {
				LayerManager.getInstance().add(arcSprite);

				if (LayerManager.getInstance().contains(arcSprite)) {
					testcasepassed = true;
				} else {
					testcasepassed = false;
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
