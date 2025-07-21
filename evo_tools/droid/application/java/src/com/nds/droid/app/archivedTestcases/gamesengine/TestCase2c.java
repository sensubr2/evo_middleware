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
 *  File Name               :  TestCase2c.java
 *  Author                  :  Prathik R
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.gamesengine;

import com.nds.core.gamesengine.GamesEngineException;
import com.nds.core.gamesengine.collision.CircleCollisionArea;
import com.nds.core.gamesengine.collision.CollisionArea;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/**
 * 
 * Test case to validate the type of the Circle collision object.
 * 
 */
public class TestCase2c extends TestCase {

	public boolean init(String sequenceId, TestCaseParam param) {
		return true;
	}

	public void execute() {

		try {
			CircleCollisionArea cca = new CircleCollisionArea();
			if (cca.getType() == CollisionArea.TYPE_CIRCLE) {
				TestLog
						.debug("[TestCase2c] [execute] The type value is properly set");
				setResult(PASS);
			} else {
				TestLog.debug("[TestCase2c] [execute] Invalid type found "
						+ cca.getType());
				setResult(FAIL);
			}
		} catch (GamesEngineException e) {
			TestLog.debug("[TestCase2c] [execute]GamesEngineException "
					+ e.getErrorMessage());
		}

	}

	public void unInit() {
		System.gc();
	}

}
