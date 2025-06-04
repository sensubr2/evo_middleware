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
 *  File Name               :  TestCase6e.java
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
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/**
 * Creation of two images with the same image id should thrown exception
 * 
 */
public class TestCase6e extends TestCase implements FileListener {

	private CoreFile coreFile1, coreFile2;
	private Image[] imgArray = new Image[2];
	private int imageCount = 0;
	private boolean testCasepassed = false;
	private int currentId = gamesengineSuite.getUniqueImageId();

	public boolean init(String sequenceId, TestCaseParam param) {
		coreFile1 = new CoreFile("black.png", this, FileListener.FILE_ACQUIRED
				| FileListener.FILE_NOT_ACQUIRED);
		coreFile2 = new CoreFile("image1.png", this, FileListener.FILE_ACQUIRED
				| FileListener.FILE_NOT_ACQUIRED);

		try {
			coreFile1.open();
			coreFile2.open();
		} catch (IOException e) {
			TestLog.debug("[TestCase6e] [execute] " + e.getMessage());
			testCasepassed = false;
		}
		
		stall(gamesengineSuite.STALL_TIME);
		return true;
	}

	public void execute() {
		if (testCasepassed) {
			TestLog.debug("[TestCase6e] [unInit] Test case passed");
			setResult(PASS);
		} else {
			TestLog.debug("[TestCase6e] [unInit] Test case failed");
			setResult(FAIL);
		}
	}

	public void unInit() {

		for (int i = 0; i < imgArray.length; i++) {
			imgArray[i] = null;
		}

		try {
			coreFile1.close();
			coreFile2.close();
		} catch (IOException e) {
			TestLog.debug("IOException caught while closing the file" + e.getMessage());
		}
		System.gc();
	}

	public void fileStateChanged(CoreFile file, int flags) {
		TestLog.debug("[TestCase6e] [fileStateChanged] " + file.getName());

		try {
			imgArray[imageCount] = new Image(file, currentId);
			TestLog.debug("[TestCase6e] [fileStateChanged] Sucessfull created"
					+ imageCount + "count");
		} catch (GamesEngineException e) {
			TestLog.debug("[TestCase6e] [fileStaeChanged] Exception caught"
					+ e.getErrorMessage());
			testCasepassed = true;
		}
		imageCount++;
	}
}
