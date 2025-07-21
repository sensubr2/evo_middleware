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
 *  File Name               :  TestCase8f.java
 *  Author                  :  Prathik R
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.gamesengine;

import com.nds.core.gamesengine.GamesEngineException;
import com.nds.core.gamesengine.animation.MotionAnimation;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;

/**
 * 
 * Validate the x-value using getter and setter methods
 * 
 */
public class TestCase8f extends TestCase {

	private MotionAnimation motionAnimation = null;

	private int xvalue;

	public boolean init(String sequenceId, TestCaseParam tcp) {

		motionAnimation = new MotionAnimation();
		xvalue = ParameterExtractor.getIntParamValue(tcp, "x-value");
		motionAnimation.setDx(xvalue);
		return true;
	}

	public void execute() {

		int currentXvalue = 0;

		try {
			currentXvalue = motionAnimation.getDx();
		} catch (GamesEngineException e) {
			setResult(FAIL);
			return;
		}

		if (currentXvalue == xvalue) {
			setResult(PASS);
		} else {
			setResult(FAIL);
		}
		
	}

	public void unInit() {
		System.gc();
	}

}
