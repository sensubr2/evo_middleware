/****************************************************************************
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
 *  File Name               :  TestCase17d.java
 *  Author                  :  Prathik R
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.gamesengine;

import java.awt.Point;

import com.nds.core.gamesengine.LayerManager;
import com.nds.core.gamesengine.sprite.PolySprite;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;

/**
 * Add a poly sprite to the layer using layer manager and validate the results
 * using contains
 * 
 */
public class TestCase17d extends TestCase {


	private PolySprite polySprite;

	public boolean init(String sequenceId, TestCaseParam param) {
		return true;
	}

	public void execute() {
		java.awt.Point[] points = { new Point(0, 2), new Point(10, 20),
				new Point(20, 25), new Point(18, 20), new Point(0, 35) };
		polySprite = new PolySprite(points, true);
		LayerManager.getInstance().add(polySprite);
		if (LayerManager.getInstance().contains(polySprite)) {
			setResult(PASS);
		} else {
			setResult(FAIL);
		}
	}

	public void unInit() {
		LayerManager.getInstance().remove(polySprite);
		System.gc();
	}

}
