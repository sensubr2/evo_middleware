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
 *  File Name               :  TestCase6t.java
 *  Author                  :  Prathik R
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.gamesengine;

import java.io.IOException;

import com.nds.core.CoreFile;
import com.nds.core.FileListener;
import com.nds.core.gamesengine.GamesEngineException;
import com.nds.core.gamesengine.Image;
import com.nds.core.gamesengine.sprite.ImageSprite;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/**
 * 
 * Creation of Image sprite using constructor ImageSprite(Image) should not
 * thrown any exception
 * 
 */
public class TestCase6t extends TestCase implements FileListener {

	private CoreFile coreFile;
	Image img;

	private boolean testcasePassed = false;

	public boolean init(String sequenceId, TestCaseParam param) {
		coreFile = new CoreFile("black.png", this, FileListener.FILE_ACQUIRED
				| FileListener.FILE_NOT_ACQUIRED);
		try {
			coreFile.open();
		} catch (IOException e) {
			TestLog
					.debug("[TestCase6t] [execute] Exception caught  while opening ");
		}
		stall(gamesengineSuite.STALL_TIME);
		return true;
	}

	public void execute() {
		try {
			new ImageSprite(img);
			testcasePassed = true;

		} catch (GamesEngineException e) {
			TestLog.debug("[TestCase6t] [fileStateChanged] Exception caught while creating image sprite");
			testcasePassed = false;
		}

		if (testcasePassed) {
			setResult(PASS);
		} else {
			setResult(FAIL);
		}

	}

	public void unInit() {
		coreFile = null;
		img = null;
		System.gc();
	}

	public void fileStateChanged(CoreFile arg0, int arg1) {

		if ((arg1 & FileListener.FILE_ACQUIRED) == FileListener.FILE_ACQUIRED) {
			img = new Image(arg0, gamesengineSuite.getUniqueImageId());
		}
	}

}
