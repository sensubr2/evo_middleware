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
 *  File Name               :  TestCase1b.java
 *  Author                  :  Prathik R
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.gamesengine;

import com.nds.core.gamesengine.sprite.ArcSprite;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/**
 * 
 * Test case to validate the default values when create the Arcsprite object
 * using the empty arc sprite constructor
 * 
 */
public class TestCase1b extends TestCase {

	public boolean init(String sequenceId, TestCaseParam param) {
		return true;

	}

	public void execute() {
		ArcSprite as = new ArcSprite();

		if (as.getX() == 0 && as.getY() == 0 && as.getHeight() == 0
				&& as.getWidth() == 0 & as.isFilled() == false) {
			TestLog
					.debug("[TestCase1b] [execute] All the default values are properly set");
			setResult(PASS);
		} else {
			TestLog
					.debug("[TestCase1b] [execute] Default values are not properly set"
							+ "x"
							+ as.getX()
							+ "y"
							+ as.getY()
							+ "height"
							+ as.getHeight() + "width" + as.getWidth());
			setResult(FAIL);
		}
	}

	public void unInit() {
		System.gc();
	}

}
