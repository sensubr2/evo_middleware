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
 *  File Name               :  TestCase2e.java
 *  Author                  :  Prathik R
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.gamesengine;

import com.nds.core.gamesengine.collision.CircleCollisionArea;
import com.nds.core.gamesengine.collision.CollisionArea;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;

/**
 * Validate the type of circle collision area
 * 
 */
public class TestCase2e extends TestCase {

	private CircleCollisionArea cca = null;

	private boolean testcasePassed = false;

	public boolean init(String sequenceId, TestCaseParam param) {

		cca = new CircleCollisionArea();
		return true;
	}

	public void execute() {
		int type1 = cca.getType();
		if (type1 == CollisionArea.TYPE_CIRCLE) {
			testcasePassed = true;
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
