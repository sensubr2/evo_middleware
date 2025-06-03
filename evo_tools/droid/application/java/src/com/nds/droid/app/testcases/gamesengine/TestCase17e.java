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
 *  File Name               :  TestCase17e.java
 *  Author                  :  Prathik R
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.gamesengine;

import com.nds.core.gamesengine.LayerManager;
import com.nds.core.gamesengine.sprite.TextSprite;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;

/**
 * Add a Text sprite to the layer using layer manager and validate the results
 * using contains
 */
public class TestCase17e extends TestCase {

	private TextSprite textSprite;

	public boolean init(String sequenceId, TestCaseParam param) {
		textSprite = new TextSprite("Hello\nWorld..?\nThis is just so wierd!!");
		LayerManager.getInstance().add(textSprite);
		return true;
	}

	public void execute() {

		if (LayerManager.getInstance().contains(textSprite)) {
			setResult(PASS);
		} else {
			setResult(FAIL);
		}

	}

	public void unInit() {
		System.gc();
		LayerManager.getInstance().remove(textSprite);
	}

}
