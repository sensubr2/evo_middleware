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
 *  File Name               :  TestCase8s.java
 *  Author                  :  Prathik R
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.gamesengine;

import java.awt.Point;

import com.nds.core.gamesengine.GamesEngineException;
import com.nds.core.gamesengine.animation.MotionAnimation;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/**
 * 
 * The setPoints of the motion animation should not thrown any exception
 * 
 */
public class TestCase8s extends TestCase {

	private MotionAnimation motionAnimation = null;

	public boolean init(String sequenceId, TestCaseParam tcp) {

		motionAnimation = new MotionAnimation();
		return true;
	}

	public void execute() {

		try {
			Point[] pointArray = { new Point(), new Point() };
			motionAnimation.setPoints(pointArray);
			setResult(PASS);
		} catch (GamesEngineException e) {
			TestLog.debug("Excepition caught Test case failed "
					+ e.getMessage());
			setResult(FAIL);
		}
	}

	public void unInit() {
		System.gc();
	}

}
