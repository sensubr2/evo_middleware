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
 *  File Name               :  TestCase20g.java
 *  Author                  :  Prathik R
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.gamesengine;

import java.awt.Color;

import com.nds.core.gamesengine.GamesEngineException;
import com.nds.core.gamesengine.sprite.TextSprite;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;

/**
 * Validate the Pen color API using getter and setter methods
 * 
 */
public class TestCase20g extends TestCase {

	private String inputText = "Demos string to be used for text sprite";

	private Color color;

	private int type = 0;

	private TextSprite textsprite;

	public boolean init(String sequenceId, TestCaseParam param) {
		textsprite = new TextSprite(inputText);
		color = new Color(type);
		textsprite.setPenColor(color);
		return true;
	}

	public void execute() {

		try {
			Color currentColor = textsprite.getPenColor();
			if (color.toString().equals(currentColor.toString())) {
				setResult(PASS);
			} else {
				setResult(FAIL);
			}
		} catch (GamesEngineException e) {
			setResult(FAIL);
		}

	}

	public void unInit() {
		inputText = null;
		color = null;
		type = 0;
	}

}
