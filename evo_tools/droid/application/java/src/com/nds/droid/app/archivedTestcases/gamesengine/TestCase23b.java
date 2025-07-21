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
 *  File Name               :  TestCase23b.java
 *  Author                  :  Prathik R
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.gamesengine;

import com.nds.core.gamesengine.GamesEngineException;
import com.nds.core.gamesengine.animation.MultiFrameAnimation;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/**
 * 
 * Create a Multiframe animation object using MultiFrameAnimation() constructor
 * 
 */
public class TestCase23b extends TestCase {

	public boolean init(String sequenceId, TestCaseParam tcp) {
		return true;
	}

	public void execute() {
		try {
			new MultiFrameAnimation();
			setResult(PASS);
		} catch (GamesEngineException e) {
			TestLog
					.debug("[TestCase23b] [execute] Exception caught while creating multipframe animation using default "
							+ "construtor");
			setResult(FAIL);
		}
	}

	public void unInit() {
		System.gc();
	}

}
