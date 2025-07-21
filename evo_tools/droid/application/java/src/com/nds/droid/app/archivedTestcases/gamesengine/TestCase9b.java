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
 *  File Name               :  TestCase9b.java
 *  Author                  :  Prathik R
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.gamesengine;

import com.nds.core.gamesengine.GamesEngineException;
import com.nds.core.gamesengine.collision.RectangleCollisionArea;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/**
 * 
 * Invoke the setHeight API of the class rectangular collision area should not
 * thrown any exception
 * 
 */
public class TestCase9b extends TestCase {

	private int height;

	private boolean testCasePassed = false;

	public boolean init(String sequenceId, TestCaseParam param) {
		height = ParameterExtractor.getIntParamValue(param, "Height");
		return true;
	}

	public void execute() {

		RectangleCollisionArea rectangleCollisionArea = new RectangleCollisionArea();

		if (height >= 0) {
			try {
				rectangleCollisionArea.setHeight(height);
				testCasePassed = true;
			} catch (GamesEngineException e) {
				TestLog
						.debug("[TestCase9b] [execute] Exception caught while setting height");
			}
		} else {
			try {
				rectangleCollisionArea.setHeight(height);
			} catch (GamesEngineException e) {
				TestLog
						.debug("[TestCase9b] [execute] Exception caught while setting height");
				testCasePassed = true;
			}
		}

		if (testCasePassed) {
			setResult(PASS);
		} else {
			setResult(FAIL);
		}

	}

	public void unInit() {
		System.gc();
	}

}
