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
 *  File Name               :  TestCase9j.java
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
 * Validate the offsetx values using getter and setter
 * 
 */
public class TestCase9j extends TestCase {

	private int offsetX;

	public boolean init(String sequenceId, TestCaseParam param) {
		offsetX = ParameterExtractor.getIntParamValue(param, "offsetX");
		return true;
	}

	public void execute() {
		RectangleCollisionArea rectangleCollisionArea = new RectangleCollisionArea();
		try {
			rectangleCollisionArea.setOffsetX(offsetX);
			rectangleCollisionArea.getOffsetX();
			if (rectangleCollisionArea.getOffsetX() == offsetX) {
				setResult(PASS);
			} else {
				TestLog
						.debug("[TestCase9j] [execute] Mismacth in the retrieved values of Offset x"
								+ rectangleCollisionArea);
				setResult(FAIL);
			}
		} catch (GamesEngineException e) {
			TestLog
					.debug("[TestCase9i] [execute] Exception caught while setting OffsetX");
			setResult(FAIL);
		}
	}

	public void unInit() {
		System.gc();
	}

}
