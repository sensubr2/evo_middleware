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
 *  File Name               :  TestCase2g.java
 *  Author                  :  Prathik R
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.gamesengine;

import com.nds.core.gamesengine.collision.CircleCollisionArea;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/**
 * 
 * Creation of circle collision with empty constructor should not thrown any
 * exception
 * 
 */
public class TestCase2g extends TestCase {
	int xOffset = 0;
	int yOffset = 0;
	int radius = 0;
	boolean xySet = false;
	boolean radiusSet = false;
	TestCaseParam tcParam = null;
	CircleCollisionArea circColnAreaWithEmptyConstr = null;

	public boolean init(String str, TestCaseParam tcp) {
		tcParam = tcp;
		xOffset = ParameterExtractor.getIntParamValue(tcParam, "xOffset");
		yOffset = ParameterExtractor.getIntParamValue(tcParam, "yOffset");
		radius = ParameterExtractor.getIntParamValue(tcParam, "radius");
		return true;
	}

	public void execute() {

		createObject();

		setXYParams();

		setRadius();

		TestLog.debug("XOFFSET::" + xOffset + " YOFFSET::" + yOffset
				+ "  RADIUS::" + radius);
		TestLog.debug("XYSET:::" + xySet + " radiusSet:::" + radiusSet);
		if (xySet) {
			setResult(PASS);
		} else {
			setResult(FAIL);
		}

	}

	public void createObject() {
		try {
			circColnAreaWithEmptyConstr = new CircleCollisionArea();
		} catch (Exception e) {
			TestLog.debug("FAILED while Creating CircleCollisionArea object:");
		}

	}

	public void setXYParams() {
		try {
			circColnAreaWithEmptyConstr.setOffset(xOffset, yOffset);
			xySet = true;
		} catch (Exception e) {
			TestLog.debug("FAILED while setting X & Y OFFSET::");
		}
	}

	public void setRadius() {
		try {
			circColnAreaWithEmptyConstr.setRadius(radius);
			radiusSet = true;
		} catch (Exception e) {
			TestLog.debug("FAILED while setting RADIUS::");
		}
	}

	public void unInit() {
		System.gc();
	}
}
