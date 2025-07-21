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
 *  File Name               :  TestCase1k.java
 *  Author                  :  Prathik R
 *
 *****************************************************************************/

package com.nds.droid.app.testcases.gamesengine;

import com.nds.core.gamesengine.GamesEngineException;
import com.nds.core.gamesengine.sprite.ArcSprite;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/**
 * 
 * Verify the start angle of a arc sprite using getter and setter
 * 
 */
public class TestCase1k extends TestCase {


	private ArcSprite arc;

	private int x, y,startAngle;


	public boolean init(String sequenceId, TestCaseParam param) {
		x = 15;
		y = 15;
		startAngle = ParameterExtractor.getIntParamValue(param,"startAngle");
		return true;
	}

	public void execute() {

		arc = new ArcSprite();
		arc.setX(x);
		arc.setY(y);
		try {
		arc.setStartAngle(startAngle);
		if(startAngle == arc.getStartAngle()) {
			setResult(PASS);
		} else {
			TestLog.debug("[TestCase1k] [execute] Expected angle + "
					+ startAngle + "Actual angle" + arc.getStartAngle());
			setResult(FAIL);
		}
		}catch(GamesEngineException e) {
			TestLog.debug("[TestCase1k] [execute] Faled to set start angle for an arc sprite");
			setResult(FAIL);
		}

	}

	public void unInit() {
		x = 0;
		y = 0;
		startAngle = 0;
		arc = null;
		System.gc();
	}
}
