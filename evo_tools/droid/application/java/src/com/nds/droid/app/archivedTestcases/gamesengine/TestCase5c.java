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
 *  File Name               :  TestCase5c.java
 *  Author                  :  Prathik R
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.gamesengine;

import com.nds.core.gamesengine.Game;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/**
 * 
 * The game instance should not be null
 * 
 */
public class TestCase5c extends TestCase {

	public boolean init(String sequenceId, TestCaseParam param) {
		return true;
	}

	public void unInit() {

	}

	public void execute() {

		Game game = Game.getInstance();
		if (game != null) {
			setResult(PASS);
		} else {
			TestLog
					.debug("[TestCase5c] [unInit] Failed to create games instance");
			setResult(FAIL);
		}

	}

}
