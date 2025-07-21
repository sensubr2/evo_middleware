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
 *  File Name               :  TestCase9n.java
 *  Author                  :  Prathik R
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.gamesengine;

import com.nds.core.gamesengine.collision.RectangleCollisionArea;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/**
 * The getType of the RectangleCollisionArea should return TYPE_RECTANGLE as its
 * type
 * 
 */
public class TestCase9n extends TestCase {

	public boolean init(String sequenceId, TestCaseParam param) {
		return true;
	}

	public void execute() {
		RectangleCollisionArea rectangleCollisionArea = new RectangleCollisionArea();
		if (rectangleCollisionArea.getType() != RectangleCollisionArea.TYPE_RECTANGLE) {
			setResult(FAIL);
			TestLog
					.debug("[TestCase9n] [execute] Expected type of the is TYPE_RECTANGLE and current is "
							+ rectangleCollisionArea.getType());
		} else {
			setResult(PASS);
		}

	}

	public void unInit() {
		System.gc();
	}

}
