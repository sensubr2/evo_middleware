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
 *  File Name               :  TestCase6c.java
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
import com.nds.core.gamesengine.sprite.Sprite;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/**
 * Validate the type of the image sprite. i.E getType() should return
 * Sprite.TYPE_IMAGE
 */
public class TestCase6c extends TestCase implements FileListener {

	private CoreFile coreFile1, coreFile2;
	private Image[] imgArray = new Image[2];
	private int imageCount = 0;
	private String currentFileName = "";
	private boolean testCasepassed;

	public boolean init(String sequenceId, TestCaseParam param) {
		coreFile1 = new CoreFile("black.png", this, FileListener.FILE_ACQUIRED
				| FileListener.FILE_NOT_ACQUIRED);
		coreFile2 = new CoreFile("image1.png", this, FileListener.FILE_ACQUIRED
				| FileListener.FILE_NOT_ACQUIRED);

		try {
			coreFile1.open();
			coreFile2.open();
		} catch (IOException e) {
			TestLog.debug("[TestCase6c] [execute] " + e.getMessage());
		}

		stall(gamesengineSuite.STALL_TIME);
		return true;
	}

	public void execute() {
		if (imageCount == 2) {
			try {
				ImageSprite imgs = new ImageSprite(imgArray);
				if (Sprite.TYPE_IMAGE != imgs.getType()) {
					TestLog.debug("[TestCase6c] [execute] received is "
							+ Sprite.TYPE_IMAGE
							+ " instead of Sprite.TYPE_IMAGE ");
					testCasepassed = false;
				} else {
					testCasepassed = true;
				}
			} catch (GamesEngineException e) {
				TestLog.debug("[TestCase6c] [execute] Failed to load the images" + e.getErrorMessage());
				setResult(FAIL);
			}
		} else {
			TestLog.debug("[TestCase6c] [execute] Failed to load the images");
			testCasepassed = false;
		}

		if (testCasepassed) {
			TestLog.debug("[TestCase6c] [execute] Test case passed");
			setResult(PASS);
		} else {
			TestLog.debug("[TestCase6c] [execute] Test case failed");
			setResult(FAIL);
		}
	}

	public void unInit() {
		try {
			coreFile1.close();
			coreFile2.close();
		} catch (IOException e) {
			TestLog.debug("IOException caught while closing the file"
					+ e.getMessage());
		}
		System.gc();
		imgArray = null;
	}

	public void fileStateChanged(CoreFile file, int flags) {
		TestLog.debug("[TestCase6c] [fileStateChanged] " + file.getName());
		if (!(currentFileName.equals(file.getName()))) {
			currentFileName = file.getName();
			imgArray[imageCount] = new Image(file, gamesengineSuite
					.getUniqueImageId());
			imageCount++;
			TestLog
					.debug("[TestCase6c] [fileStateChanged] The length of the array"
							+ imgArray.length);
		}
	}
}
