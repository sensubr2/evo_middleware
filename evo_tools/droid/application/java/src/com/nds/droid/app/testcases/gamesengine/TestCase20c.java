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
 *  File Name               :  TestCase20c.java
 *  Author                  :  Prathik R
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.gamesengine;

import com.nds.core.daVinci.Font;
import com.nds.core.gamesengine.sprite.TextSprite;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/**
 * Validate the line gap of text sprite
 */
public class TestCase20c extends TestCase {

	private String input = null;

	private int linegap = 10;

	public boolean init(String sequenceId, TestCaseParam param) {
		linegap = ParameterExtractor.getIntParamValue(param, "linegap");
		return true;
	}

	public void execute() {
		try {
			Font font = null;
			font = new Font("STAR", 32);
			String demo = "Text sprite demo for constructor 2";
			TextSprite textSprite = new TextSprite(font, demo);
			textSprite.setText(input);
			textSprite.setLineGap(linegap);
			int retrievedLineGap = textSprite.getLineGap();
			TestLog
					.debug(" [TestCase20c] [execute] execute with positive test case"
							+ retrievedLineGap);
			if (linegap != retrievedLineGap) {
				setResult(FAIL);
				TestLog
						.debug("[TestCase20c] [execute] The Gap value set and retrieved does not match");
			} else {
				setResult(PASS);
			}
		} catch (Exception e) {
			TestLog.debug("[TestCase20c] [execute] Exception caught");
		}
	}

	public void unInit() {
		input = null;
		linegap = 0;
		System.gc();
	}

}
