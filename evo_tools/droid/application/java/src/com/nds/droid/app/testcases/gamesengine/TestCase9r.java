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
 *  File Name               :  TestCase9r.java
 *  Author                  :  Prathik R
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.gamesengine;

import com.nds.core.gamesengine.GamesEngineException;
import com.nds.core.gamesengine.collision.CollisionArea;
import com.nds.core.gamesengine.collision.RectangleCollisionArea;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/**
 * Validate the type of RectangluarCollisionArea
 * 
 */
public class TestCase9r extends TestCase {

	private RectangleCollisionArea rectanglurCollisionArea = null;

	private boolean testcasePassed = false;

	public boolean init(String sequenceId, TestCaseParam param) {
		rectanglurCollisionArea = new RectangleCollisionArea();
		return true;
	}

	public void execute() {

		try {
			int type1 = rectanglurCollisionArea.getType();
			if (type1 == CollisionArea.TYPE_RECTANGLE) {
				testcasePassed = true;
			}
		} catch (GamesEngineException e) {
			TestLog.debug("[TestCase9r] [execute] GamesEngineException "
					+ e.getErrorMessage());
		}

		if (testcasePassed) {
			setResult(PASS);
		} else {
			setResult(FAIL);
		}

	}

	public void unInit() {
		System.gc();
	}

}
