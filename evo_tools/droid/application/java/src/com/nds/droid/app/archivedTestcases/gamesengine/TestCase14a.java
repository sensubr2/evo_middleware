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
 *  File Name               :  TestCase14a.java
 *  Author                  :  Prathik R
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.gamesengine;

import com.nds.core.gamesengine.collision.CollisionArea;
import com.nds.core.gamesengine.collision.PolygonCollisionArea;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;

/**
 * Validate the type of polygon collision area
 * 
 */
public class TestCase14a extends TestCase {

	private PolygonCollisionArea polygonCollisionArea = null;

	private boolean testcasePassed = false;

	public boolean init(String sequenceId, TestCaseParam param) {
		polygonCollisionArea = new PolygonCollisionArea();
		return true;
	}

	public void execute() {
		int type1 = polygonCollisionArea.getType();

		if (type1 == CollisionArea.TYPE_POLYGON) {
			testcasePassed = true;
		}

		if (testcasePassed) {
			setResult(PASS);
		} else {
			setResult(FAIL);
		}

	}

	public void unInit() {

	}

}
