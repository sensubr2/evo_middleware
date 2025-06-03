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
 *  File Name               :  TestCase20l.java
 *  Author                  :  Prathik R
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.gamesengine;

import com.nds.core.gamesengine.sprite.TextSprite;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/**
 * Creation a text sprite using empty constructor should not thrown any
 * exception
 * 
 */
public class TestCase20l extends TestCase {

	public boolean init(String sequenceId, TestCaseParam param) {

		return true;
	}

	public void execute() {

		try {
			new TextSprite();
			TestLog
					.debug("[TextSpriteTC] [execute] creation of texsprite using empty constructor sucessful");
			setResult(PASS);
		} catch (Exception e) {
			TestLog
					.debug("[TestCase20l] [execute] Exception caught while creation of text sprite");
		}
	}

	public void unInit() {
		System.gc();
	}

}
