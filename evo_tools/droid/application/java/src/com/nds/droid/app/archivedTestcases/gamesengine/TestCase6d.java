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
 *  File Name               :  TestCase6d.java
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
 * create and reset of the sequence should not throw any exception
 */
public class TestCase6d extends TestCase implements FileListener {

	private CoreFile coreFile1, coreFile2;
	private Image[] imgArray = new Image[2];
	private int imageCount = 0;
	private String currentFileName = "";
	private boolean testCasepassed = false;

	public boolean init(String sequenceId, TestCaseParam param) {
		coreFile1 = new CoreFile("black.png", this, FileListener.FILE_ACQUIRED
				| FileListener.FILE_NOT_ACQUIRED);
		coreFile2 = new CoreFile("image1.png", this, FileListener.FILE_ACQUIRED
				| FileListener.FILE_NOT_ACQUIRED);
		try {
			coreFile1.open();
			coreFile2.open();
		} catch (IOException e) {
			TestLog.debug("[TestCase6d] [execute] " + e.getMessage());
		}
		stall(gamesengineSuite.STALL_TIME);
		return true;
	}

	public void execute() {
		if (imageCount == 2) {
			int initialSequence[] = { 1, 2 };
			ImageSprite imgs = new ImageSprite(imgArray);
			try {
				imgs.setSequence(initialSequence);
			} catch (Exception e) {
				testCasepassed = false;
				TestLog.debug("[TestCase6d] [execute] " + e.getMessage());
			}

			try {
				imgs.resetSequence();
			} catch (GamesEngineException e) {
				testCasepassed = false;
				TestLog.debug("[TestCase6d] [execute] " + e.getMessage());
			}

			int retrievedSequence[] = imgs.getSequence();
			if (retrievedSequence[0] != 0 && retrievedSequence[1] != 1) {
				TestLog
						.debug("[TestCase6d] [execute] The reset operation was uncessfull expected is 0 and 1");
				testCasepassed = false;
			} else {
				TestLog
						.debug("[TestCase6d] [execute] Reset operation successful. Value1 = "
								+ retrievedSequence[0]
								+ " Value2 = "
								+ retrievedSequence[1]);
				testCasepassed = true;
			}
		}

		if (testCasepassed) {
			TestLog.debug("[TestCase6d] [unInit] Test case passed");
			setResult(PASS);
		} else {
			TestLog.debug("[TestCase6d] [unInit] Test case failed");
			setResult(FAIL);
		}
	}

	public void unInit() {

		try {
			coreFile1.close();
			coreFile2.close();
		} catch (IOException e) {
			TestLog.debug("IOException caught while closing the file" + e.getMessage());
		}
		System.gc();
		imgArray = null;
	}

	public void fileStateChanged(CoreFile file, int flags) {
		TestLog.debug("[TestCase6d] [fileStateChanged] " + file.getName());
		if (!(currentFileName.equals(file.getName()))) {
			currentFileName = file.getName();
			imgArray[imageCount] = new Image(file, gamesengineSuite.getUniqueImageId());
			imageCount++;
			TestLog.debug("[TestCase6d] [fileStateChanged] The length of the array"
							+ imgArray.length);
		}
	}
	
}
