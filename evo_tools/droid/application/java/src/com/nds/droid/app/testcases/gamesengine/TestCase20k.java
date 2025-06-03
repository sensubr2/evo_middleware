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
 *  File Name               :  TestCase20k.java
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
 * Validate the font using getter and setter method
 */
public class TestCase20k extends TestCase {

	private TextSprite textsprite;
	private Font font;

	public boolean init(String sequenceId, TestCaseParam param) {
		String inputString = "String for text sprite";
		textsprite = new TextSprite(inputString);
		font = null;
		font = new Font("STAR", 30);
		font.setBold();
		textsprite.setFont(font);

		return true;
	}

	public void execute() {
		Font getfont = textsprite.getFont();

		if (font.toString().equals(getfont.toString())) {
			setResult(PASS);
		} else {
			TestLog
					.debug("[TestCase20k] [execute] Miamatch in the font set and the font retrieved");
			setResult(FAIL);
			TestLog.debug("[TestCase20k] [execute] ");
		}

	}

	public void unInit() {
		System.gc();
	}

}
