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
 *  File Name               :  TestCase2b.java
 *  Author                  :  Prathik R
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.gamesengine;

import com.nds.core.gamesengine.GamesEngineException;
import com.nds.core.gamesengine.collision.CircleCollisionArea;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/**
 * Validate the offsetX, OffsetY and radius using getters of circle collision
 * area.
 * 
 */
public class TestCase2b extends TestCase {

	private int xOffset;

	private int yOffset;

	private int radius;

	public boolean init(String sequenceId, TestCaseParam param) {

		xOffset = ParameterExtractor.getIntParamValue(param, "xOffset");
		yOffset = ParameterExtractor.getIntParamValue(param, "yOffset");
		radius = ParameterExtractor.getIntParamValue(param, "radius");

		return true;
	}

	public void execute() {

		try {
			CircleCollisionArea cca = new CircleCollisionArea(xOffset, yOffset,
					radius);
			if (xOffset == cca.getOffsetX() && yOffset == cca.getOffsetY()
					&& radius == cca.getRadius()) {
				TestLog.debug("[TestCase2b] [execute] All values retrieved");
				setResult(PASS);
			} else {
				TestLog
						.debug("[TestCase2b] [execute] There is mismatch in the input paramaters and the output parameter xOffset"
								+ xOffset + "Yoffeset" + yOffset);
				setResult(FAIL);
			}
		} catch (GamesEngineException e) {
			TestLog
					.debug("[TestCase2b] [execute] GamesEngineException while creating circle collision area"
							+ e.getErrorMessage());
		}

	}

	public void unInit() {
		System.gc();
	}

}
