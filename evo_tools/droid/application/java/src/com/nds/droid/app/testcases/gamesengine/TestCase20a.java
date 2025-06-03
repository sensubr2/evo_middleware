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
 *  File Name               :  TestCase20a.java
 *  Author                  :  Prathik R
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.gamesengine;

import com.nds.core.daVinci.Font;
import com.nds.core.gamesengine.sprite.TextSprite;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/**
 * Create a TextSprite object using the default TextSprite constructor
 * 
 */
public class TestCase20a extends TestCase {

	private Font font;

	public boolean init(String sequenceId, TestCaseParam param) {
		font = null;
		font = new Font("STAR", 32);
		return true;
	}

	public void execute() {

		try {
			new TextSprite(font, "Text sprite demo for constructor 2");
			setResult(PASS);
		} catch (Exception e) {
			TestLog
					.debug("[TestCase20a] [execute] Exception caught while performing");
			setResult(FAIL);
		}
	}

	public void unInit() {
		System.gc();
	}

}
